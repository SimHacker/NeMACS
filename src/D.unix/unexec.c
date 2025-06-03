/* unexec.c - Convert a running program into an a.out file.
 * 
 * Author:	Spencer W. Thomas
 * 		Computer Science Dept.
 * 		University of Utah
 * Date:	Tue Mar  2 1982
 * Copyright (c) 1982 Spencer W. Thomas
 *
 * Synopsis:
 *	unexec( new_name, a_name, data_start, bss_start )
 *	char *new_name, *a_name;
 *	unsigned data_start, bss_start;
 *
 * Takes a snapshot of the program and makes an a.out format file in the
 * file named by the string argument new_name.
 * If a_name is non-NULL, the symbol table will be taken from the given file.
 * 
 * The boundaries within the a.out file may be adjusted with the data_start 
 * and bss_start arguments.  Either or both may be given as 0 for defaults.
 * 
 * Data_start gives the boundary between the text segment and the data
 * segment of the program.  The text segment can contain shared, read-only
 * program code and literal data, while the data segment is always unshared
 * and unprotected.  Data_start gives the lowest unprotected address.  Since
 * the granularity of write-protection is on 1k page boundaries on the VAX, a
 * given data_start value which is not on a page boundary is rounded down to
 * the beginning of the page it is on.  The default when 0 is given leaves the
 * number of protected pages the same as it was before.
 * 
 * Bss_start indicates how much of the data segment is to be saved in the
 * a.out file and restored when the program is executed.  It gives the lowest
 * unsaved address, and is rounded up to a page boundary.  The default when 0
 * is given assumes that the entire data segment is to be stored, including
 * the previous data and bss as well as any additional storage allocated with
 * break (2).
 * 
 * This function is only known to work on Vaxes running 4.[23]bsd and on
 * Suns running Sun Unix 2.0 and 3.0.
 *
 * If you make improvements I'd like to get them too.
 * harpo!utah-cs!thomas, thomas@Utah-20
 *
 */

#include "config.h"
#include "emacsdump.h"	    /* for DUMPABLE */

#if DUMPABLE

/* Emacs-specific error-reporting.  Not used for now. */
#if EMACS
#   define PERROR(file)	if(NLINT){ Sprintf (Err_buf,\
				"Failure operating on %s", file);\
				error(Err_see_errbuf);}else
#   define ERROR	errorstr
#else
#   define PERROR(file)	Printf("Failure operating on %s\n",file)
#   define ERROR(s)	if(NLINT){Printf(s);Fflush (stdout);} else
#endif

#if	(SYS_III || SYS_V)
#include <sys/types.h>
#endif
#include <stdio.h>	    /* before defs.h for NULL */
#include <sys/param.h>	    /* before defs.h for MIN/MAX */
#include "defs.h"
#include "messages.h"

#include "SysError.h"

#include <sys/stat.h>
#include <a.out.h>
#if !SYS_4_2
# include <core.h>
#endif

/*************************************************************\
* 							      *
* 	"Magic" numbers that are different for various	      *
* 	systems.  When moving this to another system, only    *
* 	things in this section should have to be changed      *
* 							      *
\*************************************************************/

/* Page and segment macros.  A page is the smallest unit in which memory is
   allocated.  sbrk always returns an address on a page boundary.  pagemask
   is set to getpagesize()-1.  The text and data segments are assumed to
   begin on a page boundary.  The bss segment is assumed to start on a page
   boundary.

   By "segment" here, we mean the smallest unit in which blocks of memory
   may protected (read-only or writable) -- it is the granularity of the
   memory-protection hardware.  Do not confuse this usage of "segment",
   from hardware memory-management nomenclature, with its usage in
   referring to the program text and data segments in a Unix executable
   file or in a running process.

   On most machines, the segment size is equal to the page size -- that is,
   pages can be protected individually.  On Suns, the segment size is not
   equal to the page size -- pages can only be protected in groups of more
   than one.  If SEGSIZ is not defined, the the segment size is taken to be
   the same as the page size.
 */
