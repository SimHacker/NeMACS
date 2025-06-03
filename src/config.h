/* config.h	compile time configuration parameters
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This file contains definitions of the compile time configuration
 * parameters.  There are three sections: 
 *
 *    -	system dependent	select 4.2bsd, System V, VMS, etc.
 *    -	machine dependent	select 68K, VAX, etc.
 *    -	miscellaneous		configure for user preferences
 *
 * You probably don't need to change anything in the last section.
 * See the Emacs Installation Guide for details on what these options
 * do.
 *
 * The boolean #defines should be either TRUE or FALSE to enable/disable
 * the specified feature.
 */

#ifndef TRUE
#define		TRUE		1
#define		FALSE		0
#endif

/* +++ CONFIG +++ */

/*********************  System specific section  *********************/

/* Set exactly one of the following TRUE, and all the rest FALSE
 */
#define		SYS_III		FALSE	/* ATT or Unisoft system III */
#define		SYS_V		TRUE	/* ATT or Unisoft system V */
#define		SYS_V7		FALSE
#define		SYS_4_1		FALSE	/* Berkeley 4.1bsd */
#define		SYS_4_2		FALSE	/* Berkeley 4.2bsd */
#define		SYS_4_3		FALSE	/* Berkeley 4.3bsd */
#define		SYS_VMS		FALSE
#define		SYS_AMIGA	FALSE	/* Commodore Amiga */
#define		SYS_MAC		FALSE	/* Apple Machintosh */
#define		SYS_MSDOS	FALSE	/* MS-DOS 2.1x and 3.[01]0 */

/* The following further identify the type of system, as given above.  Set to
 * TRUE those that apply.
 */
#define		SYS_XNX86	FALSE	/* Xenix on 8086-family */
#define		SYS_SCO		FALSE	/* TRUE if Santa Cruz Xenix */
#define		SYS_MICROSOFT	FALSE	/* TRUE if Microsoft Xenix */
					/* (as are IBM releases) */

#define		SYS_UNISOFT	FALSE	/* TRUE if Unisoft port */


/*********************  Machine dependent section  *********************/

#define MACHINE_NAME   	"IBMRT/AIX"
				/* This string identifies the machine type.
				 * Nothing uses it at the moment.  It might be
				 * used to construct the Emacs version string
				 * that is displayed when Emacs up.  In any
				 * case, it need not be in any particular
				 * format.
				 */

/* Specially supported machine types.  If you have one of these, set its
 * symbol TRUE, otherwise leave them all false.  Be sure to set the processor
 * type (in the next group) in any case.
 */
#define MACH_NBI        FALSE	/* if NBI U! workstation */
#define MACH_HP9K3	FALSE	/* if HP 9000 series 300 */
#define MACH_SUN	FALSE	/* Sun Microsystems Workstation */
#define MACH_IP32	FALSE	/* Intergraph InterPro32 workstation */
#define MACH_APOLLO	FALSE	/* Apollo SR9 */
#define MACH_SGI	FALSE	/* Silicon Graphics IRIS */
#define MACH_NTDV1	FALSE	/* Northern Telecom DV-1 */
#define MACH_CADMUS	FALSE	/* Cadmus */
#define MACH_PCS	FALSE	/* PCS Cadmus, European style */
#define MACH_PIXEL	FALSE	/* xePIX (nee Pixel) 100/AP or 80 */
#define	MACH_IBMPC	FALSE	/* 99% to 100% IBM-PC compatiables */
#define	MACH_MSDOS	FALSE   /* generic ANSI.SYS output */
#define	MACH_RAINBOW	FALSE	/* Dec Rainbow */
#define	MACH_TIPRO	FALSE	/* TI Professional PC */
#define	MACH_HP150	FALSE	/* HP 150 */
#define MACH_MASSCOMP	FALSE	/* Masscomp */
#define	MACH_CRDS	FALSE	/* Charles River Data systems */
#define MACH_STRIDE	FALSE	/* Stride 400 series */

