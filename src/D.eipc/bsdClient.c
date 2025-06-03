/* bsdClient.c	    client side of EIPC facility
 *
 *		Copyright(c) 1987,1985	Unipress Software, Inc.
 *
 * This module implements the client side of the EIPC mechanism.
 * It should be linked in with a program that wants to open an EIPC
 * connection to an Emacs session.  (Note that most utilities won't use this
 * module directly, but will use the service protocol instead; see service.c).
 *
 *  usage:	if ((fd = EIPCopen (sessionName)) == FAIL) {
 *		    perror ("Can't connect to session");
 *		    return;
 *		}
 *
 * If EIPCopen () doesn't return -1, then it returns a valid fd.  You can
 * use this descriptor for read()s and write()s.  To close the connection,
 * just close() it.  One warning:  the file descriptor returned acts much like
 * one returned from a pipe() call.  Hence lseek()s won't work, and if the
 * other side closes the connection and you try and write to it, SIGPIPE is
 * generated.
 */

#include "config.h"
#include "defs.h"

#define SPAWN		FALSE	    /* TRUE to spawn new Emacs upon failure */

#define DEBUGSTDERR	TRUE	    /* uncomment to enable debug logging */
#include "debuglog.h"

#include "eipc.h"

#if EIPC && BSDconnect


#define	ATIME		((unsigned) 20)

int    *alrmser ();

#if BINDCLIENT
hidden int
OpenClientSocket ()
{
    int sd;
    struct sockaddr_in  client_socket;
    register struct sockaddr_in	    *caddr = &client_socket;

    /* Create a socket for our end of the connection
     */
    (void) GetClientAddress (caddr, NULL);	    /* use INADDR_ANY */

    if ((sd = socket (EIPC_Family, EIPC_Type, 0)) < 0)
	return (FAIL);

    DoHtoNS (caddr->sin_port);
    if(bind (sd, (struct sockaddr *) caddr, sizeof(*caddr)) < 0)
	return (FAIL);
    DoNtoHS (caddr->sin_port);

    return (sd);
}
#endif

hidden success
bsdconnect (sessionp)
SessionAddr *sessionp;
{
    int     sd, timer;
    SIGTYPE	(*astat) ();
    struct sockaddr_in  listener_socket;
    register struct sockaddr_in	    *lsock = &listener_socket;

#if BINDCLIENT
    sd = OpenClientSocket ();
#else
    sd = socket (EIPC_Family, EIPC_Type, 0);
#endif

    if (sd < 0)
	return (FAIL);

    /* Set up lsock to designate the port corresponding to the session
     */
    GetListenerAddress (lsock, sessionp);

    astat = signal (SIGALRM, alrmser);
    if ((timer = alarm (ATIME)) > 0)
	if ((timer -= ATIME) < 0)
	    timer = 1;

    if (connect (sd, lsock, sizeof(*lsock)) == FAIL)
	switch (errno) {
	    default: 
		perror ("connect failed: ");

	    case EINTR: 
	    case EISCONN: 
	    case ETIMEDOUT: 
	    case ECONNREFUSED: 
		(void) close (sd);
		(void) signal (SIGALRM, astat);
		alarm (timer);
		DEBUG3 ("bsdconnect: Connection failed on port %ld;%d\n",
			(long) lsock->sin_addr.s_addr, lsock->sin_port);
		return (FAIL);
	}

    DoNtoHS (lsock->sin_port);
    (void) signal (SIGALRM, astat);
    alarm (timer);

    return (sd);
}

#define NotFromEmacs	    (getenv ("EMACSEDIT_TTY") == NULL)

/* EIPCopen opens an EIPC connection to the Emacs session whose name is given.
 * If verbose is TRUE, prints messages about its progress.  If spawn is TRUE,
 * spawns a new Emacs session to talk to if one cannot be found at the given
 * address.
 */
int
EIPCopen (sessionName, verbose, spawn)
char *sessionName;
boolean verbose;
{
    int eipcd;
    char fullSession[200];
    SessionAddr session;

    EmacsSessionAddress (&session, sessionName);
    ResolveSessionAddress (&session);
    EmacsSessionName (fullSession, &session);

    if (verbose)
	Printf ("Opening EIPC connection to %s\n", sessionName, fullSession);

    eipcd = EIPCconnect(&session);

#if SPAWN
    /* If it failed, retry; maybe even start an Emacs to talk to!
     */
    if (eipcd < 0) {
	int             pid;

	if (pid = vfork ()) {
	    int             retry = 20;

	    while (--retry >= 0) {
		Printf (".");
		if ((eipcd = EIPCconnect (&session)) > 0)
		    break;
		sleep (2);
	    }
	} else if (spawn && NotFromEmacs) {
	    /* we were invoked from outside Emacs.  start one up for the
	     * EIPCconnect in the parent to talk to.
	     */
	    execlp ("emacs", "eipc", (char *) NULL);
	    (void) write (2, "No Emacs!\n", 10);
	    exit (0);
	}
    }
#endif
    return (eipcd);
}

/* ARGSUSED */

static int *alrmser (sig)
int     sig;
{
}

#else /* BSDconnect */
int EIPCchan_dummy;		/* to keep symbol table from being empty */
#endif /* BSDconnect */