/* no getpagesize system call on Iris, so we fake it.  Hope this works on
   all Irises... */
#if MACH_SGI
#   define getpagesize()    4096
#endif

/* #define SEGSIZ	    1024  /* uncomment to set non-page segment size */
#ifndef SEGSIZ			  /* Sun defines this in a.out.h */
#   define SEGSIZ	    pagesize
#   define SEGMASK	    (SEGSIZ - 1)
#else
#   define SEGMASK	    pagemask
#endif

/* TEXT_START gives address of start of text segment */
#ifdef sun
#   if PAGSIZ == 0x2000			/* Sun Unix 3.0 */
#	define TEXT_START	0x2000
#   else				/* Sun Unix 2.0 */
#	define TEXT_START	0x8000
#   endif
#endif

#if MACH_MEGA68
#   define TEXT_START 0x400000	/* 4M */
#endif
#ifndef TEXT_START
#   define TEXT_START 0		/* dual, ns16000, pyramid, vax */
#endif



/***************************************************************************\
* 									    *
*       Macros that should not need to be changed on different systems	    *
* 									    *
\***************************************************************************/


/* Rounding macros.  These do not change addresses that already lie on a
   boundary. */
#define UpToPage(i)	(((i) + pagemask) & ~pagemask)
#define UpToSeg(i)	(((i) + SEGMASK) & ~SEGMASK)
#define DownToPage(i)	((i) & ~pagemask)
#define DownToSeg(i)	((i) & ~SEGMASK)

#define AdjustDataBssBoundary(i)	UpToPage (i)
#if MACH_SUN
#   define AdjustTextDataBoundary(i)	DownToSeg (i)
#else
#   define AdjustTextDataBoundary(i)	DownToPage (i)
#endif


/* macros to return address where segments will be loaded in memory */
#ifndef N_TXTADDR
#   define N_TXTADDR(x)	TEXT_START
#endif

#ifndef N_DATADDR
#   define N_DATADDR(x) \
	(((x).a_magic==OMAGIC) \
		? (N_TXTADDR(x)+(x).a_text) \
		    /* UpToSeg (N_TXTADDR + (x).a_text) */ \
		: (SEGSIZ+((N_TXTADDR(x)+(x).a_text-1) & ~(SEGSIZ-1))))
#endif

#ifndef N_BSSADDR
#   define N_BSSADDR(x)	(N_DATADDR(x)+(x).a_data)
#endif


/* macros to return offsets to segments in a.out file */

#if !defined(N_TXTOFF) && !MACH_VAX && !MACH_SUN
#   define N_TXTOFF(hdr)	(sizeof struct exec)
#endif

#ifndef N_DATOFF
#   define N_DATOFF(x)	    (N_TXTOFF(x) + (x).a_text)
#endif

/* The next ones are somewhat pointless and will probably disappear later. */
#ifndef N_BADMAG
#define	N_BADMAG(x) ((x.a_magic != A_MAGIC1) && (x.a_magic != A_MAGIC2) &&\
		     (x.a_magic != A_MAGIC3) && (x.a_magic != A_MAGIC4) &&\
		     (x.a_magic != A_MAGIC5) && (x.a_magic != A_MAGIC6) )

#endif
#ifndef OMAGIC
#   define	OMAGIC	A_MAGIC1    /* Magic number of Writeable text file */
#endif



#define USE_U_AREA  FALSE
				/* USE_U_AREA enables code that reads the u
				   area of the current process to get the
				   text and data segment sizes, instead of
				   reading the a.out header of the
				   executable file from which the process
				   was exec'ed.  This is highly
				   non-portable and doesn't work on most
				   machines. */

/* LastDataAddress gives the address of the byte after the last data byte
   in the currently running process.  It is the next byte that would be
   allocated by sbrk.  It is in fact the value that sbrk will return
   initially when the dumped image is run.  (In a fresh image, sbrk
   initially returns the address of "end" -- see etext(3).).
   LastDataAddress is assumed to lie on a page boundary. */

