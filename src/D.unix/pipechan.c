/* pipechan.c	asynchronous process communication using pipes
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "Chan.h"

#if	PIPEcode && ASYNCPROCESSES		/* the entire file!!! */
#include "SysError.h"
#include "SysTypes.h"
#include "portfile.h"

#include "SysSignal.h"

#include "event.h"		/* for EventCode et al */
#include <sys/fcntl.h>		/* O_NDELAY, F_SETFL; SunOS 4.1 does not
				   get these from sgtty.h */


#if !(SYS_4_2 || SYS_4_1 || SYS_V)
#   define setpgrp(g, p)    getpid()	/* (void) syntax errors otherwise */
#endif

#if ASYNCSIGCHLD
#define HOLDSIGCHLD()	    sighold(SIGCHLD)
#define RELSESIGCHLD()	    sigrelse(SIGCHLD)
#else
#define HOLDSIGCHLD()
#define RELSESIGCHLD()
#endif

extern NoOperation ();

/*****************************************************************************\
*									      *
* 		       Pipe pairs as process channels			      *
*									      *
\*****************************************************************************/


/* The macros and functions below provide a way to allocate a pair of pipes
 * (two fd's) and refer to the pair via a single integer index, which the rest
 * of this module uses as the channel index.  References to "input pipe" and
 * "output pipe" are from the subprocess's point of view, ie, the "input pipe"
 * sends data from Emacs to the process.  Note:  The non-bsd PipeClosed
 * doesn't work because the kill(pid, 0) will return success (0) even for
 * zombie processes, which is not useful to us.
 */

#define MAXCHAN 7	/* max number of pipe pairs (channels) */
			/* This is the maximum number of asynchronous
			 * processes that can be running at once.  Each
			 * channel takes up 2 fd's.  Also stdin, stdout,
			 * stderr each use an fd.  We want to leave enough for
			 * file reads and writes, which use one fd and give it
			 * back immediately.  Max number of fd's is usually
			 * 20.
			 */

visible int             procout[MAXCHAN];
visible int             procin[MAXCHAN];
hidden  int             chanused[MAXCHAN];

#if HAS_FCNTL
#   define	    PipeWSetup(p)	(void) fcntl (p, F_SETFL, O_NDELAY)
#   define	    PipeRSetup(p)	(void) fcntl (p, F_SETFL, O_NDELAY)
#   if SYS_4_2		/* perhaps ifdef EWOULDBLOCK? */
#	define	    PipeEmpty(count)	(count < 0 && errno == EWOULDBLOCK)
#	define	    PipeClosed(p,count) (count == 0)
#   else
#	define	    PipeEmpty(count)	(count == 0)
#	define	    PipeClosed(p,count) (count == 0 && kill(p->ch_pid, 0) < 0)
#   endif
#else
#   define	    PipeWSetup(p)	/* nothing */
#   define	    PipeRSetup(p)	/* nothing */
#   define	    PipeEmpty(count)	(count == 0)
#   define	    PipeClosed(p,count)	(count == 0)
#endif


#define PipeInFd(index)	    procin[index]
#define PipeOutFd(index)    procout[index]

/* PipeOpen returns next unused channel index, or FAIL if none available
 */
hidden int
PipeOpen ()
{
    register int    i;

    for (i = 0; i != MAXCHAN; i++) {
	if (!chanused[i]) {
	    chanused[i] = TRUE;
	    return (i);
	}
    }
    return (FAIL);
}

hidden int
PipeClose (index)
{
    (void) close (PipeInFd (index));
    (void) close (PipeOutFd (index));
    chanused[index] = FALSE;
}

/* PipeRead reads up to size characters from the output side of the pipe-pair
 * into the given buffer.  On 4.2 and System V, we can use a simple read,
 * since we can tell from its return value whether there was any input or not.
 * On 4.1, we use an fstat to see if there are any characters in the pipe, and
 * issue the read only if there are.
 */
#if SYS_4_2 || SYS_V
#   define  PipeRead(chan, buf, size)	read (PipeOutFd(chan), buf, size)

#else
/* On 4.1 and V7, check for pending input before trying to read
 */
hidden int
PipeRead (chan, buf, size)
int chan, size;
char *buf;
{
    struct stat	statb;	    /* <sys/stat.h> is included by portfile.h */

    (void) fstat (PipeOutFd (chan), &statb);
    if (statb.st_size != 0)
	return (read (PipeOutFd (chan), buf, size));
    return (0);
}
#endif

