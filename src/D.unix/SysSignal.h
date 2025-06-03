/* SysSignal.h	uniform signal interface for all Unix systems
 *
 *		Copyright(c) 1986	Unipress Software, Inc.
 *
 * This module provides a uniform signal mechanism on all Unix systems.  It
 * provides an interface similar to that found on Berkeley systems.  If the
 * system does not support that interface directly, the bsd-signal
 * emulation package (sigbsd.c) is used to provide it.  This file contains
 * definitions relevant only on Unix systems.  For signal-related
 * definitions relevant to all systems, see sigport.h.
 *
 * SEE ALSO the following files in D.unix:
 *  signal.c    sets up signal mechanism for session, handlers for signals
 *  sigbsd.c	emulates bsd signal mechanism on top of System V (V7) one
 *  sigchild.c	handler for SIGCHLD signal (SIGCLD on System V)
 *
 * Signal Behavior on Unix
 *
 * Under 4.2, the action set by signal(3) remains installed after the
 * signal is delivered.  Under all other systems, the action set by
 * signal(2) reverts to SIG_DFL when the signal is delivered.  However, 4.1
 * provides sigset(3) which behaves like the 4.2 signal(3) and accepts the
 * same arguments.
 *
 * 4.1 and 4.2 both provide a mechanism for blocking some signals from
 * being delivered,  but they implement it differently. The 4.1 functions
 * accept a single signal name as an argument, whereas the 4.2 functions
 * use a bitmask of the disallowed signals.  The macros sighold and sigrelse
 * are defined here so that calls to those 4.1 functions will work under 4.2.
 *
 *	SIGPAUSE(s)	    unblocks the given signal and waits for any signal
 *	SIGALLOWALL()	    unblocks all signals
 *	sigset(s, d)	    installs handler action d for signal s.
 *			    Action does NOT revert to SIG_DFL when delivered.
 *	sighold(s)	    Blocks the given signal from delivery.
 *	sigrelse(s)	    Unblocks the given signal from delivery.
 *
 * Files that must be included before this one:
 *	config.h	to define the target system
 *	Chan.h		to define ASYNCPROCESSES
 *
 * This file includes the following file if it has not been already:
 *	<signal.h>
 *	
 */
#ifndef SysSignalH
#define SysSignalH

/* +++ CONFIG +++ */
#define SYNCSIGCHLD  TRUE
			    /* If TRUE, synchronous processes (in syncproc.c,
			     * ExecBfp and FilterThroughp) will rely on
			     * SIGCHLD signal to invoke sigchild.c$child_sig,
			     * which will zero subproc_id when process dies.
			     * Otherwise, wait(2) will be used.  Under System
			     * V "Unix" [sic], signal functions will be taken
			     * from the jobs.c jobs library simulator.
			     */
#define ASYNCSIGCHLD TRUE
			    /* If TRUE, asynchronous processes will use
			     * SIGCHLD (or SIGCLD for USG) to find out when
			     * children have exited.  If FALSE, they will rely
			     * on other means, such as noticing when read(2)
			     * returns an error.  Currently this only makes
			     * sense for PIPEcode.  PTYcode and MPXcode both
			     * assume the system implements SIGCHLD.
			     */
/* --- CONFIG --- */

