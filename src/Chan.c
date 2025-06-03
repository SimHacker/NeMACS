/* Chan.c	system-independent communication channel handling functions
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 * This file contains the general channel handling routines that are the same
 * for all systems.  It calls on low-level communication primitives that
 * reside in system-specific modules.  Under Unix, these live in the directory
 * D.unix and are named ptychan.c, or pipechan.c, mpxchan.c, for communication
 * using PTYs, PIPEs, or MPX files, respectively.  Those files implement
 * various mechanisms for managing the pair of streams and for sending signals
 * ("out-of-band" messages).  Channels that have a system process on the other
 * end (as created by start-process) may be handled specially:  the
 * mechanism-specific modules may elect to use the system signal mechanism to
 * send out-of-band messages to the system process, rather than encoding the
 * messages in the data stream.  This allows the messages to be delivered to
 * and handled by "naive" programs that do not have the channel client library
 * linked into them, and hence cannot be expected to understand encoded
 * channel signal messages.
 */

/* pipechan, mpxchan and ptychan contain these routines used by schan (and
 * others):
 *
 *  SysChanEOT		send an EOT to a channel
 *  InitChan		initialize channel I/O channel
 *
 * SysProc.c defines the following:
 *
 *  SysStartSysProc	starts a subprocess
 *  SysKillSysProc	terminate subprocesses without predjudice
 *  SysSigSysProc	send a signal to a subprocess (or process group)
 *  SysDescSysProc	return process-id of a subprocess (or process group)
 *
 */


#include "config.h"
#include "defs.h"
#include "messages.h"

/* These formats are used to construct channel names.
 */
#   define STREAMBUFNAMEFMT	    "_STRM%d_"
#   define TRMBUFNAMEFMT	    "_TERM%d_"
#   define EIPCBUFNAMEFMT	    "_EIPC%d_"
#   define LSNRBUFNAMEFMT	    "_LSNR%d_"

/*#define DEBUGSTDERR		/* uncomment to enable debug logging */
#include "debuglog.h"

#include "emalloc.h"

#include "sigport.h"
#include "SysError.h"

#include "window.h"

#include "mlgen.h"		/* for SuspendGeneration */

#include "buffer.h"
#include "exob.h"
#include "keyboard.h"		/* ArgState */

#include "event.h"		/* MasterEvents, EventCode */
#include "Trm.h"		/*  */
#include "Chan.h"
#include "emacsdump.h"		/* for DUMPABLE */


#if  ASYNCPROCESSES		/* the whole file! */



#if EIPC
int             sflag;			/* the -s command line switch (enables
					 * the EIPC facility)
					 */
#endif

struct exob *EIPCFilter;		/* What to do with foreign channel
					 * output.
					 */
struct exob *EIPCSentinel;		/* What to do when foreign channel
					 * starts or exits
					 */


Channel *channelList;			/* all existing channels */
Channel *curChannel;			/* the one that we're currently
					 * dealing with
					 */

SysIntVar ProcessBufferSize;		/* maximum size to which a channel
					 * buffer will be allowed to grow
					 */
extern SysIntVar       PopUpEIPC;	/* If TRUE EIPC opens pop up windows */

visible boolean	    ChanEventOccurred;	/* Flag when a channel changes state */


/***************************************************************************\
* 									    *
* 			    Process list primitives			    *
* 									    *
\***************************************************************************/

/* ChanFromName accepts the name of a hypothetical channel buffer and returns
 * a pointer to the Channel of the channel associated with that buffer.
 * The buffer need not actually exist.
 *
 *  Returns:	Channel of given channel buffer
 *		NULLCHAN    if given null name or non-existent channel name
 */
visible Channel *
ChanFromName (buf_name)
register char  *buf_name;
{
    register Channel *ch;
    register char  *s;

    if (buf_name == NULLCHARP)
	return (NULLCHAN);
    for (ch = channelList; ch != NULLCHAN; ch = ch->ch_next) {
	if (!IsChanActive (ch))
	    continue;
	s = ChanName (ch);
	if (*s == *buf_name && strcmp (s, buf_name) == SAME)
	    break;
    }
    return (ch);
}


/* ChanUniqueName deposits into bufname the name of the buffer to be
 * associated with a channel, constructed using the sprintf format string and
 * the given integer.  (Note that the args are given in the same order as to
 * sprintf.)  Each type of channel has its own format string.  An integer
 * suffix is appended to the name if necessary to avoid collisions with other
 * channels.  (This rarely, if ever, happens.)
 */
hidden
ChanUniqueName (bufname, fmt, id)
char *bufname;
char *fmt;
int id;
{
    char		basename[60];
    register int	i;

    Sprintf (basename, fmt, id);
    for (i = 2, Strcpy (bufname, basename); ChanFromName (bufname); i++)
	Sprintf (bufname, "%.50s<%d>", basename, i);
}

/* PromptExistingChan reads the name of an existing channel (buffer) from the
 * minibuffer and returns its associated Channel structure.  Returns NULL
 * if aborted or non-existent name typed.
 */
visible Channel *
PromptExistingChan (prompt)
char           *prompt;
{
    char *bfn = getbufname (prompt, NULLCHARP, FALSE);

    if (bfn == NULLCHARP)
	return (NULLCHAN);
    return (ChanFromName (bfn));
}



/* ChanNextActive returns the first active channel in the channel list
 */
visible Channel *
ChanNextActive ()
{
    register Channel *ch = channelList;

    while (ch && !IsChanActive (ch))
	ch = ch->ch_next;
    return (ch);
}


/* ChanCount  returns the number of active channels of the given types.
 * The type argument is a bitmask that is the logical OR of the values
 * CH_EIPC, CH_SYSPROC, CH_TRM, CH_LISTENER, etc. defined in Chan.h.
 */
