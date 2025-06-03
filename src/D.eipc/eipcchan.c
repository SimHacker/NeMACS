/* eipcchan.c
 *
 * Routines for emacs IPC in an environment where there are multiple
 * emacs sessions per machine (and even per terminal).
 *
 * The basic design is:
 *
 *	client --- internet address --- emacs name server
 *			space			|
 *						|
 *					unix domain name space
 *						|
 *						|
 *					emacs session
 *
 * The emacs name server is responsible for accepting client requests
 * and passing them along to the desired emacs session.  It uses the
 * rights-passing feature of unix domain datagrams to take the (internet
 * domain) socket it has from the client and pass it along to the emacs
 * session.
 *
 * We need both address spaces because the internet address space is too
 * small (it doesn't have enough port numbers to really let you specify a
 * given terminal) and the unix domain is restricted to a single machine.
 */

#include "config.h"
#include "defs.h"

#include "eipc.h"

#if TCPconnect

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/uio.h>
#include <netdb.h>

static struct sockaddr_un UnixPort;

/*
 * Set things up to allow other processes to connect to this emacs session.
 * Return a descriptor that can be fed to EIPCaccept for use in accepting
 * connections.  (The client argument is unused.  It's left over from
 * the single machine implementation of this function.)
 */
int
EIPCchan (client)
    int client;
{
    register int dgFD;

    /* Set up our unix domain address, keyed to our terminal name. */
    UnixPort.sun_family = AF_UNIX;
    Sprintf (UnixPort.sun_path, "/tmp/emacs--%s", TTYdeviceName);

    /* Build a socket and bind it to our address. */
    if ((dgFD = socket (AF_UNIX, SOCK_DGRAM, 0)) < 0)
	return (FAIL);

    (void) unlink (UnixPort.sun_path);
    if (bind (dgFD, &UnixPort, strlen (UnixPort.sun_path) + 2) < 0) {
	(void) close (dgFD);
	return (-1);
    }

    return (dgFD);
}

/* Parallel the accept system call, returning a file descriptor obtained
 * through fd (or -1 on error).  This routine assumes that a datagram is
 * waiting for it in fd that contains the desired descriptor in its rights
 * field.  Since unix domain datagrams don't come equipped with the sender's
 * address, we punt filling in the addr and addrlen result parameters.
 */
EIPCaccept (fd, addr, addrlen)
    int fd;
    struct socket *addr;
    int *addrlen;
{
    struct msghdr	m;
    char		buf [200];
    struct iovec	io [1];
    int			FDs [20];

    /*
     * Set up a message header for recvmsg.  There's an enormous
     * amount of setup to do...
     */
    m.msg_name		= 0;
    m.msg_namelen	= 0;
    m.msg_iov		= io;
    m.msg_iovlen	= 1;
    m.msg_accrights	= (caddr_t) FDs;
    m.msg_accrightslen	= sizeof FDs;

    io[0].iov_base	= (caddr_t) buf;
    io[0].iov_len	= sizeof buf;

    /*
     * Grab the message.  We assume that select has told us that this
     * won't block.
     */
    if (recvmsg (fd, &m, 0) < 0)
	return (FAIL);

    /* Pull out and return the descriptor. */
    if (m.msg_accrightslen > 0)
	return (m.msg_accrights[0]);
    else
	return (FAIL);
}

/*
 * Hide our unix domain entry point.  Used when we suspend this emacs session
 * and therefore aren't willing to accept new connections until we resume.
 */
EIPCsuspend ()
{
    char buf[50];

    Sprintf (buf, "/tmp/emacs--%d", getpid ());
    (void) rename (UnixPort.sun_path, buf);
}

/*
 * Unhide our unix domain entry point.  Used when we resume this emacs session
 * after previously calling EIPCsuspend.
 */
EIPCresume ()
{
    char buf[50];

    Sprintf (buf, "/tmp/emacs--%d", getpid ());
    (void) rename (buf, UnixPort.sun_path);
}

/*
 * Remove our unix domain entry point.  Used when about to terminate the
 * session.
 */
EIPCquit ()
{
    /* Our descriptor for this port will be closed when we actually exit. */
    if (UnixPort.sun_path && *UnixPort.sun_path)
	(void) unlink (UnixPort.sun_path);
}

#else /* TCPconnect */

int	EIPCchan_dummy;		/* to keep symbol table from being empty */

#endif /* TCPconnect */
