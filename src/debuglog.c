/* debuglog.c
 *
 * This module defines the function log, which is invoked by the DEBUGx
 * macros defined in debuglog.h.
 */

#include "config.h"
#include "defs.h"
#include "emalloc.h"    /* for LOGMALLOC */

#include "buffer.h"
 
/* log inserts the given string at the end of the given buffer.
 */
AppendToLog (logbuf, s)
char *logbuf, *s;
{
    register struct buffer *oldb = bf_cur;

    (void) SetBfn (logbuf);
    MD_NEEDSCKP = FALSE;
    (void) WEndOfFile ();
    InsStr (s);
    SetBfp (oldb);
}

#if LOGMALLOC			    /* defined in emalloc.h */
#include <stdio.h>

/* LogMalloc is wired into the DoMalloc, DoRealloc, and DoFree when
 * LOGMALLOC is on (see emalloc.h).  The arguments give the calling-site
 * identifier string, the address assigned to the block, its size (0 for
 * DoFree), and the name of the operation (malloc, realloc, free) as a
 * string.
 */
visible
LogMalloc (tag, addr, size, funcname)
char *addr;
unsigned long size;
char *tag, *funcname;
{
    static FILE *logfp;
    static char  buf[128];

    if (!logfp) {
	logfp = fopen (MALLOCLOGNAME, "w");
    }
    Fprintf (logfp, "%-20s0x%lx\t%ld\t%s\n", 
		    tag, addr, size, funcname);
    Fflush(logfp);
}
#endif
