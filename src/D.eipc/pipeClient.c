/* pipeClient.c    client side of EIPC under System V Unix
 *
 * This is the other side of the foreign process handling system for use
 * with Gosling Emacs.  This routine should be loaded in with a program
 * that wants to open a connection to an Emacs session.
 *
 * Pipeconnect returns -1 for failure, and otherwise an index into a table
 * of pd pairs.  Subsequent reads and writes to the emacs session must be
 * done by calls to piperead() and pipewrite(), giving the index returned
 * by pipeconnect for the pd.  To close the connection, call pipeclose(),
 * giving again the pd.
 *
 * This is all wrapped up in defines from eipc.h, so that it ends up looking
 * like the following:
 *
 *	int pd;
 *	char reply[BIG];
 *	SessionAddr session;
 *
 *	if ((pd = EIPCconnect (session)) == FAIL)
 *		barf ("it didn't work");
 *	EIPCwrite (pd, "Hey, Emacs, you leathery wench!", 32);
 *	EIPCread (pd, reply, sizeof (reply) -1);
 *	EIPCclose (pd);
 *
 * One warning: the file descriptor returned acts exactly like one returned
 * from a pipe() call (because that's what it is mapped to...).  Hence 
 * lseek()s won't work, and if the other side closes the connection and you
 * try and write to it, SIGPIPE is generated.
 */ 

#include <stdio.h>
#include "config.h"
#include "defs.h"

#include "eipc.h"

#if EIPC && HAS_NAMEDPIPE	    /* defined in config.h */
#include <fcntl.h>
#include "stringdefs.h"


static int pd [10][2];

visible int
pipeconnect(session)
SessionAddr *session;
{
    char ttydev[25];
    int idx = 0;
    char *ttyptr;

    ttyptr = session ? session->ttyname : NULL;

    /* Find the first unused pair of pipe descriptors.  Since pd's are
     * actually file descriptors, there cannot be two 0's
     * (in fact there will probably not be any active 0's)
     */
    for (;;)
        if (!pd[idx][0] && !pd[idx][1])
	    break;
	else if (++idx > 9)
	    return (-1);

    /* Got some.  Now dump the /dev/ from the tty name. */
    ttyptr = rindex (ttyptr, '/') + 1;
    /* OK, open the emacs out pipe. */
    Strcpy (ttydev, "/tmp/");
    Strcat (ttydev, ttyptr);
    if ((pd[idx][0]=open(strcat(ttydev,"_out"), O_RDONLY | O_NDELAY, 0)) < 0)
	return (-1);

    /* So far so good.  Now open the Emacs in pipe. This should block until
     * the Emacs session pays attention to us.
     */
    Strcat (strcpy (ttydev, "/tmp/"), ttyptr);
    if ((pd[idx][1] = open (strcat (ttydev, "_in"), O_WRONLY, 0)) < 0)
	return (-1);
#if HAS_FCNTL
    else {
	int fcmd = fcntl (pd[idx][0], F_GETFL, 0);
	if (fcmd >= 0) {
	    fcmd &= ~O_NDELAY;
	    (void) fcntl (pd[idx][0],  F_SETFL, fcmd);
	}
    }
#endif

    /* If we got here, we are ok.  Return the index of the pipe pair. */
    return (idx);
}

/* A pretty little wrapper for writing on a pipe */
visible int
pipewrite (idx, buf, nbyte)
int idx;
char *buf;
unsigned nbyte;
{
    /* Make sure this is an index to a valid pipe pair */
    if (!pd[idx][0] && !pd[idx][1])
        return (-1);

    /* OK, do it. */
    return (write (pd[idx][1], buf, nbyte));
}

/* A pretty little wrapper for reading from a pipe */
visible int
piperead (idx, buf, nbyte)
int idx;
char *buf;
unsigned nbyte;
{
    /* Make sure this is an index to a valid pipe pair */
    if (!pd[idx][0] && !pd[idx][1])
        return (-1);

    /* OK, do it. */
    return (read (pd[idx][0], buf, nbyte));
}

/* Close up and mark free a pair of pipes. */
visible int
pipeclose (idx)
int idx;
{
    int rv = 0;

    /* Make sure this is an index to a valid pipe pair */
    if (!pd[idx][0] && !pd[idx][1])
        return (-1);

    /* OK, close them. Note that we cannot just return on an error here,
     * since we need to free up the descriptors.
     */
    if (close (pd[idx][0]) || close (pd[idx][1]))
	rv = -1;

    /* Mark them as free. */
    pd[idx][0] = pd[idx][1] = 0;
    
    return (rv);
}

#else
#   ifndef lint
    int	    PipeConDummy;	/* to keep symbol table from being empty */
#   endif
#endif /* HAS_NAMEDPIPE */