#if USE_U_AREA
#   include <sys/user.h>
#   define	UADDR	(0x80000000 - ctob(UPAGES))	/* where _u starts */
#   ifndef UPAGES
#	define UPAGES	020
#   endif
#   define LastDataAddress	    ctob( u.u_dsize ) + ctob( u.u_tsize ) 

    hidden struct user u;

/* read_u  Get the u structure (from memory) */
hidden
read_u()
{
    u = *(struct user *) UADDR;	/* Simple, when it's in core... */
}

/* CheckAOut returns SUCCEED if given a.out header matches this process's u
   area, FAIL if it does not. */
CheckAOut (hdr)
struct exec *hdr;
{
    if (hdr->a_magic != u.u_exdata.ux_mag  ||

	      ( (hdr->a_magic != OMAGIC) &&
	        (hdr->a_text != u.u_exdata.ux_tsize ||
	         hdr->a_data != u.u_exdata.ux_dsize) )  ||

	      ( (hdr->a_magic == OMAGIC) &&
		(hdr->a_data + hdr->a_text != u.u_exdata.ux_dsize) )  ||

	      hdr->a_entry != u.u_exdata.ux_entloc)
	return (FAIL);
    return (SUCCEED);
}
#else /* USE_U_AREA */
#   define LastDataAddress	sbrk (0)
#   define read_u()
#   define CheckAOut(hdr)	SUCCEED
#endif	/* USE_U_AREA */



hidden struct exec new_hdr;	/* header of new file being built */
hidden struct exec a_out_hdr;	/* header of template a.out file */

hidden int pagesize;		/* holds getpagesize () */
hidden int pagemask;		/* holds pagesize-1 */

/* ****************************************************************
 * unexec
 *
 * driving logic.
 */
unexec (new_name, a_name, data_start, bss_start, entry_address)
char *new_name, *a_name;
unsigned data_start, bss_start, entry_address;
{
    FILE *newf;
    int new, a_out = -1;

    if ( a_name && (a_out = open( a_name, 0 )) < 0 ) {
	PERROR( a_name );
	return (FAIL);
    }
    if ( (newf = fopen( new_name, "w" )) == NULL ) {
	PERROR( new_name );
	return (FAIL);
    }
    (void) fclose (newf);
    new = open( new_name, 1);

    read_u ();


    pagesize = getpagesize ();
    pagemask = pagesize - 1;

    if (make_hdr( new, a_out, data_start, bss_start, entry_address ) == FAIL ||
	copy_text_and_data ( new ) == FAIL ||
	copy_sym ( new, a_out ) == FAIL ||
	write_hdr ( new ) == FAIL)
    {
	(void) close (new);
	/* unlink ( new_name );	    	/* Failed, unlink new a.out */
	return (FAIL);	
    }

    (void) close (new);
    if ( a_out != FAIL )
	(void) close ( a_out );
    mark_x ( new_name );
    return (SUCCEED);
}


/* Print report on stdout. */
hidden
report (oldhdr, newhdr)
struct exec *oldhdr, *newhdr;
{
    Printf( "Text start    \twas %x, is now\t%x\n",
	N_TXTADDR (*oldhdr), N_TXTADDR (*newhdr));
    Printf( "    Text size\twas %x, is now\t%x\n",
	oldhdr->a_text, newhdr->a_text );
    Printf( "Data start    \twas %x, is now\t%x\n",
	N_DATADDR (*oldhdr), N_DATADDR (*newhdr));
    Printf( "    Data size\twas %x, is now\t%x\n",
	oldhdr->a_data, newhdr->a_data );
    Printf( "BSS start    \twas %x, is now\t%x\n",
	N_BSSADDR (*oldhdr), N_BSSADDR (*newhdr));
    Printf( "    BSS size\twas %x, is now\t%x\n",
	oldhdr->a_bss, newhdr->a_bss );
    Fflush (stdout);
}


/* ****************************************************************
 * make_hdr
 *
 * Make the header in the new a.out from the header in core.
 * Modify the text and data sizes.
 */
