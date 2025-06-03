/* eipcclient.c	    conglomeration of eipccat.c, emacsedit.c, and eattach.c 
 *
 *		Copyright(c) 1985, 1987, 1988  Unipress Software, Inc.
 *		(AJ Broderic 18-Oct-1988)
 *
 * -------------------------------------------------------------------------
 * eipccat.c	copy stdin to Emacs IPC channel
 *
 *		Copyright(c) 1985, 1987	Unipress Software, Inc.
 *
 *  usage:  eipccat [-h host ttyminor] [ttyname]
 *		host = name of target host
 *		ttyminor = minor of target tty
 *
 * If -h switch given, expects next two args to be host name and minor
 * number of the target tty device.  If ttyname given, connects to that tty
 * on the local system.  If ttyname is not given, defaults to EMACSEDIT_TTY
 * (for use in shell windows) or 
 * In case you couldn't tell, this is a remarkable crock...  but it will
 * get better.
 *
 * -------------------------------------------------------------------------
 * eattach.c	    attach a display to an Emacs session
 *
 *		Copyright(c) 1985, 1987	Unipress Software, Inc.
 *
 * -------------------------------------------------------------------------
 * emacsedit.c	    an "editor" for use within Emacs subprocesses
 *
 *		Copyright(c) 1985, 1987	Unipress Software, Inc.
 *
 * It really does its work by passing the buck to the containing Emacs
 * via the EIPC mechanism.
 *
 */

#include <stdio.h>
#include <string.h>
#include "config.h"
#include "defs.h"
#include "stringdefs.h"
#include "eipc.h"

#if EIPC

extern char *getenv (), *ttyname ();

hidden int   svcd;
hidden int   debug;
hidden char *given_progname;

static char *choices[] = {
    "emacsedit",
    "eattach",
    "eipccat",
    "eipcclient",
};


/* OpenService and CloseService set up and take down the given service in the
 * given server (session).  These should surround service-specific transaction
 * code.  These use the global svcd to hold the service descriptor; it is
 * set by OpenService, and may be used by the service-specific code in
 * between.
 */
#define OpenService(sessionName, serviceName); \
    svcd = -1;\
    { \
	SIGTYPE         (*oldPIPE) () = signal (SIGPIPE, SIG_IGN); \
	SIGTYPE		(*oldINT) () = signal (SIGINT, INThandler); \
	svcd = open_svc (sessionName, serviceName); \
	if (svcd < 0) { \
	    Fprintf (stderr, "%s\n", EIPC_Err_msg); \
	    exit (1); \
	}

#define CloseService() \
	if (close_svc (svcd)) { \
	    Fprintf (stderr, "%s\n", EIPC_Err_msg); \
	    exit (1); \
	} \
	(void) signal (SIGINT, oldINT); \
	(void) signal (SIGPIPE, oldPIPE); \
    }


/* INThandler is installed as the SIGINT action for eipc utilities that want
 * to cleanly abort the service when the user types ^C.
 */
hidden
INThandler ()
{
    if (svcd >= 0) {
	Printf ("%s interrupted, closing connection\n",given_progname);
	abort_svc (svcd);
    } else {
	Printf ("%s interrupted before connection was established\n",
		given_progname);
    }
    exit (0);
}

main (argc,argv)
int argc;
char *argv[];
{
#define SAME	0
    int swv, lpv;		  /* switch variable, loop variable */

    given_progname = argv[0];      /* do something with rindex here! */
    for (lpv = 0; lpv < 4; lpv++) {
	if (strcmp(given_progname,choices[lpv]) == SAME) 
	    /* barfs on full path name -AJB */
	    /* rindex should fix ? */
	    swv = lpv;
    }

    switch (swv) {
	case 0: /* emacsedit */
	    printf("New Emacsedit!\n");
	    emacsedit(argc,argv);
	    break;
	case 1: /* eattach */
	    printf("New Eattach!\n");
	    eattach(argc,argv);
	    break;
	case 2: /* eipccat */
	    printf("New Eipccat!\n");
	    eipccat(argc,argv);
	    break;
	case 3: /* eipcclient */
	    printf(
    "eipcclient: This should be ln'ed to eattach, emacsedit and eipccat.\n");
	    break;
    }
}

/***********************************************************************\
*                                                                       *
* 				   emacsedit                            *
*                                                                       *
\***********************************************************************/

