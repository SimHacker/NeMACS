/* Chan.h	process communication channel definitions
 *
 *	Copyright (c) 1985, 1989 UniPress Software, Inc.
 *
 * Files that must be included before this file:
 *	config.h
 *	exob.h
 *
 * Files that include this file:
 *	emacs.c keyboard.c mchan.c pipechan.c ptychan.c proc.c
 */

#ifndef ChanH

/* +++ CONFIG +++ */

#define USESTDOUT	TRUE
				/* TRUE to use stdout as the first output
				 * channel.  This putatively saves some buffer
				 * space.
				 */

#define PIPEcode	TRUE	/* uncomment this to force use of pipes */
/*#define PTYcode	TRUE	/* uncomment this to force use of ptys */

#include "ChanDefs.h"

/* --- CONFIG --- */

/*#define DEBUGSTDERR	TRUE	/* uncomment to generate log file */

/* The following select one of several possible implementations of the
 * mechanism used for communicating with asynchronous processes.  Here they
 * are set automatically to choose the method most appropriate for the system,
 * unless the use of pipes was forced by the line defining PIPEcode, above.
 *
 * PTYcode	TRUE to use pty's for ipc
 * PIPEcode    	TRUE to use pipes for ipc
 * MPXcode	TRUE to use mpx files for ipc (unsupported)
 */
#ifndef PTYcode
#   define  PTYcode	SYS_4_2
#endif
#ifndef PIPEcode
#   define  PIPEcode    (!PTYcode && (SYS_III || SYS_V || SYS_V7))
#endif
#ifndef MPXcode
#   define  MPXcode	FALSE
#endif


/* Sanity checks.  Force settings that make sense for this system.
 */
#if PIPEcode
#   undef   MPXcode
#   define  MPXcode	FALSE
#   undef   PTYcode
#   define  PTYcode	FALSE
#endif

/* Force ASYNCPROCESSES off on systems that can't support them
 */
#if ASYNCPROCESSES && (!SYS_UNIX || (SYS_V7 && SYS_UNISOFT))
#   undef   ASYNCPROCESSES
#   define  ASYNCPROCESSES  FALSE
#   undef   PIPEcode
#   define  PIPEcode	    FALSE
#   undef   MPXcode
#   define  MPXcode	    FALSE
#endif


#include "exob.h"	    /* struct exob */
#include "event.h"	    /* EventCode */

#if USESTDOUT
#   ifndef fileno
#	undef NULL
#	undef EOF
#	include <stdio.h>   /* FILE */
#   endif
#endif

#if ASYNCPROCESSES

/***************************************************************************\
*									    *
* 			 SysProc  system-level process			    *
*									    *
\***************************************************************************/

typedef struct {
    int		    sp_pid;	    /* system process identifier */
    int		    sp_gid;
} SysProc;

typedef struct SysProcClass {
    /* SysProc information
     */
    int	    (*sp_StartSysProc) ();  /* Starts up a system-level process with
				     * i/o on the given channel.
				     */
    int	    (*sp_SigSysProc) ();    /* Sends an signal to the specified
				     * process group.  Goes to leader (process
				     * which started whole mess) iff "leader".
				     */
    int	    (*sp_KillSysProc) ();   /* terminates the system process
				     * associated with the given Channel.
				     */

    char   *(*sp_DescSysProc) ();   /* Returns a string identifying the system
				     * process associated with the given
				     * Channel.
				     */
} SysProcClass;

extern SysProcClass curSysProcClass;
#define CURSPC	    curSysProcClass.

#define SetSysProcClass(member, func)	CURSPC member = func

#define SysStartSysProc		(*CURSPC sp_StartSysProc)
#define SysSigSysProc		(*CURSPC sp_SigSysProc)
#define SysKillSysProc		(*CURSPC sp_KillSysProc)
#define SysDescSysProc		(*CURSPC sp_DescSysProc)


/***************************************************************************\
*									    *
* 			       Channel					    *
*									    *
\***************************************************************************/

/***************************************************************************\
*									    *
* 			  Channel mechanism class			    *
*									    *
\***************************************************************************/

