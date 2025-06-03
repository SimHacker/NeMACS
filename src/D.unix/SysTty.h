/* D.unix/SysTty.h	    provides system independent terminal interface
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 * Files that must be included before this file:
 *	"config.h"	to define the system type
 *	"defs.h"	to define Ctl macro
 * Files included by this file:
 *   if SYS_4_2 || SYS_4_1 || SYS_V7
 *	<sgtty.h>
 *	<sys/ioctl.h>
 *   if SYS_V
 *	<termio.h>
 *
 * This file defines some macros that hide system dependent aspects of
 * the terminal driver.  The two sections are
 *
 *	macros for setting terminal modes		(GTTYMOD, etc.)
 *
 * The file config.h must be included before this file is, to
 * define the symbols identifying the type of system on which this
 * incarnation of the package is to run.  In config.h, the appropriate
 * symbols are #defined as 1, and all the others as 0. The symbols are
 * repeated below for reference.
 *
 *		SYS_III		ATT or Unisoft system III --- WORKING
 *		SYS_V		ATT or Unisoft system V------ WORKING
 *		SYS_V7		Bell V7 --------------------- UNTESTED
 *		SYS_4_1		Berkeley 4.1bsd ------------- WORKING
 *		SYS_4_2		Berkeley 4.2bsd ------------- WORKING
 *		SYS_VMS		DEC VAX/VMS
 *
 *		SYS_UNISOFT	true if Unisoft port, which have
 *				FIONREAD though they are otherwise
 *				USG-like.
 *
 * The terminal modes are stored in a TERMIO object (which is actually a
 * structure).  Macros are provided to fetch the current terminal modes
 * into a given TERMIO object, to examine and modify the settings reflected
 * in a TERMIO, and to set the terminal modes according to the settings in
 * a given TERMIO.  If a certain mode is not supported on some system, the
 * macros that deal with that mode will be no-ops (i.e., they expand to
 * nothing).
 *
 * The following are used to get the current settings of a tty device into
 * a given TERMIO and set the modes of the tty according to the given TERMIO.
 * fd is an file descriptor open on the tty device (e.g., fileno(stdin))
 * and td is the name of a variable of type TERMIO.
 *
 *  INIT_TTY(fd)	must be called before any other macro in this
 *			package.  
 *
 *  GTTYMOD(fd,td)	Read the current mode settings of the given tty
 *			device into the given TERMIO.
 *
 *  STTYWAIT(fd,td)	Set the modes of the given tty device according to
 *			the settings in the given TERMIO.  Waits for
 *			pending output to drain before changing the modes.
 *
 *  STTYNOW(fd,td)	Set the modes of the given tty device according to
 *			the settings in the given TERMIO.  Does not wait
 *			for pending output to drain before changing the modes.
 *
 * Only the above macros actually manipulate the tty device itself.
 * All the other macros in this package operate on TERMIO objects rather
 * than directly on the tty device.  Any settings made with them will not
 * have any effect on the tty device until STTYNOW or STTYWAIT is called to
 * set the tty's modes from a TERMIO.
 *
 * The tty modes are "coarse tuned" by the SETMODE macro, which accepts the
 * name of a TERMIO and a mode value, which is one of the following:
 *
 *	RAW	    characters are immediately available as they are typed
 *		    (i.e., they are not buffered).  No editing (ERASE,
 *		    KILL, etc.) is done on the input, nor are special
 *		    characters (INTRC, QUITC, etc.) handled.  In particular,
 *		    STARTC and STOPC are not recognized, so XON/XOFF flow
 *		    control will not work in RAW mode, and no character can
 *		    be set up to send a SIGINT to the process.
 *
 *	RARE	    As in raw mode, characters are available as they are
 *		    typed, and no input editing is done on them.  However,
 *		    special characters are recognized, so XON/XOFF flow
 *		    control will work (see USEXONFLOW), and any character
 *		    can be set up so that typing it sends a SIGINT signal
 *		    to the process.  Some systems recognize BREAK (framing
 *		    error with data all zeros) as an additional interrupt
 *		    character in RARE mode.  On 4.2bsd systems, only seven
 *		    bits of the character are passed in RARE mode; the meta
 *		    bit is stripped.  System V does not have this problem.
 *		    4.3bsd provides a native terminal mode to pass all
 *		    eight bits, but this package does not yet know about it.
 *
 *	COOKED	    This mode is similar, if not identical to, the default
 *		    tty modes set up for interactive login sessions.  Input
 *		    editing is done, and special characters are interpreted.
 *		    In practice, COOKED mode is seldom used; most code
 *		    saves the initial state of the tty in a TERMIO object
 *		    and restores it later.
 *
 * In RARE and COOKED mode, XON/XOFF flow control may be enabled or
 * disabled.  Whether it is initially enabled or disabled after a SETMODE
 * is undefined (because on 4.2 it depends on whatever STARTC/STOPC happen
 * to be).  Flow control must be explicitly enabled or disabled by calling
 * one of the following macros.  Flow control is implemented only on System
 * V and 4.[123]bsd; on other systems, these macros don't do anything.
 *
 *  USEXONFLOW(td)	enables terminal to suspend output by sending ^S
 *			and resume it by sending ^Q.  In this mode,
 *			^S and ^Q never make it through to Emacs.
 *  
 *  NOXONFLOW(td)	causes ^S and ^Q to be treated as ordinary
 *			characters rather than as start/stop flow control.
 *
 * The following can be called to "fine tune" the tty modes, after they
 * have been coarse tuned by SETMODE.  The settings do not take effect
 * until STTYNOW or STTYWAIT has been called on the TERMIO.
 *
 *  SETECHO(td,s)	if ON, input characters will be echoed.
 *  SETICRLF(td,s)	if ON, input RETURN will be translated to NEWLINE
 *  SETONLCR(td,s)	if ON, output NL will be translated to CR/NL
 *  SETXTABS(td,s)	if ON, tabs will be expanded to spaces
 *  SETXFF(td,s)	if ON, formfeed (^L) will be expanded to newlines
 *
 *  SETPARITY(td, parity)	Set the parity to one of EVENP, ODDP, ANYP
 *
 * These can be called to inquire certain things about a given TERMIO.
 * They are typically used to see what mode the tty was already in upon
 * entry to a program.
 *
 *  TTYUSESXONFLOW(td)	returns TRUE if given TERMIO has XON/XOFF flow
 *			control enabled.
 *
 *  TTYUSESTABS(td)	returns TRUE if given TERMIO assumes that the
 *			terminal has hardware tabs.
 *
 * The following can be used to inquire and set the baud rate setting in a
 * given TERMIO.   The speeds are given as a baud-rate index (e.g., B9600)
 * as defined in sgtty.h or termio.h.
 *
 *  GETSPEED(td)	return the current speed setting in the given TERMIO.
 *
 *  SETSPEED(td,speed)	set the speed in the given TERMIO to speed.
 *
 * These may be used on systems that support different line disciplines.
 *
 *  SETLDISC(td, d)	    set the line discipline
 *  GETLDISC(td)	    get the current line discipline setting
 *
 * The following set the special characters in the given TERMIO.  The
 * settings will not take effect until STTYNOW or STTYWAIT is called on the
 * TERMIO.
 *
 *  SETINTRC(td,c)
 *  SETQUITC(td,c)
 *  SETEOFC(td,c)
 *  SETBRKC(td,c)
 *  SETERASEC(td,c)
 *  SETKILLC(td,c)
 *
 * These return the current special character settings in the given TERMIO.
 *
 *  GETINTRC(td)
 *  GETQUITC(td)
 *  GETEOFC(td)
 *  GETBRKC(td)
 *  GETERASEC(td)
 *  GETKILLC(td)
 *
 * The following are only for the bsd tty driver.  They are no-ops on
 * non-bsd systems.
 *
 *  SETSUSPC(td,c)	    set the suspend character
 *  SETDSUSPC(td,c)	    set the delayed suspend character
 *  SETRPRNTC(td,c)	    set the reprint line character
 *  SETFLUSHC(td,c)	    set the flush output character
 *  SETWERASC(td,c)	    set the word erase character
 *  SETLNEXTC(td,c)	    set the literal next character
 *
 *  SETLITOUT(td,s)	    set literal output mode
 *
 * BUGS
 *  Rare mode does not pass all eight bits on 4.2bsd.  There is no way to
 *  fix this without hacking the tty driver itself.
 *
 *  The following are unimplemented:
 *	USG	    SETXFF	(don't know how)
 *		    SETPARITY	(haven't bothered)
 *		    SETBRKC	(haven't bothered)
 *	Unos	    RARE mode
 *		    SETXFF	(apparently not possible)
 *		    SETPARITY	(haven't bothered)
 *		    SETBRKC	(haven't bothered)
 *		    SETEOFC	(haven't bothered)
 *		    SETERASEC	(haven't bothered)
 *		    SETINTRC	(haven't bothered)
 *		    SETKILLC	(haven't bothered)
 *		    SETQUITC	(haven't bothered)
 *		    SETSTARTC	(haven't bothered)
 *		    SETSTOPC	(haven't bothered)
 *		    GETBRKC	(haven't bothered)
 *		    GETEOFC	(haven't bothered)
 *		    GETERASEC	(haven't bothered)
 *		    GETINTRC	(haven't bothered)
 *		    GETKILLC	(haven't bothered)
 *		    GETQUITC	(haven't bothered)
 *		    GETSTARTC	(haven't bothered)
 *		    GETSTOPC	(haven't bothered)
 *
 * LATER
 *  It would be nice to have a system independent way of setting
 *  baud rates without depending on the index assigned to them.
 *  At least comparison works, since higher speeds have higher indexes.
 */
