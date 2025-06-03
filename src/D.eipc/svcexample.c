/* svcexample.c	    an example program that uses the EIPC service layer
 *
 * This program is very similar to the emacsedit helper utility supplied with
 * Emacs.  It asks an Emacs session running on the tty given by EMACEDIT_TTY
 * to edit the file whose name is given as an argument.
 *
 * It really does its work by passing the buck to the containing Emacs
 * via the EIPC mechanism.
 */
#include <stdio.h>
#include "SysSignal.h"

#include "config.h"
#include "defs.h"
#include "Chan.h"	    /* to define PIPEcode, etc, and EIPC */
#include "eipc.h"

#if EIPC

extern char *getenv ();

main (argc, argv)
int argc;
char *argv[];
{
    register char  *term;
    register int    eipcd;
    int             NotFromEmacs;

    /* Dump our program name. */
    argc--;
    argv++;

    /* It would be aesthetically nicer to be passed this as an argument,
       but the programs that call us aren't prepared to pass it that way. */
    term = getenv ("EMACSEDIT_TTY");

    NotFromEmacs = (term == NULL);	/* assume that if EMACSEDIT_TTY is
					   not defined, that we were not
					   invoked from an Emacs shell
					   window. */

    /* if we didn't get tty from the environment, use stdin */
    if (!term || !*term) {
	char           *ttyname ();

	term = ttyname (0);
    }
    /* if it's not an absolute pathname, make it one */
    if (*term != '/') {
	static char     absterm[20];

	Strcpy (absterm, "/dev/");
	Strcat (absterm, term);
	term = absterm;
    }
    eipcd = EIPCconnect (0, term);
    if (eipcd < 0) {
	int             pid = vfork ();
	int             retry = 20;

	if (pid) {
	    while (--retry >= 0) {
		if ((eipcd = EIPCconnect (0, term)) > 0)
		    break;
		sleep (2);
	    }
	    if (eipcd < 0)
		exit (0);
	} else if (NotFromEmacs) {
	    /* we were invoked from outside Emacs.  start one up for the
	       EIPCconnect in the parent to talk to. */
	    execlp ("emacs", "emacsedit", (char *) NULL);
	    (void) write (2, "No Emacs!\n", 10);
	    exit (0);
	}
    }
#define EDITSERVICE	"eipcedit"

    /* We have a connection to the Emacs session, which will see us as an
       foreign process. */
    {
	char            buf[300];
	register char  *bp = buf;
	SIGTYPE         (*oldsig) () = signal (SIGPIPE, SIG_IGN);

	if (open_svc (eipcd, EDITSERVICE)) {
	    Fprintf (stderr, "Error starting %s service: %s\n",
		     EDITSERVICE, EIPC_Err_msg);
	    exit (1);
	}

	/* Now we're talking to the eipcedit service.  The eipcedit service
	   does not return any replies of any kind.  Construct a message to
	   the eipcedit service to pass it our command line arguments.  The
	   eipc service handler in the Emacs will hopefully pop up a window
	   on the file given by our first argument so the user can edit it.
	   When the user exits that edit (by typing ^C), the service
	   arbiter will write a "service terminated" (250) message.  We
	   don't bother to check exactly what it really said, but just go
	   ahead and exit.
	 */

	/* note this doesn't really work yet for argc > 1 */
	while (argc > 0) {
	    Sprintf (bp, "%s\n", argv[0]);
	    (void) write_svc (eipcd, bp, strlen (bp));
	    argc--, argv++;
	}
	(void) read_svc (eipcd, bp, sizeof buf);
	if (close_svc (eipcd)) {
	    Fprintf (stderr, "Error closing %s service: %s\n",
		     EDITSERVICE, EIPC_Err_msg);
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
