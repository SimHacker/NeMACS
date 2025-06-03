/* D.unix/SysTty.c	system-dependent terminal mode setting
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module takes care of setting and restoring the terminal modes
 * (RAW, CBREAK, etc.).  It uses the SysTty.h system-independent
 * terminal handling package.
 *
 * NewTty
 * DestroyTty
 * SwitchTty
 * InitTty
 *
 * StartTty	Called at first screen update (DoDsp) after entry or after
 *		resuming after a pause.  Sets the terminal modes properly
 *		for Emacs operation (no echo, pass all eight bits, etc.)
 *
 * SuspendTty	Called just before exiting or pausing.  Restores the
 *		terminal modes to the way they were upon entry to Emacs.
 *
 * ResumeTty	Called upon initial entry and when resuming after pause.
 *		Sets TTYbaudRate.
 *
 * SymsOfTty
 *
 * Tty-specific methods:
 * 
 * SetTtyForShell sets up the terminal for the given shell.
 *		Called by PushToShell.
 *
 * UnSetTtyForShell undoes what SeTtyForShell does. Called by PushToShell.
 *
 * TtyStopWorks	    Returns nonzero if shell that invoked Emacs can be
 *		    expected to know what to do if Emacs is stopped.  
 *		    Used by PauseEmacs and ReturnToShell.
 *
 * TtyPend	    returns nonzero if input characters are pending.  Does
 *		    not use a non-blocking read -- uses system library call,
 *		    if any.  Returns -1 if it cannot tell.  Used by
 *		    SysKbd.c$DflKbdPend.
 *
 * TtyScreenSize    sets the given variables to the size of the terminal
 *		    screen if the system supports it.  If not, leaves the
 *		    variables untouched.
 *
 * TouchTty	    updates tty access time so it won't look idle.
 *
 * SetBlkRead	    arranges that calls to KbdRead (see Trm.h and SysKbd.c)
 *		    will block (hang) until there is input ready
 *
 * SetTimedRead	    arranges that calls to KbdRead will timeout.  This
 *		    works only if the system tty driver supports VMIN/VTIME,
 *		    i.e., if USEDRIVER is TRUE.
 *
 * SetNonBlkRead    arranges that calls to KbdRead will not block if there
 *		    is no input ready, but will instead return a count of
 *		    zero.
 *
 * SymsOfTty	    defines Emacs functions and variables for tty control
 *
 * DflFlushOutputSlowly flushes the output queue (stdout) and tries to prevent
 *			the system tty driver from buffering the output by
 *			sleeping when necessary to keep too much unsent
 *			output from accumulating in the system tty driver. 
 *			This is installed as the default TTflushOutputSlowly
 *			function.
 *
 * DflFlushOutput	DflFlushOutput flushes the standard output buffer. 
 *			It is installed as the default TTFlushOutput function,
 *			but may be overridden by a terminal driver.
 *
 * NormalizeTtyName
 *
 */

#define ONEEMACSPERTTY	FALSE
			       /* Set this TRUE if only one Emacs is to be
				* allowed to run per tty.  This is usually
				* only necessary to get around an obnoxious
				* bug in the mpxio facility which is used when
				* asynchronous process support is turned on
				* and is set up to use mpx files (see
				* Chan.h).  If you define ASYNCPROCESSES
				* and MPXcode TRUE, then you should define
				* this symbol -- unless you have fixed the
				* kernel bug.  A fix for this bug is included
				* in the emacs distribution.
			        */

#include <stdio.h>		/* for fileno */
#include "config.h"
#include "defs.h"
#include "messages.h"

#define TTY_FULL_PATH	TRUE
				    /* If TRUE, "normalized" tty names are
				     * absolute names beginning with "/dev/".
				     * If FALSE, "normalized" names do not
				     * begin with "/dev/" but are given
				     * relative to the directory "/dev".  This
				     * only affects tty names returned by
				     * NormalizeTtyName.
				     */

