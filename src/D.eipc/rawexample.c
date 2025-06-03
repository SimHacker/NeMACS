/* D.eipc/rawexample.c	    Example of the use of low-level Emacs IPC
 *
 * THIS PROGRAM WILL NOT WORK WITH FACTORY-CONFIGURED EMACS SESSIONS.
 *
 * This program is intended only to demonstrate the lowest-level EIPC
 * bytestream connection through which a client program can send bytes to an
 * Emacs session.  It assumes that the Emacs session has had handlers
 * installed that know what to do with the data that the client sends.
 * This example assumes that the Emacs session has an EIPC handler, installed
 * via set-eipc-hook, which executes the data as MLisp code.
 *
 * Most Emacs sessions, however, use the service-layer protocol, which
 * interprets the data as requests for access to services provided by handlers
 * within the Emacs session.  See the file eipc.ml for the description of the
 * service protocol, service.c to find out how to write a client to use it,
 * and src/D.helpers/emacsedit.c for an example.
 */

#include <stdio.h>
#include <fcntl.h>
#include "config.h"	/* to define system type */
#include "defs.h"
#include "Chan.h"	/* for PIPEcode, etc. */
#include "eipc.h"	/* for EIPCconnect et al */

char bb[] = "(Process-edit-message \"junk.c\")";

main ()
{
    static char *ttyptr = ttyname();
    int pd;
    
    if ((pd = EIPCconnect (0, ttyptr)) == -1) {
	perror (ttyptr);
	return;
    }
    EIPCwrite (pd, bb, sizeof (bb));
    while (EIPCread (pd, bb, 4) == 0)
	continue;
    bb[4] = '\0';
    Printf ("%s", bb);
    EIPCclose (pd);
}
