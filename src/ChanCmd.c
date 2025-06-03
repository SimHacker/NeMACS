/* ChanCmd.c	system-independent communication channel handling functions
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 * This file defines wired functions that provide access to the general
 * multiple process handling routines that are the same for all systems.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "sigport.h"
#include "SysError.h"

#include "buffer.h"
#include "exob.h"		    /* DefOperator */
#include "keyboard.h"		    /* NoArg */

#include "window.h"

#include "Chan.h"




SysIntVar       PopUpEIPC;	/* True iff EIPC opens pop up windows */
SysIntVar       EnableEIPC;	/* Share flag, true iff opens allowed */


#if  ASYNCPROCESSES		/* the whole file! */

extern struct exob *EIPCFilter;		/* What to do with foreign process'
					 * output.
					 */
extern struct exob *EIPCSentinel;	/* What to do when foreign process
					 * starts or exits
					 */

/***************************************************************************\
* 									    *
* 				Wired Functions				    *
* 									    *
\***************************************************************************/

/* WStartProcess is an Emacs command to start up a default process:  uses
 * "Command Execution" buffer if one is not specified.  Also does default
 * stuffing.
 */
visible WiredFunction
WStartProcess ()
{
    register char  *com;
    register char  *buf;

    com = getstr (FALSE, ": start-process (command) ");
    if (STRNULL (com)) {
	error (Err_nocommand);
	return (0);
    }
    com = savestr (com);
    buf = getstr (FALSE, ":_connect to buffer ");
    if (buf == NULL)
	return (0);
    if (!*buf)			/* if defaulted */
	buf = NULL;
    ChanStartSysProc (buf, com, NULLEXOB);
    return (0);			/* ACT 8-Sep-1982 */
}


/* WStartFilteredProcess starts up a process whose output will get filtered
 * through a procedure specified by the user.
 */
hidden WiredFunction
WStartFilteredProcess ()
{
    register char  *com;
    register char  *buf;
    struct exob *proc = NothingNode;
    char            bufname[200];

    com = getstr (FALSE, ": start-filtered-process (command) ");
    if (STRNULL (com)) {
	error (Err_nocommand);
	return (0);
    }
    com = savestr (com);
    buf = getstr (FALSE, ":_connect to buffer ");
    if (buf == NULL)
	return (0);
    Strcpy (bufname, buf);
    (void) SetHook (&proc, ":_output filter procedure ");
    ChanStartSysProc (bufname[0] ? bufname : NULL, com, proc);

    return (0);			/* ACT 8-Sep-1982 */
}

hidden WiredFunction
WStartEIPCListener ()
{
    char *addr = getstr (FALSE, ": start-eipc-listener (node address) ");

#if EIPC
    if (addr)
	EIPCStartListener (addr);
#endif
    return (0);
}

hidden WiredFunction
WOpenActiveChannel ()
{
    char *name = getstr (FALSE, ": open-active-channel (on device) ");

    if (name) {
	extern Channel *ChanStartStreams ();
	StreamPair sp;

	SysChanOpenActive (&sp, name);
	(void) ChanStartStreams (name, &sp);
    }
    return (0);
}

hidden WiredFunction
WOpenPassiveChannel ()
{
    char *name = getstr (FALSE, ": open-passive-channel (on device) ");

    if (name) {
	extern Channel *ChanStartStreams ();
	StreamPair sp;

	SysChanOpenPassive (&sp, name);
	(void) ChanStartStreams (name, &sp);
    }
    return (0);
}


hidden WiredFunction
WSetChannelInputMode ()
{
    Channel *ch;

    if (ch = PromptExistingChan (": set-channel-input-mode (channel) ")) {
	int mode = getnum (":_mode: ");

	if (!Emacs_Err)				/* if not aborted by ^G */
	    SysChanSetInputMode (ch, mode);
    }
    return (0);
}

/*************  Installing and inquiring event handler functions  **********/

/* WSetProcessFilter inserts a filter-procedure between a process and emacs.
 * This function should subsume the WStartFilteredProcess function, but we
 * should retain that one for compatibility I suppose.
 */
hidden WiredFunction
WSetProcessFilter ()
{
    register Channel *ch;

    if ((ch = PromptExistingChan (": set-process-filter ")) == NULLCHAN) {
	error (Err_notaprocess);
	return (0);
    }
    return(SetHook (&ch->ch_filter, ":_filter procedure "));
}


hidden WiredFunction
WSetProcessSentinel ()
{
    register Channel *ch;

    if ((ch = PromptExistingChan (": set-process-sentinel ")) == NULLCHAN) {
	error (Err_notaprocess);
	return (0);
    }
    return(SetHook (&ch->ch_sentinel, ":_sentinel function "));
}


