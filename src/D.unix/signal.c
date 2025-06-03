/* signal.c	signal handlers for Unix
 * 
 *		Copyright(c) 1985	Unipress Software, Inc.
 *
 * This file holds all of the signal handlers that Emacs uses except for
 * the SIGWINCH handler used by the TrmSun driver.
 */
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "Chan.h"	    /* need ASYNCPROCESSES for ChanKillAll */
#include "SysKbd.h"	    /* needs INTRKEY */
#include "SysSignal.h"

char           *KillNames[] = {	/* names used for signal-to-process */
		      "", "HUP", "INT", "QUIT", "ILL", "TRAP", "IOT", "EMT",
		"FPE", "KILL", "BUS", "SEGV", "SYS", "PIPE", "ALRM", "TERM",
#ifdef	SIGURG
			       "URG",
#else
			       "",
#endif
			       "STOP", "TSTP", "CONT",
#if SYS_III || SYS_V
			       "CLD",
#else
			       "CHLD",
#endif
			       "TTIN", "TTOU",
#ifdef	SIGTINT
			       "TINT",
#else
#   ifdef	SIGIO
			       "IO",
#   else
			       "",
#   endif
#endif
			       "XCPU", "XFSZ"
};

char           *SIG_names[] = {	/* descriptive (?) names of signals */
			       "",
			       "Hangup",
			       "Interrupt",
			       "Quit",
			       "Illegal instruction",
			       "Trace/BPT trap",
			       "IOT trap",
			       "EMT trap",
			       "Floating exception",
			       "Killed",
			       "Bus error",
			       "Segmentation fault",
			       "Bad system call",
			       "Broken pipe",
			       "Alarm clock",
			       "Terminate",
#ifdef	SIGURG
			       "Urgent I/O condition",
#else
			       "Signal 16",
#endif
			       "Stopped (signal)",
			       "Stopped",
			       "Continued",
			       "Child exited",
			       "Stopped (tty input)",
			       "Stopped (tty output)",
			       "Tty input interrupt",
			       "Cputime limit exceeded",
			       "Filesize limit exceeded",
			       "Signal 26",
			       "Signal 27",
			       "Signal 28",
			       "Signal 29",
			       "Signal 30",
			       "Signal 31",
			       "Signal 32"
};

/* Pyramid compiler bug keeps this from working */
#if MACH_PYRAMID
#   define NumSignals  26
#else
#   define NumSignals  (sizeof KillNames / sizeof *KillNames)
#endif

/* SysStringToSignal returns the positive integer corresponding to the Unix
 * signal whose name is given.  Returns FAIL if the given name is not the name
 * of a signal.
 */
visible int
SysStringToSignal (s)
char *s;
{
    register        int i;
    extern char    *KillNames[];		/* defined in signal.c */

    if (*s >= '0' && *s <= '9')
	return (atoi (s));
    for (i = 0; i < NumSignals; i++)
	if (strcmp (KillNames[i], s) == SAME)
	    return (i);
    return (FAIL);
}


hidden
fatal_handler (signum)
int             signum;
{
    static	    in_progress;    /* initially FALSE (thanks to ld) */
    extern SysIntVar IgnoreHangup;

    (void) signal (signum,  SIG_DFL);

    /* don't let errors inside this handler signal recursively */
    if (in_progress)
	(void) kill (getpid(), signum);
    else {
	in_progress = TRUE;

	/* IgnoreHangup is a kludge to avoid being annoyed by buggy tty
	 * drivers that send spurious HUPs (e.g., early Sun drivers).  It is
	 * not very useful (and even dangerous) otherwise.
	 */
	if (IgnoreHangup && signum == SIGHUP) {
	    (void) signal (SIGHUP, fatal_handler);
	    return;
	}

	(void) Checkpoint (signum);
#if ASYNCPROCESSES
	ChanKillAll (CH_ALLTYPES);
#endif
	QuitSession ();
    }
    /* send HUP signal to invoking shell, assuming that it is our parent but
     * not assuming that we are still in its pgrp.  We try to send the signal
     * to all processes in the parent's process group.
     */
    if (signum == SIGHUP) {
#	if SYS_4_1 || SYS_4_2
	    (void) setpgrp (0, getpgrp(getppid()));
	    (void) kill (0, signum);
#	endif
#	if SYS_III || SYS_V
	    (void) kill (-getppid(), signum);	/* all of parent's pgrp */
#	endif
    } else
	Fprintf (stderr, Quit_abnormaltermination, SIG_names[signum]);
    (void) kill (getpid(), signum);
    /*NOTREACHED*/
}


#if DEBUGSIG
#   define fatal_handler SIG_DFL
#endif

visible
InitSig ()
{

    /* InterruptKey is the SIGINT handler defined in SysKbd.c, which returns
     * Emacs to command level when sent a SIGINT.  If TTYhalfBaked is on,
     * SysTty.c will set ^G to be the interrupt character.  If TTYhalfBaked is
     * off, you should be able to return to command level by sending SIGINT
     * anyway.
     */
#if INTRKEY
    {
	extern int InterruptKey ();
	(void) sigset (SIGINT, InterruptKey);
    }
#else
    (void) sigset (SIGINT, fatal_handler);
#endif

    (void) signal (SIGALRM, fatal_handler);
    (void) signal (SIGHUP,  fatal_handler);
    (void) signal (SIGQUIT, fatal_handler);
    (void) signal (SIGILL,  fatal_handler);
/*  (void) signal (SIGTRAP, fatal_handler);*/
    (void) signal (SIGIOT,  fatal_handler);
/*  (void) signal (SIGEMT,  fatal_handler);*/
    (void) signal (SIGFPE,  fatal_handler);
    (void) signal (SIGBUS,  fatal_handler);
    (void) signal (SIGSEGV, fatal_handler);
    (void) signal (SIGSYS,  fatal_handler);
    (void) signal (SIGTERM, fatal_handler);
#ifdef SIGXCPU
    (void) signal (SIGXCPU, fatal_handler);
#endif /* SIGXCPU */
}