/*******************************************************************\
*								    *
*		    Starting channels on arbitrary pipes	    *
*								    *
\*******************************************************************/

hidden int
PipeOpenActive (streampairp, name)
register StreamPair *streampairp;
char *name;
{
    int fd = open (name, O_RDWR);

    streampairp->sp_inStream	= fd;
    streampairp->sp_outStream	= fd;
    streampairp->sp_ChanIndex	= fd;
}

hidden int
PipeOpenPassive (streampairp, name)
register StreamPair *streampairp;
char *name;
{
    int fd = open (name, O_RDWR);

    streampairp->sp_inStream	= fd;
    streampairp->sp_outStream	= fd;
    streampairp->sp_ChanIndex	= fd;
}


/***********************************************************************\
* 								        *
* 			  Process creation			        *
* 								        *
\***********************************************************************/

/* PipeStartSysProc starts up a subprocess with its standard input and output
 * connected to a pair of pipes.  Also set its process group so we can kill
 * it, and set up its process block.
 */
visible int
PipeStartSysProc (sysprocp, activesp, command)
register SysProc *sysprocp;
register StreamPair *activesp;
register char  *command;
{
    register int    chanindex;
    register int    pid;
    int             inpipe[2], outpipe[2];	/* named from subprocess's
						   point of view */
    sigsave	    ParentSIGINT, ParentSIGQUIT;

    if ((chanindex = PipeOpen ()) == FAIL) {
	error (Err_cantconnsub);
	return (FAIL);
    }
    if (pipe (outpipe) < 0) {
	errorstr ("failed to open output pipe");
	return (FAIL);
    }
    if (pipe (inpipe) < 0) {
	errorstr ("failed to open input pipe");
	return (FAIL);
    }

    /* More stuff that must be done in the parent.  Record values for signals
     * that will be changed in the child, so that we can explicitly restore
     * them in the parent.  This is necessary to compensate for an
     * interaction between vfork and signal implementations that record state
     * in process (as opposed to kernel) address space.  (Suns do it this
     * way, for example.)
     */
    SaveSignalHandler (SIGINT, ParentSIGINT);
    SaveSignalHandler (SIGQUIT, ParentSIGQUIT);

    if ((pid = vfork ()) < 0) {
	error (Err_forkfailed);
	PipeClose (chanindex);
	return (FAIL);
    }
    if (pid == 0) {
	extern char    *NonIntShellName (), *NonIntShellOpts ();
	register char  *sh = NonIntShellName ();

	RELSESIGCHLD ();
	/* On 4.2 and on SYS_V (when using jobs.c) sigsys is equivalent to
	 * sigset.  We could probably use the sigsys lines on all systems.
	 */
#if SYS_4_1
	(void) sigsys (SIGINT, SIG_DFL);
	(void) sigsys (SIGQUIT, SIG_DFL);
	(void) sigsys (SIGPIPE, SIG_DFL);
#else
	(void) sigset (SIGINT, SIG_DFL);
	(void) sigset (SIGQUIT, SIG_DFL);
	(void) sigset (SIGPIPE, SIG_DFL);
#endif
	(void) setpgrp (0, getpid ());

	(void) close (0);
	(void) close (1);
	(void) close (2);
	dup (inpipe[0]);
	dup (outpipe[1]);
	dup (outpipe[1]);
	(void) close (inpipe[0]);
	(void) close (inpipe[1]);
	(void) close (outpipe[0]);
	(void) close (outpipe[1]);
	execlp (sh, sh, NonIntShellOpts (), command, (char *) NULL);
	(void) write (1, "Couldn't exec shell\"", 21);
	(void) write (1, sh, strlen (sh));
	(void) write (1, "\"\n", 2);
	_exit (1);
	/* NOTREACHED */
    }
    /* Force potentially altered signal handlers back to their old states. */
    RestoreSignalHandler (SIGINT, ParentSIGINT);
    RestoreSignalHandler (SIGQUIT, ParentSIGQUIT);

    (void) close (outpipe[1]);
    (void) close (inpipe[0]);
    procout[chanindex] = outpipe[0];
    procin[chanindex] = inpipe[1];
    PipeWSetup (procin[chanindex]);
    PipeRSetup (procout[chanindex]);

    activesp->sp_inStream	= procout[chanindex];
    activesp->sp_outStream	= procin[chanindex];
    activesp->sp_ChanIndex	= chanindex;
    
    sysprocp->sp_pid	= pid;
    sysprocp->sp_gid	= pid;

    return (SUCCEED);
}

