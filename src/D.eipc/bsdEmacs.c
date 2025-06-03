/* bsdEmacs.c	 Emacs side of EIPC interface using Berkeley socket protocols
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 * This module is linked into the Emacs image.  It interfaces Emacs to the bsd
 * socket protocol, defining high-level socket functions that could apply to
 * many different types of sockets.  It calls upon the tcp-specific socket
 * functions in the bsdTcpXxx modules.
 *
 *  EIPCStartListener Creates a listener socket on this session's advertised
 *		    EIPC listener port.  When select indicates a connection
 *		    request on the port, the select dispatcher calls
 *		    CheckEIPCEvent to open the connection on a select'able fd.
 *
 */
#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGSTDERR TRUE		/* uncomment to enable debug log */
#include "debuglog.h"

#include "Chan.h"			/* EIPC, sflag */
#include "eipc.h"

#if 	EIPC && BSDconnect

#include "event.h"			/* for ChanEventMask, EC_Deferred */

extern NoOperation ();

/* EIPCStartListener starts a listener channel on the given session (node)
 * address, so that EIPC clients can connect to us by giving that address.
 */
visible
EIPCStartListener (sessionName)
char *sessionName;
{
    static SysSocket listenerAddr;
    char listenerName[MAXDSPLINELEN];
    SysStream listener;
    SessionAddr sessionAddr;
    char fullSessionName[MAXDSPLINELEN];
    StreamPair sp;
    
    /* sflag is FALSE if the -s flag was given on the command line.
     */
    if (!sflag)
	return;

    EmacsSessionAddress (&sessionAddr, sessionName);
    ResolveSessionAddress (&sessionAddr);

    if (GetListenerAddress (&listenerAddr, &sessionAddr) == FAIL)
	return;

    listener = OpenListenerSocket (&listenerAddr);
    if (listener == FAIL)
	return;

    /* make this socket be close-on-exec so child processes don't inherit it.
     */
#   ifdef FIOCLEX
    (void) ioctl (listener, FIOCLEX, (char *) NULL);
#   endif

    /* Create the EIPC channel buffer for this connection.
     */
    sp.sp_inStream = listener;
    sp.sp_outStream = listener;
    sp.sp_ChanIndex = listener;

    SocketName (listenerName, &listenerAddr);
    EmacsSessionName (fullSessionName, &sessionAddr);

    if (ChanStartListener (listenerName, fullSessionName, &sp) != SUCCEED) {
	(void) close (listener);
    }
}



/* AcceptEIPCConnection is invoked when a connection request is signaled for
 * the listener socket whose channel is given.  It creates a new EIPC channel
 * connected to the foreign process that made the request to the listener.
 * This returns EC_Deferred so it may be installed as the listener channel
 * class's input event handler.
 */
visible EventCode
AcceptEIPCConnection (lch)
register Channel *lch;		/* listener channel */
{
    static SysSocket client_socket;
    SysStream       ev;

    ev = AcceptSocket (lch->ch_inStream, &client_socket);

    if (ev == FAIL) {
	EnableEIPC = FAIL;
    } else if (EnableEIPC <= 0 || !sflag) { /* we do not want it now */
	(void) close (ev);
    } else {			/* create EIPC channel for new connection */
	char	sockname[50];
	StreamPair sp;

	SocketName (sockname, &client_socket);
	sp.sp_inStream = ev;
	sp.sp_outStream = ev;
	sp.sp_ChanIndex = ev;

	if (ChanStartEIPC (sockname, &sp) != SUCCEED)
	    (void) close (ev);
    }
    return (EC_Deferred);
}

/* ListenerDescribe returns a string describing this listener channel.
 */
hidden char *
ListenerDescribe (ch, desc)
Channel *ch;
char *desc;
{
    strcpy (desc, ch->ch_action);
    return (desc);
}

visible
ListenerChanClass (ch)
register Channel *ch;
{
    SetChanClass (ch, ch_Read,		AcceptEIPCConnection);
    SetChanClass (ch, ch_Describe,	ListenerDescribe);

    SetChanClass (ch, ch_Suspend,	NoOperation);
    SetChanClass (ch, ch_Resume,	NoOperation);
    SetChanClass (ch, ch_Close,		NoOperation);
    SetChanClass (ch, ch_OpenActive,	NoOperation);
    SetChanClass (ch, ch_OpenPassive,	NoOperation);
    SetChanClass (ch, ch_Write,		NoOperation);
    SetChanClass (ch, ch_CheckProc,	NoOperation);
    SetChanClass (ch, ch_GetEvent,	NoOperation);
    SetChanClass (ch, ch_CommandEventPending, NoOperation);
    SetChanClass (ch, ch_BufEventPending, NoOperation);
    SetChanClass (ch, ch_SetInputMode,	NoOperation);
}

/***************************************************************************\
* 									    *
* 			Init, Suspend, Resume, and Quit			    *
* 									    *
\***************************************************************************/

/* InitEIPC initializes the Emacs half of the EIPC mechanism.  This is called
 * once at the beginning of a session.
 *
 * When a connection closes, any write()s to it will cause a SIGPIPE to be
 * given to us.  By ignoring the signal, write() will return FAIL after
 * setting errno = EPIPE.  The relevant routines (SysChanWrite) should test
 * for this after a losing write().  In reality though, when the peer closes
 * the connection, we'll find out via select() and an error read().  Hence,
 * SysChanRead will handle things for us.
 */
visible
InitEIPC ()
{
    (void) sigset (SIGPIPE, SIG_IGN);
    EIPCStartListener (DefaultListenerName);

#ifdef lint
    /* These functions are used only by a client, not by Emacs. */
    {
	struct sockaddr_in  laddr;
	SessionAddr s;

#if BINDCLIENT
	(void) GetClientAddress (&laddr, &s);
#endif
    }
#endif
}


#else
#   ifndef lint
int             EIPCdummy;	/* to keep symbol table from being empty */
#   endif

#endif	/* EIPC */