static int
make_hdr( new, a_out, data_start, bss_start, entry_address )
int new, a_out;
unsigned data_start, bss_start, entry_address;
{
    struct exec ohdr;    /* holds new header before adjusting segment boundaries */

    /* Get symbol table info from header of a.out file if given one. */
    if ( a_out != FAIL ) {
	if (read( a_out, &a_out_hdr, sizeof (a_out_hdr) ) != sizeof (a_out_hdr)) {
	    ERROR ( "Couldn't read header from a.out file" );
	    return (FAIL);
	}

	if (N_BADMAG (a_out_hdr)) {
	    ERROR ( "unexec: a.out file doesn't have legal magic number\n" );
	    return (FAIL);
	}
    
#	if CHECK_A_OUT
	/* Check for agreement between a.out file and program. */
	/* This is not valid when the symbol table can come from an oload
	 * incremental load file... */
	if (CheckAOut(a_out_hdr) != SUCCEED)
	{
	    ERROR ( "unexec: Program didn't come from given a.out\n" );
	    return (FAIL);
	}
#	endif
    } else {	/* else there is no a.out file */
    	ERROR ("unexec: must have a.out file to get segment offsets from.\n");
    	return (FAIL);
    }

    new_hdr = a_out_hdr;

    /* The existing template file's a.out header is now in hdr.  Tweak some
       of its fields and save it in ohdr. */

#if USE_U_AREA
    /* Set exec header fields from this process's u area.  */
    new_hdr.a_magic	    = u.u_exdata.ux_mag;
    new_hdr.a_text	    = u.u_exdata.ux_tsize;
    new_hdr.a_data	    = u.u_exdata.ux_dsize;
    new_hdr.a_bss	    = u.u_exdata.ux_bsize;
    new_hdr.a_entry	    = u.u_exdata.ux_entloc;
#endif

    /* new_hdr.a_syms has already been set from the existing header. */
    new_hdr.a_trsize    = 0;
    new_hdr.a_drsize    = 0;
    if (entry_address)
	new_hdr.a_entry = entry_address;

    ohdr = new_hdr;		    /* Save hdr before adjustments, for msgs. */

    /* Adjust data/bss boundary. */
    if ( bss_start != 0 ) {
	/* (Up) to page boundary */
	bss_start = AdjustDataBssBoundary (bss_start);
	if ( bss_start > LastDataAddress) {
	    char buf[80];
	    Sprintf ( buf,
		"unexec: Specified bss_start( %x ) is past end of program.\n",
		bss_start );
	    ERROR(buf);
	    return (FAIL);
	}
	new_hdr.a_bss = LastDataAddress - bss_start;   /* Remainder is bss. */
    } else {
	/* Default:  make all previously bss data be in writable
	   initialized data segment.  bss segment size in dumped image will
	   be zero. */
	new_hdr.a_bss = 0;
	bss_start = UpToPage (LastDataAddress);
    }

    /* Adjust text/data boundary. */
    if (data_start != 0) {
	/* (Down) to page boundary. */
	data_start = AdjustTextDataBoundary (data_start);
    } else {
	data_start = new_hdr.a_text + TEXT_START;
    }

    new_hdr.a_data = bss_start - data_start;  /* Data spans between text and bss */
    new_hdr.a_text = data_start - TEXT_START;

    if ( data_start > bss_start ) {	/* Can't have negative data size. */
	char buf[80];
	Sprintf( buf, 
	    "unexec: data_start(%x) can't be greater than bss_start( %x ).\n",
	    data_start, bss_start );
	ERROR (buf);
	return (FAIL);
    }
    report (&ohdr, &new_hdr);

/*    write_hdr (new);*/
    return (SUCCEED);
}


/* write_hdr writes the header previously constructed in new_hdr to the
   beginning of the new a.out file. */
hidden int
write_hdr (new)
int new;	    /* fd of new a.out file */
{
    lseek (new, 0L, 0);	/* header goes at very beginning */
    if ( write( new, &new_hdr, sizeof new_hdr ) != sizeof new_hdr ) {
	ERROR ( "Couldn't write header to new a.out file\n" );
	return (FAIL);
    }
    return (SUCCEED);
}