hidden WiredFunction
WSetEIPCFilter ()
{
    return(SetHook (&EIPCFilter, ": set-eipc-filter "));
}


hidden WiredFunction
WSetEIPCSentinel ()
{
    return(SetHook (&EIPCSentinel, ": set-eipc-sentinel "));
}


/***************************************************************************\
* 									    *
* 	       Wired functions for use by channel event handlers	    *
* 									    *
\***************************************************************************/

/* These functions are only to be used by channel event handlers (e.g.,
 * process-output and process-sentinel functions.  They provide
 * extension-language access to the information about the process on which the
 * event occurred, as set up by InvokeChanBound.
 *
 * SendingProcessName is used only to support the MPX-process variable, which
 * is an obsolete way that a hook can get at the process name.  It holds the
 * name of the process that most recently invoked an event handler.  Since
 * MPX-process is a variable, as opposed to a function, it is subject to
 * change by MLisp code.  Since we can't afford to have changes show through
 * to affect the process's actual name, we have to buffer the variable, by
 * keeping its value in SendingProcessName.  This is a crock.  MPX-process
 * should go away completely, in favor of the sending-process function.
 */
extern Channel	*SendingChannel;
visible char			 SendingProcessName[60];



/* WSendingProcess returns meaningful results only within a process sentinel or
 * filter hook function.  It returns the name of the process which caused the
 * hook to be invoked.
 */
hidden WiredFunction
WSendingProcess ()
{
    register char *channame = "";

    if (SendingChannel)
	channame = ChanName (SendingChannel);

    SetResultString (channame, NOFREE);
    return (0);
}


/* WProcessOutput gets the output just received over the process channel and
 * returns it to the user as a string; this is only allowed if SendingChannel
 * is non-null, indicating that this has been invoked by a hook function
 * called by InvokeChanBound.  The latter is in turn called from
 * ChanStuffBuffer and change_msgs.
 */
hidden WiredFunction
WProcessOutput ()
{
    register int    len;
    register char  *s;

    if (SendingChannel == NULLCHAN) {
	error (Err_mchan7);
	return (0);
    }
    len = SendingChannel->ch_inputCount;
    DoMalloc (s, (char *), (len + 1), return (0), "WProcessOutput");
    Bcopy (SendingChannel->ch_inputPointer, s, len);
    s[len] = '\0';
    SetResultCString (s, len, FREE);
    return (0);
}




/***************************************************************************\
* 									    *
* 			  Sending signals to processes			    *
* 									    *
\***************************************************************************/

/* These rely on the function sig_channel defined in the channel module
 * (e.g., ptychan.c or pipechan.c).
 */

/* SignalPromptedChannel asks for a channel name and sends the given signal to
 * that channel.  The signal goes to the leader process (the process which
 * started all the others in its process group) iff "leader".
 */
hidden int
SignalPromptedChannel (sig, leader)
int sig;
boolean leader;
{
    register Channel *ch;

    if ((ch = PromptExistingChan (":_channel: ")) == NULLCHAN) {
	error (Err_notaprocess);
	return (0);
    }
    ChanSendSignal (ch, sig, leader);
    return (0);
}

hidden int
SignalPromptedSignal (leader)
{
    register char  *s = getstr (TRUE, ":_signal ");
    register        i;

    if (!s || !*s)
	return (0);
    i = SysStringToSignal (s);
    if (i >= 0)
	return (SignalPromptedChannel (i, leader));

    Sprintf (Err_buf, "\"%s\" is not a signal name", s);
    error (Err_see_errbuf);
    return (0);
}

visible int
WEOTChannel ()
{
    register Channel *ch;

    if ((ch = PromptExistingChan (":_channel: ")) == NULLCHAN)
	error (Err_notaprocess);
    else
	ChanEOT (ch);
    return (0);
}

hidden WiredFunction
WSignalToProcess ()
{
    return (SignalPromptedSignal (FALSE));
}

hidden WiredFunction
WSignalToPLeader ()
{
    return (SignalPromptedSignal (TRUE));
}

hidden WiredFunction
WIntProcess ()
{
    return (SignalPromptedChannel (SIGINT, FALSE));
}

hidden WiredFunction
WIntPLeader ()
{
    return (SignalPromptedChannel (SIGINT, TRUE));
}
hidden WiredFunction
WQuitProcess ()
{
    return (SignalPromptedChannel (SIGQUIT, FALSE));
}
hidden WiredFunction
WQuitPLeader ()
{
    return (SignalPromptedChannel (SIGQUIT, TRUE));
}
hidden WiredFunction
WKillProcess ()
{
    return (SignalPromptedChannel (SIGKILL, FALSE));
}
hidden WiredFunction
WKillPLeader ()
{
    return (SignalPromptedChannel (SIGKILL, TRUE));
}
hidden WiredFunction
WStopProcess ()
{
    return (SignalPromptedChannel (SIGTSTP, FALSE));
}
hidden WiredFunction
WStopPLeader ()
{
    return (SignalPromptedChannel (SIGTSTP, TRUE));
}
hidden WiredFunction
WContProcess ()
{
    return (SignalPromptedChannel (SIGCONT, FALSE));
}
hidden WiredFunction
WContPLeader ()
{
    return (SignalPromptedChannel (SIGCONT, TRUE));
}

