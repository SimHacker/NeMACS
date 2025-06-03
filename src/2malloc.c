/* 2malloc.c	nee @(#)nmalloc.c 1 (Caltech) 2/21/82
 *
 * This is a very fast storage allocator.  It allocates blocks of a small 
 * number of different sizes, and keeps free lists of each size.  Blocks
 * that don't exactly fit are passed up to the next larger size.  In this 
 * implementation, the available sizes are (2^n)-4 (or -16) bytes long.
 * This is designed for use in a program that uses vast quantities of
 * memory, but bombs when it runs out.  To make it a little better, it
 * warns the user when he starts to get near the end.
 *
 *   June 84, ACT: modified rcheck code to check the range given to malloc,
 *  		   rather than the range determined by the 2-power used.
 *   Nov 83, Mike@BRL, Added support for 4.1C/4.2 BSD.
 *   20 Jun 1983 ACT: strange hacks for Emacs
 *
 *   26-Jun-86 Ted Lemon @ New Media Graphics
 *		made Xenix/286 version use brkctl(), which allows
 *		allocation of exactly 32768 bytes.
 *   15-Feb-86	Mike Gallaher @ Unipress Software
 *		extensively reorganized, macroized system-dependent code,
 *		cleaned up morecore and malloc.
 */

#include "config.h"
#include "defs.h"

#include "2malloc.h"
#include "emalloc.h"

#if SYS_MAC
#   include <MemMgr.h>
#endif

/***********************************************************************\
* 								        *
* 		     		2malloc					*
* 								        *
\***********************************************************************/


/* These define the names given to the various entry points in the 2malloc
 * package, according to the size of block they are to handle.  Setting
 * LMALLOC TRUE generates a 2malloc that handles blocks whose size is specified
 * by a 32-bit (long) quantity; setting it FALSE generates a 2malloc that
 * handles blocks up to 64k.  This only makes a differents on machines whose
 * int size is different from their long size.
 *
 * quantities of type msize hold the size of blocks that a client may
 * allocate.  It is the type of the size argument to malloc and realloc.
 */
#if LMALLOC
#   define MALLOC	lmalloc
#   define REALLOC	lrealloc
#   define CALLOC	lcalloc
#   define FREE		lfree
#   define CFREE	lcfree
#   define BCOPY	lbcopy
#   define msize	unsigned long
#else
#   define MALLOC	malloc
#   define REALLOC	realloc
#   define CALLOC	calloc
#   define FREE		free
#   define CFREE	cfree
#   define BCOPY	bcopy
#   define msize	unsigned int
#endif



#if NEWMALLOC

#if	BRKCTL || PROCTL
#   include <sys/brk.h>
    char    *brkctl();
#endif

#if	PROCTL
#include <sys/proctl.h>
#endif


/**********************  memory limit warning  ***************************/

/* This malloc package tries to ask the operating system how much memory is
   available to the user process in which it is running, and generates
   warnings when certain fractions of that limit have been exhausted.
   Not all systems support this feature.

   malloc and realloc issue blocks that are carved out of a larger block
   that is allocated from the operating system by the function morecore,
   which is the only thing that calls directly upon the operating system's
   memory allocation primitives (sbrk, proctl, brkctl, etc.).  When limit
   checking is enabled, morecore invokes CheckLimit to see if the process's
   memory limit is about to be exceeded.

    InitLimit	    is called at startup.  It arranges that CheckLimit shall
		    ask the system afresh how much memory is available, and
		    clears previous ideas about whether limits have been
		    exceeded.

    RecordForLimit  records that the process has allocated the given number of
		    bytes in addition to those it has already allocated.  The
		    count thus maintained is checked by CheckLimit against
		    the total number of bytes potentially available to the
		    process.

    CheckLimit	    is called just before asking the system for more memory.
		    It checks the number of bytes already allocated, as told
		    to RecordForLimit, against the total number of bytes
		    potentially available to the process.  It generates
		    warning messages when the amount of memory allocated
		    exceeds certain checkpoints.  The first time it is
		    called, it asks the system how much memory is available
		    to the process.
*/

hidden msize    alloc_already;  /* # bytes we have already gotten */

#if LIMITWARN
    hidden msize    alloc_max;	    /* max # bytes we can get from system */
    hidden int      warnlevel;	    /* # warning checkpoints we've passed */

    /* GETLIMIT and LIMITCASE are used internally by CheckLimit.  GETLIMIT
     * is supposed to set alloc_max to the amount of memory that the system
     * says is available to the process.  WARNMSG defines the mechanism used
     * to print messages warning about impending memory limits.
     */