/* Processor type.  Always set exactly ONE of these TRUE.
 */
#define MACH_68K	FALSE	/* if 68000 */
#define MACH_32K	FALSE	/* if NS320xx */
#define MACH_VAX	FALSE	/* if VAX */
#define	MACH_8086	FALSE	/* if 8086, 8088, 80186 */
#define MACH_80286	FALSE	/* if 80286 */
#define MACH_80386	FALSE	/* if 80386 */
#define	MACH_IBMRT	TRUE	/* if IBM-PC/RT */
#define MACH_PYRAMID	FALSE	/* if Pyramid */
#define MACH_GOULD	FALSE	/* if Gould */
#define MACH_PERKEL	FALSE	/* if Perkin-Elmer */
#define	MACH_HP9K5	FALSE	/* if HP 9000 series 500 */
#define MACH_3B		FALSE	/* if AT&T 3B series */
#define MACH_MIPS	FALSE	/* if MIPS processor */
#define MACH_TITAN	FALSE	/* if DECWRL Titan */
#define MACH_CRAY	FALSE	/* if Cray UniCos */
#define	MACH_SPARC	FALSE	/* if Sun 4 Sparc chip */


#define LONGNAMES	TRUE	
				/* FALSE if extern symbols must be unique
				 * within 8 chars
				 */

/* You can leave LONGNAMES set to TRUE and skip the rest of this file
 * if you are compiling on one of the following systems:
 *	4.1bsd
 *	4.2bsd
 *	System Vr2
 *	Xenix 286
 *	Silicon Graphics System V
 *	Pixel versions >= 2.00
 *
 * These systems have no problems with any identifier length (i.e., they
 * can compile the "longname" sources without map.h).
 *
 * Otherwise, you may have to uncomment the map.h line to map long
 * identifier names into shorter names.  If you're really unlucky, you may
 * have a system that can't use this mapping trick; you'll have to use a
 * set of sources that has had the transformation done to them with m4.
 *
 * On some systems the map.h trick works, because the preprocessor
 * can accept names that are unique within 16 characters, even though the
 * linker demands that they be unique within 8 characters.  Include map.h
 * on such systems.  Systems where this is known to work:
 *	Unisoft System V    (Heurikon, Convergent)
 *	HP9000/500
 *
 * Some systems cannot use map.h because there are then "too many defines":
 *	Unisoft V7	    Dual release 1.60 (at least)
 *	Unisoft SYS_III	    Cadmus, PCS (European Cadmus)
 *
 * Other systems cannot use map.h because even the preprocessor cannot
 * resolve names that are not unique within 8 characters:
 *	Plexus P/60
 *	System Vr0,1
 *	Macintosh Aztec C version 
 *
 * On such systems you must use the preprocessor supplied in the Emacs
 * distribution in src/D.helpers/D.cpp instead of the one supplied by the
 * system.  (See the Emacs Installation Guide for details).
 */

/**************  Miscellaneous config paramters  **************************/

#define SMALL		FALSE
				/* Setting SMALL TRUE generally influences the
				 * settings of other parameters to reduce the
				 * size of the Emacs image.  It reduces the
				 * size of various arrays, such as the abbrev
				 * and syntax tables, the undo memory, the
				 * number of macro (function) names, the max
				 * size of a regular expression, and
				 * eliminates most terminal drivers (see
				 * Trm.c).
				 */

/**************  indicate which features the system has  ******************/

/* fd_set appears to be on all 4.2, except that Pyramid renamed it to fd_set_t
 * (argh!).  Look in your <sys/types.h>.
 */
#define HAS_FDSET	FALSE
#define HAS_KILLPG	FALSE    /* FALSE if killpg(2) system call exists */
#define HAS_PUTENV	TRUE
#define HAS_NAMEDPIPE	TRUE
#define HAS_SYMLINKS	FALSE
#define HAS_FCNTL	TRUE
#define HAS_SELECT	FALSE
#define HAS_DOPRNT	FALSE