/*=================================================================*/

#ifndef SysTtyH

/*  NONBLOCKREAD	TRUE if KbdPend uses non-blocking reads to 
 *			check for input from the terminal.  You can set
 *		        this deliberately by uncommenting the line below
 *		        that sets it, or you can let the following code
 *			decide whether to use it for you.  You don't have
 *			to force this on unless you really want to test.
 *			The code always uses FIONREAD if it is defined,
 *			unless you force NONBLOCKREAD TRUE.
 *
 *  USEDRIVER		TRUE if the terminal driver can do timed reads.
 *			Used by SysKbd.c$KbdTimedRead.  The driver will be used
 *			on systems where it works (USG).  You can force it
 *		        not to use the driver by uncommenting the line
 *			below that sets USEDRIVER to FALSE.
 */
/* #define NONBLOCKREAD	TRUE	/* uncomment this line to force KbdPend
				   to use non-blocking reads, instead of
				   FIONREAD or any other system-specific
				   pending-input check. */
/* #define USEDRIVER FALSE    	/* uncomment this line to force KbdTimedRead
				   to use alarmed reads instead of the
				   VMIN/VTIME feature of the driver (if the
				   driver supports it). */

/* +++ MSK +++ */
#if defined(FIONREAD)
#define FION	1
#else
#define FION    0
#endif
#ifndef NONBLOCKREAD		/* if no "forcing" definition above */
/*
#define NONBLOCKREAD (!defined(FIONREAD)&&!SYS_XNX86&&!MACH_HP9K5)||MACH_HP9K3||MACH_MASSCOMP
*/
#define NONBLOCKREAD (!FION&&!SYS_XNX86&&!MACH_HP9K5)||MACH_HP9K3||MACH_MASSCOMP
#endif
#undef FION
/* --- MSK --- */

