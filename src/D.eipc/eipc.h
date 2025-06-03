/* eipc.h	Definitions to select the appropriate connect code
 *
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 *
 * Using fdopen to open a standard i/o FILE on top of the descriptor
 * returned by EIPCconnect works under PTYcode and MPXcode, but not
 * PIPEcode.  It happens that the descriptor returned by EIPCconnect under
 * PTYcode and MPXcode is also a file descriptor suitable as an argument to
 * fdopen to create a stdio FILE to buffer i/o to and from the EIPC
 * channel.  However, under PIPEcode, the descriptor returned by
 * EIPCconnect is *not* a system file descriptor, but an index into a table
 * of pipe end pairs.  This index won't make sense to fdopen, because the
 * stdio library only knows how to handle real system file descriptors.
 *
 * The following are defined in mechanism-specific header files
 * (bsd.h, pipe.h).
 *
 * DefaultSessionName may be given to a client that wants to connect
 * to the user's own associated Emacs session, which will be one of the
 * following:
 *
 *	-   the session controlling the shell in which the client is running,
 *	    when an EIPC client is run in an Emacs shell window
 *
 *	-   some session owned by the current user on this local host machine,
 *	    when a client is run outside of Emacs.
 * 
 * DefaultListenerName is the address on which an Emacs session listens for
 * connection requests from clients.
 * 
 * Files that must be included before this file:
 *  config.h
 *  Chan.h	    for PIPEcode, PTYcode, etc.
 */

#ifndef EIPC
#   include "Chan.h"
#endif

#include "SysSignal.h"
#include "SysTypes.h"
#include "SysError.h"

/* +++ CONFIG +++ */

/* Select exactly one of the following IPC mechanisms.
 */
#define TCPconnect	FALSE	    /* Berkeley TCP sockets 4.3, hybrid sysv */
#define UDPconnect	FALSE	    /* not yet implemented */
#define PIPEconnect	TRUE	    /* SYS_V */
#define MPXconnect	MPXcode

/* --- CONFIG --- */


/**********************************************************************/

#define BSDconnect  (TCPconnect || UDPconnect)

#if BSDconnect
#   include "bsd.h"
#   define EIPCconnect(session)	    bsdconnect(session)
#   define EIPCread		    read
#   define EIPCwrite		    write
#   define EIPCclose		    close
#endif

#if PIPEconnect
#   include "pipe.h"
#   define EIPCconnect(session)	    pipeconnect(session)
#   define EIPCread		    piperead
#   define EIPCwrite		    pipewrite
#   define EIPCclose		    pipeclose
#endif

#if MPXconnect
#   define EIPCconnect(session)	    mpxconnect(session)
#   define EIPCread		    read
#   define EIPCwrite		    write
#   define EIPCclose		    close
#endif


/* error codes */

#define	    ESVCOPEN	512
#define	    ESVCCLOSE	513

/* public symbols */

extern char EIPC_Err_msg[];	/* service error messages left here */
extern int  EIPC_Err_code;	/* service error codes left here */
extern char *LocalHostName ();