/* Systems that implement the bsd directory structure with variable-length
 * file names should have HAS_BSD_DIR == TRUE.  Such systems must provide
 * opendir, closedir, and readdir for use by filecomp.c,
 * D.helpers/mergemail.c, and D.unix/getwd.c to access directory entries.
 * Otherwise, the system is assumed to have the fixed-length-name V7/SystemV
 * directory structure, and the BSD-simulation library (D.unix/nonbsddir.h,
 * D.unix/xxxdir.c) will be used to access directory entries.  These functions
 * assume maximum 14 character file names.
 */

#define HAS_BSD_DIR	FALSE

/* --- CONFIG --- */

/**********************************************************************
 * You probably don't have to change anything after this line, unless *
 * you are moving Emacs to a machine where it has not been before.    *
 **********************************************************************/

/* machine type sanity check */

#if !MACH_32K && MACH_IP32
#define MACH_32K    TRUE
#endif

#if (MACH_80286 || MACH_IBMPC || MACH_MSDOS || MACH_RAINBOW || MACH_TIPRO || MACH_HP150)
#undef MACH_8086
#define MACH_8086	TRUE
#endif

#ifdef CRAY
#define MACH_CRAY	TRUE
#endif

/***********  System type sanity checks and modifications  ****************/

/* We treat SYS_4_3 as a modifier to SYS_4_2, which is forced TRUE.  This is
 * somewhat of a crock, but is the easiest way for now.
 */
#if SYS_4_3
#   undef SYS_4_2
#   define SYS_4_2	    TRUE
#endif


/* Xenix runs on several processors, including the 8086 and 68k.  Emacs
 * specially treats only the 8086 version.  A Xenix may be Microsoft brand
 * (same as IBM) or Santa Cruz Operation (SCO) brand.  Other Xenixes may
 * exist, but Emacs knows not of them.
 */
#ifndef M_XENIX			/* defined on microsoft, at least */
#   undef   SYS_XNX86
#   undef   SYS_SCO
#   undef   SYS_MICROSOFT
#   define  SYS_XNX86	    FALSE
#   define  SYS_SCO	    FALSE
#   define  SYS_MICROSOFT   FALSE
#endif

#if SYS_SCO && SYS_MICROSOFT	/* can't be both */
#undef SYS_SCO			/* most likely microsoft */
#define SYS_SCO FALSE
#endif

#if SYS_SCO || SYS_MICROSOFT
#   undef SYS_XNX86
#   define SYS_XNX86	TRUE
#endif

/* LightspeedC does not have the "defined" operator...
 */
#if SYS_MAC
#   define SYS_UNIX	FALSE
#else
#   if defined(unix) || defined(xenix) || SYS_XNX86 || SYS_V
#	define SYS_UNIX	TRUE 
#   else
#	define SYS_UNIX	FALSE
#   endif
#endif


#if SYS_UNIX
#   include <signal.h>	    /* SysSignal.h won't include this again later */
#endif

/* Silicon Graphics pre-5.3 system V lacks the select system call, so
 * we have to resort to the following to catch it.
 */
#if MACH_SGI
#   ifndef SIG_HOLD
#	undef HAS_SELECT
#	define HAS_SELECT  FALSE
#   endif
#endif



/******************  system function name mappings  *********************/

#if !(SYS_4_1 || SYS_4_2 || MACH_HP9K5 || MACH_HP9K3) || MACH_APOLLO
#define vfork	 fork
#endif

/* masscomp has neither bcopy/bcmp nor memcpy/memcmp (argh!).  Such systems
 * use generic bcopy/bcmp in bcopy.c, so make sure they are not #define'ed
 * here.
 */
#if (SYS_V && !MACH_SGI && !MACH_MASSCOMP) || SYS_XNX86
#   if SYS_UNISOFT
#	define bcopy(s, d, n)	(void) blt(d,s,n)
#   else
#	define bcopy(s, d, n)	(void) memcpy(d, s, n)
#   endif
#   define bcmp			memcmp
#endif

