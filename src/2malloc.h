/* 2malloc.h	interface to 2malloc package
 *
 *		Copyright(c) 1987	Unipress Software, Inc.
 *
 * This package provides a replacement for the system-supplied malloc
 * package.  It is optimized for speed on virtual memory machines where it
 * is inexpensive to allocate large blocks of memory.  It also lets us get
 * at the internals of the malloc package for statistics, and range
 * checking during debugging.  Except on systems whose own malloc is
 * hopelessly broken, there is no real reason why 2malloc must be used;
 * Emacs can almost always get along just fine with the system-supplied
 * malloc.  The exception is Xenix -- we MUST use 2malloc there because the
 * Xenix malloc (by design!!!)  cannot return blocks larger than 32k!  This
 * is not likely to be fixed as such, because it is due to the fact that
 * the argument to malloc is an int, which is 16 bits on the 80286.  See
 * 2malloc.c for the details on how it works on Xenix.
 *
 * If you suspect that 2malloc is causing problems, set NEWMALLOC
 * to FALSE in this file and recompile Emacs to use the system malloc
 * instead.
 *
 * Files that must be included before this file:
 *	config.h	to define system type
 *	defs.h		other definitions
 */

/* NEWMALLOC enables the use of the 2malloc package instead of the
 * system-supplied malloc.  Some systems have quirks that prevent us from
 * using 2malloc, so we must set this FALSE on those systems.  The most
 * serious consequence of this is that it may lead to problems in dumped
 * sessions; most malloc packages seem to be able to survive being dumped and
 * re-animated, however.  Also, the system malloc may not provide an mstats
 * function, so the memory-allocation-statistics function won't work on such
 * systems.
 *
 * 2malloc package won't work on Suns because the SunView library uses
 * memalign, which is supposed to be part of the malloc package (since it
 * presumes to know about the format of malloc'ed blocks).  Unless this
 * package is extended to include memalign, we have to use Sun's own malloc.
 *
 * RCHECK compiles in code that tries to detect misuses of malloced areas
 * (data written past the end of blocks, freeing blocks twice, freeing blocks
 * that weren't malloced to begin with, reallocing blocks that weren't
 * malloced, etc.).
 *
 * MSTATS enables code that keeps statistics on how many mallocs were done,
 * how many frees, etc.  This information is made available by the mstats
 * function, which returns a pointer to a struct mstat whose fields contain
 * the various statistics.
 *
 */

/* +++ CONFIG +++ */

#define NEWMALLOC   FALSE
#define NEWCALLOC   FALSE	    /* to use our own calloc/cfree */

#define RCHECK	    FALSE	    /* TRUE to enable range-checking */
#define MSTATS	    FALSE	    /* TRUE to enable statistics */

#define BRKCTL	    (SYS_V && SYS_XNX86 && SYS_SCO)
#define PROCTL	    (SYS_V && SYS_XNX86 && SYS_MICROSOFT)

#define LIMITWARN   (SYS_4_1 || SYS_4_2)


/* --- CONFIG --- */

/***************************  Sanity checks  ******************************/

/* power-of-two malloc package doesn't work on some systems
 */
#if MACH_SUN || MACH_APOLLO || MACH_HP9K5 || SYS_MAC
#   undef NEWMALLOC
#   define NEWMALLOC FALSE
#endif

#if MACH_HP9K3
#   undef MSTATS
#   define MSTATS   FALSE
#endif

#if RCHECK
#   undef NEWCALLOC
#   define NEWCALLOC	TRUE
#endif


#if MACH_PIXEL
#   undef LIMITWARN
#   define  LIMITWARN    FALSE
#endif

/*********************  malloc statistics structure  **********************/

#if MSTATS && NEWMALLOC
#define NSLOTS	30
struct mstats {
    /* these are continuously maintained by malloc, free, realloc */
    int noutstanding[NSLOTS];	/* mallocs - frees per category (size) */
    int nfrees;			/* total number of frees */
    int nreallocs;		/* total number of reallocs */
    int nmallocs;		/* total number of mallocs */
    /* these are filled in by mstats */
    int freeblocks[NSLOTS];	/* free blocks per category */
    long bytesalloted;		/* total bytes taken from system */
    long bytesused;		/* total bytes malloced (all categories) */
    long bytesfree;		/* total bytes free (all categories) */
};

    extern struct mstats *mstats();
#endif