#   if SYS_4_2
#	include <sys/time.h>		/* warn the user when near the end */
#	include <sys/resource.h>	/* we use soft limit */
#	define GETLIMIT()     {	struct rlimit   rlim;\
				getrlimit (RLIMIT_DATA, &rlim);\
				alloc_max = rlim.rlim_cur; }
#   endif
#   if SYS_4_1
#	include <sys/vlimit.h>
#       define GETLIMIT() 	alloc_max = vlimit (LIM_DATA, -1)
#   endif

#   define WARNMSG(msg)		(void) write (2, msg, sizeof(msg))

#   define LIMITCASE(num, den, msg) \
	    if (alloc_already > (alloc_max / den) * num) {\
		warnlevel++; WARNMSG(msg); }

#   define InitLimit()	if (NLINT) { \
	    alloc_max = 0; alloc_already = 0; warnlevel = 0; } else

#   define RecordForLimit(siz)	    alloc_already += siz

#   define CheckLimit()  if (NLINT) { \
        if (alloc_max == 0) { GETLIMIT(); }\
	switch (warnlevel) {\
	case 0:\
	    LIMITCASE (3,4, "\rwarning: past 75% of memory limit\7");\
	    break;\
	case 1:\
	    LIMITCASE (17,20, "\rwarning: past 85% of memory limit\7");\
	    break;\
	case 2:\
	    LIMITCASE (19,20, "\rwarning: past 95% of memory limit\7");\
	    break;\
	}\
    }

#else /* LIMITWARN */

#   define CheckLimit()
#   define RecordForLimit(siz)	alloc_already += siz
#   define InitLimit()

#endif


/*******************   2malloc block definition  ********************/

/**********************  block size index definition  ***********************/

typedef char sizeindex;		/* A number identifying a class of blocks of
				 * a certain size.  Each block in class of
				 * index n has 2**(n+3) bytes.  Thus, index 0
				 * refers to 8-byte blocks, 1 has 16-byte
				 * blocks, etc.  NOTE: If you change this type,
				 * look at what you have done to union mhead!
				 */

/* PowerOfTwo performs the assignment  " result = 1 << shift ".
 *	- Xenix compiler botches <<
 *	- LightSpeedC lacks defined() cpp operator
 */
#if SYS_XNX86 && !lint
#   define PowerOfTwo(result, shift)  \
	if (NLINT) { long nnu = (shift); result = 1L << (nnu); } else
#else 
#   define PowerOfTwo(result, shift)    result = 1 << (shift)
#endif


/* SizeFromIndex assigns to the given lvalue s the number of bytes
 * contained in a block whose index is x.
 *
 * IndexFromSize assigns to the given lvalue x the index of the block whose
 * size is s.  s must be a power of two.
 */
#define SizeFromIndex(s,x)	PowerOfTwo (s, (x) + 3)

#if SYS_XNX86	    /* Xenix compiler botches >>= */
#   define IndexFromSize(x,s)  if (NLINT) { \
	register msize shiftr = (s) - 1; \
	x = 0;\
	for (shiftr = shiftr >> 3; shiftr; shiftr = shiftr >> 1) x++; } else
#else
#   define IndexFromSize(x,s)  if (NLINT) { \
	register msize shiftr = (s - 1) >> 2; \
	x = 0;\
	while (shiftr >>= 1) x++; } else
#endif


/****************   2malloc block structure definition  ********************/

#define ISALLOC ((char) 0xf7)	/* magic byte that implies allocation */

