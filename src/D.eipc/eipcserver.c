/*
 * eipcserver.c: version 1.4 of 9/1/84
 * Emacs Name Server
 */
# ifdef SCCS
static char *___what = "@(#)eipcserver.c	1.4	9/1/84";
# endif

/* Emacs IPC name server.  This program is designed for an environment
   where there are multiple emacs sessions per machine (and even per terminal).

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
   given terminal) and the unix domain is restricted to a single machine.

   We can be invoked in one of two ways:
	emacs-ipcd
	emacs-ipcd -s
   The first of these is how /etc/inetd gets hold of us.  In this case, all
   the work of establishing the Internet domain connection with the client
   has already been taken care of.  The second case asks us to act as a full-
   fledged server, doing everything that inetd would normally do for us. */

/* N.B.: The error printouts below should probably be converted to use
   the new 4.2 syslog facilities -- there's no sensible place to send
   them to as things stand. */

#include "config.h"
#include "defs.h"
#include "eipc.h"

#if TCPconnect
#include <stdio.h>
#ifndef DEBUG
#include <sgtty.h>
#endif  /* DEBUG */
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/un.h>
#include <sys/uio.h>
#include <netdb.h>

#define EPORT	2005	/* Default used if not recorded in /etc/services */

/*
 * The two addresses we need.  We rendezvous with our client at the
 * ClientPort address and communicate with the desired emacs session
 * at the EmacsPort address.
 */
static struct sockaddr_in	ClientPort = { AF_INET };
static struct sockaddr_un	EmacsPort  = { AF_UNIX };

int	debug,
	server;

main (argc, argv)
	int	argc;
	char	**argv;
{
	register char		*cp;
	register int		listenFD,
				clientFD;
	register struct hostent	*hostp;
	register struct servent	*servp;
	char			LocalHost [32];
	int			hlen = sizeof LocalHost;

	argc--, argv++;

	/*
	 * Check for flags.
	 */
	while (argc > 0 && *(cp = *argv) == '-') {
		switch (cp[1]) {
		case 'd':	/* Turn on debugging */
			debug++;
			break;

		case 's':	/* Act as a server */
			server++;
			break;

		default:
			break;
		}
		argc--, argv++;
	}

	/*
	 * If invoked as a server, stick around forever,
	 * waiting for connections and processing them as
	 * they arrive.
	 */
	if (server) {
		/*
		 * If we haven't been invoked by /etc/inetd, go through
		 * all the work of setting up a socket to listen for
		 * connections, and wait for a client to come along.
		 */

		/*
		 * Get service port, our host address, etc.
		 */
		ClientPort.sin_port = htons (EPORT);
		servp = getservbyname ("emacs-ipc", (char *) 0);
		if (servp != NULL) {
			/*
			 * Override default port with real one.
			 */
			ClientPort.sin_port = servp->s_port;
		}
		LocalHost[0] = 0;
		(void) gethostname (LocalHost, &hlen);
		if ((hostp = gethostbyname (LocalHost)) == NULL) {
			Fprintf (stderr, "emacs-ipcd: %s: unknown host\n",
					LocalHost);
			exit (1);
		}
		Bcopy (hostp->h_addr, (char *) &ClientPort.sin_addr,
			hostp->h_length);

		/*
		 * If we're not debugging, unhook from the controlling
		 * terminal.
		 *	This is the last spot we can do it before acquiring
		 *	file descriptors we care about.
		 */
#		ifndef DEBUG
		if (!debug) {
			register int	f;

			if (fork ())
				exit (0);
			for (f = getdtablesize () - 1 ; f >= 0; f--)
				(void) close (f);
			(void) open ("/", 0);
			(void) dup2 (0, 1);
			(void) dup2 (0, 2);
			if ((f = open ("/dev/tty", 2)) >= 0) {
				(void) ioctl (f, TIOCNOTTY, 0);
				(void) close (f);
			}
		}
#		endif DEBUG

		/*
		 * Build the socket that listens for clients,
		 * bind its address, and start listening for them.
		 */
		if ((listenFD = socket (AF_INET, SOCK_STREAM, 0)) < 0) {
			perror ("emacs-ipcd: socket");
			exit   (2);
		}
		if (bind (listenFD, &ClientPort, sizeof ClientPort) < 0) {
			perror ("emacs-ipcd: bind");
			exit   (3);
		}
		listen (listenFD, 5);

		/*
		 * Main loop:
		 *	Wait for a client connection,
		 *	then process it synchronously.
		 *	(Repeat forever.)
		 */
		for ( ;; ) {
			/*
			 * Get a new client without worrying about who he is.
			 * If something goes wrong, don't sweat it, just try
			 * again.
			 */
			if ((clientFD = accept (listenFD, 0, 0)) < 0)
				continue;

			/*
			 * Process this client and then dump
			 * our connection with him.
			 */
			ProcessClientRequest (clientFD);
			(void) close (clientFD);
		}
	}
	else {
		/*
		 * We've been invoked by /etc/inetd, which has already
		 * established the connection with our client, and given
		 * it to us as descriptor 0.
		 */
		ProcessClientRequest (0);
		exit (0);
	}
}