visible
ChanCount (types)
ChanType types;
{
    register Channel *ch;
    register int    count = 0;

    for (ch = channelList; ch != NULLCHAN; ch = ch->ch_next)
	if (IsChanActive (ch) && (ch->ch_type & types))
	    count++;
    return (count);
}


/***************************************************************************\
*									    *
* 		       Inquiring about channel status			    *
*									    *
\***************************************************************************/


hidden
ChanEventDescription (ch, lp)
Channel *ch;
register char *lp;
{
    extern char    *SIG_names[];		/* defined in signal.c */

    switch (ch->ch_state) {

    case SIGNALED:
	Sprintf (lp, "%.20s%s", SIG_names[ch->ch_reason],
		 ch->ch_flag & COREDUMPED ? " (core dumped)" : "");
	break;
    case EXITED:
	Sprintf (lp,
		 ch->ch_reason ? "Exited, code %d" : "Exited normally",
		 ch->ch_reason);
	break;
    case RUNNING:
	Strcpy (lp, "Running");
	break;
    case STOPPED:
	Strcpy (lp, "Stopped");
	break;
    default:
	Sprintf (lp, "Illegal state 0x%x", ch->ch_state);
	break;
    }
}


/***************************************************************************\
*									    *
* 			      Listing channels				    *
*									    *
\***************************************************************************/

hidden listChanTypes;

#define CHANLISTHEADER "\
Buffer\t\t Status\t\t Type  Description\n\
------\t\t ------\t\t ----  -----------\n"

/* typename = ChanTypeNames[log2 (ch->ch_type)];
 * NOTE: This depends on the order of CH_XXX defines in Chan.h!
 */
hidden char *ChanTypeNames[] = { 
    "EIPC", "PROC", "STRM", "TERM", "LSNR"
};

/* DoLstChannels builds a report, in the current buffer, listing the recently
 * active channels.  After listing stopped or exited channels, flush them
 * from the channel list.
 */
visible int
DoLstChannels ()
{
    register Channel *ch, *nextch;
    char	line[MAXDSPLINELEN];
    char	desc[MAXDSPLINELEN];

#   define BufPrintf1(fmt, a)	if (NLINT) { \
				    Sprintf (line, fmt, a); \
				    InsStr (line); } else

    InsStr (CHANLISTHEADER);

    HOLDSIGCHLD ();

    for (ch = channelList; ch != NULLCHAN; ch = nextch) {
	nextch = ch->ch_next;

	if (!(ch->ch_type & listChanTypes))	/* if it's not interesting */
	    continue;

	BufPrintf1 ("%-16.60s", ChanName (ch));

	ChanEventDescription (ch, desc);
	BufPrintf1 (" %-15.50s", desc);

	{
	    register int i = 0, t = ch->ch_type;

	    while (i < (sizeof (ChanTypeNames) / sizeof (*ChanTypeNames))) {
		if (t & 1)
		    break;
		t >>= 1;
		i++;
	    }
	    BufPrintf1 (" %-5.50s", ChanTypeNames[i]);
	}

	SysChanDescribe (ch, desc, TRUE);
	BufPrintf1 (" %-17.50s\n", desc);

	if (!IsChanActive (ch))
	    ChanDestroy (ch);
    }

    RELSESIGCHLD ();
    return (0);
}

visible
ListChannels (types)
ChanType types;
{
    listChanTypes = types;
    return ( UseTypeoutWindow ("*help*", DoLstChannels) );
}


/***************************************************************************\
* 									    *
*			Starting and stopping channels			    *
* 									    *
\***************************************************************************/

/* DflChanDestroy is installed as the default SysChanDestroy method, for
 * destroying a channel object -- i.e., reclaiming the storage it occupies.
 * For most channels, this is done after list-processes.
 * The object must have already been closed, or bad things will happen.
 */
hidden
DflChanDestroy (ch)
Channel *ch;
{
    DoFree ((char *) ch, "DflChanDestroy");
}

/* DflChanClose is the default SysChanClose method for closing the given
 * channel's low-level mechanism.  It is invoked by ChanDispatchEvent when
 * SysChanWrite or SysChanRead returns EC_ChanClose, indicating that the
 * channel has nothing more to say or will listen no further, and needs to be
 * taken down.  This works for any channel that has a pair of SysStream's (on
 * Unix, file descriptors).
 */
hidden
DflChanClose (ch)
register Channel *ch;
{
    (void) close (ch->ch_inStream);
    if (ch->ch_inStream != ch->ch_outStream)
	(void) close (ch->ch_outStream);
    ch->ch_inStream = ch->ch_outStream = FAIL;
}

/* DflChanEOT is the default SysChanEOT method.  It returns EC_ChanClose to
 * cause ChanEOT to shut down the channel, suspending it first if necessary,
 * and calling SysChanClose.
 */
hidden
DflChanEOT (ch)
Channel *ch;
{
#ifdef lint
    ch = ch;
#endif
    return (EC_ChanClose);
}

/* DflChanSignal is the default SysChanSignal method.  It returns EC_Signaled
 * to cause ChanSendSignal to shut down the channel, suspending it first if
 * necessary, and calling SysChanClose.
 */
hidden
DflChanSignal (ch)
Channel *ch;
{
#ifdef lint
    ch = ch;
#endif
    return (EC_ChanSignaled);
}

/* SetupChan fills in the given Channel with things that are common to all
 * newly created channels.  It creates the channel's associated buffer, if
 * necessary.  The newly-created channel will not have an input source or
 * output sink associated with it yet; that must be done by SysStartSysProc or
 * ChanStartEIPC.  The channel may then be activated by ChanStart.
 */