/* Each block of memory allocated by a client is prefaced by a union
 * mhead, which contains overhead information used by the malloc package.
 * Each allocated block may be somewhat larger than the size that the client
 * asked for, since it is actually the smallest power-of-two-sized block that
 * will hold the requested size.  The mhead structure indicates the total
 * (power-of-two) size of the block.  For small blocks, it also indicates
 * the exact number of bytes actually requested by (and presumably in use by)
 * the client.  The mhead also contains some magic bytes whose presence is
 * used to verify that it is indeed a valid mhead, and that it has not been
 * corrupted by errant client code.
 *
 * Power-of-two blocks that have been acquired from the system but which
 * have not yet been assigned to a client, or have been freed, are kept in
 * a free list.  Each size category (power-of-two) has its own free list.
 * nextf is the array that holds the head of the free list for each category.
 * Malloc decides which power-of-two-sized block will fit the requested size,
 * and gets one out of the free list if it is not empty.  Otherwise, it invokes
 * morecore to get some memory from the system and place it in the free list.
 *
 * If a block has not been allocated to a client, then the mhead contains
 * only a pointer to the next block.  This assumes that the client won't stomp
 * on blocks that have not been explicitly allocated, which is not really
 * a good assumption -- usually when the mhead is corrupted, it is by code
 * that overshot some block that *was* allocated, which happened to lie before
 * the victimized block.  Note that the mhead of unallocated blocks does not
 * have any indication of how big the block is -- that is implied by the
 * free list in which it appears.
 *
 * If range checking is not turned on, the mhead has only a flag indicating
 * whether memory is allocated, an index in nextf[], and a size field; to
 * realloc() memory we copy either size bytes or SizeFromIndex(index) bytes
 * depending on whether the former can hold the exact size (given the value of
 * 'index').  If range checking is on, we always need to know how much space
 * is allocated, so the 'size' field is never used.  See the BlockSize macro.
 *
 * NOTE: If you change mhead, be careful to keep its size a multiple of 4!
 * We explicitly give type unsigned long to nbytes, even though we should
 * strictly use msize, since msize might be 16-bits on some machines (8086)
 * if LMALLOC is FALSE.  We also retain the size member even if RCHECK is on
 * even though it isn't used in that case, just to preserve the alignment.
 */
union mhead {
    struct {
	char            alloc;		/* ISALLOC => is allocated */
	sizeindex       index;		/* index in nextf[] */
	unsigned short  size;		/* size, if < 0x10000 */
#	if RCHECK
	unsigned long	nbytes;		/* number of bytes allocated */
	unsigned long   magic4;		/* should be == MAGIC4 */
#	endif
    }               mh_m;
    union mhead    *mh_nextfree;
};

#define mh_alloc mh_m.alloc
#define mh_index mh_m.index
#define mh_size  mh_m.size

#if RCHECK
#define mh_magic4 mh_m.magic4
#define mh_nbytes mh_m.nbytes
#endif

/* BlockSize assigns to the given lvalue sz the number of bytes actually
 * used in the block whose mhead is given.  For blocks less than 64k,
 * this will be the exact number of bytes allocated by the client.  For
 * larger blocks, the best we can do is the power-of-two size of the entire
 * block, which will generally be somewhat larger than the number of bytes
 * actually used by the client.  If RCHECK is on, then we can always tell
 * the exact number of allocated bytes.
 */
#if RCHECK
#   define BlockSize(sz, mhp)	sz = (mhp)->mh_nbytes
#else
    /* If the size of the block fits in 16 bits (which we can tell roughly
     * from its index), we will find its exact size in mh_size.  If it is
     * bigger, then all we know is the size of the power-of-two-sized block 
     * that contains it; we can subtract the size of the overhead (mhead) in
     * that case, though, since it's not available for use by the client.
     */
#   define BlockSize(sz, mhp) 	if ((mhp)->mh_index >= 13) { \
				    SizeFromIndex (sz, (mhp)->mh_index); \
				    sz -= sizeof (union mhead); \
				} else sz = (mhp)->mh_size
#endif


/***********************  free list definition  ***************************/

/* nextf[i] points at the next free block of size 2^(i+3).  The smallest
 * allocatable block is 8 bytes.  The overhead information will go in the
 * first sizeof(union mhead) bytes of the block (4 if range-checking is off
 * on most machines).  The pointer returned by malloc will point to the byte
 * immediately after that.
 */

hidden union mhead *nextf[30];


/***********************************************************************\
* 								        *
* 			    Range checking code			        *
* 								        *
\***********************************************************************/

#if RCHECK

/* To implement range checking, we write magic values at the beginning and
 * end of each allocated block, and make sure they are undisturbed whenever a
 * free or a realloc occurs.
 */
#   define MAGIC1 	0x55
#   define MAGIC4 	0x55555555
#   define ASSERT(p) 	if (!(p)) botch("p"); else
#   define EXTRA  	4	/* 4 bytes extra for MAGIC1s */
#else
#   define ASSERT(p)
#   define EXTRA  	0
#endif