/* The following parameters describe the behavior of the signal mechanism
 * on the target system.
 *
 * USE_BSDSIG_EMULATOR	    TRUE if the bsd signal emulation package in
 * 			    sigbsd.c is to be used to provide a signal model
 * 			    wherein signal handlers may be installed so that
 * 			    they remain installed after the signal is
 * 			    delivered, and may be selectively ignored, held
 * 			    for later delivery, and released.
 * 			    USE_BSDSIG_EMULATOR should be FALSE if the system
 * 			    itself provides sighold/sigrelse, or has
 * 			    sigblock/sigvec.  (In the former case, HAS_SIGVEC
 * 			    will be FALSE; in the latter, TRUE.)  See
 * 			    sigport.h for documentation on the behavior that
 * 			    Emacs expects.  In general, set this FALSE if the
 * 			    "raw" signal mechanism provided by the operating
 * 			    system itself (or by system library functions) is
 * 			    similar to one found on Berkeley Unix and on later
 * 			    System V (starting with Vr3).  On 4.1bsd, you must
 * 			    link Emacs with the jobs library to provide this
 * 			    signal interface; on 4.2 it comes for free.  On
 * 			    other systems where USE_BSDSIG_EMULATOR is TRUE
 * 			    (e.g., early System V), the bsd signal emulation
 * 			    package in sigbsd.c is used to provide this
 * 			    interface.
 *
 * HAS_SIGVEC	    TRUE if system has sigvec(2) function, as found on
 *		    4.[23]bsd and IBM AIX.
 *
 * HAS_WAIT3	    TRUE if system has wait3 system call which doesn't
 *		    block if there are no unwaited-for children.
 *		    Otherwise, a blocking wait call will be used.  If the
 *		    latter, there had better be a way to ensure that the
 *		    handler will be called for each dead child (e.g.,
 *		    SIGCHLD_QUEUED).
 *
 * SIGCHLD_QUEUED   TRUE if a separate SIGCHLD signals is queued for each
 *		    child process that dies, even while the handler for a
 *		    previous one is executing.  Otherwise, we assume that
 *		    SIGCHLD (or SIGCLD) is delivered only once even
 *		    though there may be more than one unwaited-for dead
 *		    child process.  In the latter case, the SIGCHLD handler
 *		    (child_sig) must loop until wait3 says there are no
 *		    more dead children.
 * SIGCHLD_RESET    TRUE if the SIGCHLD handler (previously installed via
 *		    sigsys or sigset) is automatically reset when it is
 *		    caught.  Otherwise, the SIGCHLD action reverts to
 *		    SIG_DFL when the signal is delivered, so the handler
 *		    must re-install itself.  NB: It must re-install itself
 *		    only after issuing the wait, or it may get called
 *		    recursively because the SIGCHLD is still pending.  This
 *		    is not a problem on systems where SIGCHLD_QUEUED is
 *		    FALSE (non-USG systems).
 */
/* SCO Xenix V.2 does not support Vr3 signals, but it defines SIG_HOLD and
 * externs sighold et al anyway!!  When it gets around to really implementing
 * them, set HALFASS_VR3_SIGNALS to FALSE.
 */
#define HALFASS_VR3_SIGNALS (MACH_80386 && SYS_SCO)

#ifndef SIGINT
#   if HALFASS_VR3_SIGNALS		/* sidestep the phony declarations */
#	define sighold  __BADSIGHOLD
#	define sigrelse __BADSIGRELSE
#   endif
#   include <signal.h>
#   if HALFASS_VR3_SIGNALS
#	undef sighold
#	undef sigrelse
#   endif
#endif

#define SYS_AIX		(MACH_IBMRT && SYS_V)

#define HAS_WAIT3	!(MACH_PIXEL) && (SYS_4_3 || SYS_4_2 || SYS_4_1)
/*#define HAS_SIGVEC  ((SYS_4_2 || MACH_HP9K5 || SYS_AIX) && !MACH_MASSCOMP)*/
#define HAS_SIGVEC	(SYS_4_2 || MACH_HP9K5 || SYS_AIX || MACH_MASSCOMP)

#ifdef SIG_HOLD
#   define HAS_VR3_SIGNALS	(!HAS_SIGVEC && !HALFASS_VR3_SIGNALS)
#else
#   define HAS_VR3_SIGNALS	FALSE
#endif

/* This doesn't make sense.  Either the masscomp has sigvec, so it shouldn't
 * use bsdsig emulator, or it doesn't, so it should.  It can't be both,
 * which nevertheless these are the settings that are reported to work.
 */
/*#define USE_BSDSIG_EMULATOR	!(HAS_SIGVEC || HAS_VR3_SIGNALS || SYS_4_1)*/
#define USE_BSDSIG_EMULATOR \
	(MACH_MASSCOMP || !(HAS_SIGVEC || HAS_VR3_SIGNALS || SYS_4_1))
#define SIGCHLD_QUEUED	(SYS_III || SYS_V)
#define SIGCHLD_RESET	!MACH_HP9K5


#if SYS_III || SYS_V
#   ifdef SIGCHLD
#	undef SIGCHLD
#   endif
#   define SIGCHLD	    SIGCLD
#endif

#if (SYS_V7 && SYS_UNISOFT) || MACH_PCS
#   undef SIGTSTP
#endif

/* System Vr3 defines a signal mechanism somewhat like that of 4.1bsd.  It
 * defines SIG_HOLD, which may be given as an argument to sigset.  Under Vr3,
 * signal, sigset, and the user-defined handler functions themselves are given
 * type void rather than int.
 */

#if HAS_VR3_SIGNALS
#   define SIGTYPE	void
#else
#   define SIGTYPE	int
#endif

#if MACH_CRAY
#   undef SIGMASK
#endif

/* SIGMASK returns a bitmask representing the signal whose number is given,
 * suitable for use by system calls.
 */
# if MACH_APOLLO
#   define SIGMASK(s)		(1 << (s))
# else
#   define SIGMASK(s)		(1 << ((s) - 1))
#endif

