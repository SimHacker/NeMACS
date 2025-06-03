/* simil.c      program to compute the similarity of two strings
 *
 *	Copyright (c) 1988 by UniPress Software, Inc.
 *
 * simil (s1, s2)	returns integer between 0 and 100 that indicates the
 *			degree of similarity between the two strings.  0
 *			means that the strings have nothing in common, 100
 *			means they are exactly alike.
 */

#include <stdio.h>
#include "config.h"
#include "defs.h"

hidden int
compt (t1, t2, x, y)
char *t1, *t2;
int x, y;
{
    char *b1, *b2, *e1, *e2;	/* begin/end of strings */
    int count;			/* chars processed */

    if (!(count = compare (t1, t2 ,x, y, &b1, &b2, &e1, &e2)))
	return (0);

    count += compt (t1, t2, b1 - t1, b2 - t2)
	     + compt (e1, e2, x - (e1 - t1), y - (e2 - t2));
    return (count);
}

hidden int
compare (s1, s2, n, m, q1, q2, r1, r2)
char *s1, *s2, **q1, **q2, **r1, **r2;
int n, m;
{
    char *p1, *p2, *oldp1, *oldp2;
    int newm, count, big_count, small;

    if (n <= 0 || m <= 0)
	    return (0);
    small = n > m ? m : n;
    big_count = 0;
    for (p1 = s1; 0 < n; ++p1, --n) {	/* n can become negative!! */
	p2 = s2;			/* reset each time into loop */
	newm = m - big_count ;	/* ditto */
	oldp1 = p1;
	for (oldp2 = p2; 0 < newm; p2 = ++oldp2, --newm) {
	    count = 0;
	    for (; *p1 && (*p1 == *p2); p1++, p2++)
		++count;
	    if (big_count < count) {
		    *q1 = p1 - count;
		    *q2 = p2 - count;
		    *r1 = p1;
		    *r2 = p2;
		    big_count = count;
		    n -= big_count;
	    }
	    p1 = oldp1;
	}
    }
    return (big_count > small ? small : big_count);
}

visible int
simil (s1, s2)
char *s1, *s2;
{
    int score, total;		/* chars that match, total chars */
    char *b1, *b2, *e1, *e2;	/* begin/end of strings that match */
    int n, m;			/* string lengths */
    int compare();

    if (!s1 || !s2 || !*s1 || !*s2)
    return (0);
    total = (n = strlen (s1)) + (m = strlen (s2));
    if (!(score = compare(s1, s2, n, m, &b1, &b2, &e1, &e2)))
    return (0);
    score += compt (s1, s2, b1 - s1, b2 - s2)
	     + compt (e1, e2, n - (e1 - s1), m - (e2 - s2));
    return ((score * 200)/total);
}