#if RCHECK
visible
botch (how)
char *how;
{
    static int again;		/* to avoid botch recursion */

    if (again)
	_exit (1);		/* out, now, fast! */
    (void) write (1, "assertion botched: ", 19);
    (void) write (1, how, strlen (how));
    (void) write (1, "\r\n", 2);
    again++;
    if (vfork () == 0) {
	(void) write (1, "Dumping core ... \r\n", 19);
	abort ();
    }
    quit (1, "malloc: assertion botched: %s\n\
Please tell your Emacs maintainer about this.\n\
(If at all possible, save the core dump!)\n", how);
}
#endif /* RCHECK */


/***********************************************************************\
* 								        *
* 		       Memory allocation statistics		        *
* 								        *
\***********************************************************************/

/* mstats makes the internally maintained statistics available to clients
   of the 2malloc package.
 */

#if MSTATS
hidden struct mstats ms;

struct mstats *
mstats ()
{
    register int    	  i, nfree;
    register union mhead *p;
    register msize  	  siz;

    ms.bytesused = 0;
    ms.bytesfree = 0;
    for (i = 0; i < NSLOTS; i++) {
	SizeFromIndex (siz, i);
	for (nfree = 0, p = nextf[i]; p; p = p->mh_nextfree)
	    nfree++;
	ms.freeblocks[i] = nfree;
	ms.bytesfree += nfree * siz;
	ms.bytesused += ms.noutstanding[i] * siz;
    }
    ms.bytesalloted = alloc_already;
    return (&ms);
}

/* IncrStat is used by the rest of 2malloc to increment the members
 * of the package-wide statistics struction.
 */
#   define IncrStat(member)	ms.member++
#   define DecrStat(member)	ms.member--

#else  /* MSTATS */

#   define IncrStat(member)
#   define DecrStat(member)

#endif  /* MSTATS */


/***********************************************************************\
* 								        *
* 			   malloc and its staff				*
* 								        *
\***********************************************************************/

/***************  system-dependent allocation macros  ********************/

/* PeekMemAddr	returns the address that the next GetMem would return, without
		actually allocating any memory.
   AdjMem	allocates a small amount (< 4k) of memory.  This is
		intended be used to gobble small bits of memory to
		to ensure that the the next GetMem will return an
		address that is aligned to the given boundary.
		Memory allocated is counted against the process memory limit
		maintained by the LIMITCHECK code, above.
   GetMem	allocates the amount of memory given by siz, assigning the
		address of the beginning of the block to cp.  If that
		amount cannot be allocated for some reason, executes the
		statement given by fail.
		Memory allocated is counted against the process memory limit
		maintained by the LIMITCHECK code, above.

   On Xenix286, sbrk doesn't necessarily return chunks that are contiguous
   with previously allocated ones.  Even with proctl/brkctl, we aren't
   guaranteed that the blocks will be contiguous with the previously
   allocated bss segment.  Luckily, it is not necessary for our purposes here
   that the blocks of memory be contiguous with previously allocated ones.
 */
#if BRKCTL || PROCTL
#   define PeekMemAddr()    brkctl (BR_IMPSEG, 0L, (char *) NULL)
#   define AdjMem(siz) \
	if (NLINT) { brkctl(BR_IMPSEG,(long)(siz)); RecordForLimit(siz); }else
#   if BRKCTL
#	define GetMem(cp,siz,fail) \
	    if ((long) (cp = brkctl ( BR_IMPSEG, siz)) == -1L) fail;\
	    else RecordForLimit(siz)
#   else				/* must be PROCTL*/
#	define GetMem(cp,siz,fail)  if (NLINT) { \
	    struct pr_cmemarg cm;\
	    int rv;\
	    cm.bsize = (long) (siz);\
	    rv = proctl (getpid(), (int) PRHGETCMEM, (char far *) &cm);\
	    if (rv < 0)\
		fail;\
	    RecordForLimit (siz);\
	    cp = (char *) (cm.addr); }
#   endif
#endif

#if SYS_MAC
#   define PeekMemAddr()    MaxBlock();

#   define AdjMem(cp)	    if (NLINT) { NewPtr ((long) cp); RecordForLimit (cp); } else

#   define GetMem(cp,siz,fail) \
	if ((long) (cp = NewPtr ((long) siz)) == -1L) fail; \
	else RecordForLimit (siz)
#endif


