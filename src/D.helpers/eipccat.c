/* eipccat.c	copy stdin to Emacs IPC channel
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
 */
#include <stdio.h>
#include "config.h"
#include "defs.h"

#include "eipc.h"

extern char *getenv ();

#if EIPC

usage(prog)
char *prog;
{
    (void) fprintf (stderr, "usage:  %s [%s]\n", prog, SessionNameDescription);
    exit (1);
}

int debug;

main(argc, argv)
int argc;
char *argv[];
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

INThandler ()
{
    if (passingfd >= 0) {
	if (!pid)	/* only let the parent print this */
	    Printf ("eipccat interrupted, closing connection\n");
	EIPCclose (passingfd);
	exit (0);
    }
}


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

#else	/* EIPC */
main ()
{
    printf ("This Emacs does not support client connections\n");
    return (0);
}
#endif   /* EIPC */