/* On older systems (V7 and some of its cousins), there is no advertised way
 * to check for pending tty input, but it is possible to kludge.  (This is not
 * necessary on 4.[123]bsd and System V; ignore this section completely on
 * those systems.)  Here we set FSTAT_TTYPEND is TRUE if fstat can be used to
 * check for pending input by comparing the read and write times of the
 * terminal descriptor.  This method is very costly, so you may want to
 * disable it here by uncommenting the following line which forces this value
 * to FALSE.  Some systems have been hacked so the number of pending
 * characters appears in st.st_size.
 */

/*#define FSTAT_TTYPEND_WORKS FALSE /* uncomment to disable use of fstat */

#ifndef FSTAT_TTYPEND_WORKS
#   define FSTAT_TTYPEND_WORKS	!(SYS_III || SYS_V)
#endif

#include "emalloc.h"
#include "Chan.h"
#include "portfile.h"
#include "stringdefs.h"
#include "SysTypes.h"
#include "SysSignal.h"
#include "Trm.h"		/* for TTkbdIsTty */
#include "SysTty.h"
#include "SysKbd.h"		/* for INTRKEY */

#include "exob.h"


#ifdef	SIGTSTP			/* {4} */

#include <setjmp.h>

static jmp_buf  StopBuf;

/* StopHandler
 *
 * This gets called on signals which stop us while initializing the terminal,
 * usually if the STTYWAIT generates one.  When this happens, we must halt;
 * then when we are resumed, we must restart the tty initialization from the
 * GTTYMOD call in StartTty, or the modes may be wrong.
 */
hidden
StopHandler (sig)
{
    (void) sigset (sig, SIG_DFL);	/* Also releases it */
    (void) kill (0, sig);
    longjmp (StopBuf, 1);
}

#endif	/* SIGTSTP */

#define IfKbdNotTty(s)		if (!TTkbdIsTty) {s;} else

#define TTYMODEWAIT  SYS_4_2
				/* TRUE to cause Emacs to wait for a short
				 * time after setting the initial tty modes
				 * and before re-setting the final modes on
				 * the way in and out of Emacs, respectively.
				 * This is to workaround a bug in 4.2 rlogin
				 * (and maybe others) that would otherwise
				 * cause the last few characters sent by Emacs
				 * to be lost.  The wait seems to give rlogin
				 * time to catch up.
				 *
				 * Using SYS_4_2 for this conditional may be
				 * wrong; it may depend on the type of the
				 * machine through which rlogin is being run
				 * rather than the machine running this Emacs
				 * session
				 */
#if TTYMODEWAIT
hidden SysIntVar    TtyModeWait; /* number of seconds to sleep after setting
				  * terminal modes, or zero for no waiting.
				  * This is a workaround for a bug in 4.2
				  * rlogin (and maybe others).
				  */

/* OverRlogin returns TRUE if this session is running over an rlogin
 * connection.
 */
visible boolean
OverRlogin ()
{
    /* We try to see if the controlling terminal is a pty slave.  If it is,
     * odds are that we are talking to the user over an rlogin or telnet
     * connection.  It would be nice to have a reliable way to tell if a given
     * device is a pty slave, perhaps by seeing if a pty-slave-specific ioctl
     * fails, or something.  I can't find such a trick, so I'll assume here
     * that the pty is named "tty[pqrs][0-9a-f]".
     */
    register char    *tn = file_leaf_name (TTYdeviceName);
    int rv;

    rv = (strncmp (tn, "tty", 3) == SAME) && (index ("pqrs", tn[3]) != NULL);
    return (rv);
}

/* ttymodewait waits for a short time after setting the initial tty modes and
 * before restoring the previous modes on the way in and out of Emacs.  This
 * works around a 4.2 (4.3 too?)  rlogin bug.
 */
#   define  ttymodewait()  if (TtyModeWait) sleep((unsigned)TtyModeWait);else
#else
#   define  ttymodewait()
#endif


/* see SysKbd.[ch] for details on INTRKEY
 */
