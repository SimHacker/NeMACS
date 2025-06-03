/* D.unix/SysKbd.c	Unix-specific user input device functions
 *
 *		Copyright(c) 1987,1985	Unipress Software, Inc.
 *
 * This module interfaces the system-independent code in keyboard.c with
 * the terminal driver (Trm*) and the tty device (ttymodes).  It contains
 * functions that check for pending keyboard input, and others that read a
 * character from the keyboard.  The top-level functions that are called by
 * Kbd.c are:
 *
 *  SysKbdGetEvent
 *
 * The names used to refer to various abstractions of the input device
 * have a prefix according to these conventions:
 *
 *	Tty	    the device interface itself, e.g. "/dev/tty"
 *		    These are system-dependent and live in SysTty.c.
 *
 *	Kbd	    the keyboard as presented by the terminal driver, which
 *		    produces keystrokes as typed by the user and mouse
 *		    events encoded as keystrokes.  These are
 *		    terminal-driver dependent and live in Trm*.c.
 *		    
 * This module attempts to deal with the Kbd level.  The terminal driver may
 * choose to pass the buck to the Tty level if it needn't do anything
 * special for a given operation (e.g., pending input check).
 */

#include "config.h"
#include "defs.h"

#include "Chan.h"
#include "SysError.h"

#include "event.h"
#include "Trm.h"	    /* for TTkbdIsTty */
#include "SysTty.h"
#include "SysKbd.h"	    /* INTRKEY */



/* READ_RESTARTED is TRUE if read(2) is automatically restarted
 * when a signal is delivered.  Otherwise, we assume that read(2) returns with
 * -1 and errno set to EINTR or ECHILD.
 *
 * TimedRead is TRUE if using timed read rather than select.
 */
#define TimedRead   !SELECT

#define READ_RESTARTED	(SYS_4_2 || SYS_4_1)


#if INTRKEY || READ_RESTARTED
#   include <setjmp.h>	    /* for the only two non-local goto's in Emacs */
#   include "sigport.h"	    /* includes <signal.h> */
#endif


/***************************************************************************\
* 									    *
* 			     Tty Read Mode Setting			    *
* 									    *
\***************************************************************************/

/* The following macros call the appropriate functions in SysTty.c to set
 * the tty in the proper modes for reading a character and for checking
 * pending input.  The mode can be either blocking, non-blocking, or timed-out
 * (see SysTty.c).
 *
 *
 *  SetInitMode(fd)	    called at session start/resumption (SetSysKbd)
 *
 *  SetFinalMode(fd)	    called at session pause/exit (SuspendSysKbd)
 *
 *  SetReadMode(fd,to)	    called before issuing read.  Places tty in
 *			    "read mode" suitable for reading a character.
 *			    If the driver is supposed to time out the read,
 *			    this sets it up to do so.
 *
 *  SetPendCheckMode(fd)    called after issuing read.  Places tty in a
 *			    mode suitable for whatever pending-input
 *			    mechanism is in use (i.e., either NONBLOCKREAD,
 *			    or some other method).  If using NONBLOCKREAD
 *			    for pending-input checks,  places the tty in
 *			    non-blocking read mode.
 *
 *
 * The DflKbdTimedRead function calls SetPendCheckMode after reading a
 * character so that the pending input function e.g., DflCommandEventPending,
 * which is called very often, need not do so each time it is called.
 *
 * The actions taken by these macros depend on the "pending input method",
 * which refers to the mechanism, out of several possible ones, that is being
 * used to check pending input (see ttymodes.[ch] for details).
 *
 * If the pending input check and the read both require the same tty mode,
 * SetInitMode may place the tty in that mode at startup and leave it that way
 * for the rest of the session.  In that case, SetReadMode and
 * SetPendCheckMode need not do anything, since the tty is always already in a
 * mode suitable for both reading and checking pending input.  However,
 * SetReadMode must set the timeout value each time, in case it is changed
 * after startup (i.e., after SetInitMode).  It may be better to have a
 * function set-key-timeout-interval, which would do the ioctl to set the tty
 * modes when it is called, rather than using the variable
 * key-timeout-interval, which necessitates having to do the extra ioctl for
 * each keyboard read.
 *
 * The only pending input method that requires different tty modes for reading
 * and for checking pending input is NONBLOCKREAD.  In that case, SetInitMode
 * must set the tty in non-block mode so that DflCommandEventPending will
 * work even before the first time DflKbdTimedRead is called.  The timeout
 * argument to SetInitMode is ignored when alarmed reads are used, since the
 * tty driver has no idea what to do with a timeout value, which is why
 * alarmed reads must be used in the first place.  (The timeout value is
 * passed as an argument to DflKbdTimedRead in that case.)
 */
extern unsigned int  EventTimeout;

#define IfKbdIsTty(s)		if (TTkbdIsTty) {s;} else