hidden Channel *
SetupChan (ch, buf, action, popup, revertbuf)
register Channel *ch;
char	   *buf;		    /* name given to associated buffer */
char	   *action;		    /* action (purpose) of this channel */
boolean	    popup;		    /* pop up window on buffer if TRUE */
boolean	    revertbuf;		    /* revert to previous buffer if TRUE, but
				     * leaves the channel window visible if
				     * popup.
				     */
{
    register struct buffer *oldb = bf_cur;

    if (SetBfn (buf))			/* if newly created buffer */
	MD_NEEDSCKP = FALSE;
    modified_buffer_cache = FALSE;

    ch->ch_state		= STOPPED;
    ch->ch_action		= action;
    ch->ch_buffer		= bf_cur;
    ch->ch_filter		= NULLEXOB;
    ch->ch_sentinel		= NULLEXOB;

    ch->ch_outputCount		= 0;
    ch->ch_outputPtr		= NULL;
    ch->ch_inputPointer		= ch->ch_inputBuffer;
    ch->ch_inputCount		= 0;

    /* Default channel class methods
     */
    SetChanClass (ch, ch_Destroy,	DflChanDestroy);
    SetChanClass (ch, ch_Close,		DflChanClose);
    SetChanClass (ch, ch_EOT,		DflChanEOT);
    SetChanClass (ch, ch_Kill,		DflChanEOT);
    SetChanClass (ch, ch_Signal,	DflChanSignal);
    SetChanClass (ch, ch_Start,		NoOperation);

    if (popup)
	WindowOn (bf_cur, TRUE);
    if (revertbuf) {
	SetBfp (oldb);
	if (popup)
	    WindowOn (bf_cur, FALSE);
    }
}

/* NewChan creates a new Channel and fills it in with things that are common
 * to all newly created channels.  It creates the channel's associated buffer,
 * if necessary.  Returns a pointer to the newly created Channel, or NULL if
 * the Channel could not be created.  The newly-created channel will not have
 * an input source or output sink associated with it yet; that must be done by
 * SysStartSysProc or ChanStartEIPC.  The channel may then be activated by
 * ChanStart.
 */
hidden Channel *
NewChan (buf, action, popup, revertbuf)
char	   *buf;		    /* name given to associated buffer */
char	   *action;		    /* action (purpose) of this channel */
boolean	    popup;		    /* pop up window on buffer if TRUE */
boolean	    revertbuf;		    /* revert to previous buffer if TRUE, but
				     * leaves the channel window visible if
				     * popup.
				     */
{
    register Channel *ch;

    DoMalloc (ch, (Channel *), sizeof (Channel), return (NULL), "NewChan");
    SetupChan  (ch, buf, action, popup, revertbuf);
    return (ch);
}

/* ChanDestroy removes the given inactive channel from the channel list and
 * releases the storage associated with the channel.
 * Raises an error if the channel is active.
 */
ChanDestroy (target)
register Channel *target;
{
    register Channel *ch, *lch;

    if (IsChanActive (target)) {
	error (Err_mchan5);
	return;
    }
    lch = NULLCHAN;
    for (ch = channelList; ch; ch = ch->ch_next) {
	if (ch == target) {
	    if (lch == NULLCHAN)
		channelList = target->ch_next;
	    else
		lch->ch_next = target->ch_next;
	    SysChanDestroy (ch);	/* invoke channel class method */
	    return;
	}
	lch = ch;
    }
    error (Err_cantfindproc);
    return;
}

/* ChanInstall adds the given channel to the list of active channels.  The
 * channel must have been set up by SetupChan and XxxChanClass.
 */
hidden
ChanInstall (ch)
Channel *ch;
{
    curChanClass = &ch->ch_class;   /* CROCK for future open-channel's */

    HOLDSIGCHLD ();
	ch->ch_next    = channelList;
	channelList	    = ch;
    RELSESIGCHLD ();
}

/***************************************************************************\
*									    *
*			Tying streams to channels			    *
*									    *
\***************************************************************************/

/* This section ties a channel created by NewChan to a pair of streams.
 */

/* At some point, the class of sysproc, stream, and EIPC channels will be
 * selectable at run time...
 */
#if PTYcode
#   define SysChanClass PtyChanClass
#endif
#if PIPEcode
#   define SysChanClass PipeChanClass
#endif

/* SetupTrmChan sets up the channel part of an existing Trm.  The channel will
 * later be started by TrmStart, after the stream id's have been set by
 * TrmResume.  (A Trm is a subclass of Channel and thus contains a Channel as
 * its first member so that the Trm may be referenced as a Channel.)  It
 * assumes that the Channel's StreamPair and the Trm-specific parts of the Trm
 * have already been initialized.  The channel name will be made unique if
 * necessary by adding an integer suffix.  The buffer will be created if
 * necessary.  The filter and sentinel functions are initially set to
 * "nothing", but may be set via set-process-filter and set-process-sentinel.
 * This is called by TrmStart when a terminal is set up for business.
 */
SetupTrmChan (ch)
register Channel *ch;
{
    char		bufname[60];

    ChanUniqueName (bufname, TRMBUFNAMEFMT, ((Trm *) ch)->t_trmIndex);
    SetupChan (ch, savestr (bufname),
	       savestr (((Trm *) ch)->t_termDeviceName), FALSE, TRUE);
    ch->ch_type	    = CH_TRM;

    TrmChanClass (ch);
    ChanInstall (ch);

    /* NOTE this does not do ChanStart, which is instead done in TrmStart. */
}

/* ChanStartSysProc creates a new channel and starts up a new system process
 * on it by calling SysStartSysProc to start the system-level process running
 * on that channel.
 */
visible
ChanStartSysProc (buf, com, filter)
register char  *buf, *com;
struct exob *filter;
{
    register Channel *ch;
    StreamPair	streampair;

    if (com == NULLCHARP)
	return;
    if (buf == NULLCHARP)
	buf = "Command execution";

    /* setup */
    ch = NewChan (buf, com, interactive, FALSE);
    if (ch == NULLCHAN)
	return;
    ch->ch_streamPair	= streampair;
    ch->ch_type		= CH_SYSPROC;
    ch->ch_filter	= filter;

    SysChanClass (ch);		    /* set up class methods */
    ChanInstall (ch);		    /* install in chan list */