/* USEDRIVER is TRUE if tty driver can do timed reads */
#ifndef USEDRIVER		/* if not forced */
#   define USEDRIVER (SYS_III||(SYS_V&&!MACH_HP9K5&&!MACH_MASSCOMP))
#endif

/************************  internally used macros  **********************/

#define	SGTTYB			struct sgttyb

#ifdef lint
#   if MACH_SUN
	typedef int tioc_t;
#   else
	typedef long tioc_t;
#   endif
#else
    typedef int tioc_t;
#endif

#if 1			/* code around Motorola compiler bug */
#define setbit(w, fieldmask, flag)	(w &= ~(fieldmask), \
				    ((flag) ? ( w |= (fieldmask)) : (flag)))
#else
#define setbit(w, fieldmask, flag)	(w &= ~(fieldmask), \
					 flag && ( w |= (fieldmask)))
#endif

#define setfield(w, fieldmask, value)	(w &= ~(fieldmask), w |= value)

#ifndef Ctl			    /* this is in defs.h in emacs */
#   define Ctl(c)   ((c) & 0x1f)
#endif

#ifndef MAXTTYNAMELEN
#   define MAXTTYNAMELEN	20
#endif

#ifndef EMACS			    /* Emacs defs.h defines this */
#   define SysIntVar   int
#endif


/* IsUndef
 *
 * We need this pseudo-function because lint incorrectly gripes that
 * ``char c; c == (char) -1'' is an unportable character comparison
 * (``char'' may be unsigned, for instance).  With the typecast, the
 * expression is perfectly legal, but for some reason lint doesn't
 * understand.
 */
#ifdef lint
#define IsUndef(c) ((c) == (char) 255)
#else
#define IsUndef(c) ((c) == (char) -1)
#endif


/***************************************************************************\
* 									    *
* 		   Berkeley and V7 terminal interface			    *
* 									    *
\***************************************************************************/


#if SYS_4_1 || SYS_4_2 || SYS_V7
#include <sgtty.h>		/* automatically includes <sys/ioctl.h> */

#if !MACH_APOLLO
#ifndef O_NDELAY
#   include <sys/fcntl.h>
#endif
#endif

struct Termio {			/* holds terminal modes */
    struct sgttyb   sg;
    struct tchars   tc;
    int             lm;		/* local modes */
    struct ltchars  lt;		/* local tchars */
    int             ldisc;	/* line discipline */
};
typedef struct Termio TERMIO;

#define INIT_TTY(fd)		/* no setup needed */

#define GETSPEED(td)		(td.sg.sg_ospeed)
#define SETSPEED(td,speed)	(td.sg.sg_ispeed = td.sg.sg_ospeed = speed)


#define GTTYMOD(fd,td)		(ioctl((int) fd, (tioc_t) TIOCGETP, \
                                             (char *) &td.sg) || \
				 ioctl((int) fd, (tioc_t) TIOCGETC, \
                                             (char *) &td.tc) || \
				 ioctl((int) fd, (tioc_t) TIOCLGET, \
                                             (char *) &td.lm) || \
				 ioctl((int) fd, (tioc_t) TIOCGLTC, \
                                             (char *) &td.lt) || \
				 ioctl((int) fd, (tioc_t) TIOCGETD, \
                                             (char *) &td.ldisc))
#define STTYNOW(fd,td)		(ioctl((int) fd, (tioc_t) TIOCSETN, \
                                             (char *) &td.sg) || \
				 ioctl((int) fd, (tioc_t) TIOCSETC, \
                                              (char *) &td.tc) || \
				 ioctl((int) fd, (tioc_t) TIOCLSET, \
                                              (char *) &td.lm) || \
				 ioctl((int) fd, (tioc_t) TIOCSLTC, \
                                              (char *) &td.lt) || \
				 ioctl((int) fd, (tioc_t) TIOCSETD, \
                                              (char *) &td.ldisc))
