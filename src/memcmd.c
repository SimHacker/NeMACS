/* memcmd.c	memory allocation commands
 *
 *		Copyright(c) 1987	Unipress Software, Inc.
 */

#include "config.h"
#include "defs.h"

#include "2malloc.h"

#include "buffer.h"

#include "exob.h"		/* for DefOperator */

#if MSTATS			/* the whole file */

/********************  display malloc statistics  *************************/

#   define BPrintf3(fmt,a,b)	if (NLINT) { \
	Sprintf (line, fmt, a, b); \
	InsStr(line); } else

#   define BPrintf4(fmt,a,b,c)	if (NLINT) { \
	Sprintf (line, fmt, a, b, c); \
	InsStr(line); } else

#   define BPrintf5(fmt,a,b,c,d)	if (NLINT) { \
	Sprintf (line, fmt, a, b, c,d); \
	InsStr(line); } else

#   define BPrintf8(fmt,a,b,c,d,e,f,g)	if (NLINT) { \
	Sprintf (line, fmt, a, b, c,d,e,f,g); \
	InsStr(line); } else


#if NEWMALLOC

/* 2malloc mstats version
 *
 * InsMStats inserts into the current buffer a printed representation of
 * the statistics returned by the malloc package's mstats function.  Prints
 * two sets of numbers, one showing the length of the free list for each
 * size category, the second showing the number of mallocs - frees for each
 * size category.
 */
hidden
InsMStats ()
{
#   define tenthsep(x)	((((x) + 1) % 10) == 0 ? "\n\t" : "")
    register struct mstats   *ms = mstats ();
    register int 	i;
    char		line[150];

    InsStr ("Memory allocation statistics\nfree:\t");
    for (i = 0; i < NSLOTS; i++) {
	BPrintf3 ("%5d%s", ms->freeblocks[i], tenthsep (i));
    }
    BPrintf5 (line, "frees+reallocs = %5d+%5d = %5d\nused:\t",
	 ms->nfrees - ms->nreallocs, ms->nreallocs, ms->nfrees);
    for (i = 0; i < NSLOTS; i++) {
	BPrintf4 (line, "%5d%s", ms->noutstanding[i], tenthsep (i));
    }
    Bprintf8 (line, "mallocs+reallocs = %5d+%5d = %5d\n\n\
Total bytes used+free = %ld+%ld = %ld     total alloted = %ld\n",
	ms->nmallocs - ms->nreallocs, ms->nreallocs, ms->nmallocs,
	(long) ms->bytesused, (long) ms->bytesfree,
        (long) (ms->bytesused+ms->bytesfree), (long) ms->bytesalloted);
    return (0);
}
#else

#include "malloc.h" 

/* System V mallinfo version.
 *
 * InsMStats inserts into the current buffer a printed representation of
 * the statistics returned by the malloc package's mstats function.  Prints
 * two sets of numbers, one showing the length of the free list for each
 * size category, the second showing the number of mallocs - frees for each
 * size category.
 */
hidden
InsMStats ()
{
    struct mallinfo	mi;
    char		line[150];

    mi = mallinfo ();
    InsStr ("Memory allocation statistics\n");
    BPrintf3 ("%8d\t%s\n", mi.arena,	 "total space in arena");
    BPrintf3 ("%8d\t%s\n", mi.ordblks,   "number of ordinary blocks");
    BPrintf3 ("%8d\t%s\n", mi.smblks,    "number of small blocks");
    BPrintf3 ("%8d\t%s\n", mi.hblks,	 "number of holding blocks");
    BPrintf3 ("%8d\t%s\n", mi.hblkhd,    "space in holding block headers");
    BPrintf3 ("%8d\t%s\n", mi.usmblks,   "space in small blocks in use");
    BPrintf3 ("%8d\t%s\n", mi.fsmblks,   "space in free small blocks");
    BPrintf3 ("%8d\t%s\n", mi.uordblks,  "space in ordinary blocks in use");
    BPrintf3 ("%8d\t%s\n", mi.fordblks,  "space in free ordinary blocks");
    BPrintf3 ("%8d\t%s\n", mi.keepcost,  "cost of enabling keep option");

#if MACH_SUN /* more properly, SYS_SUNOS, but we don't have that option */
    BPrintf3 ("%8d\t%s\n", mi.mxfast,    "max size of small blocks");
    BPrintf3 ("%8d\t%s\n", mi.nlblks, 
			 "number of small blocks in a holding block");
    BPrintf3 ("%8d\t%s\n", mi.grain,	 "small block rounding factor");
    BPrintf3 ("%8d\t%s\n", mi.uordbytes,
			 "space (including overhead) allocated in ord. blks");
    BPrintf3 ("%8d\t%s\n", mi.allocated,
			 "number of ordinary blocks allocated");
    BPrintf3 ("%8d\t%s\n", mi.treeoverhead,
			 "bytes used in maintaining the free tree");
#endif

    return (0);
}

#endif

hidden WiredFunction
WMemoryAllocationStatistics ()
{
    if (interactive)
	UseTypeoutWindow ("Memory Allocation Stats", InsMStats);
    else
	(void) InsMStats ();
    return (0);
}

hidden WiredFunction
WMemoryInUse ()
{

    struct mallinfo	mi;

    mi = mallinfo ();
    SetResultInteger (mi.uordblks);
    return (0);
}

visible SysIntVar LogMallocs;	    /* used only when LOGMALLOC is on */

visible
SymsOfMemCmd ()
{
    DefIntVar ("log-mallocs",			&LogMallocs);

    DefOperator ("memory-allocation-statistics", WMemoryAllocationStatistics);
    DefOperator ("memory-in-use",		WMemoryInUse);
}
#else	/* MSTATS */

SymsOfMemCmd () { }

#endif	/* MSTATS */