/* **********************************************************************
 * write_seg
 *
 * Writes a block of memory (a "segment"), starting at memptr and spanning
 * size bytes, to the given file starting at file_offset.
 */
hidden int
write_seg (name, fd, fileoffset, memptr, size)
char *name;
int fd;			/* fd of new a.out file */
long fileoffset;	/* offset in a.out file to write this segment */
char *memptr;		/* starting address of segment in current process's
			   memory */
int size;		/* size of segment in current process's memory */
{
    int ret;
    register int i = 0;

    lseek (fd, (long) fileoffset, 0);
    while (i < size) {
	register int nwrite = 512;

	if (nwrite > size - i)
	    nwrite = size - i;
	ret = write (fd, memptr, nwrite);
	if (ret == FAIL && errno == EFAULT) {
	    lseek (fd, (long) (fileoffset + i + nwrite), 0);
	} else if (nwrite != ret) {
	    char buf[80];
	    Sprintf (buf,
"unexec: Failed writing %s segment:\n\
	memptr 0x%x i 0x%x nwrite 0x%x ret 0x%x errno %d\n",
			 name, memptr, i, nwrite, ret, errno);
	    ERROR (buf);
	    return (FAIL);
	}
	i += nwrite;
	memptr += nwrite;
    }
    return (i);
}


/* ****************************************************************
 * copy_text_and_data
 *
 * Copy the text and data segments from memory to the new a.out
 */
hidden int
copy_text_and_data (new)
int new;
{
    int size;
    int nwrite;
    char *ptr;

    /* write text segment */
    size = new_hdr.a_text;
    ptr = (char *) N_TXTADDR (new_hdr);
    nwrite = write_seg ("text", new, (long) N_TXTOFF (new_hdr), ptr, size);
    if (nwrite != size)
	return (FAIL);

    /* write data segment */
    size = new_hdr.a_data;
    ptr = (char *) N_DATADDR (new_hdr);
    nwrite = write_seg ("data", new, (long) N_DATOFF (new_hdr), ptr, size);
    if (nwrite != size)
	return (FAIL);
    return (SUCCEED);
}

/* ****************************************************************
 * copy_sym
 *
 * Copy the relocation information and symbol table from the a.out to the new
 */
static int
copy_sym( new, a_out )
int new, a_out;
{
#   define PSIZE	    10240   /* size of buffer for symbol table */
    char page[PSIZE];
    int n;

    if (a_out == FAIL)
	return (SUCCEED);

    lseek (a_out, (long) N_SYMOFF (a_out_hdr), 0);  /* Position template to symtab.*/
    lseek (new, (long) N_SYMOFF (new_hdr), 0);	    /* Position new to symtab.*/
    while ( (n = read( a_out, page, PSIZE )) > 0 ) {
	if ( write( new, page, n ) != n ) {
	    perror ("Error writing symbol table to new a.out");
	    ERROR ("new a.out should be ok otherwise.\n");
	    return (SUCCEED);
	}
    }
    if ( n < 0 ) {
	perror ("Error reading symbol table from a.out\n");
	ERROR ("new a.out should be ok otherwise.\n");
    }
    return (SUCCEED);
}

/* ****************************************************************
 * mark_x
 *
 * After succesfully building the new a.out, mark it executable
 */
hidden
mark_x (name)
char *name;
{
    struct stat sbuf;
    int um;

    um = umask (0777);
    umask (um);
    if (stat(name, &sbuf) == FAIL) {
	perror ("Can't stat new a.out" );
	Fprintf (stderr, "Setting protection to %o\n", 0777 & ~um );
	sbuf.st_mode = 0777;
    }
    sbuf.st_mode |= 0111 & ~um;
    if (chmod(name, sbuf.st_mode) == FAIL)
	perror("Couldn't change mode of new a.out to executable");

}
#else
int unexec_Dummy;	/* to keep symbol table from being empty */
#endif	/* DUMPABLE */