#define STTYWAIT(fd,td)		(ioctl((int) fd, (tioc_t) TIOCSETP, \
                                              (char *) &td.sg) || \
				 ioctl((int) fd, (tioc_t) TIOCSETC, \
                                              (char *) &td.tc) || \
				 ioctl((int) fd, (tioc_t) TIOCLSET, \
                                              (char *) &td.lm) || \
				 ioctl((int) fd, (tioc_t) TIOCSLTC, \
                                              (char *) &td.lt) || \
				 ioctl((int) fd, (tioc_t) TIOCSETD, \
                                              (char *) &td.ldisc))

/* Terminal mode setting macros.
 * mode is one of the following:
 *	COOKED	is the normal (usually default) mode where input is buffered,
 *		editing characters are processed and cr/nl conversion is
 *		done.
 *	RARE	is a "half-cooked" mode where each character is returned
 *		immediately when it is typed (i.e., unbuffered).  All other
 *		processing is done except input editing.
 *	RAW	disables all processing except flushing via LFLUSHO.  8 bits
 *		of input data are passed as soon as a character is available,
 *		and 8 bits are passed on output.
 * If mode is not one of these values, the mode will be set to COOKED.
 */

/*
 * RAW is defined in sgtty.h;  we don't really care what its value is as
 * long as it is different from COOKED and RARE defined here.
 */
#define COOKED	1		/* enables all character processing */
#define RARE	2		/* lets each character be availible immed. */
#define SETMODE(td,mode)	switch (mode) { \
				   case RAW: \
					setbit(td.sg.sg_flags, RAW, 1); \
					setbit(td.sg.sg_flags, CBREAK, 0); \
					break; \
				   case RARE: \
					setbit(td.sg.sg_flags, RAW, 0); \
					setbit(td.sg.sg_flags, CBREAK, 1); \
					   break; \
				   case COOKED: \
				   default: \
					setbit(td.sg.sg_flags, \
						(RAW|CBREAK), 0); \
					   break; \
				   }	/* switch */


#define OFF 			0
#define ON  			1

/* s is either ON or OFF
 */
#define SETECHO(td,s)		setbit(td.sg.sg_flags, ECHO, s)
#define SETICRLF(td,s)		setbit(td.sg.sg_flags, CRMOD, s)
#define SETONLCR(td,s)		setbit(td.sg.sg_flags, CRMOD, s) /* FIXME */
#define SETXTABS(td,s)		setfield(td.sg.sg_flags, TBDELAY, s?XTABS:0)
#define SETXFF(td,s)		setfield(td.sg.sg_flags, VTDELAY, s?FF1:FF0)

#define TTYUSESTABS(td)		((td.sg.sg_flags & TBDELAY) == TAB0)

/* Set the parity to one of EVENP, ODDP, ANYP (defined in sys/ioctl.h)
 */
#define SETPARITY(td, par)	setfield(td.sg.sg_flags, ANYP, par)

/* XON/XOFF flow control */

#define	XONFLOW_WORKS	TRUE	/* 4.[123] does support flow control */

#define SETSTARTC(td,c)		(td).tc.t_startc = (c)
#define SETSTOPC(td,c)		(td).tc.t_stopc = (c)

#define GETSTARTC(td)		(td).tc.t_startc
#define GETSTOPC(td)		(td).tc.t_stopc

#define TTYUSESXONFLOW(td)	!IsUndef((td).tc.t_startc)

/* Other special characters
 */
#define SETINTRC(td,c)		td.tc.t_intrc = (c)
#define SETQUITC(td,c)		td.tc.t_quitc = (c)
#define SETEOFC(td,c)		td.tc.t_eofc = (c)
#define SETBRKC(td,c)		td.tc.t_brkc = (c)
#define SETERASEC(td,c)		td.sg.sg_erase = (c)
#define SETKILLC(td,c)		td.sg.sg_kill = (c)


#define GETINTRC(td)		td.tc.t_intrc
#define GETQUITC(td)		td.tc.t_quitc
#define GETEOFC(td)		td.tc.t_eofc
#define GETBRKC(td)		td.tc.t_brkc
#define GETERASEC(td)		td.sg.sg_erase
#define GETKILLC(td)		td.sg.sg_kill

/* The following are only for the bsd tty driver
 */
#if	SYS_4_2 || SYS_4_1
#define SETSUSPC(td,c)		td.lt.t_suspc = (c)
#define SETDSUSPC(td,c)		td.lt.t_dsuspc = (c)
#define SETRPRNTC(td,c)		td.lt.t_rprntc = (c)
#define SETFLUSHC(td,c)		td.lt.t_flushc = (c)
#define SETWERASC(td,c)		td.lt.t_werasc = (c)
#define SETLNEXTC(td,c)		td.lt.t_lnextc = (c)

#define	SETLITOUT(td,s)		setbit(td.lm, LLITOUT, s)
#define SETLDISC(td, d)		td.ldisc = (d)
#define GETLDISC(td)		td.ldisc

