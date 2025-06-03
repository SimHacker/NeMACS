/* emacsedit.c	    an "editor" for use within Emacs subprocesses
 *
 *		Copyright(c) 1985, 1987	Unipress Software, Inc.
 *
 * It really does its work by passing the buck to the containing Emacs
 * via the EIPC mechanism.
 */
#include <stdio.h>
#include "config.h"
#include "defs.h"

#include "eipc.h"

#if EIPC

extern char *getenv ();

main (argc, argv)
int argc;
char *argv[];
{
    register int    eipcd;

    /* Dump our program name. */
    argc--;
    argv++;

#   define EDITSERVICE	"eipcedit"

    {
	char            buf[300];
	register char  *bp = buf;
	SIGTYPE         (*oldsig) () = signal (SIGPIPE, SIG_IGN);

	eipcd = open_svc (DefaultSessionName, EDITSERVICE);

	if (eipcd < 0) {
	    Fprintf (stderr, "%s\n", EIPC_Err_msg);
	    exit (1);
	}

	/* Now we're talking to the eipcedit service.  The eipcedit service
	 * does not return any replies of any kind.  Construct a message to
	 * the eipcedit service to pass it our command line arguments.  The
	 * eipc service handler in the Emacs will hopefully pop up a window on
	 * the file given by our first argument so the user can edit it.  When
	 * the user exits that edit (by typing ^C), the service arbiter will
	 * write a "service terminated" (250) message.  We don't bother to
	 * check exactly what it really said, but just go ahead and exit.
	 */

	/* note this doesn't really work yet for argc > 1 */
	while (argc > 0) {
	    Sprintf (bp, "%s\n", argv[0]);
	    (void) write_svc (eipcd, bp, strlen (bp));
	    argc--, argv++;
	}
	(void) read_svc (eipcd, bp, sizeof buf);
	if (close_svc (eipcd)) {
	    Fprintf (stderr, "%s\n", EIPC_Err_msg);
	    exit (1);
	}
	(void) signal (SIGPIPE, oldsig);
    }
    return (0);
}

#else /* EIPC */

main ()
{
    Printf ("emacsedit: EIPC not supported in this Emacs.\n");
    exit (1);
}
#endif /* EIPC */