/***************************************************************************\
* 									    *
* 			      Process Channel I/O			    *
* 									    *
\***************************************************************************/


/* CloseOnZeroRead returns TRUE if the given process should be closed when a
 * read on its pipe returns zero.  This is used only by ChanMarkClose.
 */				   
#if ASYNCSIGCHLD
#   define CloseOnZeroRead(ch)	!IsChanActive (ch)
#else
#   if !SYS_4_2
	/* on non-bsd, this is the only way to tell if it is really dead,
	 * aside from trying to write to the output pipe and seeing if we get
	 * an error.
	 */
#	define CloseOnZeroRead(ch)	(kill ((ch)->ch_pid, 0) != 0)
#   else
#	define CloseOnZeroRead(ch)	TRUE
#   endif
#endif

/* PipeChanClose closes the given channel.  It is invoked by ChanDispatchEvent
 * when PipeChanWrite or PipeChanRead returns EC_ChanClose, indicating that
 * the channel has nothing more to say or will no longer listen, and needs to
 * be taken down.
 */
hidden
PipeChanClose (ch)
Channel *ch;
{
    PipeClose (ch->ch_ChanIndex);
}

/* PipeChanRead reads input from the channel and sends it to the channel's
 * associated Emacs buffer.  This will usually invoke a process-output-filter
 * function installed in the buffer, or if the buffer has none, append the
 * process output to the end of the buffer.
 * 
 * PipeChanRead is invoked by CheckProcEvent when the event mask indicates
 * that this channel has input data available.
 *
 *  Returns:	EC_ChanClose	if the channel was closed
 *		EC_ChanInDone	if it was open and the data was read
 *				successfully
 */
hidden EventCode
PipeChanRead (ch)
register Channel *ch;
{
    register int cc;

    cc = PipeRead (ch->ch_ChanIndex, ch->ch_inputBuffer, CHANINBUFSIZE);

    if (!PipeEmpty (cc)) {	/* pipe is not empty */
	ch->ch_inputPointer	= ch->ch_inputBuffer;
	ch->ch_inputCount	= cc;
    }
    /* A zero-length read indicates that the pipe is empty (System V) or that
     * the process on the other side has exited (bsd).
     */
    if (cc == 0 && CloseOnZeroRead (ch))
	return (EC_ChanClose);

    return (EC_ChanInDone);
}

/* PipeChanWrite sends any output pending on the given channel.  This is
 * invoked by CheckProcEvent when the event indicates that this channel is
 * ready to accept more output.
 *
 *  Returns:	EC_ChanClose	  if the channel is closed
 *		EC_ChanOutDone	  if all output has been sent
 *		EC_ChanOutPending if some output sent, but more output remains
 */
hidden EventCode
PipeChanWrite (chan)
register Channel *chan;
{
    register int	fd	= PipeInFd (chan->ch_ChanIndex);

    if (!IsSysProcChan (chan)) {
	if (write (fd, "", 0) < 0)
	    return (EC_ChanClose);	    /* channel is closed */
    }

    if (chan->ch_outputCount) {
	register int    cc;

	cc = write (fd, chan->ch_outputPtr, chan->ch_outputCount);
	if (cc > 0) {
	    chan->ch_outputPtr += cc;
	    chan->ch_outputCount -= cc;
	}
	if (chan->ch_outputCount != 0)
	    return (EC_ChanOutPending);
    }
    return (EC_ChanOutDone);		/* no more output to be done */
}


/*******************************************************************\
*								    *
*			Sending signals on channels		    *
*								    *
\*******************************************************************/


/* PipeEOT sends an EOT "signal" to the given process, which causes the engine
 * on the other side to see end-of-stream.  Returns the event code that should
 * be raised on the channel, or EC_Deferred if no event should be raised.  If
 * EC_Deferred is returned, an event may be raised later when a change in the
 * channel's state is reported that resulted from the EOT.  If the remote node
 * is a system process, the EOT will most likely cause it to exit; when it
 * does, the local node will receive a SIGCHLD, which will queue an
 * EC_ChanClosed event.
 */
hidden EventCode
PipeEOT (ch)
register Channel *ch;
{
    /*(void) write (fd, "", 0);*/
    (void) close (PipeInFd (ch->ch_ChanIndex));
    return (EC_ChanClose);
}