/***********************************************************************\
* 								        *
* 			     Process I/O functions		        *
* 								        *
\***********************************************************************/


/* WRegionToProcess Take input from mark to dot and feed to the subprocess
 */
hidden WiredFunction
WRegionToProcess ()
{
    register Channel *ch;
    char *start;
    bufpos length;

    if ((ch = PromptExistingChan (": region-to-process ")) == NULLCHAN) {
	error (Err_notaprocess);
	return (0);
    }
    /* get the region from the current buffer as a contiguous string */
    if (GetRegion (&start, &length) == FAIL)
	return (0);
    ChanWrite (ch, start, length, NOFREE);
    return (0);
}

/* WStringToProcess sends a string to a process as input.
 */
hidden WiredFunction
WStringToProcess ()
{
    register char      *s;
    bufpos		l;
    register Channel   *ch;
    boolean free;

    if ((ch = PromptExistingChan (": string-to-process ")) == NULLCHAN) {
	error (Err_notaprocess);
	return (0);
    }

    if (interactive) {
	s = GetCStr (&l, ":_string: ");
	free = FALSE;
    } else {
	PushPfxArg (1, NoArg);
	if (StringArg (EI.Nis) == FAIL || !ResultIsString)
	    error (Err_stringexpected);
	else {
	    s    = ResultString;
	    l    = ResultLength;
	    free = ResultFree;	/* TRUE to free it when all has been sent */
	    SetResultFree (FALSE);
	}
	PopPfxArg ();
    }

    if (!Emacs_Err)
	ChanWrite (ch, s, l, free);

    return (0);
}

/* WAwaitProcessInput waits for input from the keyboard or any child process
 * or EIPC process.  The FALSE argument to ProcessEvent tells it not to
 * consider input from the terminal; such input will be buffered until
 * requested.
 */
hidden WiredFunction
WAwaitProcessInput ()
{
    (void) ProcessEvent (FALSE, FALSE);
    return (0);
}


/***************************************************************************\
* 									    *
* 		      Functions to inquire about processes		    *
* 									    *
\***************************************************************************/


/* current-process returns the name of the process that is currently being
 * considered by extension-langauge code.  This process is often used as the
 * implicit destination of signals or data.  The current process is also
 * returned by active-process when the current buffer has no associated
 * process.  When no processes are active, there is no current process, so
 * current-process returns a null string.  The first process created becomes
 * the current process until some other one is made current by
 * change-current-process.  When the current process terminates, some other
 * process, chosen at random, is made current.  Note that the notion of the
 * "current process" is solely for the benefit of extension-language code, and
 * has no other significance to the Emacs internals.
 */
hidden WiredFunction
WCurrentProcess ()
{
    char    *ret = curChannel ? ChanName (curChannel)
				   : "";
    SetResultString (ret, NOFREE);
    return (0);
}


/* active-process returns the name of the currently active process.  It is
 * defined as the name of the current buffer if is attached to an active
 * process, or the last process that was made active by
 * change-current-process.  When the active process terminates, the next
 * process in the process list becomes the active process.  If no process is
 * active, active-process returns the null string.
 */
hidden WiredFunction
WActiveProcess ()
{
    register Channel *ch;
    register char  *s;
    register int    l;

    for (ch = channelList; ch != NULLCHAN; ch = ch->ch_next)
	if (IsChanActive (ch) && (ch->ch_buffer == bf_cur))
	    break;
    if (ch == NULLCHAN)
	ch = curChannel;
    if (ch == NULLCHAN) {
	l = 0;
	s = NULL;
    } else {
	l = strlen (s = ChanName (ch));
    }
    SetResultCString (s, l, NOFREE);
    return (0);
}


/* change-current-process makes the given process be the current process.  The
 * "current process" is the one returned by current-process, or by
 * active-process if the current buffer is not a process buffer.
 */
hidden WiredFunction
WChangeCurrentProcess ()
{
    register Channel *ch;

    ch = PromptExistingChan (": change-current-process ");
    if (ch == NULLCHAN) {
	error (Err_notaprocess);
	return (0);
    }
    curChannel = ch;
    return (0);
}


/* WProcessStatus    return the process' status:
 *	-1 - not an active process
 *	 0 - a stopped process
 *	 1 - a running process
 *
 * It's tempting to make this call PromptExistingChan, but do not, because we
 * want to allow arguments that are not processes (return -1 for them).
 */
