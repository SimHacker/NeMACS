/* bsdTcpAddr.c	    TCP addresses used by Emacs EIPC listener
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 * This module contains code common to both listeners and clients.
 * 
 * SocketName		copies into the given buffer a printable name for the
 *			given socket.  This name consists of the name of the
 *			host (possibly in "dot" notation) followed by the
 *			decimal port number.
 *
 * GetListenerAddress	fills in a given TCP address structure with the
 *			address of the socket on which the Emacs session
 *			identified by a given SessionAddr will listen for
 *			incoming EIPC connections (i.e., the session's
 *			advertised EIPC listener port).  If the given session
 *			address is NULL, GetListenerAddress returns a listener
 *			port address which may be given to OpenListenerSocket
 *			to create a socket that will listen for EIPC
 *			connections with a wildcard address (INADDR_ANY).
 *
 * Internally used functions:
 * 
 * RAddr		returns the official host name of the given internet
 *			address, or else the address in ASCII dot notation.
 *
 * rhost		returns the internet address of the local host, and
 *			changes *nm to point to its official hostname.  This
 *			is in the system library in 4.1bsd.
 */

#include "config.h"
#include "defs.h"

#include "eipc.h"

#if TCPconnect

/* GetListenerAddress sets up the sockaddr_in pointed at by the laddr
 * parameter to designate the socket on which the Emacs session identified by
 * the given SessionAddr will listen for incoming EIPC connections.  If the
 * hostname given in the SessionAddr is NULL, empty, or "localhost", quickly
 * returns a socket with the host address INADDR_LOOPBACK.
 * 
 * This is called by the client with the address of the desired server session
 * (very often from DefaultSessionName), where the host may be another
 * machine.  It is also called by the server with the SessionAddr constructed
 * from DefaultListenerName.
 * 
 * Returns
 *  SUCCEED if all goes well.
 *  FAIL    with errno set to EINVAL if given an invalid SessionAddress
 *			      ENETDOWN
 */

visible success
GetListenerAddress (laddr, s)
register struct sockaddr_in  *laddr;
register SessionAddr *s;
{
    long    iaddr = INADDR_LOOPBACK;

    if (!s || s->portnum < 0) {
	errno = EINVAL;
	return (FAIL);
    }

    /* If the hostname given is NULL, empty, or "localhost", or if it turns
     * out to be an alias for the localhost, leave the socket address (iaddr)
     * set to the address of this system.  Otherwise, set iaddr to the address
     * of the host as given.
     */
    if (s->host && *(s->host) && strcmp (s->host, "localhost") != SAME) {
	char    hostname[BUFSIZ];
	char    localname[BUFSIZ];
	char   *hostptr = hostname;
	char   *localptr = localname;
	long    liaddr;

	(void) gethostname (localname, sizeof (localname));
	Strncpy (hostname, s->host, sizeof (hostname) - 1);
	if ((iaddr = rhost (&hostptr)) == FAIL) {
	    errno = EINVAL;
	    return (FAIL);
	}
	if ((liaddr = rhost (&localptr)) == FAIL) {
	    errno = ENETDOWN;
	    return (FAIL);
	}
	if (iaddr == liaddr)	    /* if s->host was alias for localhost */
	    iaddr = INADDR_LOOPBACK;
    }

    laddr->sin_family	    = EIPC_Family;
    laddr->sin_port	    = s->portnum;
    laddr->sin_addr.s_addr  = (u_long) iaddr;

    return (SUCCEED);
}

#if BINDCLIENT

/* GetClientAddress sets up the sockaddr_in pointed at by the laddr
 * parameter to designate the address to be assigned to a client socket that
 * is to be connected to an Emacs listener socket.
 */
visible success
GetClientAddress (laddr, s)
register struct sockaddr_in  *laddr;
register SessionAddr *s;
{
#ifdef lint
    s = s;
#endif
    laddr->sin_family	    = EIPC_Family;
    laddr->sin_port	    = 0;
    laddr->sin_addr.s_addr  = (u_long) INADDR_ANY;

    return (SUCCEED);
}

#endif

/* SocketName copies into the given buffer a printable name for the given
 * socket.  This name consists of the name of the host (possibly in "dot"
 * notation) followed by the decimal port number.  This does not check the
 * length of the name; the given buffer should be at least about 50 characters
 * long.
 */
visible
SocketName (s, sock)
char *s;
struct sockaddr_in *sock;
{
#   define SOCKNAMEFMT	"%.40s/%d"

    Sprintf (s, SOCKNAMEFMT, RAddr (&sock->sin_addr), sock->sin_port);
}

/* RAddr		returns the official host name of the given internet
 *			address, or else the address in ASCII dot notation.
 */
hidden char    *
RAddr (ip)
register struct in_addr *ip;
{
    static char     host[64];
    register long   i;
    register struct hostent *h;
    struct hostent *gethostbyaddr ();

    if (h = gethostbyaddr ((char *) &ip->s_addr, sizeof ip->s_addr, AF_INET))
	return (h->h_name);
    /* The preferred way didn't work -- do it by hand. */
    i = ntohl (ip->s_addr);
    Sprintf (host, "%d.%d.%d.%d",
	    (i >> 24) & 0xff, (i >> 16) & 0xff, (i >> 8) & 0xff, i & 0xff);
    return (host);
}

/* rhost		returns the internet address of the local host, and
 *			changes *nm to point to its official hostname.  This
 *			is in the system library in 4.1bsd.
 */
hidden long
rhost (nm)
char **nm;
{
    long rv;
    static struct hostent *h;

    sethostent (1);
    h = gethostbyname (*nm);
    endhostent ();
    if (h == NULL) {
	perror ("gethostbyname");
	return (FAIL);
    }
    Bcopy (h->h_addr, (char *) &rv, h->h_length);
    *nm = h->h_name;
    return (rv);
}

#else /* TCPconnect */
int EIPCchan_dummy;		/* to keep symbol table from being empty */
#endif /* TCPconnect */