typedef struct ChannelClass {

    int	    (*ch_Suspend) ();		/* suspend a running channel */

    int	    (*ch_Resume) ();		/* resume a suspended channel */

    int	    (*ch_Start) ();		/* start a running channel */

    int	    (*ch_Destroy) ();		/* destroy a closed channel */

    int	    (*ch_OpenActive) ();	/* Opens a channel as specified by a
					 * given name string.
					 */
    int	    (*ch_OpenPassive) ();	/* Opens a channel as specified by a
					 * given name string.
					 */
    int	    (*ch_Close) ();		/* SysChanClose closes the given
					 * channel.  It is invoked by
					 * ChanDispatchEvent when SysChanRead
					 * or SysChanWrite return EC_ChanClose
					 * indicating that the channel has
					 * nothing more to say or will not
					 * listen to any further input, and
					 * should be taken down.
					 */

    EventCode (*ch_Read) ();	/* Read reads input from the channel and sends
				 * it to the channel's associated Emacs
				 * buffer.  This will usually invoke a
				 * process-output-filter function installed in
				 * the buffer, or if the buffer has none,
				 * append the process output to the end of the
				 * buffer.  Returns EC_ChanClose if the
				 * channel was closed, EC_ChanInDone if it was
				 * open and the data was read successfully.
				 * SysChanRead is invoked by CheckProcEvent
				 * when the event indicates that this channel
				 * has input data available.
				 */
    EventCode (*ch_Write) ();	/* Write sends any output pending on the given
				 * channel.  This is invoked by CheckProcEvent
				 * when the event indicates that this channel
				 * is ready to accept more outputj.  Returns
				 * EC_ChanOutDone if all the output queued on
				 * the channel has already been sent.  Returns
				 * EC_ChanOutPending if some of the output has
				 * been sent, but more remains to be sent.
				 * Returns EC_ChanOutClosed if the output
				 * stream was closed.
				 */
    /* Channel signals
     */
    EventCode   (*ch_EOT) ();	    /* Sends an EOT to a channel.
				     */
    EventCode   (*ch_Signal) ();    /* Sends a signal on a channel.
				     */
    EventCode	(*ch_Kill) ();	    /* Abort the channel.  Usually done only
				     * when exiting abruptly.
				     */
    int		(*ch_CheckProc) (); /* Inquires process group for signals.
				     * This must be called before calling
				     * SysKillSysProc or SysSigSysProc.
				     */
    char	*(*ch_Describe) (); /* Returns a string describing this
				     * channel.
				     */
    int		(*ch_GetEvent) ();  /* Reads the next input event (keypress,
				     * mouse button, mouse motion, timeout)
				     * from the input device.  If AwaitEvent
				     * has not said that an input event has
				     * occurred, this may block until an event
				     * occurs.
				     */
    boolean	(*ch_CommandEventPending) ();
				    /* Returns nonzero if command input events
				     * (NOT mouse motions) are waiting to be
				     * read by TTGetEvent.
				     */

    boolean	(*ch_BufEventPending) ();
				    /* Returns nonzero if any events
				     * (including mouse motions) are waiting
				     * to be read by TTGetEvent.  This usually
				     * indicates events that have been
				     * buffered internally within the terminal
				     * driver.
				     */

    int		(*ch_SetInputMode) ();
				    /* Sets input mode to CM_LINE or CM_CHAR.
				     * In CM_LINE, input characters (bytes)
				     * are accumulated and sent a line's worth
				     * at a time.  In CM_CHAR, each input
				     * character is received separately.
				     */
#	define CM_CHAR	    0
#	define CM_LINE	    1

} ChannelClass;

extern ChannelClass *curChanClass;

#define CURCC	curChanClass->

#define SetChanClass(ch, member, func)	(ch)->ch_class.member = func

#define SysChanOpenActive	(*CURCC ch_OpenActive)
#define SysChanOpenPassive	(*CURCC ch_OpenPassive)

#define SysChanSuspend(ch)	(*ch->ch_class.ch_Suspend) (ch)
#define SysChanResume(ch)	(*ch->ch_class.ch_Resume) (ch)
#define SysChanStart(ch)	(*ch->ch_class.ch_Start) (ch)
#define SysChanDestroy(ch)	(*ch->ch_class.ch_Destroy) (ch)