#if INTRKEY
#   define InterruptKey	    Ctl ('G')
#else
#   define InterruptKey	    -1		/* makes intr char be "undefined" */
#endif

/* StartTty is invoked on a TtyDevice once after it has had ResumeTty done.
 * This is done by TrmStart upon the first screen update.
 */
visible WiredFunction
StartTty (tty)
register TtyDevice *tty;
{
    SETMODE (tty->td_emacsModes, tty->td_halfBaked ? RARE : RAW);

    SETECHO (tty->td_emacsModes, OFF);	/* enable the modes we want */
    SETICRLF (tty->td_emacsModes, OFF);	/* do not translate CR to NL */
    SETXTABS (tty->td_emacsModes, OFF);	/* do not expand tabs to spaces */

    if (tty->td_halfBaked) {
	SETPARITY (tty->td_emacsModes, ANYP);
	SETQUITC (tty->td_emacsModes, -1);
	SETINTRC (tty->td_emacsModes, InterruptKey);
	SETBRKC (tty->td_emacsModes, -1);
	SETSUSPC (tty->td_emacsModes, -1);
	SETDSUSPC (tty->td_emacsModes, -1);
	SETRPRNTC (tty->td_emacsModes, -1);
	SETFLUSHC (tty->td_emacsModes, -1);
	SETWERASC (tty->td_emacsModes, -1);
	SETLNEXTC (tty->td_emacsModes, -1);
	SETLITOUT (tty->td_emacsModes, ON);
    }

    if (tty->td_xonFlow == DONTCARE)	    /* -1 */
	tty->td_xonFlow = TTYUSESXONFLOW (tty->td_emacsModes);

#   if	XONFLOW_WORKS
    /* under 4.2, must do TIOSETC (hidden within STTYWAIT) even in raw mode
     * because rlogin et al notice change in use/non-use of flow control.
     */
    if (tty->td_xonFlow) {
	USEXONFLOW (tty->td_emacsModes);
    } else {
	NOXONFLOW (tty->td_emacsModes);
    }
#   endif

#   if defined(SIGTSTP) || defined(SIGTTOU) || defined(SIGTTIN)
	(void) setjmp (StopBuf);
#   endif
#   ifdef	SIGTSTP
	(void) sigset (SIGTSTP, StopHandler);
#   endif
#   ifdef	SIGTTOU
	(void) sigset (SIGTTOU, StopHandler);
#   endif
#   ifdef	SIGTTIN
	(void) sigset (SIGTTIN, StopHandler);
#   endif

#if SETTTYPGRP
    /* We save the tty's old pgrp here in the SysTty and
     * restore it upon Suspend.
     */
    {
	int pgrp = getpid ();

	if (GetTtyProcGroup (tty->td_inStream,
			     &tty->td_prevProcGroup) != SUCCEED) {
	    tty->td_prevProcGroup = -1;
	}
/* This makes Sun shelltools exit when Emacs takes them over! */
/*	(void) SetTtyProcGroup (tty->td_inStream, &pgrp);*/
    }
#endif

    /* set modes to new ones */
    (void) STTYWAIT (tty->td_inStream, tty->td_emacsModes);
/*    ttymodewait ();				  /* work around rlogin bug */

#   ifdef	SIGTTOU
	(void) sigset (SIGTTOU, SIG_DFL);
#   endif
#   ifdef	SIGTTIN
	(void) sigset (SIGTTIN, SIG_DFL);
#   endif
#   ifdef	SIGTSTP
	(void) sigset (SIGTSTP, SIG_DFL);
#   endif

    tty->td_isStarted = TRUE;

    return (0);
}

/* SuspendTty is invoked by SuspendDsp just before pausing or exiting the
 * session.
 */