emacsedit (argc, argv)
int argc;
char **argv;
{
    char *sessionName = DefaultSessionName;
    char *serviceName =	"eipcedit";

    /* Dump our program name. */
    argc--;
    argv++;

    OpenService (sessionName, serviceName);
    {
	char            buf[300];
	register char  *bp = buf;

	/* Now we're talking to the eipcedit service.  The eipcedit
	 * service does not return any replies of any kind.  Construct a
	 * message to the eipcedit service to pass it our command line
	 * arguments.  The eipc service handler in the Emacs will
	 * hopefully pop up a window on the file given by our first
	 * argument so the user can edit it.  When the user exits that
	 * edit (by typing ^C), the service arbiter will write a "service
	 * terminated" (250) message.  We don't bother to check exactly
	 * what it really said, but just go ahead and exit.
	 */

	/* note this doesn't really work yet for argc > 1 */
	while (argc > 0) {
	    Sprintf (bp, "%s\n", argv[0]);
	    (void) write_svc (svcd, bp, strlen (bp));
	    argc--, argv++;
	}
	(void) read_svc (svcd, bp, sizeof buf);
    }
    CloseService ();
    return (0);
}

/***********************************************************************\
*                                                                       *
* 				    eattach                             *
*                                                                       *
\***********************************************************************/

eattach (argc, argv)
int argc;
char **argv;
{
    register char  *term, *display, *tty;
    char *sessionName;
    char *serviceName = "execute";

    /* Dump our program name. */
    argc--;
    argv++;

    if (argc > 0 && *argv[0] == '-') {
        Printf ("usage: eattach [display] [termtype] [session-name]\n");
        exit (1);
    }
    display	= (argc > 0) ? argv[0] : "";
    term	= (argc > 1) ? argv[1] : getenv ("TERM");
    sessionName	= (argc > 2) ? argv[2] : DefaultSessionName;

    OpenService (sessionName, serviceName);
	{
	    char            buf[300];
	    register char  *bp = buf;

	    /* Now we're talking to the execute service.  Construct a message
	     * to the execute service to pass it our command line arguments.
	     * The execute service will reply with the value returned by the
	     * expression, which we read and ignore.  When the session exits,
	     * the service arbiter will write a "service terminated" (250)
	     * message.  We don't bother to check exactly what it really said,
	     * but just go ahead and exit.
	     */
	    Sprintf (bp, "(create-terminal \"%s\" \"%s\")\n",
			    display, term);
	    (void) write_svc (svcd, bp, strlen (bp));

	    (void) read_svc (svcd, bp, sizeof buf);  /* return value */
	    (void) read_svc (svcd, bp, sizeof buf);  /* farewell message */
	    Printf ("eattach: exiting\n");
	    
	}
    CloseService ();
    return (0);
}


/***********************************************************************\
*                                                                       *
* 				  eipccat                               *
*                                                                       *
\***********************************************************************/

eipccat (argc, argv)
int argc;
char **argv;
{
    char *prog, *sessionName = DefaultSessionName;
    int fd;

    debug = 0;
    prog = *argv++;
    while (--argc > 0) {
	if ((*argv)[0] == '-') {
	    switch ((*argv)[1]) {
		case 'd':
		    debug++;
		    break;
		default:
		    usage (prog);
		    break;
	    }
	} else
	    sessionName = *argv;
	argv++;
    }    

    fd = EIPCopen (sessionName, debug, FALSE);

    if (fd < 0) {
	perror("EIPCconnect failed");
	exit(1) ;
    }
    pass (fd);
    EIPCclose (fd);
}
 
#ifndef BUFSIZ
#   define BUFSIZ   512
#endif

#define EndsTextLine(c)	    ((c) == '\n')

hidden int passingfd, pid;

pass (fd)
int fd;
{
    passingfd = fd;

    (void) signal (SIGINT, INThandler);
    
    if (pid = fork ()) {	/* child */
	FILE *remotefp = fdopen (fd, "r");
	char c;

	while ((c = getc (remotefp)) != EOF)
	    Putchar (c);
    } else {		/* parent */
	register char c;
	char *p, buf[BUFSIZ];

	p = buf;
	while ((c = getchar()) != EOF) {
	    *p++ = c;
	    if (!EndsTextLine (c))
		continue;

	    if (EIPCwrite (fd, buf, p - buf) <= 0) {
		perror("EIPCwrite failed");
	    }
	    p = buf;
	}
    }
}

usage (prog)
char *prog;
{
    (void) fprintf (stderr, "usage:  %s [%s]\n", prog, SessionNameDescription);
    exit (1);
}


#else /* EIPC */

main ()
{
    Printf ("%s: EIPC not supported in this Emacs.\n",argv[0]);
    exit (1);
}

#endif /* EIPC */
