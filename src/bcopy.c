/* bcopy.c	    bsd library functions for non-bsd systems
 *
 * This routine moves n bytes starting at address from and deposits
 * them starting at address to
 */

bcopy (from, to, n)
register char  *from, *to;
register int    n;
{
    while (n--)
	*to++ = *from++;
}

bcmp (s1, s2, n)
register char *s1, *s2;
register int   n;
{
    while (n--)
	if (*s1++ != *s2++)
	    return (1);
    return (0);
}

bzero(s, n)
register char  *s;
register int	n;
{
    while (n--)
	*s++ = '\0';
}