hidden WiredFunction
WProcessStatus ()
{
    register char  *name = getstr (FALSE, ": process-status (process) ");
    register Channel *ch = ChanFromName (name);
    register int    st;

    if (ch == NULLCHAN)
	st = -1;
    else if (IsChanRunning (ch))
	st = 1;
    else
	st = 0;
    SetResultInteger (st);
    return (0);
}


/* ChanDescChan returns a string identifying the system process associated
 * with the given channel.  This might be a numeric process ID (as on Unix).
 * Describes the channel itself if leader is FALSE, or of its parent
 * (actually, process group leader) if leader is TRUE.
 */
hidden int
ChanDescChan (leader)
boolean leader;
{
    register char  *name = getstr (FALSE, ":_channel name: ");
    register Channel *ch;
    char buf[MAXSHCOMLEN];

    ch = name ? ChanFromName (name) : NULL;
    if (ch) {
	SysChanDescribe (ch, buf, leader);
	SetResultString (savestr (buf), FREE);	
    }
    return (0);
}

/* WProcessID get the process id of a subprocess
 */
visible WiredFunction
WProcessID ()
{
    return (ChanDescChan (0));
}


/* WPLeaderID gets the process leader id
 */
visible WiredFunction
WPLeaderID ()
{
    return (ChanDescChan (1));
}


extern DoLstChannels ();

hidden WiredFunction
WListChannels ()
{

    return ( ListChannels (CH_ALLTYPES) );
}

hidden WiredFunction
WListProcesses ()
{
    return ( ListChannels (CH_SYSPROC) );
}


/***************************************************************************\
* 									    *
* 			     Module Initialization			    *
* 									    *
\***************************************************************************/

visible
SymsOfAsyncProc ()
{
    extern SysIntVar ProcessBufferSize;

    ProcessBufferSize = 50000;
    PopUpEIPC = TRUE;
    EnableEIPC = TRUE;

    DefStrVar ("MPX-process",		SendingProcessName);
    DefIntVar ("process-buffer-size",	&ProcessBufferSize);
    DefIntVar ("pop-up-eipc-windows",	&PopUpEIPC);
    DefIntVar ("enable-eipc",		&EnableEIPC);

    DefOperator ("start-process",	WStartProcess);
    DefOperator ("start-filtered-process",WStartFilteredProcess);
    DefOperator ("open-active-channel",	WOpenActiveChannel);
    DefOperator ("open-passive-channel", WOpenPassiveChannel);
    DefOperator ("set-channel-input-mode", WSetChannelInputMode);

    DefOperator ("sending-process",	WSendingProcess);
    DefOperator ("await-process-input",	WAwaitProcessInput);
    DefOperator ("process-output",	WProcessOutput);

    DefOperator ("region-to-process",	WRegionToProcess);
    DefOperator ("string-to-process",	WStringToProcess);

    DefOperator ("eot-process",		WEOTChannel);
    DefOperator ("int-process",		WIntProcess);
    DefOperator ("quit-process",	WQuitProcess);
    DefOperator ("kill-process",	WKillProcess);
    DefOperator ("stop-process",	WStopProcess);
    DefOperator ("continue-process",	WContProcess);
    DefOperator ("signal-to-process",	WSignalToProcess);

    DefOperator ("int-process-leader",	WIntPLeader);
    DefOperator ("quit-process-leader",	WQuitPLeader);
    DefOperator ("kill-process-leader",	WKillPLeader);
    DefOperator ("stop-process-leader",	WStopPLeader);
    DefOperator ("continue-process-leader",WContPLeader);
    DefOperator ("signal-to-process-leader",WSignalToPLeader);

    DefOperator ("change-current-process",WChangeCurrentProcess);
    DefOperator ("current-process",	WCurrentProcess);
    DefOperator ("active-process",	WActiveProcess);

    DefOperator ("process-status",	WProcessStatus);
    DefOperator ("process-id",		WProcessID);
    DefOperator ("process-leader-id",	WPLeaderID);

    DefOperator ("&list-processes",	WListProcesses);
    DefOperator ("&list-channels",	WListChannels);

    DefOperator ("set-process-filter",	WSetProcessFilter);
    DefOperator ("set-process-sentinel",WSetProcessSentinel);

    DefOperator ("start-eipc-listener",	WStartEIPCListener);
    DefOperator ("set-eipc-filter",	WSetEIPCFilter);
    DefOperator ("set-eipc-sentinel",	WSetEIPCSentinel);
}

#else /* ASYNCPROCESSES */

#   ifndef line
int             SchanDummy;	/* to keep symbol table from being empty */
#   endif

#endif /* ASYNCPROCESSES */