visible
SuspendTty (tty)
TtyDevice *tty;
{
    if (!tty->td_isStarted)
	return;

    /* if we can tell, reset the tty modes only if we are controlling it. */
#   if	SETTTYPGRP
    {
	int pg;
	if (GetTtyProcGroup (tty->td_inStream, &pg) != SUCCEED
	    || pg != getpgrp (0)) {
	    return;	    /* we're not in the tty's process group */
	}
	if (tty->td_prevProcGroup != -1 && tty->td_prevProcGroup != pg)
	    SetTtyProcGroup (tty->td_inStream, &tty->td_prevProcGroup);
    }
#   endif
    ttymodewait ();			/* work around rlogin bug */
    (void) STTYWAIT (tty->td_inStream, TTYprevModes);
#if	ONEEMACSPERTTY
    UnlockTty (tty);
#endif
    tty->td_isStarted = FALSE;
}

/* ResumeTty is called from dispctl.c$ResumeDsp when resuming Emacs after
 * pushing to a shell or suspending Emacs.  The tty modes will have been reset
 * by SuspendTty.
 */
visible
ResumeTty (tty)
TtyDevice *tty;
{
    /* Get the terminal speed.  ospeed is stored as an index into a table of
     * actual baud rates (baud_convert[]).  If ospeed = 0 then TTYbaudRate will
     * be set to 1200.  If ospeed is larger than the size of the table,
     * TTYbaudRate will be set to 19200.  Otherwise, TTYbaudRate will be set to
     * the value found in the table.  This baud rate conversion should really
     * be done in SysTty.h since it is undoubtedly system dependent.
     */
    extern short    ospeed;	/* defined by termlib or ospeed.c */
    static short    baud_convert[] = {
			    0, 50, 75, 110, 135, 150, 200, 300, 600,
#   if MACH_HP9K5
	 900, 1200, 1800, 2400, 3600, 4800, 7200, 9600, 19200, 38400
#   else
				 1200, 1800, 2400, 4800, 9600, 19200
#   endif
    };

    TERMIO          td;	/* {1} */

	
    (void) GTTYMOD (tty->td_inStream, td);
    ospeed = GETSPEED (td);

    tty->td_baudRate = (ospeed == 0
		  ? 1200
		  : ospeed < sizeof (baud_convert) / sizeof (baud_convert[0])
			 ? baud_convert[ospeed] : 19200);
    tty->td_slowTerminal = (tty->td_baudRate != 0 && tty->td_baudRate < 2400);
    tty->td_usesTabs = TTYUSESTABS (td);
#if TTYMODEWAIT
    TtyModeWait	= OverRlogin ();
#endif
}

/* SetTtyForShell sets up the terminal for the given shell.  Called by
 * PushToShell.
 */
/*ARGSUSED*/
visible
SetTtyForShell (sh)
char           *sh;
{
#if (SYS_4_1 || SYS_4_2)
    register int disc;

    IfKbdNotTty (return);
    disc = ShellUsesNewLineDisc (sh) ? NTTYDISC : OTTYDISC;
    (void) ioctl (TTYinStream, TIOCSETD, (char *) disc);
#endif
}

/*ARGSUSED*/
UnSetTtyForShell (sh)
char           *sh;
{
    IfKbdNotTty (return);
#if (SYS_4_1 || SYS_4_2)
    (void) ioctl (TTYinStream, TIOCSETD, (char *) &TTYprevModes.ldisc);
#endif
}

visible boolean SessionCanStop = TRUE;  /* XXX CROCK! */

visible int
TtyStopWorks ()
{
    if (!SessionCanStop)
	return (FALSE);
    
/*    IfKbdNotTty (return (FALSE));*/
#if MACH_MASSCOMP || MACH_SGI
    return (TRUE);	    /* always works on masscomp */
#else
#   ifdef NTTYDISC
	return (GETLDISC (TTYprevModes) == NTTYDISC);
#   else
	return (FALSE);
#   endif
#endif
}

/* TtyPend checks the given tty device to see if read will have to wait for
 * characters.  Not all systems support this function.  It returns >0 if
 * character(s) available, 0 if not, and -1 if it cannot tell.
 */