#ifndef GetMem	    /* if none of the above, try standard Unix sbrk */
    /* Use sbrk to get memory from the system.  sbrk normally tacks a
     * block of contiguous memory onto the end of the existing bss
     * (uninitialized data) segment.  This is not the case in Xenix!
     * Fortunately we don't rely on this property in this package...
     * GRIPE: sbrk should have been designed to return NULL on failure - argh!
     */
    extern char *sbrk ();
#   define PeekMemAddr()    sbrk (0)

#   define AdjMem(cp)	    if (NLINT) { sbrk (cp); RecordForLimit (cp); } else

#   define GetMem(cp,siz,fail) \
	if ((long) (cp = sbrk (siz)) == -1L) fail; \
	else RecordForLimit (siz)
#endif


/* GETMEMZEROS is TRUE if the GetMem function zeros the newly allocated
 * memory.  For now we just assume that it doesn't.
 */
#define GETMEMZEROS FALSE

/****************************  morecore  *****************************/

/* morecore is what gets large chunks of memory from the operating system.
 * malloc and realloc then carve their blocks from that large chunk.  This
 * asks the system for a chunk of memory, into which it constructs one or
 * more blocks of the power-of-two size dictated by the given index (see
 * SizeFromIndex, above).  This sets the pointer in nextf to point at the
 * newly allocated set of blocks.  This will never allocate less than 2k:
 * if the given index specifies a block size less than 2k, it allocates 2k
 * and divides it up into as many blocks of the given size as will fit in 2k.
 * For blocks larger than 2k, allocates enough memory for one such block.
 */
/* We could avoid the overhead of asking the system for more memory
 * by grabbing a larger block out of its free list (assuming there
 * is such a block) and splitting it up into several blocks of the
 * desired size.  If there are often lots of unused large blocks lying
 * around, that scheme might win.
 */

hidden
morecore (nux)
register sizeindex    nux;		/* size index to get more of  */
{
    register char	*cp = (char *) NULL;
    register int	 nblks;
    register msize	 siz;

#define SPLITLARGEBLOCKS TRUE
	
#if SPLITLARGEBLOCKS
    /* Try to find a larger block that has already been acquired from the
     * system but has not yet been allocated to a client by looking at the
     * free list entries with higher indices.  (We assume that the list for
     * the index we're attempting to fill is empty, or we wouldn't have been
     * called by malloc.)  If we find one, steal it from the free list we found
     * it in, and leave cp pointing at it.  Set nblks to the number of blocks
     * of the desired size that it contains.  Below, we'll split it up and
     * place it in the free list for the desired index just as if we had gotten
     * it from the system.
     *
     * NOTE: We may not want to split up larger blocks in some cases, since
     * it might lead to lots of tiny blocks that won't get used.  Perhaps we
     * only want to split a larger block if it won't turn into more than
     * 8 or 16 smaller blocks (i.e., exit loop if ix < nux + 3).
     */
    {
	register sizeindex ix;

	for (ix = nux+1; ix < NSLOTS; ix++)
	    if (cp = (char *) nextf[ix]) {
		/* we've found a free block, steal it from its list */
		nextf[ix] = nextf[ix]->mh_nextfree;
		PowerOfTwo (nblks, ix - nux);
		break;
	    }
    }
    /* if we couldn't find larger block to steal, cp is NULL */
#endif

    if (cp == (char *) NULL) {
        /* Ask the system for a chunk of memory into which we will construct
	 * one or more power-of-two-blocks.
	 */
	CheckLimit ();	    /* print warning if we have passed a memory
				   allocation limit checkpoint (no-op if
				   LIMITWARN FALSE) */

	/* adjust current sbrk value so that when we sbrk the next block it
	 * will land on a 1k boundary.  This is probably not what we want to
	 * do on Xenix, but it doesn't seem to hurt anything... 
	 */
	{
	    register int asz = (int) PeekMemAddr() & 0x3ff;

	    if (asz)
		AdjMem (1024 - asz);
	}

	/* Compute from the size index the additional number of bytes we want
	 * to get from the system.  Adjust it if necessary so that we get at
	 * least 2k, and set nblks to the number of blocks of the desired size
	 * that fit in that amount of memory.  Thus, for blocks larger than 2k,
	 * we allocate only enough for one, but for blocks smaller than 2k, we
	 * allocate enough to hold several.
	 */
	{
	    register sizeindex    szx = nux;

	    nblks = 1;
	    if (szx < 8) {
		szx = 8;
		PowerOfTwo (nblks,  8 - nux);
	    }

	    SizeFromIndex (siz, szx);
	    GetMem (cp, siz, return);
	}

#if !SYS_XNX86	    /* this is too much to expect of the Xenix compiler... */
	/* Make sure the block begins on an eight-byte boundary.  (It shouldn't
	 * happen otherwise, but just in case...)
	 */
	if ((int) cp & 7) {
	    cp = (char *) (((long) cp + 8) &~7);
	    nblks--;
	}
#endif
    }

    /* Now cp points to a raw chunk of memory, and nblks holds the number
     * of power-of-two blocks of the given index that will fit in that chunk.
     * Place the newly allocated block (or the first of the group) onto
     * the head of the free list (which must have already been empty or we
     * wouldn't have been called).  Then construct power-of-two block(s) out
     * of the raw allocated chunk by placing mhead structures at the beginning
     * of each block.  Since the blocks are initially free (unallocated to
     * clients), the mhead contains only the pointer to the next free block.
     */
    nextf[nux] = (union mhead *) cp;

    SizeFromIndex (siz, nux);		/* siz = number of bytes per block */
    while (--nblks > 0) {
	((union mhead *) cp)->mh_nextfree = (union mhead *) (cp + siz);
	cp += siz;
    }

#   if !GETMEMZEROS
    /* Zero the mh_nextfree pointer in the last block in the list.
     * If GetMem zeros the memory it allocates, this is already done for us.
     */
    ((union mhead *) cp)->mh_nextfree = (union mhead *) NULL;
#   endif
}

