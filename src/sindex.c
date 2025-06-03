/* sindex.c	search for target string within a larger string
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * sindex searches for a substring of big which matches small, and returns
 * a pointer to this substring.  Returns NULL if no matching substring is
 * found.
 */
/*LINTLIBRARY*/
/* BEWARE this function is often passed NULL pointers. */

#include "config.h"
#include "defs.h"

visible char   *
sindex (big, small)
register char  *big, *small;
{
    /* if the string ptr is null return zero (no match) */
    if (STRNULL (big))
	return ((char *) NULL);	/* {1} */

    if (STRNULL (small))	/* {1} */
	return (big);
    while (*big) {
	if (*big++ == *small) {
	    register char  *cur = big, *sp = small;

	    while ((*++sp) && (*sp == *cur++));
	    if (*sp == '\0')
		return (big - 1);
	}
    }
    return ((char *) NULL);
}