#define GETSUSPC(td)		td.lt.t_suspc
#define GETDSUSPC(td)		td.lt.t_dsuspc
#define GETRPRNTC(td)		td.lt.t_rprntc
#define GETFLUSHC(td)		td.lt.t_flushc
#define GETWERASC(td)		td.lt.t_werasc
#define GETLNEXTC(td)		td.lt.t_lnextc
#endif	/* SYS_4_2 || SYS_4_1 */

#endif /* SYS_4_1 || SYS_4_2 || SYS_V7 */



/***************************************************************************\
* 									    *
* 			System V (USG) tty driver			    *
* 									    *
\***************************************************************************/



#if SYS_V || SYS_III

#ifndef VINTR
#   include <termio.h>
#endif

#ifndef TCGETA			/* Perkin-Elmer System V defines this here */
#   include <sys/ioctl.h>
#endif

typedef struct termio TERMIO;

#define INIT_TTY(fd)		/* apparently no setup needed */

#define GTTYMOD(fd,td)		ioctl((int) fd, (int) TCGETA, \
                                              (char *) &td)
#define STTYNOW(fd,td)		ioctl((int) fd, (int) TCSETA, \
                                              (char *) &td)
#define STTYWAIT(fd,td)		ioctl((int) fd, (int) TCSETAW, \
                                              (char *) &td)

/*
 * Speed is determined by the following defines.
 * B0,B50,B75,B110,B134,B150,B200,B300,B600,B1200,B1800,B2400,B4800,B9600
 * CBAUD should be defined in termio as 017, I hope that it is.
 */
#define GETSPEED(td)		(td.c_cflag & CBAUD)
#define SETSPEED(td,speed)	(td.c_cflag |= speed)
/*
 * Terminal mode setting macros.
 * mode is one of the following:
 *	COOKED	is the normal (usually default) mode where input is buffered,
 *		editing characters are processed and cr/nl conversion is
 *		done.
 *	RARE	is a "half-cooked" mode where each character is returned
 *		immediately when it is typed (i.e., unbuffered).  All other
 *		processing is done except input editing.
 *	RAW	disables all processing except flushing via LFLUSHO.  8 bits
 *		of input data are passed as soon as a character is available,
 *		and 8 bits are passed on output.
 * If mode is not one of these values, the mode will be set to COOKED.
 */

#define COOKED	1		/* enables all character processing */
#define RARE	2		/* lets each character be availible immed. */
#define RAW	3

/* The following define the flags that will be turned on/off for the
 * RAW, RARE, and COOKED modes.
 */
#if MACH_NTDV1	    	    	    /* code around bug in NT tty driver */
#define RAWO_OFF	OPOST|ONLCR
#else
#define RAWO_OFF	OPOST
#endif
#define RAWI_OFF	IGNBRK|IGNPAR|PARMRK|BRKINT|INPCK|ISTRIP|INLCR|\
			IGNCR|ICRNL|IUCLC|IXON|IXANY|IXOFF
#define RAWL_OFF	ICANON|ISIG|XCASE|ECHO|ECHOE|ECHOK|ECHONL|NOFLSH

#define RARO_OFF	OPOST
#define RARI_ON		IXON|IXANY|IXOFF
#define RARI_OFF	IGNBRK|IGNPAR|PARMRK|BRKINT|INPCK|ISTRIP|INLCR|\
			IGNCR|ICRNL|IUCLC
#define RARL_ON		ISIG
#define RARL_OFF	ICANON|XCASE|ECHO|ECHOE|ECHOK|ECHONL|NOFLSH

#define CKDI_ON		IGNBRK|ICRNL|IXON|IXANY
#define CKDI_OFF	BRKINT|IGNPAR|PARMRK|INPCK|ISTRIP|INLCR|IGNCR|\
			IUCLC|IXOFF

/* Here we define the VMIN and VTIME values used for non-blocking reads and
 * for timed reads.  The non-blocking read may be used by KbdPend if it
 * doesn't have a better way, like FIONREAD.  (NONBLOCKREAD will be nonzero if
 * it uses non-blocking read).  The timed read is used by ProcessEvents (if
 * asynchronous processes are enabled).  Under USG systems the tty driver
 * itself can do the timed reads.  Under other systems, a blocking read that
 * is interrupted by an alarm is used instead.  USEDRIVER will be nonzero if
 * the tty driver can do the timed read.  [Note that all this stuff is really
 * implemented in the SysKbd package, which uses SysTty.h.]
 *
 * We have definitions here for various systems because implementors have
 * wildly varying ideas on what VMIN and VTIME actually mean, regardless of
 * what their documentation says.  The behavior we want is
 *
 *	non-blocking 				(NBLVMIN, NBLVTIME)
 *		return pending char, or 0 if none, immediately
 *	timed					(TMDVMIN, TMDVTIME)
 *		return char, or 0 if none typed within VTIME
 */

/* On Uniplus System III, at least on the Momentum, when VMIN is set greater
 * than 0, the read request never times out, regardless of the value of VTIME,
 * so the program is hung waiting for terminal input.  When VMIN is set to 0
 * the read request returns immediately, regardless of the value of VTIME, so
 * the program works, but loads the cpu heavily.
 */