/*ARGSUSED*/
visible
TtyPend (fd)
int fd;
{
    /* First, system-specific definitions.  If one of these doesn't define it,
     * one of the generic ones below will.
     */
#   if SYS_XNX86
#	define TTYPEND_WORKS TRUE
	return (rdchk (fd));
#   endif

    /* use FIONREAD if we can */
#   if !defined(TTYPEND_WORKS) && defined(FIONREAD)
#	define TTYPEND_WORKS TRUE
	long i;
	(void) ioctl (fd, FIONREAD, (char *) &i);
	return (i);
#   endif


    /* "last resort" code, used if none of the above apply.  This has a remote
     * chance of working, but it is always VERY expensive.  On USG systems, it
     * always returns zero, so we don't even bother with it then.
     */
#   if !defined(TTYPEND_WORKS) && FSTAT_TTYPEND_WORKS
#	define TTYPEND_WORKS
#	include <sys/stat.h>
	struct stat     __finode;
	return (fstat (fd,&__finode) ? 0 : (long)__finode.st_size);
#   endif

    /* This throws in the towel and disables KbdPend altogether, which
     * means pending input will not pause the screen refresh and asynchronous
     * processes will only be serviced when each input character is typed, or
     * not at all.
     */
#   ifndef TTYPEND_WORKS
	return (-1);	/* just can't do it */
#   endif
}

/* TtyScreenSize sets the given variables to the size of the terminal screen
 * if possible.  If not, leaves the variables untouched.
 */
TtyScreenSize (lp, wp)
int *lp, *wp;
{
/* 4.3bsd */
#ifdef TIOCGWINSZ
#   define DONE
    struct winsize ws;

    /* fortunately, our convention (that 0 => no size change) is also in
       use in 4.3BSD... */
    if (ioctl (TTYinStream, TIOCGWINSZ, &ws) != SUCCEED)
	return;
    if (ws.ws_row) *lp = ws.ws_row;
    if (ws.ws_col) *wp = ws.ws_col;
#endif

/* Sun */
#if !defined (DONE) && defined (TIOCGSIZE)
#   define DONE
    struct ttysize ts;

    if (ioctl (TTYinStream, TIOCGSIZE, (char *) &ts) || ts.ts_lines == 0)
	return;
    *lp = ts.ts_lines;
    *wp = ts.ts_cols;
#endif
#ifdef DONE
#   undef DONE
#endif

#ifdef lint
    lp = wp;
    wp = lp;
#endif    
}

/* TouchTty sets tty access time so it won't look idle.  Called in keyboard.c
 * upon each checkpoint.  - SWT
 */
/*ARGSUSED*/
visible
TouchTty ()
{
#   if MPXcode
	if (*TTYdeviceName && !TTkbdIsTty) {
	    long    now[2];
	    now[0] = now[1] = time ((long *) NULL);
	    utime (TtyDeviceName, now);
	 } 
#   endif
}


#if USEDRIVER

visible
SetBlkRead (fd)
{
    SETVMIN (TTYemacsModes, TMDVMIN);
    SETVTIME (TTYemacsModes, TMDVTIME);
    (void) STTYWAIT (fd, TTYemacsModes);
}
visible
SetTimedRead (fd, to)
{
    SETVMIN (TTYemacsModes, TMDVMIN);
    SETVTIME (TTYemacsModes, to);
    (void) STTYWAIT (fd, TTYemacsModes);
}
visible
SetNonBlkRead (fd)
{
    SETVMIN (TTYemacsModes, NBLVMIN);
    SETVTIME (TTYemacsModes, NBLVTIME);
    (void) STTYWAIT (fd, TTYemacsModes);
}

#else /* USEDRIVER */

#if SYS_4_1
visible
SetBlkRead (fd)
{
     int arg = LINTRUP;
 
     (void) ioctl (fd, TIOCLBIC, &arg);
}

visible
SetNonBlkRead (fd)
{
    int arg = LINTRUP;

    (void) signal (SIGTINT, SIG_IGN);
    (void) ioctl (fd, TIOCLBIS, &arg);
}

#else	/* SYS_4_1 */

