/* stringdefs.h	    portable string handling functions declarations
 *
 * Files that must be included before this one:
 *	"config.h"
 */
/* Note that we provide both directions of the [r]index <-> str[r]chr
   mapping. */
#if SYS_III || SYS_V || SYS_MAC
/* USG systems */
#   if !MACH_MASSCOMP && !SYS_MAC
#	include	<string.h>			/* masscomp has no string.h */
#   else
	extern  char *strchr(), *strrchr();	/* but it does have these */
#   endif
#   define	index	    strchr
#   define	rindex	    strrchr

#else
/* non-USG systems */
#   include	<strings.h>
#   define	strchr	    index
#   define	strrchr	    rindex
#endif

extern char *sindex();	    /* defined in sindex.c.  I don't know of any
			       system that has this in its native library. */
extern char *srindex();	    /* defined in srindex.c */