/******************************  malloc  ******************************/

visible char   *
MALLOC (n)			/* get a block */
msize     n;
{
    register union mhead   *p;
    register msize	    nbytes;	/* size in bytes of the power-of-two
					   sized block we need */
    register sizeindex	    szx;	/* size index (into nextf) of the size
					   of block we need */

    /* Figure out how many bytes are required, rounding up to the nearest
     * multiple of 4.  Then set szx to the index that corresponds to the
     * smallest power-of-two-sized block that will hold that number of
     * bytes.  This is the index into nextf of the area from which the
     * block is to be taken.
     */
    nbytes = (n + sizeof *p + EXTRA + 3) & ~3;

    IndexFromSize (szx, nbytes);	/* szx = index for nbytes */

    /* If there are no blocks of the appropriate size, go get some. */
    if (nextf[szx] == (union mhead *) NULL)
	morecore (szx);

    /* Get one block off the list, and set the new list head */
    if ((p = nextf[szx]) == (union mhead *) NULL)
	return (NULL);
    nextf[szx] = p->mh_nextfree;

    /* Fill in the info, and if range checking, set up the magic numbers */
    p->mh_alloc = ISALLOC;
    p->mh_index = szx;
#if RCHECK
    p->mh_nbytes = n;
    p->mh_magic4 = MAGIC4;
    {
	register char  *m = (char *) (p + 1) + n;

	*m++ = MAGIC1, *m++ = MAGIC1, *m++ = MAGIC1, *m = MAGIC1;
    }
#else
    p->mh_size = n;
#endif

    IncrStat (noutstanding[szx]);
    IncrStat (nmallocs);

    /* return the address of the byte just past the union mhead. */
    return ((char *) (p + 1));
}

/*******************************  free  ******************************/

visible
FREE (mem)
char           *mem;
{
    register union mhead *p;

    {
	register char  *ap = mem;

	ASSERT (ap != 0);
	p = (union mhead *) ap - 1;
	ASSERT (p->mh_alloc == ISALLOC);
#if RCHECK
	ASSERT (p->mh_magic4 == MAGIC4);
	ap += p->mh_nbytes;
	ASSERT (*ap++ == MAGIC1);
	ASSERT (*ap++ == MAGIC1);
	ASSERT (*ap++ == MAGIC1);
	ASSERT (*ap == MAGIC1);
#endif
    }
    /* Link the now free block into the free list maintained for blocks in
     * its size category.
     */
    {
	register sizeindex    szx = p->mh_index;

	ASSERT (szx < NSLOTS);
	p->mh_nextfree = nextf[szx];
	nextf[szx] = p;

	DecrStat (noutstanding[szx]);
	IncrStat (nfrees);
    }
}

/***************************  realloc  **********************************/

#if LMALLOC
/* This should really go in bcopy.c, but 2malloc.c is the only thing that
   uses it, so it stays here. */