    SysStartSysProc (&ch->ch_sysproc, &ch->ch_streamPair, com);

    /* Technically, we needn't do ChanResume here because Start would do it
     * for us upon noticing that Resume hasn't already been done.  But it
     * doesn't hurt...
     */
    ChanResume (ch);		    /* invoke startup handler */
    ChanStart (ch);		    /* start listening for its events */
}


/* ChanStartStreams sets up an uncommitted channel buffer.  It creates the
 * channel, assigning the given name to it, and connects the given StreamPair
 * to the channel.  The name will be made unique if necessary by adding an
 * integer suffix.  The buffer will be created if necessary.  The filter and
 * sentinel functions are initially set to "nothing", but may be set via
 * set-process-filter and set-process-sentinel.
 */
visible Channel *
ChanStartStreams (portname, streampairp)
char *portname;
StreamPair *streampairp;
{
    register Channel   *ch;
    char		bufname[60];
    static		numSTRM;    /* session-unique id, used in name */

    ChanUniqueName (bufname, STREAMBUFNAMEFMT, numSTRM++);

    ch = NewChan (savestr (bufname), savestr (portname), FALSE, TRUE);
    if (ch == NULLCHAN)
	return (ch);

    ch->ch_type		= CH_EIPC;
    SysChanClass (ch);		    /* set up class methods */
    ChanInstall (ch);		    /* install in chan list */

    ch->ch_streamPair	= *streampairp;	/* prep streams */

    /* Technically, we needn't do ChanResume here because Start would do it
     * for us upon noticing that Resume hasn't already been done.  But it
     * doesn't hurt...
     */
    ChanResume (ch);		    /* invoke startup handler */
    ChanStart (ch);		    /* start listening for its events */

    return (ch);
}


#if EIPC

/* ChanStartListener sets up an EIPC listener channel buffer.  It connects the
 * given StreamPair to the channel.  The name will be made unique if necessary
 * by adding an integer suffix.  The buffer will be created if necessary.
 */
visible success
ChanStartListener (portname, sessionname, streampairp)
char *portname, *sessionname;
StreamPair *streampairp;
{
    Channel *ch;
    char		bufname[60];
    static		numLSNR;

#ifdef lint
    portname = portname;
#endif
    ChanUniqueName (bufname, LSNRBUFNAMEFMT, numLSNR++);

    ch = NewChan (bufname, savestr (sessionname), FALSE, TRUE);
    if (ch == NULLCHAN)
	return (FAIL);
    ch->ch_type		= CH_LISTENER;
    ListenerChanClass (ch);	    /* set up class methods */
    ChanInstall (ch);		    /* install in chan list */

    ch->ch_streamPair = *streampairp;

    /* Technically, we needn't do ChanResume here because Start would do it
     * for us upon noticing that Resume hasn't already been done.  But it
     * doesn't hurt...
     */
    ChanResume (ch);		    /* invoke startup handler */
    ChanStart (ch);		    /* start listening for its events */
    
    return (SUCCEED);
}


/* ChanStartEIPC sets up an EIPC channel buffer.  This is called by
 * BuildEIPCbuf in the active EIPC module when a new EIPC connection is
 * detected.  It creates the channel, assigning the given name to it, and
 * connects the given StreamPair to the channel.  The name will be made unique
 * if necessary by adding an integer suffix.  The buffer will be created if
 * necessary.  The filter and sentinel functions are initially set to those
 * set up by set-eipc-filter and set-eipc-sentinel.
 */
visible success
ChanStartEIPC (portname, streampairp)
char *portname;
StreamPair *streampairp;
{
    Channel *ch;
    char		bufname[60];
    static		numEIPC;    /* session-unique id, used in name */

    ChanUniqueName (bufname, EIPCBUFNAMEFMT, numEIPC++);

    ch = NewChan (bufname, savestr (portname), (boolean) PopUpEIPC, TRUE);
    if (ch == NULLCHAN)
	return (FAIL);

    ch->ch_type		= CH_EIPC;
    ch->ch_filter	= EIPCFilter;
    ch->ch_sentinel	= EIPCSentinel;
    SysChanClass (ch);		    /* set up class methods */
    ChanInstall (ch);		    /* install in chan list */

    ch->ch_streamPair	= *streampairp;

    /* Technically, we needn't do ChanResume here because Start would do it
     * for us upon noticing that Resume hasn't already been done.  But it
     * doesn't hurt...
     */
    ChanResume (ch);		    /* invoke startup handler */
    ChanStart (ch);		    /* start listening for its events */

    return (SUCCEED);
}

#endif /* EIPC */


/***********************************************************************\
*								        *
* 		    Functions that queue channel events		        *
*								        *
\***********************************************************************/


/* ChanStart activates a channel previously created by NewChan, so that data
 * stream events occurring on it will be signaled via AwaitEvent.  It assumes
 * that the channel has had an input source and output sink associated with it
 * by SysStartSysProc or ChanStartEIPC.  (TrmChans adopt the SysStreams in
 * their Resume handler.)  It expresses interest in the input events generated
 * by the input source.
 */
visible
ChanStart (ch)
Channel *ch;
{
    HOLDSIGCHLD ();
	ChanQueueEvent (ch, EC_ChanStart, 0, 0);
	ChanDispatchEvent (ch);
    RELSESIGCHLD ();
}

visible
ChanSuspend (ch)
Channel *ch;
{
    HOLDSIGCHLD ();
	ChanQueueEvent (ch, EC_ChanSuspend, 0, SIGTSTP);
	ChanDispatchEvent (ch);
    RELSESIGCHLD ();
}

/* ChanResume is the first phase of starting a newly created channel or
 * restarting a suspended channel.  For some types of channel, Resume is all
 * that is needed to activate the channel.  Other types of channel, such as
 * Trms, require a Start after the Resume to fully activate them.  Resume
 * places such channels in "standby", readying them for use but deferring the
 * actual startup for the Start handler.  This allows channels to allocate
 * some resources (such as system file descriptors) early, but to defer their
 * full activation (such as setting tty modes) until the first I/O operation
 * is performed on them.
 */
