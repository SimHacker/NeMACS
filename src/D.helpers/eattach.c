/* eattach.c	    attach a display to an Emacs session
 *
 *		Copyright(c) 1985, 1987	Unipress Software, Inc.
 *
 */
#include <stdio.h>
#include "config.h"
#include "defs.h"

#include "eipc.h"

#if EIPC

extern char *getenv (), *ttyname ();

hidden int    svcd;

INThandler ()
{
    if (svcd >= 0) {
	Printf ("eattach interrupted, closing connection\n");
	abort_svc (svcd);
    } else {
	Printf ("eattach interrupted before connection was established\n");
    }
    exit (0);
}

main (argc, argv)
int argc;
char *argv[];
{
    register char  *term, *display, *sessionName, *tty;

    /* Dump our program name. */
    argc--;
    argv++;

    svcd = -1;

    if (argc > 0 && *argv[0] == '-') {
        Printf ("usage: eattach [display] [termtype] [session-name]\n");
        exit (1);
    }
    display	= (argc > 0) ? argv[0] : "";
    term	= (argc > 1) ? argv[1] : getenv ("TERM");
    sessionName	= (argc > 2) ? argv[2] : DefaultSessionName;

#   define SERVICE	"execute"

    /* Open a connection to the service in the Emacs session, which will see
     * us as a foreign process.
     */
    {
	char            buf[300];
	register char  *bp = buf;
	SIGTYPE         (*oldPIPE) () = signal (SIGPIPE, SIG_IGN);
	SIGTYPE		(*oldINT) () = signal (SIGINT, INThandler);


	svcd = open_svc (sessionName, SERVICE);
	if (svcd < 0) {
	    Fprintf (stderr, "%s\n", EIPC_Err_msg);
	    exit (1);
	}

	/* Now we're talking to the execute service.  Construct a message to
	 * the execute service to pass it our command line arguments.  The
	 * execute service will reply with the value returned by the
	 * expression, which we read and ignore.  When the session exits, the
	 * service arbiter will write a "service terminated" (250) message.
	 * We don't bother to check exactly what it really said, but just go
	 * ahead and exit.
	 */
        Sprintf (bp, "(create-terminal \"%s\" \"%s\")\n",
                        display, term);
        (void) write_svc (svcd, bp, strlen (bp));

	(void) read_svc (svcd, bp, sizeof buf);      /* return value */
	(void) read_svc (svcd, bp, sizeof buf);      /* farewell message */
Printf ("eattach: exiting\n");

	if (close_svc (svcd) < 0) {
	    Fprintf (stderr, "%s\n", EIPC_Err_msg);
	    exit (1);
	}
	(void) signal (SIGPIPE, oldPIPE);
	(void) signal (SIGINT, oldINT);
    }
    return (0);
}

#else /* EIPC */

main ()
{
    Printf ("eattach: EIPC not supported in this Emacs.\n");
    exit (1);
}
#endif /* EIPC */