#if !LONGNAMES
#   include	"map.h"		/* for long name mapping */
#endif

/**************************  word alignment  ***************************/

/* BIGENDIAN is TRUE if the machine stores integer values that are longer than
 * one byte with the higher-order bits in bytes at lower addresses.
 * This is used to convert internal integer representations to common network
 * byte ordering, and for compiled MLisp object files.
 */
#define BIGENDIAN   !(MACH_VAX || MACH_80386)

#if MACH_CRAY
#   define ALIGNMENT	8
#endif


/* If the machine type is not one of those above, specify its alignment
 * requirements by setting ALIGNMENT to one of the following.  This tells
 * whether your CPU can access longwords and pointers on byte, word, or
 * longword boundaries.  Most machines should use the value 4, even if they
 * can use smaller alignments, so that .mo files and databases (.dat, .dir,
 * .pag) may be shared on network fileservers.
 *
 *	1   if your machine doesn't care about boundaries, i.e., byte
 *	    alignment	    NOTE THIS DOES NOT WORK!!!
 *	2   if your machine only deals with word (16 bit)
 *	    boundaries (68000, VAX)
 *	4   if your machine wants longword (32 bit) boundaries.  Most machines
 *	    should use this.
 *	    (SPARC, Pyramid, Perkin-Elmer, 3B, Gould)
 *	8   if your machine wants quadword (64 bit) boundaries. (Cray)
 */
/*undef ALIGNMENT	/* uncomment to force ALIGNMENT to 4 */

#ifndef ALIGNMENT
#   define ALIGNMENT	4
#endif


/*******************************************************************\
* 								    *
* 		Miscellaneous and experimental stuff		    *
* 								    *
\*******************************************************************/

/* Force certain machines to use a small Emacs. */

#if MACH_8086 || MACH_IP32 || SYS_MAC
#   undef SMALL
#   define SMALL    TRUE
#endif

/* KANJI support involves changes to the command dispatcher to allow
 * input codes to be composed of more than one byte, and to the
 * display code to allow for multiple-byte codes that occupy one screen
 * column.  The most complicated changes are to the search functions
 * in search.c.
 * Set exactly one of UJIS or SJIS true; these have an effect only when KANJI
 * is TRUE.
 */
#define KANJI		    FALSE	/* TRUE to enable KANJI support */
#define UJIS		    TRUE
#define SJIS		    FALSE

/* Set EIGHT_BIT_CHARS TRUE to allow input characters to be eight bits wide.
 * With eight-bit characters, syntax tables and keymaps have 256 entries
 * instead of 128.  Regardless of the setting of EIGHT_BIT_CHARS, characters
 * in the buffer are always eight bits wide, and the display code knows how to
 * display them as long as there are font members for them, at the discretion
 * of the terminal driver.  See the documentation for map-meta-to-prefix.
 */
#define EIGHT_BIT_CHARS	    (SYS_MAC || MACH_SUN)

#if KANJI			/* KANJI requires eight-bit characters */
#   undef EIGHT_BIT_CHARS
#   define EIGHT_BIT_CHARS  TRUE
#endif

/* NB:  Don't mess with this.  It is experimental and will not work right.
 * Define FULL_EMACS TRUE if the full version of Emacs is to be created.  If
 * it is FALSE, it will take out lots of stuff.
 */
#define	    FULL_EMACS	TRUE	
#define	    MINIMACS	FULL_EMACS == 0

#define	    ABBREVS		    TRUE    /* true to enable abbrevs. */
#define	    VIRTUAL_BUFFER_BOUNDS   TRUE
#define	    BUFSPEC_VARIABLES	    TRUE
#define	    REPLACECASE		    TRUE
#define	    REGEXP		    TRUE    /* TRUE for regular expressions */
#define	    EXTLANG		    TRUE    /* TRUE for extension language */

/* config.h ends here */
