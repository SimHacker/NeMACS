/* exobname.h	Executable object namespace management
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This file uses pointers to structures defined in:
 *	"exob.h"	struct exob
 */


/* If NEW_MACS is true, the exob names will be stored in a dynamically
 * allocated area instead of in a fixed array.  The restriction is that
 * there must be a fair number of namespace slots very early on so the
 * DefProc and other friends have room to grow.  Once all the InitXxx()
 * routines have finished, the dynamic stuff can take over.  However, in
 * case this code is wrong, turning NEW_MACS off will revert back to the
 * old code.  -sjf
 */
#define		NEW_MACS	FALSE

/* If MALLOC_MACRO_TABLE is TRUE, storage for the macro name table will be
 * allocated using malloc.  Otherwise, it will be kept in an array.
 */
#define		MALLOC_MACRO_TABLE	TRUE /*(NEW_MACS || SYS_MAC)*/

/* maxmacs gives the maximum number of macros that may be defined. */
#if	SMALL
#   define  maxmacs	1400
#else
#   define  maxmacs	2048
#endif

#if	NEW_MACS
#   undef	maxmacs
#   define	maxmacs	400
#endif


extern int      NMacs;		/* the number of defined macros */

#if	NEW_MACS
#   define		    MAC_INCR	64
    extern int		    NMacAlloc;    /* # of name slots allocated */
#endif

#if	MALLOC_MACRO_TABLE

    extern char		    **MacNames;
    extern struct exob	    **MacBodies;

#else

    extern char		*MacNames[maxmacs + 1]; /* The names of the exobs */
    extern struct exob	*MacBodies[maxmacs];    /* their bodies */

#endif