extern SysIntVar KeyTimeoutInterval;	/* deciseconds between key timeouts */

#if (SYS_III && SYS_UNISOFT)	/* Unisoft System III */
#define NBLVMIN	    0		/* for non-blocking read */
#define NBLVTIME    0

#define TMDVMIN	    0		/* for timed read */
#define TMDVTIME    KeyTimeoutInterval
#endif

#if SYS_V			/* all system V */
#define NBLVMIN	    0		/* for non-blocking read */
#define NBLVTIME    0

#define TMDVMIN	    0		/* for timed read */
#define TMDVTIME    KeyTimeoutInterval
#endif

#if !defined(NBLVMIN)		/* last-ditch effort */
#define NBLVMIN	    0		/* for non-blocking read */
#define NBLVTIME    0

#define TMDVMIN	    0		/* for timed read */
#define TMDVTIME    KeyTimeoutInterval
#endif


/* choose either non-blocking or timed read as the initial setting.  This
 * should be timed if (USEDRIVER && !NONBLOCKREAD).
 */
#if USEDRIVER && !NONBLOCKREAD
#   define DFLVMIN	TMDVMIN		/* for timed read */
#   define DFLVTIME	TMDVTIME
#else
#   define DFLVMIN	NBLVMIN		/* for non-blocking read */
#   define DFLVTIME	NBLVTIME
#endif

#define STM_RAW(td)			td.c_iflag &= ~(RAWI_OFF);\
					td.c_oflag &= ~(RAWO_OFF);\
					td.c_lflag &= ~(RAWL_OFF);\
					td.c_cc[VMIN] = DFLVMIN;\
					td.c_cc[VTIME] = DFLVTIME

#define STM_RARE(td)			td.c_iflag |= (RARI_ON);\
					td.c_iflag &=  ~(RARI_OFF);\
					td.c_oflag &= ~(RARO_OFF);\
					td.c_lflag |= (RARL_ON);\
					td.c_lflag &= ~(RARL_OFF);\
					td.c_cc[VMIN] = DFLVMIN; \
					td.c_cc[VTIME] = DFLVTIME

#define STM_COOKED(td)			td.c_iflag |= (CKDI_ON);\
					td.c_iflag &= ~(CKDI_OFF)

#define SETMODE(td,mode)	{switch (mode) {\
				   case RAW:\
					   STM_RAW(td); \
					   break;\
				   case RARE:\
					   STM_RARE(td);\
					   break;\
				   case COOKED:\
					   STM_COOKED(td);\
				   default:\
					   break;\
				   }}


#define OFF 			0
#define ON  			1

/* s is either on or off */
#define SETECHO(td,s)		(setbit(td.c_lflag, ECHO, s))

#define SETICRLF(td,s)		(setbit(td.c_iflag, ICRNL, s))

#define SETONLCR(td,s)		(setbit(td.c_oflag, ONLCR, s))
#define SETXFF(td,s)		/* don't know how to do this */
#define SETXTABS(td,s)		(setbit(td.c_oflag, TAB3, s))

#define TTYUSESTABS(td)		((td.c_oflag & TABDLY) == TAB0)

/* Set the parity to one of EVENP, ODDP, ANYP.
 * This is not implemented under System III/V yet;
 * the definitions for EVENP etc. are just there to avoid compilation
 * errors.
 */
#define EVENP	1
#define ODDP	2
#define ANYP	3
#define SETPARITY(td, par)	/* setfield(td.sg.sg_flags, ANYP, par) */

/* XON/XOFF flow control */

#define XONFLOW_WORKS	TRUE	/* System III/V does allow flow control */

/* SETSTARTC disables output flow control if given -1
 *  SETSTOPC enables any character to resume output if given anthing but ^Q
 *	Thus SETSTARTC(td, Ctl('S'));
 *	     SETSTOPC(td, Ctl('Q'));	enables ^S/^Q flow control
 *	and  SETSTARTC(td, -1);
 *	     SETSTOPC(td, -1);		disables ^S/^Q flow control
 */
#define TTYUSESXONFLOW(td)	(td.c_iflag & IXANY)

#define SETSTARTC(td,c)	setbit(td.c_iflag, IXON, !IsUndef((char) (c)))
#define SETSTOPC(td,c)	setbit(td.c_iflag, IXANY, ((char) (c)) != Ctl('Q'))

#define GETSTARTC(td)		(TTYUSESXONFLOW(td) ? Ctl ('Q') : -1)
#define GETSTOPC(td)		(TTYUSESXONFLOW(td) ? Ctl ('S') : -1)

/* Other special characters
 */
#define SETBRKC(td,c)		/* td.tc.t_brkc = (c) */
#define SETEOFC(td,c)		td.c_cc[VEOF] = (c)
#define SETERASEC(td,c)		td.c_cc[VERASE] = (c)
#define SETINTRC(td,c)		td.c_cc[VINTR] = (c)
#define SETKILLC(td,c)		td.c_cc[VKILL] = (c)
#define SETQUITC(td,c)		td.c_cc[VQUIT] = (c)