visible
ChanResume (ch)
Channel *ch;
{
    HOLDSIGCHLD ();
	ChanQueueEvent (ch, EC_ChanResume, 0, SIGCONT);
	ChanDispatchEvent (ch);
    RELSESIGCHLD ();
}

/****************************************************************************\
*									     *
*       Functions that do things to channels that cause deferred events	     *
*									     *
\****************************************************************************/
    
/* ChanEOT closes the given channel in an orderly manner.  It sends an EOT
 * message to the remote node.  The event code returned by SysChanEOT will be
 * queued immediately.  Depending on the low-level channel mechanism, the act
 * of sending the EOT message may cause an EC_ChanClose event to be queued
 * (i.e., SysChanEOT returns EC_ChanClose), so that the channel is closed
 * immediately.  Alternatively, the EC_ChanClose event will not happen right
 * away (SysChanEOT returns EC_Deferred); in this case it is up to the remote
 * node to respond to the EOT message by closing the channel itself, causing
 * an EC_ChanClose event to be delivered then.  In the first case, the channel
 * is closed when the local node sends the EOT message, regardless of anything
 * the remote node may do.  In the second case, the EOT message advises the
 * remote node that it should close the channel, and the channel is actually
 * closed only when the remote node does so.
 */
visible
ChanEOT (ch)
register Channel *ch;
{
    HOLDSIGCHLD ();
	ChanQueueEvent (ch, SysChanEOT (ch), 0, 0);
	ChanDispatchEvent (ch);
    RELSESIGCHLD ();
}

/* ChanKill aborts a channel immediately.  It tries to tell the other node
 * that the channel is about to die.  For some channel mechanisms, such as
 * ptys and pipes, if the remote node is a system process, ChanKill may send
 * it a SIGKILL signal to force it to exit.  ChanKill immediately raises a
 * ChanSignaled event, which causes the channel to be shut down without
 * waiting for the remote side to do anything.  ChanKill may be used to abort
 * channels quickly, as when bailing out of a dying Emacs session, in which
 * case the ChanClose or ChanSignaled event is ignored (because the session
 * exits without servicing further events).
 */
visible
ChanKill (ch)
Channel *ch;
{
    HOLDSIGCHLD ();
	(void) SysChanKill (ch);
	ChanQueueEvent (ch, EC_ChanSignaled, 0, SIGKILL);
	ChanDispatchEvent (ch);
    RELSESIGCHLD ();
}

/* ChanSendSignal sends an out-of-band message (signal) on the given channel.
 * The signal is given as the Unix signal name, e.g., SIGKILL or SIGTERM.
 * Some signals terminate the channel, others pause or resume it.  For others
 * signals, the result depends on how the recipient elects to handle the
 * signal.
 */
visible
ChanSendSignal (ch, sig, leader)
register Channel *ch;
int sig;
boolean leader;
{
    HOLDSIGCHLD ();
	ChanQueueEvent (ch, SysChanSignal (ch, sig, leader), 0, sig);
	ChanDispatchEvent (ch);
    RELSESIGCHLD ();
}


/***************************************************************************\
* 									    *
*			    Channel I/O functions			    *
* 									    *
\***************************************************************************/


/* ChanWrite queues the given string to be sent on the channel's
 * "output" stream.  If free is TRUE, the block of data will be free'ed when
 * all of it has been sent.
 */
visible
ChanWrite (ch, start, length, dofree)
Channel *ch;
char *start;
bufpos length;
boolean dofree;
{
    if (ch->ch_outputCount)
	message	(FALSE, "overwriting data on blocked channel");

    ch->ch_outputData		= start;
    ch->ch_outputPtr		= start;
    ch->ch_outputCount		= length;
    ch->ch_outputFree		= dofree;

#if 1
    DEBUG2 ("SysChanWrite %d\n", ch->ch_outputCount);
    ChanQueueEvent (ch, SysChanWrite (ch), 0, 0);
#else
    SysChanWrite (ch);
#endif
}

/* ChanCheckCmdPending returns TRUE if there are any command events pending on
 * the given channel that will cause a display update.  This sets
 * ch_inputPending to the value returned.  Most clients need only check
 * ch_inputPending, but other clients should call ChanCheckCmdPending to
 * ensure that it gets called periodically to make TTinputPending reflect
 * reality.
 */
visible boolean
ChanCheckCmdPending (ch)
register Channel *ch;
{
    if (!IsChanRunning (ch))	/* not when suspended or closed */
	return (FALSE);

    if (!ch->ch_inputPending)
	ch->ch_inputPending = ch->ch_inputCount > 0 ||
				TTCommandEventPending (ch);
    if (!ch->ch_inputPending)
	TTFlushOutput (ch);

    return (ch->ch_inputPending);
}

/* ChanBufPending returns TRUE if there is any input pending on the channel
 * that will not be detected by SysAwaitEvent because it has been read into
 * the channel buffer but that has not yet been read from it.  This does NOT
 * account for input pending from the kbd device that has not yet been read
 * into the buffer; that is detected by SysAwaitEvent.  This reports
 * non-command events (those that will not cause a display update) as well as
 * command events.
 * 
 * Note that this does NOT set ch_inputPending, because that is supposed to
 * reflect only command events (keystrokes), whereas ChanBufPending
 * considers ALL input events, including mouse motions, in addition to
 * keystroke events.
 */
visible boolean
ChanBufPending (ch)
register Channel *ch;
{
    if (!IsChanRunning (ch))	/* not when suspended or closed */
	return (FALSE);

    return (ch->ch_inputPending
	    || ch->ch_inputCount > 0 
	    || TTBufEventPending (ch));
}

