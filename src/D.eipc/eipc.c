/* eipc.c	Functions common to all EIPC implementations
 *
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 * Format of Emacs session name:	ttyname@host:minor
 * Examples:	    /dev/ttyp2@brillig.umd.edu
 *		    @brillig.umd.edu:0
 * 
 *  EmacsSessionName	copies into the given buffer a printable name for the
 *			Emacs session identified by the given SessionAddr.
 *
 *  EmacsSessionAddress parses the given printable name of an Emacs session
 *			and fills in the given SessionAddr with the 
 *			resulting address.
 */

#include <stdio.h>
#include <ctype.h>	    /* isdigit */

#include "config.h"
#include "defs.h"

#include "eipc.h"
#include <sys/stat.h>	    /* */

#if EIPC		    /* the whole file */

#define	BASE_PORT	4096	    /* can you say "magic number"? */
#define DEFAULT_PORT	BASE_PORT

visible
EmacsSessionName (name, s)
char *name;
SessionAddr *s;
{
    /* if it's not an absolute pathname, make it one
     */
    Sprintf (name, "%s@%s:%d", s->ttyname, s->host, s->portnum);
}

visible
EmacsSessionAddress (s, name)
SessionAddr *s;
char *name;
{
    register char *np = name, *ap;
    static char buf[200];

    if (!name || !s)
	return;

    s->ttyname = ap = buf;
    while (*np && *np != '@')
	*ap++ = *np++;
    *ap++ = '\0'; np++;

    s->host = ap;
    while (*np && *np != ':')
	*ap++ = *np++;
    *ap++ = '\0'; np++;

    s->portnum = isdigit (*np) ? atoi (np) : -1;
}


/* NodePort makes sure that the SessionAddr's portnum is set to the port
 * number assigned to that node, as determined by other information in the
 * SessionAddr.  If the portnum is not negative, that value is left alone.
 * Otherwise, the node's port number is computed from the other fields of the
 * SessionAddr (the ttyname).  If the port address cannot be given for some
 * reason, returns a default port number that is the same for all such
 * sessions.
 */
hidden
NodePort (s)
register SessionAddr *s;
{
    struct stat st;

    /* If portnum is valid, return it.
     */
    if (s->portnum >= 0)
	return;

    s->portnum = DEFAULT_PORT;

    /* Otherwise try to decide on one based on the controlling tty device.
     */
    if (!s->ttyname || *s->ttyname == '\0')
	return;
    if (stat (s->ttyname, &st) == FAIL)
	return;
    if ((st.st_mode & S_IFMT) != S_IFCHR) {
	errno = ENOTTY;
	return;
    }
    s->portnum = BASE_PORT | minor (st.st_rdev);
}

/* ResolveSessionAddress fills in the given session address as best it can.
 * If the address is completely absurd, returns FAIL.
 */
visible success
ResolveSessionAddress (s)
SessionAddr *s;
{
    char *getenv ();
    if (!s)
	return(FAIL);

    /* if we didn't get tty as an arg, use stdin
     */
    if (!s->ttyname || !*(s->ttyname)) {
	char           *ttyname ();

	if (!(s->ttyname = getenv ("EMACSEDIT_TTY")))
	    if (!(s->ttyname = ttyname (fileno (stdin))))
	        return(FAIL);
    }
    if (*s->ttyname != '/') {
	static char     abstty[MAXTTYNAMELEN];

	Strcpy (abstty, "/dev/");
	Strcat (abstty, s->ttyname);
	s->ttyname = abstty;
    }
    if (!s->host) {
	static char host[200];
	host[0] = '\0';
	s->host = host;
    }
    if (!*(s->host))
	(void) gethostname (s->host, 200);

    NodePort (s);

#if 0
    if (rhost (&s->host) == FAIL) {
	/*s->host = "erewhon";*/
    }
#endif

    return(SUCCEED);
}
#endif	    /* EIPC */