#define GETBRKC(td)		-1
#define GETEOFC(td)		td.c_cc[VEOF]
#define GETERASEC(td)		td.c_cc[VERASE]
#define GETINTRC(td)		td.c_cc[VINTR]
#define GETKILLC(td)		td.c_cc[VKILL]
#define GETQUITC(td)		td.c_cc[VQUIT]

#define	SETVMIN(td, n)		td.c_cc[VMIN] = n
#define SETVTIME(td, n)		td.c_cc[VTIME] = n

/* MASSCOMP extensions to the System V "standard" termio structure.
 */
#ifdef VSUSP
#   define SETSUSPC(td, c)      td.c_cc[VSUSP] = (c)
#   define GETSUSPC(td)		td.c_cc[VSUSP]
#endif
#ifdef VDSUSP
#   define SETDSUSPC(td, c)     td.c_cc[VDSUSP] = (c)
#   define GETSUSPC(td)		td.c_cc[VDSUSP]
#endif

/* SGI extensions to the System V "standard" termio structure.
 */
#ifdef VSWTCH
#   define SETSUSPC(td,c)	td.c_cc[VSWTCH] = (c)
#   define GETSUSPC(td)		td.c_cc[VSWTCH]
#endif
#ifdef VLNEXT
#   define SETLNEXTC(td,c)	td.c_cc[VLNEXT] = (c)
#   define GETLNEXTC(td)	td.c_cc[VLNEXT]
#endif
#ifdef VWERASE
#   define SETWERASC(td,c)	td.c_cc[VWERASE] = (c)
#   define GETWERASC(td)	td.c_cc[VWERASE]
#endif
#ifdef VRPRNT
#   define SETRPRNTC(td,c)	td.c_cc[VRPRNT] = (c)
#   define GETRPRNTC(td)	td.c_cc[VRPRNT]
#endif
#ifdef VFLUSHO
#   define SETFLUSHC(td,c)	td.c_cc[VFLUSHO] = (c)
#   define GETFLUSHC(td)	td.c_cc[VFLUSHO]
#endif

#else /* not USG */

/* define these null on non-usg systems
 */
#define	SETVMIN(td, n)
#define SETVTIME(td, n)


#endif /* SYS_V | SYS_III */

#if XONFLOW_WORKS
    /* enables ^S/^Q flow control */
#   define USEXONFLOW(td)	if (NLINT) {    SETSTARTC(td, Ctl('Q'));\
						SETSTOPC(td, Ctl('S')); } else

    /* disables ^S/^Q flow control */
#   define NOXONFLOW(td)	if (NLINT) {    SETSTARTC(td, -1);\
						SETSTOPC(td, -1);	} else
#endif


/***************************************************************************\
* 									    *
* 			   Machine dependent tweaking			    *
* 									    *
\***************************************************************************/


/* Whenever possible, avoid changing the definitions above.  Try to put a
 * BandAid (brand adhesive bandage) for wounded machines here instead.
 */

#if MACH_PIXEL
#undef SETXTABS
#undef SETXFF
#define SETXTABS
#define SETXFF
#endif


/* If this system doesn't support a particular macro, it will be undefined at
 * this point.  Define such macros to be no-ops, or to return reasonable
 * values.
 */
#ifndef SETSUSPC
#   define SETSUSPC(td,c)
#   define GETSUSPC(td)			Ctl ('Z')
#endif
#ifndef SETDSUSPC
#   define SETDSUSPC(td,c)
#   define GETDSUSPC(td)		Ctl ('Y')
#endif
#ifndef SETRPRNTC
#   define SETRPRNTC(td,c)
#   define GETRPRNTC(td)		Ctl ('R')
#endif
#ifndef SETFLUSHC
#   define SETFLUSHC(td,c)
#   define GETFLUSHC(td)		Ctl ('O')
#endif
#ifndef SETWERASC
#   define SETWERASC(td,c)
#   define GETWERASC(td)		Ctl ('W')
#endif
#ifndef SETLNEXTC
#   define SETLNEXTC(td,c)
#   define GETLNEXTC(td)		Ctl ('V')
#endif

#ifndef SETLITOUT
#   define SETLITOUT(td,s)
#endif

#ifndef SETLDISC
#   define SETLDISC(td, d)
#   define GETLDISC(td)
#endif


/***************************************************************************\
*									    *
* 				Tty Device				    *
*									    *
\***************************************************************************/

#ifdef EMACS

#include "SysTypes.h"

#define SETTTYPGRP  0 /* MSK && defined (TIOCGPGRP)*/
				    /* TRUE to set the pgrp of ttys used by
				     * StartTty and SuspendTty.
				     */

#ifdef TIOCSPGRP
#   define GetTtyProcGroup(fd,ip)   ioctl (fd, (tioc_t) TIOCGPGRP, (char *) ip)
#   define SetTtyProcGroup(fd,ip)   ioctl (fd, (tioc_t) TIOCSPGRP, (char *) ip)

#else
#   define GetTtyProcGroup(fd,ip)   (*ip = -1)
#   define SetTtyProcGroup(fd,ip)
#endif