/* ChanSimulateInput stuffs the given string into the channel so that it
 * will appear as if the string had been sent to Emacs from the remote side.
 * This currently only works for terminals, because terminal channels are
 * the only ones that pay attention to anything that is already in the
 * channel input buffer before reading in on top of it.
 */
visible
ChanSimulateInput (ch, s, len)
Channel *ch;
char *s;
int len;
{
    len = MIN (len, sizeof(ch->ch_inputBuffer) - ch->ch_inputCount);
    bcopy (s, &ch->ch_inputBuffer[ch->ch_inputCount], len);
    ch->ch_inputCount += len;
}

/* FlushBufferProcess flushes the channel associated with the given buffer.
 */
visible success
FlushBufferProcess (b)
BUFFER         *b;
{
    register Channel *ch, *next;

    for (ch = channelList; ch; ch = next) {
	next = ch->ch_next;
	if (b != ch->ch_buffer)
	    continue;
	if (IsChanActive (ch)) {
	    error (Err_mchan5);
	    return (FAIL);
	}
	ChanDestroy (ch);
    }
    return (Emacs_Err ? FAIL : SUCCEED);	/* ugh.  fix later... mg */
}

/***************************************************************************\
* 									    *
*			Queuing channel events				    *
* 									    *
\***************************************************************************/

/* The following functions queue events that mark a change in the state of the
 * channel, reflecting changes in the state of the underlying streams or
 * system process.  The events raised here are later serviced by the
 * dispatcher section, below.
 */

/* ChanQueueEvent marks the given channel to indicate that the event has
 * occurred on it.  flag and reason further describe the event.
 * ChanEventPending will thereafter return TRUE until the channel event has
 * been serviced by ChanDispatchEvent.  An event may cause a change in the
 * channel's state when it is dispatched.
 */
hidden
ChanQueueEvent (ch, event, flag, reason)
Channel *ch;
EventCode event;
int flag, reason;
{
#if DEBUGLOG
    if (ch != (Channel *) curTrm) {
	DEBUG5 ("Queue:\tch = %s\tevent = %d\tflag = %d\t reason = %d\n",
		ch ? ChanName(ch): "(null)", ch->ch_event, flag, reason);
    }
#endif
    if (event != EC_Deferred) {
	ch->ch_event	= event;
	ch->ch_flag	= flag;
	ch->ch_reason	= reason;
	ChanMarkChanged (ch);
    }
}


/* ChanMarkSignal is called by the system-specific signal handler when a child
 * process of the session changes state.  It determines which channel is
 * associated with the system process whose system pid is given, and queues an
 * event for that channel to be serviced later by the event dispatcher.
 * Returns SUCCEED if the given process did indeed have a channel associated
 * with it and if the signal was recorded successfully.  It returns FAIL if
 * the process had no channel associated with it.
 *
 * The event argument tells how the system-level process was affected by the
 * signal, and may have one of the following values:
 *
 *	EC_ChanSuspend	means that the signal caused or was caused by the
 *			process becoming temporarily paused
 *
 *	EC_ChanClose	means that the signal caused or was caused by the
 *			process exiting permanently
 *
 *	EC_ChanSignaled	means that the process received a
 *			signal sent to it by some other system-level process,
 *			which may have been the Emacs session itself.  This
 *			signal is seen as an out-of-band message on the
 *			channel.
 *
 * The flag argument supplies system-dependent information on how the
 * system-level process was affected by the signal, and may have one of the
 * following values:
 *
 *	COREDUMPED	means that the system process died and left a core file
 *
 * The reason parameter supplies additional system-dependent information about
 * the signal.  It is not interpreted by the Emacs channel mechanism, but is
 * made available to extension-language code.
 *
 * Note that this is assumed to be called from inside of the SIGCHLD handler,
 * so it doesn't do its own HOLDSIGCHLD/RELSESIGCHLD around the code that
 * modifies the channel state.
 */
visible success
ChanMarkSignal (pid, event, flag, reason)
int pid;
EventCode   event;
int flag, reason;
{
    DEBUG5 ("ChanMarkSignal (pid=%d event=%d flag=%d reason=%d);   ",
	    pid, event, flag, reason);
    if (pid > 0) {
	register Channel *ch;

	for (ch = channelList; ch != NULLCHAN; ch = ch->ch_next)
	    if (pid == ch->ch_pid)
		break;

	DEBUG2 ("Channel = %s\n", ch ? ChanName (ch) : "(null)");
	if (ch == NULLCHAN)
	    return (FAIL);

	ChanQueueEvent (ch, event, flag, reason);
    }
    return (SUCCEED);
}

/***************************************************************************\
* 									    *
* 			 Invoking channel event handlers		    *
* 									    *
\***************************************************************************/

/* SendingChannel points at the Channel of the process that most recently
 * invoked an event handler (i.e., a filter or sentinel hook function).  It is
 * valid only within such a hook function, which may get the name of the
 * process by calling the function sending-process or the output most recently
 * generated by the channel via process-output.
 */
visible Channel	*SendingChannel;

/* ChanInvokeEventHandler invokes an event handler that is bound to a channel,
 * setting up prefix argument and SendingChannel as appropriate, and saving
 * states along the way.  During the execution of the event handler ``proc'',
 * SendingProcess will contain the name of the channel associated with the
 * event and SendingChannel will point at the channel on which the event
 * occurred.  These are accessible to extension-language code via
 * sending-process and process-output.
 */
hidden
ChanInvokeEventHandler (chan, proc, newstate, newarg)
register Channel *chan;
register struct exob *proc;
ARGSTATES       newstate;
bufpos          newarg;
{
    Channel	*old_chan   = SendingChannel;
    extern char SendingProcessName[];

    SendingChannel = chan;
    Strcpy (SendingProcessName, ChanName (chan));

    SuspendGeneration ();	/* don't generate call to this hook! */
    PushPfxArg (newarg, newstate);
	(void) ExecuteBound (proc);
    PopPfxArg ();
    ResumeGeneration ();

    SendingChannel	    = old_chan;
}