#ifndef SIGCHLD
#   undef   SYNCSIGCHLD	    /* can't use it if system doesn't have it! */
#   undef   ASYNCSIGCHLD
#   define  SYNCSIGCHLD FALSE
#   define  ASYNCSIGCHLD FALSE
#endif

/* This is new code for UNOS.  AJ Broderick 7 Oct 1988
 * Apparently Unos 8.0 does not deliver SIGCHLD properly.
 */
#if MACH_CRDS
#   undef   SYNCSIGCHLD		/* Apparently UNOS screws this up */
#   undef   ASYNCSIGCHLD
#   define  SYNCSIGCHLD	    FALSE
#   define  ASYNCSIGCHLD    FALSE
#endif

#if !ASYNCSIGCHLD && (MPXcode || PTYcode)
#   define ASYNCSIGCHLD	TRUE	/* this produces "redefined" warning message */
#endif

#if ASYNCSIGCHLD && !SYNCSIGCHLD
#   define SYNCSIGCHLD TRUE	/* can't allow this; ExecBfp would wait but */
				/* SIGCLD would get delivered and child_sig */
				/* would do the wait instead, so ExecBfp  */
				/* would hang waiting. */
#endif

/*!MACH_HP9K5 &&(SYS_4_1 || ((SYNCSIGCHLD||ASYNCSIGCHLD)&&(SYS_III||SYS_V)))*/

#if HAS_SIGVEC
#   define sighold(s)		(void) sigblock(SIGMASK(s))
#   define sigrelse(s)		(void) sigsetmask(sigblock(0) & ~SIGMASK(s))
#   define sigset(s,d)		signal(s,d)
#   define SIGPAUSE(s)		sigpause(sigblock(0) & ~SIGMASK(s))
#   define SIGALLOWALL()	(void) sigsetmask(0)
#else
    /* under early SYS_V, these are all in sigbsd.c. */
    extern SIGTYPE 		(*sigset())();	
    extern SIGTYPE 		(*sigignore())();
    extern int 			sighold();
    extern int			sigrelse();
    extern int			sigpause();
#   define SIGPAUSE(s)		sigpause(s)
#   define SIGALLOWALL()	(void) sigset (SIGCHLD, SIG_DFL)
#endif


#ifndef SIGTSTP			/* for SYS_III and SYS_V */
#   define SIGTSTP    SIGUSR1
#endif
#ifndef SIGCONT
#   define SIGCONT    SIGUSR1
#endif

#if ASYNCSIGCHLD
#   define HOLDSIGCHLD()	    sighold(SIGCHLD)
#   define RELSESIGCHLD()	    sigrelse(SIGCHLD)
#else
#   define HOLDSIGCHLD()
#   define RELSESIGCHLD()
#endif


/* The following implements a way to save the state of the handler function
 * for the given signal so that it may be restored later.  The "state"
 * consists of the address of the function installed as the handler for that
 * signal.  On 4.[23], it also contains the signal mask and on-stack flag.
 * SaveSignalHandler records the current state of the given signal in the
 * given object of type sigsave.  RestoreSignalHandler restores the handler
 * state from the object, so it will be the same as it was when the save was
 * done.
 *
 * On 4.[23] systems we can use sigvec to inquire the signal handler without
 * changing it.  On other systems we have to kludge a bit and actually change
 * the signal handler for a short time; to be safe, we hold and release the
 * signal (NB:  this will release the signal if it was previously held for
 * some other reason!)
 */
#if HAS_SIGVEC	    /* sigvec is the best way! */
#   define SaveSignalHandler(sig, save) \
	(void) sigvec (sig, (struct sigvec *) NULL, &save)
#   define RestoreSignalHandler(sig, save) \
	(void) sigvec (sig, &save, (struct sigvec *) NULL);
    typedef struct sigvec sigsave;

#else
#   if HAS_VR3_SIGNALS
#	define SaveSignalHandler(sig, save) \
	    (void) sigset (sig, save = sigset (sig, SIG_HOLD));
#	define RestoreSignalHandler(sig, save) \
	    (void) sigset (sig, save);
	typedef SIGTYPE (* (sigsave))();
#   else
#	define SaveSignalHandler(sig, save) if (NLINT) {\
	    sighold (sig); \
	    (void) sigset (sig, save = sigset (sig, SIG_DFL)); \
	    sigrelse (sig); } else
#	define RestoreSignalHandler(sig, save) \
	    (void) sigset (sig, save);
    	typedef SIGTYPE (* (sigsave))();
#   endif
#endif

#endif	/*  SysSignalH */