visible
SetBlkRead (fd)
{
#if HAS_FCNTL
    (void) fcntl (fd, F_SETFL, fcntl (fd,F_GETFL,0) & ~O_NDELAY);
#endif
}

visible
SetNonBlkRead (fd)
{
#if HAS_FCNTL
    (void) fcntl (fd, F_SETFL, fcntl (fd,F_GETFL,0) | O_NDELAY);
#endif
}

#endif	/* SYS_4_1 */

/* SetTimedRead here doesn't set timeout, but this isn't used anyway. */
/*ARGSUSED*/
visible
SetTimedRead (fd,to)
int fd;
unsigned int to;
{
    SetBlkRead (fd);
}

#endif /* USEDRIVER */

/***************************************************************************\
* 									    *
* 			      Flush output				    *
* 									    *
\***************************************************************************/

/* DflFlushOutputSlowly flushes the output queue (stdout) and tries to prevent
 * the system tty driver from buffering the output by sleeping when necessary
 * to keep too much unsent output from accumulating in the system tty driver.
 * This is installed as the default TTflushOutputSlowly function.
 */
visible
DflFlushOutputSlowly ()
{
    register TtyDevice *tty = curTty;

    TTFlushOutput ();

#   ifdef TIOCOUTQ		/* prevent system I/O buffering */
    /* really, we want to do this only if TTYoutStream == TToutStream */
    if (tty->td_baudRate < 2400 && tty->td_baudRate != 0) {
	int             outq;

	(void) ioctl (tty->td_outStream, TIOCOUTQ, (char *) &outq);
	outq *= 100;
	outq /= tty->td_baudRate;	/* outq in deciseconds */
	if (outq >= 15) {
	    /* COMPILER BUG:  (unsigned) cast on parameter to sleep makes the
	     * division be unsigned, instead of the result.
	     */
	    register unsigned int t = (outq - 5) / 10;

	    sleep (t);
	}
    }
#   endif
}

IntFunc (WBaudRate, TTYbaudRate);
StrFunc (WTtyName, TTYdeviceName);

/* NormalizeTtyName "normalizes" the given terminal name in place.  The
 * normalized name is guaranteed to be an absolute pathname beginning with
 * "/dev/".  If the name was found and normalized successfully, returns TRUE,
 * else returns FALSE.
 */
hidden int
NormalizeTtyName (buf)
char           *buf;
{
    char	    tty[MAXTTYNAMELEN+1];
    register char  *tt = tty;

    Strncpy (tt, buf, MAXTTYNAMELEN);
    tt[MAXTTYNAMELEN] = '\0';

#if TTY_FULL_PATH
    buf[0] = '\0';
    if (*tt != '/')
	Strcpy (buf, "/dev/");
    Strncat (buf, tt, MAXTTYNAMELEN - 5);
#else
    Strncpy (buf, file_leaf_name (tt), MAXTTYNAMELEN);
#endif
    return (TRUE);
}


/****************************************************************************\
*									     *
* 			   Module Initialization			     *
*									     *
\****************************************************************************/

TtyDevice   *curTty;		/* holds current tty object, used as the
				 * implicit argument to various tty-related
				 * functions
				 */

TtyDevice *controllingTty;

#ifndef fileno
#   define fileno(s)	0	/* for NewTty, below */
#endif

/* NewTty creates a new terminal device object that provides access to the tty
 * device whose name is given.  Returns a pointer to the initialized
 * TtyDevice, and makes that tty be the current tty.  If given a device name
 * that is a NULL pointer or null string, the controlling tty of the process
 * will be made current and returned.  Returns NULL if the given device is not
 * a tty, or if it is a tty but cannot be opened.
 *
 * Note that this only opens the tty; it does not change its modes or send
 * anything to it.  To set up the tty, call ResumeTty.  To revert the tty to
 * its previous state, call SuspendTty.
 * 
 * If the controlling tty is being opened (i.e., the argument is NULL), a
 * TtyDevice will be created and returned even if the device itself cannot be
 * opened.  This is so that things that try to use the fields in the
 * controlling tty structure will have something to work with.  In that case,
 * most of the fields of the TtyDevice will be set to reasonable values, but
 * the td_inStream and td_outStream fields will be set to -1.
 */
