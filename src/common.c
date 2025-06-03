/* common.c	functions available to all of Emacs
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Functions that are used just about everywhere, or that have no
 * other place to live.
 *
 * HISTORY
 * {1}	27-Feb-85  Mike Gallaher (mg) at unipress
 *	Created.  Moved shell from  subproc.c and  savestr from buffer.c.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

/* savestr
 *
 * Save a string in managed memory.
 *
 * Returns:	pointer to saved string in managed memory.
 *
 * recoded with pointers directly for speed (friedl at kentvax)
 */
visible char   *
savestr (s)
register char  *s;
{
    register char  *ret, *t;

    t = s;
    while (*t++)
	continue;
    DoMalloc (ret, (char *), (t - s), return (0), "savestr");
    t = ret;
    while (*t++ = *s++)
	continue;
    return (ret);
}				/* savestr */