/* Unless the driver decides to use a special display device (see
 * TTtermDeviceName) it will use the controlling tty as the command input
 * stream and the display output stream.  Emacs examines the settings that the
 * tty had when it was started, to decide how the user likes to do things (so
 * listener windows use the same editing keys as a system terminal session).
 */

typedef struct TtyDevice {

    char    td_deviceName[MAXTTYNAMELEN + 1];
	/* The name of this tty device in a format that makes sense for the
	 * system.  It is usually the name of the (interface) device used to
	 * communicate with the terminal (on Unix, "/dev/").  It may be either
	 * a full path name ("/dev/ttyi4") or only a leaf name ("ttyi4") (see
	 * NormalizeTtyName).  This is the string returned by tty-name.  This
	 * may be set by TTY environment variable or by -T command line
	 * switch.  Otherwise, filled in by ttyname system library call.
	 */

    int	    td_baudRate;    /* tty baud rate as integer, e.g., 1200, 9600.
			     * Unix:  Note this is NOT a baud index (B1200,
			     * B9600) as ospeed is.  Set in SysTty.c.
			     */
    SysIntVar td_slowTerminal;	/* TRUE if current speed is to be considered
				 * "slow".  This inhibits verbose messages,
				 * pop-up windows, etc., that are more
				 * annoying that useful on slow terminals.
				 */
    int	    td_usesTabs;    /* TRUE if the tty device to which the terminal is
			     * attached knows how to use hardware tabs.  This
			     * is set by SysTty.c to according to whether the
			     * system terminal driver had been using them or
			     * not.  The terminal should use tabs only if both
			     * TtyUsesTabs is true and the terminfo entry also
			     * allows them.
			     */

    int	    td_xonFlow;	    /* nonzero if tty is using xon/xoff flow control.
			     * Initially set according to whether the terminal
			     * was using xon/xoff upon entry to Emacs, but can
			     * be set any time before the first redisplay (or
			     * later; see set-tty-modes).  Declared in
			     * config.c, accessible to MLisp as
			     * xon/xoff-flow-control (see SysTty.c).
			     */

    StreamPair	td_streamPair;	/* input and output system file descriptors */

    boolean	td_isStarted;	/* TRUE if the tty has been started, i.e. had
				 * its mode set specially by StartTty so that they need
				 * to be restored by SuspendTty.  Note that a
				 * tty may be resumed (ResumeTty) so that its
				 * modes may be read without having been
				 * started.
				 */
    TERMIO	td_prevModes;
    TERMIO	td_emacsModes;

    SysIntVar td_halfBaked;

#ifdef SETTTYPGRP
    int	      td_prevProcGroup;
#endif

    SysIntVar td_stopChar;
    SysIntVar td_startChar;

    SysIntVar td_intrChar;
    SysIntVar td_quitChar;
    SysIntVar td_eofChar;
    SysIntVar td_eraseChar;
    SysIntVar td_killChar;

    SysIntVar td_brkChar;

    /* Variables supported only by the "new" bsd tty driver.  These will be
     * set to default values on systems whose tty driver doesn't support them
     * so that extension-language code can use them needn't bother to check
     * whether they exist.
     */
    SysIntVar td_suspChar;
    SysIntVar td_dsuspChar;
    SysIntVar td_rprntChar;
    SysIntVar td_flushChar;
    SysIntVar td_werasChar;
    SysIntVar td_lnextChar;

} TtyDevice;

#define td_inStream	td_streamPair.sp_inStream
#define td_outStream	td_streamPair.sp_outStream


extern	TtyDevice      *NewTty ();
extern	TtyDevice      *curTty;
extern	TtyDevice      *controllingTty;	    /* the controlling tty for this
					     * process.
					     */

#   define CURTTY	curTty->

#define TTYdeviceName		CURTTY td_deviceName
#define TTYbaudRate		CURTTY td_baudRate
#define TTYslowTerminal		CURTTY td_slowTerminal

#define TTYusesTabs		CURTTY td_usesTabs
#define TTYxonFlow		CURTTY td_xonFlow
#define TTYinStream		CURTTY td_inStream
#define TTYoutStream		CURTTY td_outStream

#define TTYprevModes		CURTTY td_prevModes
#define TTYemacsModes		CURTTY td_emacsModes

#define TTYhalfBaked		CURTTY td_halfBaked

#define TTYstopChar		CURTTY td_stopChar
#define TTYstartChar		CURTTY td_startChar
#define TTYintrChar		CURTTY td_intrChar
#define TTYquitChar		CURTTY td_quitChar
#define TTYeofChar		CURTTY td_eofChar
#define TTYbrkChar		CURTTY td_brkChar
#define TTYeraseChar		CURTTY td_eraseChar
#define TTYkillChar		CURTTY td_killChar

#define TTYsuspChar		CURTTY td_suspChar
#define TTYdsuspChar		CURTTY td_dsuspChar
#define TTYrprntChar		CURTTY td_rprntChar
#define TTYflushChar		CURTTY td_flushChar
#define TTYwerasChar		CURTTY td_werasChar
#define TTYlnextChar		CURTTY td_lnextChar

#endif	    /* Emacs */

#define SysTtyH
#endif	/* SysTtyH */