/*
 * Read descriptor f to determine an emacs session to attach to.
 * Pass the descriptor along to that session.
 *	First cut: the client must write the leafname of the terminal
 *	to be attached to as the initial data on the descriptor.
 *	Ultimately, we want to be able to identify the user by name
 *	and accept the terminal as disambiguating information only.
 */
ProcessClientRequest (f)
	int	f;
{
	struct stat	sbuf;
	struct msghdr	m;
	struct iovec	io[1];
	int		FDs[1];
	char		ttyb[sizeof "ttyXX"];
	register int	u;

	/*
	 * Determine which session the client wants to attach to.
	 */
	if (read (f, ttyb, sizeof ttyb) != sizeof ttyb) {
		if (debug)
			perror ("emacs-ipcd: read");
		return;
	}

	/*
	 * Stash the path name leading to the desired session
	 * into the Unix domain port address.
	 */
	Sprintf (EmacsPort.sun_path, "/tmp/emacs--%s", ttyb);

	/*
	 * See whether there's any hope of connecting.
	 */
	if (  stat (EmacsPort.sun_path, &sbuf) < 0 
	   || (sbuf.st_mode & S_IFMT) != S_IFSOCK
	   ) {
		if (debug)
	   		Fprintf (stderr, "emacs-ipcd: `%s': not a socket\n",
					EmacsPort.sun_path);
		return;
	}

	/*
	 * Set up and send the datagram that passes
	 * the descriptor to the emacs session.
	 */

	if ((u = socket (AF_UNIX, SOCK_DGRAM, 0)) < 0) {
		if (debug)
			perror ("emacs-ipcd: (unix) socket");
		return;
	}

	/*
	 * Set up the message header.
	 *	We would prefer to send a null message body, since all
	 *	we really care about is passing the descriptor f along.
	 *	However, the semantics of select force us to send a nonnull
	 *	message; passing rights isn't sufficient to make a Unix
	 *	domain datagram socket select for read.
	 */
	m.msg_name		= (caddr_t) &EmacsPort;
	m.msg_namelen		= strlen (EmacsPort.sun_path) + 2;
	m.msg_iov		= io;
	m.msg_iovlen		= 1;
	m.msg_accrights		= (caddr_t) FDs;
	m.msg_accrightslen	= 1 * sizeof (int);

	io[0].iov_base	= (caddr_t) "XXX";
	io[0].iov_len	= sizeof "XXX";

	FDs[0] = f;

	if (sendmsg (u, &m, 0) < 0) {
		if (debug)
			perror ("emacs-ipcd: sendmsg");
	}

	(void) close (u);
}
#else /* TCPconnect */
int	EIPCchan_dummy;		/* to keep symbol table from being empty */
#endif /* TCPconnect */
