/* malloc.c
 *
 * This storage allocator code is from Caltech.  It is usable only on a
 * VAX, since it uses asm()s.  This is a cousin of 2malloc.c.  The vax-
 * specific asm's should be merged into 2malloc.c,  and this file should
 * then disappear.
 *
 * @(#)nmalloc.c 1(Caltech) 2/21/82
 *  This is a very fast storage allocator.  It allocates blocks of a small 
 *  number of different sizes, and keeps free lists of each size.  Blocks that
 *  don't exactly fit are passed up to the next larger size.  In this 
 *  implementation, the available sizes are(2^n)-4(or -12) bytes long.
 *  This is designed for use in a program that uses vast quantities of memory,
 *  but bombs when it runs out.  To make it a little better, it warns the
 *  user when he starts to get near the end.
 */

/* nextf[i] is the pointer to the next free block of size 2^(i+3).  The
 * smallest allocatable block is 8 bytes.  The overhead information will
 * go in the first int of the block, and the returned pointer will point
 * to the second.
 */

static unsigned int *nextf[30];

#define		TRUE		1
#define		FALSE		0

#define		MSTATS		FALSE
#define		RCHECK		FALSE
#define		DEBUG		FALSE
#define		WARNUSER	FALSE

#include <sys/vlimit.h>     /* warn the user when near the end */
#if	DEBUG
#define ASSERT(p)   if (!(p))botch("p"); else
#else	/* DEBUG */
#define ASSERT(p)
#endif	/* DEBUG */

#define NULL 0

#if	RCHECK
#define MAGIC 0x55555555
#endif	/* RCHECK */

/*      The overhead on a block will be four bytes long.  When free, it will
 *  contain a pointer to the next free block, and the bottom two bits must
 *  be zero.  When in use, the first byte will be set to 0xFF, and the second
 *  byte will be the size index.  The other two bytes are only used for
 *  alignment.  If you are range checking, and the size of the block will fit
 *  into two bytes, then the top two bytes hold the size of the requested block
 *  plus the range checking words, and the header word MINUS ONE.
 */

/*
 * ask system for more memory
 */
static
morecore(nu)
register int nu;        /* size index to get more of  */
{
char *sbrk();
register unsigned int *cp;
register int rnu;       /* 2^rnu bytes will be requested */
register int nblks;     /* that becomes nblks blocks of the desired size */
register int siz;       /* size in ints, not bytes */

	if (nextf[nu] != NULL)
		return;

	siz = vlimit(LIM_DATA,-1);        /* find out how much we can get */
	cp= ((unsigned int *)sbrk(0));
	if ((((int)cp)&0x3ff) != 0)       /* land on 1K boundaries */
		(void)sbrk(1024-(((int)cp)&0x3ff));

/*
 * take 2k unless the block is bigger than that
 */
	rnu = (nu <= 8) ? 11 : (nu + 3);
	nblks = 1 << (rnu - (nu + 3));	/* how many blocks to get */
	if (rnu < nu)
		rnu = nu;
	if ((int)(cp = (unsigned int*)sbrk(1 << rnu)) == -1)/* no more room! */
		return;
	if (((int)cp & 7) != 0)
	{
		cp= (unsigned int*)((((int)cp)+8)&~7);
		nblks--;
	}
	nextf[nu] = cp;
	siz = 1 << (nu+1);
	while (--nblks > 0)
	{
		((unsigned int **)cp)[0] = &cp[siz];
		cp = (unsigned int*) &cp[siz];
	}
}

char *
malloc(nbytes)    /* get a block */
register unsigned nbytes;
{
register unsigned char *p;
register int nunits = 0;
register unsigned shiftr;

#if	RCHECK
	nbytes+=12;     /* make sure the range checkers will fit */
#else	/* RCHECK */
	nbytes+=4;      /* add on for the overhead */
#endif	/* RCHECK */
	nbytes = (nbytes + 3) & ~3;  /* round up, but still measure in bytes */
	shiftr = (nbytes - 1) >> 2;
	while ((shiftr >>= 1) != 0)  /* apart from this loop, this is O(1) */
		nunits++;
	if (nextf[nunits] == NULL)   /* needed block,nunits is the size index*/
		morecore(nunits);
	if ((p = (unsigned char*)(nextf[nunits])) == NULL)
		return(NULL);
	nextf[nunits] = (unsigned int *)*nextf[nunits];
	p[0] = 0xff;
	p[1] = nunits;
#if	RCHECK
	if (nbytes <= 0x10000)
		(unsigned short*)p[1]= (unsigned short)nbytes-1;
	*((int *)(p + 4)) = MAGIC;
	*((int *)(p + nbytes - 4)) = MAGIC;
	return((char*)(p + 8));
#else	/* RCHECK */
	return((char*)(p + 4));
#endif	/* RCHECK */
}

free(ap)
#ifdef	lint
register char *ap;
#else	/* lint */
register unsigned char *ap;
#endif	/* lint */
{   
register int si;

	if (ap == NULL)
		return;
#if	RCHECK
	ap -= 4;
	ASSERT(*(int*)ap==MAGIC);
#endif	/* RCHECK */
	ap -= 4;                            /* point back to overhead word */
#if	DEBUG
	ASSERT(ap[0] == 0xff);                /* make sure it was in use */
#else	/* DEBUG */
	if (ap[0]!=0xff)
		return;
#endif	/* DEBUG */
#if	RCHECK
	if (ap[1] <= 13)
	{
		si= (unsigned short *)ap[1] - 11;/* get the size of the data */
		ASSERT(*((int*)(ap + si + 8)) == MAGIC);/* check for oflow */
	}
#endif	/* RCHECK */
	ASSERT(ap[1] <= 29);
	si = ap[1];
	*(unsigned int**)ap =nextf[si];
	nextf[si]= (unsigned int*)ap;
}

char *
realloc(p, nbytes)
register char *p; 
register unsigned nbytes;
{   
register char *res;
register unsigned int onb;

	if (p == NULL)
		return(malloc(nbytes));
#if	RCHECK
	if (p[-7] < 13)
		onb = (unsigned short*)p[-3] - 11;/* old # of data bytes only*/
	else
		onb = (1 << (p[-7] + 3)) - 12;
#else	/* RCHECK */
	onb = (1 << (p[-3] + 3)) - 4;
#endif	/* RCHECK */
	if ((res=malloc(nbytes)) == NULL)
		return(NULL);
	copymem((nbytes < onb) ? nbytes : onb, p, res);
	free(p);
	return(res);
}

/*
 * fast memory copy. DO NOT move any variables around in
 * this function.  The inline asm() relies on their
 * locations.
 */
/* ARGSUSED */
copymem(n, from, to)
unsigned	n;
register char	*from,			/* R11 */
		*to;			/* R10 */
{
register int	i;			/* R9 */

	while (n != 0)
	{
		i = n > 65535L ? 65535L : n;
		asm("	movc3	r9,(r11),(r10)");	/* glug! */
		n  -= i;
		from += i;
		to += i;
	}
#ifdef	lint
	copymem(n, from, to);		/* keep lint happy */
#endif	/* lint */
}