#define SysChanClose(ch)	(*ch->ch_class.ch_Close) (ch)
#define SysChanRead(ch)		(*ch->ch_class.ch_Read) (ch)
#define SysChanWrite(ch)	(*ch->ch_class.ch_Write) (ch)

#define SysChanEOT(ch)		(*ch->ch_class.ch_EOT) (ch)
#define SysChanSignal(ch,sig,leader) \
				(*ch->ch_class.ch_Signal) (ch,sig,leader)
#define SysChanKill(ch)		(*ch->ch_class.ch_Kill) (ch)

#define SysChanCheckProc(ch)	(*ch->ch_class.ch_CheckProc) (ch)
#define SysChanDescribe(ch,buf,leader) \
				(*ch->ch_class.ch_Describe) (ch, buf, leader)
#define SysChanGetEvent(ch, ev)	(*ch->ch_class.ch_GetEvent) (ch, ev)
#define SysChanCommandEventPending(ch) \
				(*ch->ch_class.ch_CommandEventPending) (ch)
#define SysChanBufEventPending(ch)	\
				(*ch->ch_class.ch_BufEventPending) (ch)
#define SysChanSetInputMode(ch,mode)	\
				(*ch->ch_class.ch_SetInputMode) (ch, mode)

/***************************************************************************\
*									    *
* 			    Channel Instance				    *
*									    *
\***************************************************************************/

#define CHANINBUFSIZE	2048		/* size of channel input buffer */
#define CHANOUTBUFSIZE  4096		/* size of channel input buffer */

typedef short		ChanIndex;	/* value of ch_ChanIndex */
typedef unsigned char	ChanState;
typedef unsigned char	ChanType;

/* Channel records pertinent information about open communication channels.
 * There is one channel associated with each async child or foreign (EIPC)
 * process.
 */
typedef struct channel_blk {

    struct channel_blk *ch_next;	/* link to next channel in list */

    struct buffer  *ch_buffer;	    /* Emacs buffer associated with channel */
    char	   *ch_action;	    /* action (purpose) of this channel.  For
				     * system process channels, this holds the
				     * command that the process was spawned to
				     * execute.
				     */

    /* Channel state and event handling.  These are defined as bits so that
     * classes of channel may be specified by a bitmask.
     * NOTE: If you change this, also change ChanTypeNames in Chan.c.
     */
    ChanType	    ch_type;	    /* status flags */
#	define	    CH_EIPC	1   /* foreign process channel */
#	define	    CH_SYSPROC	2   /* system process channel */
#	define	    CH_STREAMS	4   /* uncommitted stream pair */
#	define	    CH_TRM	8   /* command dispatcher/display */
#	define	    CH_LISTENER	16  /* socket listener */

#	define	    CH_ALLTYPES	0xff /* matches all types of channel */

    ChanState	    ch_state;	    /* current state of channel */
#	define	STOPPED		0
#	define	RUNNING		1
#	define	EXITED		2
#	define	SIGNALED	3

    EventCode	    ch_event;	    /* last event that occurred */

    char            ch_reason;	    /* signal, if event is EC_ChanSignaled */
    char            ch_flag;	    /* RUNNING, STOPPED, etc */
#	define	COREDUMPED	0x10
#	define	CHANGED		0x20

    struct exob	   *ch_filter;	    /* Procedure called on output */
    struct exob	   *ch_sentinel;    /* Procedure called on start & stop */

    /* Channel i/o
     */
    StreamPair	    ch_streamPair;  /* system-level input and output
				     * descriptors.
				     */
    /* Output
     */
#if USESTDOUT
    FILE           *ch_outFILE;	    /* Stdio file open on output.  THIS IS
				     * REALLY SYSTEM-SPECIFIC, or stdio
				     * specific...
				     */
#endif
    char	    ch_outputBuffer[CHANOUTBUFSIZE];
    bufpos	    ch_outputCount;
    char	   *ch_outputPtr;
    char	   *ch_outputData;  /* Points at the block of bytes that was
				     * last queued for output on this channel.
				     * OutputPtr starts at this location and
				     * scans upward as data is sent.
				     */
    boolean	    ch_outputFree;  /* TRUE to free block pointed at by
				     * OutputData when it has all been sent
				     */
    /* Input
     */
    char	    ch_inputBuffer[CHANINBUFSIZE];
				    /* buffer for characters read from the
				     * channel.  This is also used by
				     */
    char           *ch_inputPointer; /*	points to the position in
				      * ch_inputBuffer at which the next
				      * character will be stored.
				      */
    short           ch_inputCount;  /* # characters remaining in buffer */
    boolean	    ch_inputPending; /*	TRUE if there is keyboard input in the
				      * queue.  This is initialized to FALSE
				      * by SuspendSysKbd and NewKbd.  It is
				      * set by ChanCheckCmdPending, which is
				      * called periodically.
				      */
    /* channel-type (i.e., subclass) specific stuff -- should probably be a
     * union
     */
    SysProc	    ch_sysproc;
    ChannelClass    ch_class;
} Channel;

