/* tcpport.c	    TCP port used by Emacs EIPC listener
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 * EmacsPort returns the number of the TCP port on which the Emacs session
 * running on the given terminal will listen for EIPC connection requests.
 * If the port cannot be determined for some reason, returns -1.
 *
 */

#define	IPPORT_EMACS	4096

#include "config.h"
#include "defs.h"

#if BSDconnect
#include "SysError.h"

#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>


#define DEFAULT_PORT	IPPORT_EMACS + 17   /* can you say "magic number"? */

visible success
EmacsPort (ttyptr)
char *ttyptr;
{
    struct stat st;

    if (!ttyptr || *ttyptr == '\0')
	return (DEFAULT_PORT);

    if (stat (ttyptr, &st) == FAIL)
	return (DEFAULT_PORT);
    if ((st.st_mode & S_IFMT) != S_IFCHR) {
	errno = ENOTTY;
	return (DEFAULT_PORT);
    }
    return (IPPORT_EMACS | minor (st.st_rdev));
}

#else /* BSDconnect */
int EIPCchan_dummy;		/* to keep symbol table from being empty */
#endif /* BSDconnect */
