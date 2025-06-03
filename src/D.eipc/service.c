/* service.c	    foreign-process side of eipc service level
 *
 *  open_svc	open service on an EIPC channel established by EIPCconnect
 *  close_svc	close service opened by open_svc
 *  abort_svc	abort service (terminate connection immediately)
 *  read_svc	read a string of bytes from the service
 *  write_svc	write a string of bytes to the service
 *
 * If one of these functions incurs an error, it sets the global variable
 * EIPC_Err_code to the integer code of the error, with the corresponding
 * printable message in the char array EIPC_Err_msg.
 * The error codes are:
 *
 *	ESVCOPEN
 *	ESVCCLOSE
 */

#include "config.h"	    /* to define system type */
#include "defs.h"
#include "SysError.h"
#include "eipc.h"

char EIPC_Err_msg[133];	    /* service error messages left here by open_svc */
int  EIPC_Err_code;	    /* service error code left here */


/* open_svc connects to the Emacs session named by sessionName and asks it to
 * open the service named by svc.  It returns an integer identifying the
 * service connection that may be given to read_svc, write_svc, abort_svc, and
 * close_svc.  For the service connection to be completed properly, the remote
 * session must first have an active EIPC arbiter (see eipc.ml) and must have
 * loaded the package that defines the particular service itself (e.g., see
 * eipcedit.ml).
 * 
 * When the connection is completed, the session sends some informational
 * (211) messages followed by a "send service name" message (220).  We send it
 * the name of the service we want.  If it is not a service that the Emacs
 * recognizes, it replies with an "unknown service" (502) message and waits
 * for us to send another service name.  If it is a valid service, it starts
 * it and sends us a "service starting" (350) message.  Thereafter, all bytes
 * sent on the EIPC channel is received and processed by the service.  It is
 * up to the service to decide when to terminate the connection; the EIPC
 * arbiter has no more to do with it.
 *
 *  Errors:	ESVCOPEN    The session could not start the service for some
 *			    reason.  Most often this is due to an access
 *			    restriction or that the session does not have the
 *			    service loaded.  The explanation sent by EIPC arbiter
 *			    is available in EIPC_Err_msg.
 */
visible int
open_svc (sessionName, svc)
char   *sessionName;
char   *svc;		/* name of service to open */
{
    char            buf[300];
    register char  *bp = buf;
    int		    cc;
    int		    eipcd;

    eipcd = EIPCopen (sessionName, FALSE, FALSE);

    if (eipcd < 0) {
	Sprintf (EIPC_Err_msg, "Couldn't connect to session %s: %s",
	    sessionName, SysErrorString);
	exit (1);
    }

    /* skip everything until "send service name" message (i.e., ignore the
     * informational messages)
     */
    do {
	read_svc (eipcd, bp, sizeof buf);
    } while (!(bp[0] == '2' && bp[1] == '2'));

    /* send the service name */
    Sprintf (bp, "%s\n", svc);
    (void) write_svc (eipcd, bp, strlen (bp));
    cc = read_svc (eipcd, bp, sizeof buf);
    bp[cc] = '\0';
    if (bp[0] != '3') {		/* if the reply was not service starting */
	Sprintf (EIPC_Err_msg, "Error starting service %s: %s", svc, bp);
	EIPC_Err_code = ESVCOPEN;
	return (FAIL);
    }
    return (eipcd);
}


/* close_svc terminates the service connection in an orderly manner.
 */
close_svc (eipcd)
int	eipcd;		/* descriptor for eipc channel */
{
#if 1
    EIPCclose (eipcd);	/* take the easy way out for now */
#else
    EIPCread (eipcd, bp, sizeof (buf));
    if (bp[0] != '2') {	/* if the reply was not success */
	if (strlen (bp) > 4)
	    return (ESVCCLOSE);
    }
#endif
    return (0);
}


/* abort_svc terminates the service connection immediately, without any
 * handshaking with the remote side.
 */
abort_svc (eipcd)
int eipcd;
{
    EIPCclose (eipcd);
}


/* write_svc writes a string of bytes to a remote service on the connection
 * previously opened by open_svc.
 */
write_svc (eipcd, bp, count)
int	eipcd;
char   *bp;
int	count;
{
    int rv = EIPCwrite (eipcd, bp, count);
    return (rv);
}


/* read_svc read a string of bytes from a remote service on the connection
 * previously opened by open_svc.
 */
read_svc (eipcd, bp, count)
int	eipcd;
char   *bp;
int	count;
{
#if PIPEcode
    int rv = 0;
    
    do {
	EIPCread (eipcd, bp+rv, 1);
    } while (*(bp+rv++) != '\n' && rv < count);
    *(bp+rv) = '\0';
#else
    int rv = EIPCread (eipcd, bp, count);
#endif
    return (rv);
}