#if NONBLOCKREAD		/* if KbdPend uses non-blocking read */
#   define SetInitMode(fd)	IfKbdIsTty (SetNonBlkRead (fd))
#   define SetFinalMode(fd)	IfKbdIsTty (SetBlkRead (fd))
#   if USEDRIVER
#	define SetReadMode(fd, to)  IfKbdIsTty(SetTimedRead(fd,(unsigned)to))
#	define SetPendCheckMode(fd) IfKbdIsTty(SetNonBlkRead(fd))
#   else
#	define SetReadMode(fd, to)  IfKbdIsTty(SetBlkRead(fd))
#	define SetPendCheckMode(fd) IfKbdIsTty(SetNonBlkRead(fd))
#   endif
#else				/* otherwise leave it set to timeout */
#   define SetInitMode(fd)	IfKbdIsTty(SetTimedRead(fd, EventTimeout))
#   define SetFinalMode(fd)
#   define SetReadMode(fd, to)	IfKbdIsTty(SetTimedRead(fd, (unsigned) to))
#   define SetPendCheckMode(fd)
#endif




/* DflBufEventPending is installed as the default TTBufEventPending
 * function.  It may be overridden by a function installed by a terminal
 * driver.  This is supposed to return TRUE when there are *any* input events
 * known to be pending to be read by TTGetEvent, in which case TTGetEvent will
 * be called to get the event.  If TTBufEventPending returns FALSE, then
 * AwaitEvent will be called to wait for an event to happen.
 * DflBufEventPending always returns FALSE, so AwaitEvent will always be
 * called if there is no other input pending from keyboard macros, etc.
 */
visible
DflBufEventPending ()
{
    return (FALSE);
}

/***********************************************************************\
* 								        *
*   DflCommandEventPending    Default command input pending check       *
* 								        *
\***********************************************************************/


/* DflCommandEventPending calls on the system-dependent terminal package
 * (SysTty.c) to check the terminal device itself for pending input, rather
 * than the input buffer.  Thus, it indicates whether the user has typed a
 * character that has not yet been read into the input buffer.
 *
 * If NONBLOCKREAD, we call read and see if the nonblocking read read anything.
 * Here we assume that the tty has been set up in non-blocking read mode.
 * When DflKbdTimedRead is called, it sets the terminal to block, issues its
 * read, and sets it back to non-blocking mode.  Otherwise, if not
 * NONBLOCKREAD, we call TtyPend from the tty package, which usually does an
 * ioctl to query the tty device.
 */
visible
DflCommandEventPending (ch)
register Channel *ch;
{
#if NONBLOCKREAD
    if (!IsTrmStarted ((Trm *) ch))
	ChanStart (ch);	    /* crock!  fix this later...  we have to make sure
			     * the tty modes are set
			     */
    if (ch->ch_inputCount > 0)
	return (ch->ch_inputCount);
    ch->ch_inputPointer = ch->ch_inputBuffer;
    if ((ch->ch_inputCount =
	    read (ch->ch_inStream, ch->ch_inputBuffer, CHANINBUFSIZE)) < 0)
	ch->ch_inputCount = 0;
    return (ch->ch_inputCount);
#else
    return (TtyPend (ch->ch_inStream));
#endif /* NONBLOCKREAD */
}

/***************************************************************************\
* 									    *
* 	      DflGetEvent	   Default event reader			    *
* 									    *
\***************************************************************************/

#if READ_RESTARTED
#   define ShouldRetry(cc)  FALSE
#else
#   define ShouldRetry(cc)  ((cc) < 0 && (errno == EINTR || errno == ECHILD))
#endif

/* DflGetEvent is installed as the TTGetEvent vector if the terminal driver
 * has not installed a function of its own for it.
 */
visible
DflGetEvent (ch, evp)
Channel	   *ch;
InputEvent *evp;
{
    register int cc;

    SetEventCode (evp, EC_ChanInDone);
    StdInClrEof (stdin);		    /* mark "no EOF yet" for stdio */
    do {
	cc = read (ch->ch_inStream, ch->ch_inputBuffer, CHANINBUFSIZE);
    } while (ShouldRetry (cc));

    if (cc < 0) {		/* if an error occurred */
	StdInSetEof (stdin);	/* mark "EOF encountered" for stdio */
	SetEventCode (evp, EC_Error);
    }
    ch->ch_inputCount = cc;
}

/***************************************************************************\
* 									    *
* 	      PollAwaitEvent	   Polling event indicator		    *
* 									    *
\***************************************************************************/

/* Under the keyboard-polling input model (used where select is not available,
 * as on System V), we wait for the user to type a character.  If they do not
 * type a character within KeyTimeoutInterval deciseconds, we return FAIL.
 * Otherwise, we return SUCCEED, having read the character into the curTrm
 * channel's input buffer.
 */
#if TimedRead

#if USEDRIVER
/* PollAwaitEvent for systems whose tty driver can do timed reads (System V)
 */