/* PipeSignal sends an signal on the specified channel.  Goes to leader (main
 * process on the other side) iff "leader".  Returns the event code that
 * should be raised on the channel, or EC_Deferred if no event should be
 * raised.  If EC_Deferred is returned, an event may be raised later when a
 * change in the channel's state is reported that resulted from the signal.
 * This happens when a SIGCHLD is delivered to Emacs after it has sent a
 * SIGTERM, for instance.
 */
hidden EventCode
PipeSignal (ch, sig, leader)
register Channel *ch;
register int	sig;
register int    leader;
{
    if (!IsSysProcChan (ch))
	return (sig != SIGCONT ? PipeEOT () : EC_ChanResume);

    /* We can only get here if the channel is a system process channel.  Send
     * a system-level signal to our associated system process.  If
     * SysSigSysProc returns EC_Deferred, we don't queue a channel event here;
     * instead, we let the child_sig handler do it for us when the process
     * actually changes state.  child_sig will invoke ChanMarkSignal, which
     * will queue the proper event.
     */
    SysChanCheckProc (ch);
    return (SysSigSysProc (ch, sig, leader));
}

/* PipeKill sends an unconditional kill signal on the given channel, which
 * causes the engine on the other side to exit abortively with no chance of
 * recovery.  Returns the event code that should be raised on the channel, or
 * EC_Deferred if no event should be raised.  If EC_Deferred is returned, an
 * event may be raised later when a change in the channel's state is reported
 * that resulted from the signal.  This happens when a SIGCHLD is delivered to
 * Emacs after it has sent a SIGTERM, for instance.
 */
hidden EventCode
PipeKill (ch)
register Channel *ch;
{
/*    PipeClose (ch->ch_ChanIndex);*/
    return (IsSysProcChan (ch) ? SysKillSysProc (ch) : PipeEOT (ch));
}

/* PipeCheckProc is called before calling SysSigSysProc, SysKillSysProc, or
 * SysDescSysProc on the sysproc associated with this channel.
 */
hidden
PipeCheckProc (ch)
register Channel *ch;
{

}

/* PipeDescribe returns a string describing this channel.
 */
char *
PipeDescribe (ch, buf, leader)
register Channel *ch;
char *buf;
boolean leader;
{
    if (IsSysProcChan (ch)) {
	SysChanCheckProc (ch);	    /* set pgrp (tty and pty) */
	SysDescSysProc (ch, buf, leader);
    } else {
	Strcpy (buf, ch->ch_action);
    }
    return (buf);
}


hidden
PipeSetInputMode (ch, mode)
int mode;
{
    switch (mode) {
	case CM_CHAR:		/* character-at-a-time mode */
	
	break;
	case CM_LINE:		/* line-at-a-time mode */
	
	break;
    }
}


/***************************************************************************\
* 									    *
* 		 Initialization, pause, resumption and shutdown		    *
* 									    *
\***************************************************************************/


/* PipeResumeChan (Re)initialize the channel at startup time or after a pause.
 */
hidden
PipeResumeChan (ch)
Channel *ch;
{
#ifdef lint
    ch = ch;
#endif
    (void) signal (SIGPIPE, SIG_IGN);
}

InitPipeChan ()
{
    
}

PipeChanClass (ch)
register Channel *ch;
{
    SetChanClass (ch, ch_Suspend,	NoOperation);
    SetChanClass (ch, ch_Resume,	PipeResumeChan);
    SetChanClass (ch, ch_EOT,		PipeEOT);
    SetChanClass (ch, ch_Signal,	PipeSignal);
    SetChanClass (ch, ch_Kill,		PipeKill);

    SetChanClass (ch, ch_OpenActive,	PipeOpenActive);
    SetChanClass (ch, ch_OpenPassive,	PipeOpenPassive);
    SetChanClass (ch, ch_Close,		PipeChanClose);
    SetChanClass (ch, ch_Read,		PipeChanRead);
    SetChanClass (ch, ch_Write,		PipeChanWrite);

    SetChanClass (ch, ch_CheckProc,	PipeCheckProc);
    SetChanClass (ch, ch_Describe,	PipeDescribe);
    SetChanClass (ch, ch_GetEvent,	NoOperation);
    SetChanClass (ch, ch_CommandEventPending, NoOperation);
    SetChanClass (ch, ch_BufEventPending, NoOperation);
    SetChanClass (ch, ch_SetInputMode,	PipeSetInputMode);
}

#else   /* PIPEcode && ASYNCPROCESSES */

#   ifndef lint
int		KchanDummy;	/* to keep symbol table from being empty */
#   endif

#endif	/* PIPEcode && ASYNCPROCESSES */