#define ch_inStream	ch_streamPair.sp_inStream
#define ch_outStream	ch_streamPair.sp_outStream
#define ch_ChanIndex	ch_streamPair.sp_ChanIndex

#define ch_pid		ch_sysproc.sp_pid
#define ch_gid		ch_sysproc.sp_gid


#define NULLCHAN    ((Channel *) NULL)

/* ChanName	    returns the name of the given channel.  This is the
 *		    same as its associated buffer.
 *
 * IsChanActive	    is TRUE if the given channel is currently running or paused
 *		    It is FALSE if the status of the given channel indicates
 *		    that the channel has been halted and should be taken
 *		    down and flushed.
 *
 * IsChanRunning    is TRUE if the given channel is currently running (NOT paused)
 * IsEipcChan	    is TRUE if the given channel is an EIPC connection
 * IsSysProcChan    is TRUE if the given channel is connected to a system
 *		    process on this node
 */

#define ChanName(ch)		    ((ch)->ch_buffer->b_name)

#define IsChanChanged(ch)	    ((ch)->ch_flag & CHANGED)
#define ChanMarkChanged(ch)	    {(ch)->ch_flag |= CHANGED;\
					ChanEventOccurred   = TRUE;}
#define ChanMarkDispatched(ch)	    (ch)->ch_flag &= ~CHANGED
#define ChanChgEventPending()	    ChanEventOccurred

#define IsChanActive(ch)	    ((ch) \
					&& (ch)->ch_state != EXITED \
					&& (ch)->ch_state != SIGNALED)
#define IsChanRunning(ch)	    ((ch) \
					&& (ch)->ch_state == RUNNING)

#define IsTrmChan(ch)		    ((ch)->ch_type == CH_TRM)
#define IsSysProcChan(ch)	    ((ch)->ch_type == CH_SYSPROC)

/* The Express and Revoke input and output interest macros are used when the
 * channel is suspended or resumed.  They arrange that the master event
 * dispatcher will listen for (or ignore) events on the given system streams.
 */
#define RevokeInInterest(ch) \
		    DisableInputEvent ((ch)->ch_inStream, &MasterEvents)
#define RevokeOutInterest(ch) \
		    DisableOutputEvent ((ch)->ch_outStream, &MasterEvents)
#define ExpressInInterest(ch) \
		    EnableInputEvent ((ch)->ch_inStream, &MasterEvents)
#define ExpressOutInterest(ch) \
		    EnableOutputEvent ((ch)->ch_outStream, &MasterEvents)

/*  FlushInput		    Removes any typeahead by clearing the input
 *			    buffer. This macro may be null on some systems.
 *
 */
#define FlushInput(ch)	    if (NLINT) {    (ch)->ch_inputCount = 0; \
					    (ch)->ch_inputPending = 0; } else


/***************************************************************************\
*									    *
* 			     External functions				    *
*									    *
\***************************************************************************/

extern Channel *channelList;	    /* all existing processes */
extern Channel *curChannel;	    /* the one we're currently dealing with
				     */
extern Channel *PromptExistingChan ();
extern Channel *ChanFromName ();
extern Channel *ChanNextActive ();

#endif

#if EIPC
extern int      sflag;		/* the -s command line switch (enables the
				 * EIPC facility)
				 */
#endif

extern SysIntVar    EnableEIPC;		/* in proc.c */

extern boolean ChanEventOccurred;

#define ChanH

#endif /* ChanH */
