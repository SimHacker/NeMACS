/* D.unix/sigchild.c	the SIGCHLD (or SIGCLD) signal handler
 *
 *		Copyright(c) 1985,1986	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module contains the handler function for SIGCHLD signals (or
 * SIGCLD, on ATT systems), which are delivered to a process when one of
 * its children exits, stops, or receives a fatal signal.  This handler
 * makes the appropriate changes in the process block structure (see
 * {pty,pipe}chan.c and proc.c), which is a system-independent abstraction
 * through which Emacs keeps track of its child processes.  The SIGCHLD
 * handler may be used to detect changes in asynchronous child processes
 * (ASYNCSIGCHLD) or in synchronous child processes (SYNCSIGCHLD).  See
 * SysSignal.h.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "Chan.h"	    /* Channel, etc. */

#include "SysSignal.h"
#include "SysError.h"
#include "waitdefs.h"


#if SYS_4_2 || SYS_4_3
#   include <sys/time.h>
#   include <sys/resource.h>
#   define RUSAGE	struct rusage
#else
#   define RUSAGE	char
#endif

#if HAS_WAIT3
#   define Wait(wp)	wait3 (&w, WUNTRACED | WNOHANG, (RUSAGE *) NULL);
#else
#   define Wait(wp)	wait (wp)
#endif


/* #if ASYNCPROCESSES && !HAS_WAIT3 && !SIGCHLD_QUEUED
 *
 * This system has neither a non-blocking wait3 nor a queued SIGCHLD
 * mechanism, so it may fail to notice when some of its children die, so
 * they'll be left unwaited for.  (Such zombie processes appear as "<defunct>"
 * in ps listings on most Unix systems.)
 *
 * #endif
 */


extern int	    subproc_id;		/* pid of synchronous process started
					 * by syncproc.c
					 */

/* child_sig is installed as the SIGCHLD (or SIGCLD) handler on Unix.  It
 * handles the Unix-specific aspects of process care, and invokes
 * ChanMarkSignal with appropriate information to handle the Emacs-level
 * aspects of process care.
 *
 * subproc_id is the pid of a synchronous subprocess started by
 * subproc.c$ExecBfp.  If we get a SIGCHLD signal for that process, we zero
 * subproc_id here so ExecBfp will know it has finished.
 *
 * SIGCHLD must be used if ASYNCPROCESSES is TRUE.  If SIGCHLD_QUEUED is TRUE
 * (i.e., under USG unix), SIGCLD (#defined to be SIGCHLD in SysSignal.h) is
 * delivered over and over for each dead process, so we only have to worry
 * about waiting for one at a time here.  Under others where HAS_WAIT3 is
 * TRUE, we have to loop until wait3 says there are no more dead children.  If
 * neither that SIGCLD behavior nor wait3 are available on this system, then
 * this system loses, and we may end up missing dead children or hanging in
 * wait.
 *
 * If the SIGCHLD handler is not effectively re-installed after the signal is
 * caught, do so here.  If SIGCHLD_QUEUED is TRUE, then if we did this while
 * the SIGCHLD was still in the queue, the handler might get called again
 * instantly, while it is still executing.  Therefore, we do it after the
 * wait, which removes the signal from the queue.
 */
#if ASYNCPROCESSES || SYNCSIGCHLD
visible
child_sig ()
{
    register int    pid;
    WAIT            w;

    do {    
	pid = Wait (&w);		    /* wait3 on 4.[23] */

#	if !SIGCHLD_RESET
	    (void) sigset (SIGCHLD, child_sig);	/* do this after the wait! */
#	endif

	/* pid is  -1 if there are no unwaited-for children, or wait was
	 *	      interrupted.
	 *	    0 if there are no stopped or exited children.
	 */
	if (pid <= 0) {
	    if (errno == EINTR) {	    /* the wait was interrupted */
		errno = 0;
		continue;
	    }
	    /* if (pid == -1), there are no unwaited-for children */
	    return;
	}

#	if	SYNCSIGCHLD
	if (pid == subproc_id) {	/* It may not be our progeny */
	    subproc_id = 0;		/* Take care of our sync procs first */	    continue;
	}
#	endif

#	if ASYNCPROCESSES
	{
	    EventCode	event;
	    int		reason;
	    int		flag = 0;

	    if (WIFSTOPPED (w)) {
		event	= EC_ChanSuspend;
		reason	= WSTOPSIG (w);
	    } else if (WIFEXITED (w)) {
		event	= EC_ChanClose;
		reason	= WRETCODE (w);
	    } else if (WIFSIGNALED (w)) {
		event	= EC_ChanSignaled;
		reason	= WTERMSIG (w);
		if (WCOREDUMP (w))
		    flag |= COREDUMPED;
	    } else {		    /* this shouldn't happen, but... */
		event	= EC_ChanClose;
		reason	= -1;
	    }

	    if (ChanMarkSignal (pid, event, flag, reason) < 0)
		continue;		    /* the process wasn't our child */
	}
#	endif

    } while (!SIGCHLD_QUEUED);	/* only once if SIGCHLD_QUEUED */

}				/* child_sig */

#else
int             SigChildDummy;	/* to keep symbol table from being empty */

#endif /* ASYNCPROCESSES || SYNCSIGCHLD */