visible TtyDevice *
NewTty (deviceName)
register char *deviceName;
{
    register TtyDevice *tty;
    extern boolean ForcedHalfBaked, ForcedXonFlow;

    if ((!deviceName || !*deviceName) && controllingTty)
	return (curTty = controllingTty);

    DoMalloc (tty, (TtyDevice *), sizeof (TtyDevice), return (NULL), "NewTty");
    curTty = tty;

    tty->td_xonFlow	= ForcedXonFlow;
    tty->td_halfBaked	= ForcedHalfBaked;
    tty->td_isStarted	= FALSE;
    tty->td_inStream = tty->td_outStream = -1;	    /* in case of error */

    for (;;) {	/* break out of this for failure, or reach end for success */

	if (deviceName && *deviceName) {	/* use given device */
	    int             fd;
/*	    struct stat     st;*/

	    Strncpy (tty->td_deviceName, deviceName, MAXTTYNAMELEN);
	    deviceName = tty->td_deviceName;
	    (void) NormalizeTtyName (deviceName);
	    fd = open (deviceName, O_RDWR, 0666);
	    tty->td_inStream = tty->td_outStream = fd;
	    if (fd < 0 || !isatty (fd)) {
		(void) close (fd);
		break;	    /* go return failure */
	    }
	} else {			    /* else use controlling tty */
	    extern char    *ttyname ();

	    deviceName = ttyname (fileno (stdin));
	    if (deviceName) {
		Strncpy (tty->td_deviceName, deviceName, MAXTTYNAMELEN);
		tty->td_inStream  = fileno (stdin);   /* always 0 (Unix) */
		tty->td_outStream = fileno (stdout);  /* always 1 (Unix) */
	    } else {
		Sprintf (tty->td_deviceName, "pid-%d-/dev/tty", getpid ());
		tty->td_inStream = tty->td_outStream 
				 = open ("/dev/tty", O_RDWR, 0666);
	    }
	}
#	if	ONEEMACSPERTTY
	    if (LockTty (tty) != SUCCEED)   /* ensure no other Emacs on tty */
		break;			    /* go return failure */
#	endif
	/* read the tty modes so that ptychan can examine them
	 */
	INIT_TTY (tty->td_inStream);    /* do system-dependent init. {4} */
	if (GTTYMOD (tty->td_inStream, tty->td_prevModes) == SUCCEED) {

	    tty->td_emacsModes = tty->td_prevModes; /* copy of current mode */

	    /* Set defaults for the tty special character values available to
	     * extension-language as _tty-xxx-char.
	     */
	    tty->td_stopChar	= GETSTOPC (tty->td_prevModes);
	    tty->td_startChar	= GETSTARTC (tty->td_prevModes);

	    tty->td_intrChar	= GETINTRC (tty->td_prevModes);
	    tty->td_quitChar	= GETQUITC (tty->td_prevModes);
	    tty->td_eofChar	= GETEOFC (tty->td_prevModes);
	    tty->td_brkChar	= GETBRKC (tty->td_prevModes);
	    tty->td_eraseChar   = GETERASEC (tty->td_prevModes);
	    tty->td_killChar	= GETKILLC (tty->td_prevModes);

	    tty->td_suspChar	= GETSUSPC (tty->td_prevModes);
	    tty->td_dsuspChar   = GETDSUSPC (tty->td_prevModes);
	    tty->td_rprntChar   = GETRPRNTC (tty->td_prevModes);
	    tty->td_flushChar   = GETFLUSHC (tty->td_prevModes);
	    tty->td_werasChar   = GETWERASC (tty->td_prevModes);
	    tty->td_lnextChar   = GETLNEXTC (tty->td_prevModes);

	} else {
	    /* We're hosed.  Set the tty characters to the system
	     * defaults, so that there will at least be some way to
	     * generate interrupts and EOFs from within shell windows and
	     * so that listener window editing characters (see _tty-xxx-char)
	     * will have meaningful values.
	     */
	    tty->td_stopChar	= CSTOP;
	    tty->td_startChar	= CSTART;

	    tty->td_intrChar	= CINTR;
	    tty->td_quitChar	= CQUIT;
	    tty->td_eofChar	= CEOF;
	    tty->td_eraseChar   = CERASE;
	    tty->td_killChar	= CKILL;

#	    ifdef CBRK
	    tty->td_brkChar	= CBRK;
#	    endif

#	    ifdef CSUSP
	    tty->td_suspChar	= CSUSP;
	    tty->td_dsuspChar   = CDSUSP;
	    tty->td_rprntChar   = CRPRNT;
	    tty->td_flushChar   = CFLUSH;
	    tty->td_werasChar   = CWERASE;
	    tty->td_lnextChar   = CLNEXT;
#	    endif
	}
	return (tty);	    /* it's valid tty, or fake controlling tty */
    }

    /* we get here only if something above did a break, signifying failure */
    DoFree (tty, "NewTty");
    return (NULL);
}

