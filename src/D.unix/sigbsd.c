/* D.unix/sigbsd.c    emulates bsd signal mechanism on top of V7 one
 *
 * This module provides a signal mechanism similar to that on Berkeley
 * systems, on old System V (and System III, or any system that has only the
 * "old" version 7 signal mechanism).  In this (emulated) model, signals that
 * occur while their handler is executing are queued for delivery later, after
 * the handler has exited.  Signals may be temporarily blocked from delivery,
 * and restored later.
 *
 * This module is not used on bsd systems or System Vr3, or other systems with
 * "bsd signals", since the signal primitives provided by the system already
 * behave this way.
 *
 *  sigset (signo, f)	installs a signal action (ignore, default, or
 *			handler) such that a handler will remain installed
 *			even after the signal is delivered.
 *  sigsys (signo, f)	identical to sigset
 *  sigignore (signo)	temporarily ignores the given signal until it is
 *			released by sigrelse.  If the signal occurs while
 *			it is being ignored, it will never be noticed.
 *  sighold (signo)	defers processing of the given signal until it is
 *			released by sigrelse.  If the signal occurs while
 *			it is held, it will be serviced as soon as the
 *			sigrelse is issued.
 *  sigrelse (signo)	Allows a signal to be serviced again if it had been
 *			held or ignored.  If it had been held, signals that
 *			occurred while it was held will be serviced
 *			instantly.
 *  sigpause (signo)	Unblocks delivery of the given signal and waits for
 *			the delivery of *any* signal.
 *
 * BUGS
 *  Raw system signals are caught by the emulation's internal sigcatch
 *  function, which then dispatches to the function installed by the user
 *  via sigset.  This scheme assumes that if a signal is delivered while the
 *  handler is executing, it will happen while the user's function
 *  (installed by sigset) is executing, rather than while the dispatcher
 *  (sigcatch) is executing.
 *
 * HISTORY
 *  {1}	26-Mar-83 Chris Torek (chris) at University of Maryland
 *	Created.
 */
#include "config.h"
#include "defs.h"
#include "SysSignal.h"	    /* only for USE_BSDSIG_EMULATOR, SIGCHLD_QUEUED */

#if USE_BSDSIG_EMULATOR

/* 
 * This assumes that handler functions installed by signal() revert
 * to SIG_DFL when the signal is delivered.  However, under USG if
 * you try to do signal(SIGCLD, foo) from inside the SIGCLD handler
 * before doing a wait, SIGCLD will get delivered again,  and again,
 * and again...
 *
 * held_sigs      == the signals held via sighold()
 * executing_sigs == the signals held because the signal handler is already
 *                   running
 * pending_sigs   == the signals pending, for sigrelse() or whatever
 */

static long     held_sigs, pending_sigs, executing_sigs;
static int      (*sigfuncs[32]) ();
int             sigcatch ();

visible SIGTYPE     (*
sigset (signo, f)) ()
register        signo;
int             (*f) ();

{
    int             (*rv) () = sigfuncs[signo];

    if (f == SIG_DFL || f == SIG_IGN) {	/* these are just zap-em-ins */
	sigfuncs[signo] = f;
	(void) signal (signo, f);
	pending_sigs &= ~(1 << signo);
	return (rv);
    }
    sigfuncs[signo] = f;
    (void) signal (signo, sigcatch);	/* sigcatch() does the real work */
    return (rv);
}

/* this is the same as a sigset */
visible SIGTYPE     (*
sigsys (signo, f)) ()
register        signo;
int             (*f) ();

{
    int             (*rv) () = sigfuncs[signo];

    if (f == SIG_DFL || f == SIG_IGN) {	/* these are just zap-em-ins */
	sigfuncs[signo] = f;
	(void) signal (signo, f);
	pending_sigs &= ~(1 << signo);
	return (rv);
    }
    sigfuncs[signo] = f;
    (void) signal (signo, sigcatch);	/* sigcatch() does the real work */
    return (rv);
}

visible int     (*
sigignore (signo)) ()
int             signo;
{
    register        sigbit;

    sigbit = 1 << signo;
    pending_sigs &= ~sigbit;	/* Clear pending signals */
    executing_sigs &= ~sigbit;	/* Not executing anymore */
    (void) signal (signo, SIG_IGN);	/* only temp until next release */
}

/* This is easy too ... */
visible
sighold (signo)
int             signo;
{
    held_sigs |= 1 << signo;
}

visible
sigrelse (signo)
int             signo;
{
    register        sigbit;

    sigbit = 1 << signo;

    held_sigs &= ~sigbit;
    executing_sigs &= ~sigbit;	/* Not executing anymore */
    (void) signal (signo, sigcatch);
    if (pending_sigs & sigbit)
	sigcatch (signo);	/* sigcatch() does the real work */
}

/* RACE CONDITIONS ABOUND! */
/* This code assumes that if a second signal occurs it will be during
   the user's function.  That isn't quite true, but... that's the way
   it goes. */
hidden
sigcatch (signo)
register        signo;
{
    register        sigbit;

#if SIGCHLD_QUEUED
    if (signo != SIGCHLD)
#endif
	(void) signal (signo, sigcatch);
    sigbit = 1 << signo;
resig:
    /* If it's already executing, or if the user asked to hold it, then don't
       call the function yet. */
    if ((executing_sigs | held_sigs) & sigbit) {
	pending_sigs |= sigbit;
	return;
    }
    pending_sigs &= ~sigbit;	/* Clear pending signals */
    executing_sigs |= sigbit;	/* Say this one is executing */
    (*sigfuncs[signo]) (signo);	/* Call user function */
    executing_sigs &= ~sigbit;	/* Not executing anymore */
    if (pending_sigs & sigbit)
	goto resig;
#if SYS_III || SYS_V
    if (signo == SIGCLD)
	(void) signal (signo, sigcatch);
#endif
}

sigpause (signo)
register        signo;
{
    sigrelse (signo);
    pause ();
}

#else
#   ifndef lint
    int             SigBsdDummy;    /* to keep symbol table from being empty */
    DummySigBsd () { }
#   endif
#endif

#if SYS_AIX
/* This emulates the signal(2) system call using the sigvec mechanism.  This
 * behaves as on 4.2bsd:  the handler will remain installed after the signal
 * is delivered.  This function is available as a standard library function on
 * 4.2bsd, but in AIX the system-supplied signal function behaves like that of
 * system V, even though AIX has the sigvec mechanism.  Since we use the
 * sigvec mechanism on AIX, we have to supply our own version of signal to use
 * it here.
 */
visible SIGTYPE     (*
signal (signo, f)) ()
register	signo;
int		(*f) ();
{
    struct sigvec invec, outvec;

    invec.sv_handler	= f;
    invec.sv_mask	= 0;
    invec.sv_onstack	= 0;

    sigvec (signo, &invec, &outvec);
    return (outvec.sv_handler);
}

#endif
