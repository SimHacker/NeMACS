/* eipcconnect.c

   Routine for attaching to an emacs session.  It's designed for an
   environment where there are multiple emacs sessions per machine (and
   even per terminal).

   The basic design is:

	client --- internet address --- emacs name server
			space			|
						|
					unix domain name space
						|
						|
					emacs session

   The emacs name server is responsible for accepting client requests
   and passing them along to the desired emacs session.  It uses the
   rights-passing feature of unix domain datagrams to take the (internet
   domain) socket it has from the client and pass it along to the emacs
   session.

   We need both address spaces because the internet address space is too
   small (it doesn't have enough port numbers to really let you specify a
   given terminal) and the unix domain is restricted to a single machine. */


#include "config.h"
#include "defs.h"

#include "eipc.h"

#if TCPconnect

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>

#include "stringdefs.h"		/* rindex */

char	*ttyname ();

#define EPORT	2005	/* Default used if not recorded in /etc/services */

/*
 * The emacs server's address.
 */
static struct sockaddr_in	ServerPort = { AF_INET };

EIPCconnect (host, term)
	char	*host,
		*term;
{
	char			tbuf [sizeof "ttyXXXX"];
	register struct hostent	*hostp;
	register struct servent	*servp;
	register int		sessionFD;
	register char		*lp;

	/*
	 * Validate and massage our second argument
	 * (specifying the emacs session's associated terminal).
	 */
	if (term == NULL || *term == 0) {
		/*
		 * If the terminal is unspecified, use the terminal
		 * associated with the calling process.  Of course,
		 * this doesn't make much sense if we won't be talking
		 * to the local host...
		 *	We assume that stderr is intact.
		 */
		term = ttyname (2);
	}
	if (term == NULL || *term == 0)
		return -1;
	if (lp = rindex (term, '/'))
		term = lp + 1;
	if (strlen (term) < sizeof tbuf)
		Strcpy (tbuf, lp ? lp + 1 : term);
	else
		return -1;

	/*
	 * Set up the server's address.
	 */

	/*
	 * First, look up the server's port.  If we can't find it,
	 * we use a default value.
	 */
	ServerPort.sin_port = htons (EPORT);
	if ((servp = getservbyname ("emacs-ipc", (char *) 0)) != NULL) {
		/*
		 * Override default port with real one.
		 */
		ServerPort.sin_port = servp->s_port;
	}

	/*
	 * Next, find the desired machine.  If we're not given a legal
	 * host as argument, we use the local host as a default.
	 */
	if ((hostp = gethostbyname (host)) == NULL) {
		char	LocalHost [32];
		int	hlen = sizeof LocalHost;

		LocalHost[0] = 0;
		(void) gethostname (LocalHost, &hlen);

		/*
		 * One last try...
		 */
		if ((hostp = gethostbyname (LocalHost)) == NULL) {
			Fprintf (stderr, "gethostbyname (%s) failed\n",
					LocalHost);
			return -1;
		}
	}
	Bcopy (hostp->h_addr, (char *) &ServerPort.sin_addr, hostp->h_length);

	/*
	 * Set up an Internet domain socket upon which to
	 * connect to the emacs server.  The server passes
	 * this socket along to the emacs session itself,
	 * so it's later used to talk to emacs.
	 */
	if ((sessionFD = socket (AF_INET, SOCK_STREAM, 0)) < 0) {
		perror ("socket");
		return -1;
	}

	/*
	 * Connect to the server and tell it which
	 * session we wish to be connected to.
	 */
	if (connect (sessionFD, &ServerPort, sizeof ServerPort) < 0) {
		perror ("connect");
		(void) close (sessionFD);
		return -1;
	}
	if (write (sessionFD, tbuf, sizeof tbuf) != sizeof tbuf) {
		perror ("write");
		(void) close (sessionFD);
		return -1;
	}

	return sessionFD;
}
#else /* TCPconnect */
int	EIPCchan_dummy;		/* to keep symbol table from being empty */
#endif /* TCPconnect */