hidden
lbcopy (from, to, n)
register char  *from, *to;
register long	n;
{
    while (n--)
	*to++ = *from++;
}
#endif

/* One potential optimization here would be to notice blocks that are not
   actually changing "real sizes".  --ACT */
visible char   *
REALLOC (mem, n)
char           *mem;
register msize  n;
{
    register union mhead *p;
    register msize tocopy;

    IncrStat (nreallocs);

    if ((p = (union mhead *) mem) == (union mhead *) NULL)
	return MALLOC (n);
    p--;
    ASSERT (p->mh_alloc == ISALLOC);
    ASSERT (p->mh_magic4 == MAGIC4);

    BlockSize (tocopy, p);		/* set tocopy to our best guess at the
					   number of bytes used by client.
					   If RCHECK, this will be exact;
					   otherwise it will be somewhat larger
					   than the client actually uses. */
#if RCHECK
    {
	register char  *m = mem + tocopy;

	ASSERT (*m++ == MAGIC1);
	ASSERT (*m++ == MAGIC1);
	ASSERT (*m++ == MAGIC1);
	ASSERT (*m == MAGIC1);
    }
#endif

    if (n < tocopy)
	tocopy = n;
    {
	register char  *new;

	if ((new = MALLOC (n)) == (char *) NULL)
	    return (NULL);
	BCOPY (mem, new, tocopy);
	DoFree (mem, "REALLOC");
	return (new);
    }
}


/***********************************************************************\
* 								        *
* 			      New calloc/cfree			        *
* 								        *
\***********************************************************************/


#if	NEWCALLOC
/* The standard calloc clears memory by zeroing some number of integers.
   However, it doesn't round up to integers before calling malloc!  The
   following code, while somewhat sloppy, works.  May not work for XENIX. */
char *
CALLOC (num, size)
msize num, size;
{
    register msize  n;
    register int   *p;
    char   *rv;

    n = num * size;
    n += sizeof (int) / sizeof (char) - 1;
    n /= sizeof (int) / sizeof (char);
    if ((rv = MALLOC (n * sizeof (int))) == (char *) NULL)
	return (NULL);
    p = (int *) rv;
    while (--n >= 0)
	*p++ = 0;
    return (rv);
}

CFREE (p)
char *p;
{
    (void) FREE (p);
}
#endif	/* NEWCALLOC */

#endif	/* NEWMALLOC */

/***********************************************************************\
* 								        *
* 			    auxiliary functions			        *
* 								        *
\***********************************************************************/

/* These are concerned with the maintenance of the malloc package itself.
 *
 * malloc_very_first	must be called before ANYTHING else is done in a
 *			program that uses 2malloc.
 *
 * malloc_freeze	prepares the malloc package for dumping, so that it
 *			may be restarted afresh in the dumped session (or,
 *			hopefully, continue in the session that is being
 *			dumped).
 */

#define PUREBOUNDARY FALSE	/* not working yet */
#if PUREBOUNDARY
extern char     etext;		/* end of the read-only code */
extern int	end;		/* end of all data (sbrk starts here) */
extern int	edata;		/* end of initialized data */

hidden char *endofpure;		/* holds address of first byte of impure
				   (non-sharable) data */
#endif	/* PUREBOUNDARY */


/* malloc_freeze causes the next morecore (which does sbrk) to inquire
   afresh about memory limits, and sets its idea of the beginning of impure
   (read/write,non-shared) memory.  This is done when preparing an Emacs to
   be dumped, so that malloc can warm-start properly when the dumped image
   is started.  The initial sbrk value in the dumped image is the same as
   the final sbrk value in the fresh image just before dumping. */

visible
malloc_freeze (end)
char *end;
{
#if PUREBOUNDARY
    endofpure = end;	/* initially &etext */
#endif

#if NEWMALLOC
    InitLimit ();	/* no-op if LIMITWARN is FALSE */
#endif
#ifdef lint
    end = end;
#endif
}


/* note that this is present even if NEWMALLOC is FALSE... */

visible
malloc_very_first ()
{
#if PUREBOUNDARY
    endofpure = &etext;
#endif
#   if	MACH_APOLLO
	/* Up our sbrk limit from (256K!) to "large" as the VERY FIRST STEP */
	set_sbrk_size (4 * 1024 * 1024);
#   endif
#ifdef lint
    malloc_freeze ("");
#endif
}
