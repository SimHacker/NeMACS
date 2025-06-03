 /* srindex.c	search backwards for target string within a larger string
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * srindex searches for a substring of big which matches small, starting
 * from the end of big and searching backwards, and returns a pointer to
 * this substring.  Returns NULL string if no matching substring is found.
 */
/*LINTLIBRARY*/
/* BEWARE this function is often passed NULL pointers. */

#include "config.h"
#include "defs.h"

visible char   *
srindex (big, small)
register char  *big, *small;
{
    register char *bp, *sp;
    /* if the string ptr is null return zero (no match) */
    if (STRNULL (big))
	return ((char *) NULL);	/* {1} */
    if (STRNULL (small))	/* {1} */
	return (big + strlen(big));
    bp = big + strlen(big) -1;
    sp = small + strlen(small) -1;
    while (*bp) {
	if (*bp-- == *sp) {
	    register char  *cur = bp, *t = sp;

	    while ( t != small && (--t) && (*t == *cur--));
	    if (t == small && *t == *++cur)
		return (cur);
	}
    }
    return ((char *) NULL);
}