/* DestroyTty frees the storage associated with the given tty device.
 * This assumes that SuspendTty (QuitTty?) has already been called.
 */
DestroyTty (tty)
TtyDevice *tty;
{
    if (tty != controllingTty) {
	(void) close (tty->td_inStream);
	(void) close (tty->td_outStream);
	free ((char *) tty);
    }
}

SwitchTty (tty)
TtyDevice *tty;
{
    curTty	= tty;
}

/* InitTty sets up controllingTty the first tty object open on the controlling
 * terminal.  If ForcedTtyDeviceName is set to the name of an accessible tty
 * device, that device will be used as the controlling terminal for the
 * session.  ForcedTtyDeviceName may have previously been set in
 * ExamineEnvironment or by a run-time argument to the Emacs display (e.g., a
 * command line argument), or by our own argument.
 */
InitTty ()
{
    extern char *ForcedTtyDeviceName;

    controllingTty = NULL;  /* so NewTty won't try to use it */
    controllingTty = NewTty (ForcedTtyDeviceName);
}

/* SymsOfTty is called from dispctl.c$SymsOfDsp when Emacs starts up.
 */
visible
SymsOfTty ()
{
#if TTYMODEWAIT
    DefIntVar ("_wait-for-tty-modes",		&TtyModeWait);
#endif

    DefIntVar ("xon/xoff-flow-control",		&TTYxonFlow);
    DefIntVar ("tty-mode-rare",			&TTYhalfBaked);
    DefIntVar ("terminal-is-slow",		&TTYslowTerminal);
    DefIntVar ("_tty-stop-char",		&TTYstopChar);
    DefIntVar ("_tty-start-char",		&TTYstartChar);

    DefIntVar ("_tty-interrupt-char",		&TTYintrChar);
    DefIntVar ("_tty-quit-char",		&TTYquitChar);
    DefIntVar ("_tty-eof-char",			&TTYeofChar);
    DefIntVar ("_tty-break-char",		&TTYbrkChar);
    DefIntVar ("_tty-erase-char",		&TTYeraseChar);
    DefIntVar ("_tty-line-kill-char",		&TTYkillChar);

    DefIntVar ("_tty-suspend-char",		&TTYsuspChar);
    DefIntVar ("_tty-dsuspend-char",		&TTYdsuspChar);
    DefIntVar ("_tty-reprint-line-char",	&TTYrprntChar);
    DefIntVar ("_tty-flush-output-char",	&TTYflushChar);
    DefIntVar ("_tty-word-erase-char",  	&TTYwerasChar);
    DefIntVar ("_tty-literal-next-char",	&TTYlnextChar);

    DefOperator ("baud-rate",		WBaudRate);
/*  DefOperator ("set-tty-modes",	StartTty);*/
    DefOperator ("tty-name",		WTtyName);
}