hidden
ChanInvokeChangeHandler (ch)
Channel *ch;
{
    char desc[MAXDSPLINELEN];

    ChanEventDescription (ch, desc);

    if (ch->ch_sentinel) {	/* SIGNALED, EXITED, RUNNING, STOPPED */
	bufpos arg;

	arg =	(ch->ch_reason & 0xffff);
	arg |=	(1 << ch->ch_state);	    /* compatibility with pre-2.20 */
	arg |=	(ch->ch_flag << 16);
	ch->ch_inputPointer   = desc;
	ch->ch_inputCount = strlen (desc);
	ChanInvokeEventHandler (ch, ch->ch_sentinel, HaveArg, arg);
    } else if (!IsChanActive (ch)) {	    /* SIGNALED, EXITED */
	PushBfp (ch->ch_buffer);
	    ToAbsEndOfBuffer ();
	    InsCStr ("\n", (bufpos) 1);
	    InsStr (desc);
	    InsCStr ("\n", (bufpos) 1);
	    if (IsTrmStarted (curTrm))
		DoDsp (TRUE);
	RestoreBf ();
    }
}

/* ChanInvokeInputHandler is invoked after SysChanRead reads input from its
 * input stream.  Assumes that output has been recieved from the remote side
 * on chan, and inserts it at the end of the channel's buffer.
 */
hidden
ChanInvokeInputHandler (ch)
register Channel *ch;
{
    int             old_buffer_is_visible = curWin->w_buf == bf_cur;

    if (ch->ch_filter) {
	ChanInvokeEventHandler (ch, ch->ch_filter, NoArg, (bufpos) 1);
	PushBfp (ch->ch_buffer);
	    /* Trim chars from beginning of buffer if necessary to make sure
	     * the buffer is limited to ProcessBufferSize.  The handler may
	     * have deleted the buffer, so make sure that we are really in it
	     * or we may trim the wrong buffer!!!
	     */
	    if (bf_cur == ch->ch_buffer)
		ForceFitBuffer (ProcessBufferSize);
	RestoreBf ();
    } else {
	PushBfp (ch->ch_buffer);
	    ToAbsEndOfBuffer ();
	    InsCStr (ch->ch_inputPointer, (bufpos) ch->ch_inputCount);
	    ForceFitBuffer (ProcessBufferSize);
	    if (bf_cur->b_mark == NULLMARKER)
		bf_cur->b_mark = NewMark ();
	    SetMark (bf_cur->b_mark, bf_cur, dot);
	    if (IsTrmStarted (curTrm))
		DoDsp (TRUE);
	RestoreBf ();
	if (interactive && old_buffer_is_visible)
	    WindowOn (bf_cur, FALSE);  /* will this restore dot to curWin->w_dot? */
    }
    ch->ch_inputCount = 0;

    return;
}

/***********************************************************************\
* 								        *
* 			Dispatch on channel events		        *
* 								        *
\***********************************************************************/


#define	NUMSTATES   4

ChanState _chanNextState[] = {
/*   event/state	STOPPED	    RUNNING	EXITED	    SIGNALED
 */
/*EC_ChanSuspend    */	STOPPED,    STOPPED,	EXITED,	    SIGNALED,
/*EC_ChanResume	    */	RUNNING,    RUNNING,	EXITED,	    SIGNALED,
/*EC_ChanStart	    */	RUNNING,    RUNNING,	EXITED,	    SIGNALED,
/*EC_ChanClose	    */	EXITED,     EXITED,	EXITED,	    SIGNALED,
/*EC_ChanSignaled   */	SIGNALED,   SIGNALED,	EXITED,	    SIGNALED,
/*EC_ChanInDone	    */	STOPPED,    RUNNING,	EXITED,	    SIGNALED,
/*EC_ChanOutDone    */	STOPPED,    RUNNING,	EXITED,	    SIGNALED,
/*EC_ChanOutPending */	STOPPED,    RUNNING,	EXITED,	    SIGNALED,
};

#define ChanNextState(state, event) \
	_chanNextState[(event-EC_ChanBase)*NUMSTATES + state]


/* ChanDispatchEvent handles "channel state changed" events, invoking the
 * sentinel function of channels whose state has changed.  The sentinel may
 * get the name of the channel via the sending-process function, and may
 * determine the reason that the channel exited by examining the string
 * returned by the process-output function:
 *
 *	SIGNALED    "signame [(core dumped)]"	    "Quit (core dumped)"
 *	EXITED	    "Exited" or "Exit nn"	    "Exit 1"
 *	RUNNING	    "Running"
 *	STOPPED	    "Stopped"
 *
 * Channels that have an associated SysProc will receive an EC_ChanClose,
 * EC_ChanSuspend or EC_ChanSignaled when the other side (e.g., process) exits
 * or stops in response to a signal, because the system signal handler
 * (child_sig) raises one of those events (via ChanMarkSignal).  Thus, for
 * SysProc channels, ChanSendSignal need only send the system signal to the
 * channel and wait for child_sig to report the change in channel state and
 * raise the proper channel event.  This method ensures that the channel state
 * will be maintained properly when the channel dies due to signals that were
 * not sent by ChanSendSignal.
 *
 * For non-SysProc (e.g., EIPC) channels, ChanSendSignal itself raises the
 * channel event when it sends the "signal" to the channel.
 * EC_ChanClose is raised by SysChanRead or SysChanWrite when they try to
 * read or write to a channel that turned out to have been closed.
 *
 * Dead channels are not removed from the channel list until after a
 * list-channels command has been issued so that the user doesn't wonder
 * where the channels went in times of intense hacking.
 *
 * If the curChannel has become inactive, it makes the next eligible
 * channel in the list be the curChannel.
 */
