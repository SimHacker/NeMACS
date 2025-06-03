/* bsdTcpListen.c	    TCP socket listener-side functions
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 * This module contains low-level functions that are specific to the Berkeley
 * TCP protocol family.  They are called upon by the general EIPC interface to
 * the bsd networking protocols, which in turn is called upon by the select
 * dispatcher in Emacs.
 *
 * OpenListenerSocket	returns the socket descriptor of a socket set up to
 *			listen on the port given by the address.  This
 *			descriptor can be given in a select mask.
 *
 * AcceptSocket		accepts a connection request made on the given
 *			listener socket, assuming that there is a request
 *			for one pending on it, as indicated by select.
 */
#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGSTDERR TRUE		/* uncomment to enable debug log */
#include "debuglog.h"

#include "eipc.h"

#if EIPC && TCPconnect
#include <fcntl.h>


/* OpenListenerSocket returns the socket descriptor of a socket set up to
 * listen on the port given by the address.  This descriptor can be given in
 * the select mask.  When select indicates that there is data available for
 * reading on it, it really means that a foreign process wants to connect to
 * it.  At that time, AcceptSocket may be called to accept the connection.
 * Returns FAIL if the socket could not be open or bound, after having
 * signaled the error via the Emacs message function.  (Such errors are not
 * considered fatal to Emacs, and won't halt MLisp code, etc.)
 */
visible int
OpenListenerSocket (laddr)
struct sockaddr_in *laddr;
{
    char on = 1;
    int sd, rv;

    sd = socket (EIPC_Family, EIPC_Type, 0);
    if (sd < 0)	{
	Sprintf (Msg_buf, "unable to get socket: %s", SysErrorString);
	message (FALSE, Msg_buf);
	DEBUG (Msg_buf);
	return (FAIL);
    }

#ifndef SO_DONTLINGER
    {
	struct linger linger;

	linger.l_onoff = 0;
	(void) setsockopt (sd, SOL_SOCKET, SO_LINGER, &linger, sizeof linger);
    }
#else
    (void) setsockopt (sd, SOL_SOCKET, SO_DONTLINGER, &on, sizeof on);
#endif
    (void) setsockopt (sd, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof on);
    (void) setsockopt (sd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);

    DoHtoNS (laddr->sin_port);
    rv = bind (sd, (struct sockaddr *) laddr, sizeof (*laddr));
    DoNtoHS (laddr->sin_port);
    if (rv < 0) {
	Sprintf (Msg_buf, "unable to bind socket: %s", SysErrorString);
	switch (errno) {
	    default:			/* perhaps do something else here? */
		message (FALSE, Msg_buf);
	    case EADDRINUSE:		/* another Emacs on this tty */
	    case EADDRNOTAVAIL:		/* should not happen */
		DEBUG (Msg_buf);
	}
	return (FAIL);
    }
    DEBUG2 ("listening on event %d  ", sd);
    (void) listen (sd, 5);

/* #ifndef NO_REHMI_KLUDGES
    fcntl (sd, F_SETFL, fcntl (sd, F_GETFL) | FNDELAY);
 #endif /* NO_REHMI_KLUDGES */

    return (sd);
}

/* AcceptSocket accepts a connection request made on the given listener
 * socket, assuming that there is a request for one pending on it, as
 * indicated by select.  Fills in the given address with the address of the
 * remote socket that made the request.  Returns an fd open on the remote
 * connection socket, or FAIL if the connection couldn't be accepted due to
 * an error in accept or because it was the wrong type of socket (wrong
 * protocol family).
 */
visible int
AcceptSocket (listener, incomingsock)
int listener;
register struct sockaddr_in *incomingsock;
{
    int		    s;
    int             socklen = sizeof (struct sockaddr_in);

    s = accept (listener, (struct sockaddr *) incomingsock, &socklen);
    DoNtoHS (incomingsock->sin_port);

    if (s == FAIL) {
	Sprintf (Msg_buf,
		"unable to accept connection on listener socket %d: %s",
		 listener, SysErrorString);
	switch (errno) {
	    default:
		message (FALSE, Msg_buf);
	    case ECONNRESET:		/* we were not quick enough... */
	    case EISCONN:		/* should not happen */
	    case EWOULDBLOCK:		/* select lied to us */
		DEBUG2 ("unable to complete socket: %s\n", Msg_buf);
	}
	return (FAIL);
    }
#if	DEBUGLOG
    {
	char  ListenerName[50], IncomingName[50];
	struct sockaddr_in laddr;

	getsockname (listener, &laddr, &socklen);

	DoNtoHS (laddr.sin_port);
	SocketName (ListenerName, &laddr);
	SocketName (IncomingName, incomingsock);
	DEBUG3 ("listener %s accepted incoming connection from %s\n",
		ListenerName, IncomingName);
    }
#endif	/* DEBUGLOG */
    if (incomingsock->sin_family != EIPC_Family) {	/* wrong family */
	(void) close (s);
	return (FAIL);
    }
    return (s);
}


#else
#   ifndef lint
int             EIPCdummy;	/* to keep symbol table from being empty */
#   endif

#endif	/* EIPC */
