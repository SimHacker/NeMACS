/* bsd.h	    header file for EIPC code under bsd Unix
 *
 *		Copyright(c) 1988	Unipress Software, Inc.
 */

#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>

#define BINDCLIENT  FALSE
				/* TRUE to bind client sockets (in the client
				 * programs, not in Emacs servers) to a
				 * particular socket address.  If FALSE, the
				 * client socket address will be assigned at
				 * random by the system.
				 */

/* SessionAddr uniquely identifies an Emacs session.  Currently this is a
 * kludge to provide both local connections where the name of the terminal
 * device is known, and connections to other machines where the minor number
 * of the terminal device is known.  (Note that the minor number does not
 * necessarily uniquely identify a terminal on the remote system.)
 *
 * The port address corresponding to the given hostname, ttyname,
 * and portnum parameters as follows:
 *
 *		    host	ttyname	    portnum
 *		 |---------------------------------------
 * foreign host: |  hostname	dont-care   IPC port number
 *		 |
 * local host:	 |  NULL or	tty name    0
 *		 |  localhost
 */
typedef struct {
    char    *host;
    char    *ttyname;
    int	     portnum;
} SessionAddr;

#define SysSocket   struct sockaddr_in

#if BIGENDIAN
#   define DoHtoNS(h)
#   define DoNtoHS(n)
#else
#   define DoHtoNS(h)	(h) = htons (h)
#   define DoNtoHS(n)	(n) = ntohs (n)
#endif

#ifndef INADDR_LOOPBACK
#   if BIGENDIAN
#	define INADDR_LOOPBACK	0x7f000001
#   else
#	define INADDR_LOOPBACK	0x0100007f
#   endif
#endif

/* EIPC_Family identifies the protocol family used on EIPC sockets.
 */
#define EIPC_Family	AF_INET
#define EIPC_Type	SOCK_STREAM

#define DefaultSessionName	    "@localhost"
#define DefaultListenerName	    "@localhost"
#define SessionNameDescription	    "ttyname@host;port"

extern char *RAddr ();		/* Returns official host name of the given
				 * internet address, or the address in ASCII
				 * dot notation.
				 */

extern long rhost ();		/* rhost returns the internet address of the
				 * local host, and changes *nm to point to its
				 * official hostname.  This is in the system
				 * library in 4.1bsd.
				 */
#ifndef	BUFSIZ
#   define BUFSIZ   512
#endif