hidden
ChanDispatchEvent (ch)
register Channel *ch;
{
    ChanState prevstate;

    prevstate = ch->ch_state;
    ch->ch_state = ChanNextState (ch->ch_state, ch->ch_event);

#if DEBUGLOG
	if (ch != (Channel *) curTrm) {
	    char statebuf[255];

	    ChanEventDescription (ch, statebuf);
	    DEBUG4 ("Dispatch:\tch = %s\tevent = %d\t%s\n",
		    ch ? ChanName(ch): "(null)", ch->ch_event, statebuf);
	}
#endif

    if (prevstate == RUNNING) {
	switch (ch->ch_event) {
	    case EC_ChanStart:
		ExpressInInterest (ch);
		SysChanStart (ch);
	    break;
	    case EC_ChanSuspend:
		SysChanSuspend (ch);		/* suspend */
		RevokeInInterest (ch);
		RevokeOutInterest (ch);
		ChanInvokeChangeHandler (ch);
	    break;
	    case EC_ChanClose:
	    case EC_ChanSignaled:		/* suspend and close */
		SysChanSuspend (ch);		/* suspend, since RUNNING */
		RevokeInInterest (ch);
		RevokeOutInterest (ch);
		SysChanClose (ch);		/* close */
		ch->ch_inputPending = FALSE;
		ChanInvokeChangeHandler (ch);	/* knows Close vs. Signal */
		break;
	    case EC_ChanOutDone:
		RevokeOutInterest (ch);
		if (ch->ch_outputFree) {
		    ch->ch_outputFree = FALSE;
		    free (ch->ch_outputData);
		}
	    break;
	    case EC_ChanOutPending:
		ExpressOutInterest (ch);
	    break;
	    case EC_ChanInDone:
		ChanInvokeInputHandler (ch);
	    break;
	}
    } else if (prevstate == STOPPED) {
	switch (ch->ch_event) {
	    case EC_ChanResume:
		SysChanResume (ch);
		ExpressInInterest (ch);		/* start */
		ChanInvokeChangeHandler (ch);
	    break;
	    case EC_ChanStart:			/* resume it and start it */
		SysChanResume (ch);		/* resume, since STOPPED */
		ExpressInInterest (ch);		/* start */
		SysChanStart (ch);
		ChanInvokeChangeHandler (ch);
	    break;
	    case EC_ChanClose:
	    case EC_ChanSignaled:
		SysChanClose (ch);		/* close */
		ch->ch_inputPending = FALSE;
#		if !ASYNCSIGCHLD
		if (IsSysProcChan (ch)) {
		    /* Waits on process, invokes ChanMarkSignal to update
		     * the process block.  We must be SURE the process has
		     * really gone away, or this will hang until it does.
		     */
		    child_sig ();
		}
#		endif
	    break;
	}
    }

    ChanMarkDispatched (ch);

    if (!IsChanActive (curChannel))
	curChannel = ChanNextActive ();
}


/* CheckChanEvent is invoked by ProcessEvents with an event mask returned by
 * AwaitEvent.  It services the channels that need it, as indicated by the
 * given event mask.  It modifies the global MasterEvents when it closes a
 * connection.
 */
visible
CheckChanEvent (evmp)
ChanEventMask *evmp;
{
    register Channel *ch;

    HOLDSIGCHLD (); sighold (SIGINT);

    for (ch = channelList; ch != NULLCHAN; ch = ch->ch_next) {

	if (IsChanChanged (ch))
	    ChanDispatchEvent (ch);

	if (IsChanRunning (ch) && IsInputEvent (ch->ch_inStream, evmp)) {
	    DisableInputEvent (ch->ch_inStream, evmp);
	    ChanQueueEvent (ch, SysChanRead (ch), 0, 0);
	}
	if (IsChanChanged (ch))	    /* see if closed, suspended, etc. */
	    ChanDispatchEvent (ch);

	if (IsChanRunning (ch) && IsOutputEvent (ch->ch_outStream, evmp)) {
	    DisableOutputEvent (ch->ch_outStream, evmp);
	    switch (ch->ch_type) {
		case CH_TRM:	    /* Trms use stdio for output */
		    break;
		default:
		    DEBUG3 ("SysChanWrite (%s); outputCount = %d\n",
				    ChanName (ch), ch->ch_outputCount);
		    ChanQueueEvent (ch, SysChanWrite (ch), 0, 0);
		    break;
	    }
	}
	if (IsChanChanged (ch))
	    ChanDispatchEvent (ch);
    }				/* for */
    ChanEventOccurred = FALSE;
    
    sigrelse (SIGINT); RELSESIGCHLD ();
}


/***************************************************************************\
*									    *
* 			  Init, Suspend, Resume, Quit			    *
*									    *
\***************************************************************************/

visible ChannelClass *curChanClass;

ChanResumeAll ()
{
    register Channel *ch;

    for (ch = channelList; ch != NULLCHAN; ch = ch->ch_next) {
	ChanResume (ch);
    }
}

ChanSuspendAll (types)
ChanType types;
{
    register Channel *ch;

    for (ch = channelList; ch != NULLCHAN; ch = ch->ch_next) {
	if (ch->ch_type & types)
	    ChanSuspend (ch);
    }
}

/* ChanKillAll kills (aborts) all channels of the given types that are
 * running, and destroys the channel objects to reclaim their storage.
 */
visible
ChanKillAll (types)
ChanType types;
{
    register Channel *ch, *nextch;

    for (ch = channelList; ch; ch = nextch) {
	nextch = ch->ch_next;
	if (ch->ch_type & types) {
	    ChanKill (ch);
	    ChanDestroy (ch);
	}
    }
}


/* InitChan	Initialize the channel system.
 * Called once per session, at startup.
 */
InitChan ()
{
    InitSysProc ();
#if PTYcode
    InitPtyChan ();
#endif
#if PIPEcode
    InitPipeChan ();
#endif
}


#else /* ASYNCPROCESSES */

#   ifndef line
int             SchanDummy;	/* to keep symbol table from being empty */
#   endif

#endif /* ASYNCPROCESSES */