visible int
PollAwaitEvent (evmp)
ChanEventMask   *evmp;
{
    register int   cc;
    register Channel *ch = (Channel *) curTrm;

    if (!TTkbdIsTty)
	return SUCCEED;

    SetReadMode (ch->ch_inStream, EventTimeout);
    ch->ch_inputPointer = ch->ch_inputBuffer;
    ch->ch_inputCount = 0;

    cc = read (ch->ch_inStream, ch->ch_inputBuffer, CHANINBUFSIZE);
    SetPendCheckMode (ch->ch_inStream);
    if (cc < 0)
	return (FAIL);
    if (cc == 0) {
	DisableInputEvent (EM_UserInput, evmp);
	EnableTimeoutEvent (EC_Timeout, evmp);
    } else
	EnableInputEvent (EM_UserInput, evmp);
    ch->ch_inputCount = cc;
    return (SUCCEED);
}

#else /* USEDRIVER ********************************************************/

hidden boolean	    alarmed;

#if READ_RESTARTED
    /* under 4.2 we have to use longjmp to break out of the read because it
     * will be restarted after the alarm signal
     */
    hidden jmp_buf  rdjmp;
#endif

hidden
RdAlrm ()
{
    alarmed = TRUE;
#   if READ_RESTARTED
    longjmp (rdjmp, 1);
#   endif
}


#define LONGTIME    ((unsigned) 10000)

/* PollAwaitEvent for systems whose tty driver can't do timed reads.  This
 * uses an alarm to interrupt the read.
 */
visible int
PollAwaitEvent (evmp)
ChanEventMask   *evmp;
{
    register int             oldalrm;
    register int             (*oldalrmfunc) ();
    register int             cc = 0;
    register Channel	    *ch = (Channel *) curTrm;

    alarmed = FALSE;

    oldalrm = dalarm (LONGTIME);
    oldalrmfunc = sigset (SIGALRM, RdAlrm);
    dalarm (EventTimeout);

    SetReadMode (ch->ch_inStream, EventTimeout);
    ch->ch_inputPointer = ch->ch_inputBuffer;
    ch->ch_inputCount = 0;

#   if READ_RESTARTED
    if (!setjmp (rdjmp))
#   endif
	while ((cc = read (ch->ch_inStream, 
			 ch->ch_inputBuffer, CHANINBUFSIZE)) <= 0
		&& !alarmed)
	    continue;

    oldalrm -= dalarm (LONGTIME);
    SetPendCheckMode (ch->ch_inStream);
    (void) sigset (SIGALRM, oldalrmfunc);
    dalarm (oldalrm > 0 ? oldalrm : 0);

    if (cc < 0)
	return (FAIL);
    if (cc == 0)
	EnableTimeoutEvent (EC_Timeout, evmp);
    else
	EnableInputEvent (EM_UserInput, evmp);
    ch->ch_inputCount = cc;
    return (SUCCEED);
}

#endif /* USEDRIVER */
#endif /* TimedRead */



/***************************************************************************\
* 									    *
*    SysKbdGetEvent -- the "top level" entry point of the SysKbd module	    *
* 									    *
\***************************************************************************/


#if INTRKEY
    hidden boolean  Reading;	/* TRUE iff currently trying to read a
				 * character from the tty
				 */
    hidden jmp_buf  ReaderEnv;  /* With the new signal system, system calls
				 * get continued.  If we get a SIGINT when
				 * reading from the tty we want to return
				 * EC_Interrupt, so we have to break out of
				 * the read with a longjmp.
				 */

/* InterruptKey is called at interrupt level on receipt of an INT signal.  It
 * cleanly terminates whatever is going on at the moment.
 */
visible
InterruptKey ()
{
    (void) sigset (SIGINT, InterruptKey);

    (void) Checkpoint (SIGINT);

    if (!Reading)
	(void) WIllegalOperation ();
    else {
	Reading = FALSE;
	SetPendCheckMode (0);
	sigrelse (SIGINT);
	longjmp (ReaderEnv, 1);
    }
}


/* SysKbdGetEvent is called by Kbd.c$GetKbdEvent.  It is responsible for
 * reading an event from the keyboard device presented by the terminal driver
 * (TTGetEvent) or the default keyboard device (DflGetEvent) It uses whatever
 * means is appropriate for the system.  It returns the next character read
 * from the keyboard.  "Special events" are indicated by setting the given
 * InputEvent.
 */
visible
SysKbdGetEvent (ch, evp)
Channel *ch;
InputEvent *evp;
{
    if (setjmp (ReaderEnv)) {
	SetEventCode (evp, EC_Interrupt);
    } else {
	Reading = TRUE;
	TTGetEvent (ch, evp);
    }
    Reading = FALSE;
}
#else /* INTRKEY */

visible
SysKbdGetEvent (ch, evp)
Channel	   *ch;
InputEvent *evp;
{
    TTGetEvent (ch, evp);
}

#endif /* INTRKEY */


/***************************************************************************\
* 									    *
*        Setup entry points called during initialization and cleanup	    *
* 									    *
\***************************************************************************/

SuspendSysKbd (ch)
Channel *ch;
{
    FlushInput (ch);
    SetFinalMode (ch->ch_inStream);
#ifdef lint
    ch = ch;
#endif
}

ResumeSysKbd (ch)
Channel *ch;
{
    SetInitMode (ch->ch_inStream);

#ifdef lint
    SetNonBlkRead (0);
#endif
}

