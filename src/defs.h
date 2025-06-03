/* defs.h	global definitions available in all Emacs source files
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 *  Files that must be included before this file:
 *	<stdio.h>	to define NULL - if not, it will be defined here
 */

/********************  Emacs data types used in C code  *******************/

typedef long	    bufpos;	    /* anything that can hold a buffer
				     * position as a positive integer.  Must
				     * be long on machines where ints are
				     * 16-bits.
				     */
typedef long	    SysIntVar;	    /* system integer variable */

typedef int	    WiredFunction;  /* kernel functions, written in C, that
				     * are made accessible to the user via
				     * DefOperator (see exobname.c).  A wired
				     * function returns zero upon success and
				     * negative if it thinks the current
				     * recursive edit or session should exit.
				     * Positive values are reserved.
				     */
typedef int	    boolean;	    /* for values that can be TRUE or FALSE */
typedef int	    MacroLength;    /* holds keyboard macro length */

typedef short FontIndex;
typedef short TrmIndex;		/* ID of Trm */
typedef short FrameIndex;	/* global ID of Frame.  This is unique among
				 * all Frames of all Trms.
				 */
typedef short TrmFrameIndex;	/* ID of Frame as known by the Trm that owns
				 * it; this is distinct from its global ID,
				 * which is unique among all Frames of all
				 * Trms.
				 */
#define EMACS	    TRUE
				/* This tells various portable header files
				 * that they should define things specific to
				 * Emacs.  Other programs can leave this
				 * undefined to use all but the Emacs-specific
				 * things.
				 */

typedef int	    success;	/* for things that return SUCCEED or FAIL */
#define	SUCCEED	    0
#define	FAIL	   -1

#define DONTCARE   -1		/* complements TRUE and FALSE */

#define SAME	    0		/* for return values of strcmp, strncmp */

#define	visible			/* for externally accessible things */
#define	hidden	    static	/* for local things */

#define MINSHORT    -32768	/* minimum signed short value */
#define MAXSHORT    32767	/* maximum signed short value */

#if 0
typedef long	time_t;		/* some systems might not have this (?) */
#endif

/******* Ascii manipulation and mnemonic control character definitions ******/

#define		Ctl(c)		((c)&037)
#define ESC	0x1b		/* ascii escape */
#define SPACE	0x20		/* ascii space */
#define DEL	0x7f		/* ascii delete */

/*****************  Character-set related definitions  **************/
/* These might later go into a new .h file... */
#if EIGHT_BIT_CHARS
#   define LAST_CHAR	0xff
    typedef int	DispChar;
#else
#   define LAST_CHAR	0x7f
    typedef char DispChar;
#endif

/* CharMask produces a value that is guaranteed to be between zero and
 * LAST_CHAR, inclusive.  It is used on characters that must be looked up in
 * arrays such as keymaps and syntax tables, and to avoid sign-extension
 * problems in comparisons.
 */
#define CharMask(c)  ((c) & LAST_CHAR)	/* evaluate argument only once! */

#if KANJI
/*
 *	Kanji-code handling routine
 *	Copyright(c) 1986, 1987  D.I.T., All rights reserved.
 *	Written by Y.Tokugawa (seismo!vortex!rena!toku)
 */

typedef unsigned char KCHAR;
#define UC(c)	((KCHAR)(c))

#if UJIS
#   define IsKanji(c) (UC(c) >= 0xa1 && UC(c) <= 0xfe)
#   define IsKana(c) (UC(c) == 0x8e)
#   define Is2ByteChar(c) (((c) & 0200) != 0)
#else /* if not UJIS then SJIS */
#   define IsKanji(c) ((UC(c) >= 0x81 && UC(c) <= 0x9f) || \
	(UC(c) >= 0xe0 && UC(c) <= 0xfc))
#   define IsKana(c) (UC(c) >= 0xa1 && UC(c) <= 0xdf)
#   define Is2ByteChar(c) IsKanji(c)
#endif
#endif

/***********************  Miscellaneous macros ****************************/

#ifndef NULL			/* if not already defined by stdio.h */
#define NULL	    0
#endif

/* lintproofing definitions of NULL.  Each header file that defines a struct
 * also defines a NULL pointer for that struct, which is usually just a
 * cast of NULL to the proper type.  ALL of these "null object pointers"
 * begin with the prefix "NULL".
 */

#define NULLCHARP   ((char *) NULL)
#define NULLFUNC    ((int (*)()) NULL)	/* pointer to function returning int */

#define STRNULL(s)  ( (s) == NULLCHARP || *(s) == 0 )

#ifndef MAX
#define MAX(a, b)     ((a) > (b) ? (a) : (b))
#define MIN(a, b)     ((a) < (b) ? (a) : (b))
#endif

/* DSecToSec converts deciseconds to seconds.  Used for timeout values. */
#define	    DSecToSec(t)    ((unsigned short)(t+5)/((short)10))


/* NLINT normally expands to 1.  It is used in if conditions in the
 * definitions of various macros whose bodies consist of more than one
 * executable statement.  In order to ensure that the macro will nevertheless
 * expand to something that is a single statement, the statements are enclosed
 * in the body of "if(1) { <statements> } else".  This makes SysV lint
 * complain about "constant in conditional context" so we use NLINT instead of
 * 1.  Under lint, NLINT expands to Emacs_Err, which is chosen because it is
 * accessible in all modules.
 */
#ifdef lint
#   define NLINT    Emacs_Err
#else
#   define NLINT    1
#endif

/*********************** Global size constants **************************/

#define PATHLEN		200	/* Max. length of path name */

#define MAXTTYNAMELEN	20	/* Max. length of tty and pty device name */
				/*   (probably won't be a full path name) */
#define	MAXMBUFINLEN	100	/* max. length of input typed into minibuf */
#define MAXPROMPTLEN	40	/* max. length of minibuffer prompt */
#define MAXDSPLINELEN	133	/* max. length of display line */
#define MAXKEYSEQLEN	100	/* max. length of keystroke sequence buffer */
#define MAXMACNAMELEN	200	/* max. length of macro name */
#define MAXSHCOMLEN	1000	/* max. length of shell command */
				/*   (perhaps expanded) */
#define MAXCOMWORDS	500	/* max. number of words in expanded shell */
				/*   command */

#define MAXGMODESTRLEN	30	/* max. length of global mode string */
#define MAXMDSTRLEN	30	/* max. length of buffer mode string */
#define MAXMDFMTLEN	120	/* max. length of mode line format string */
#define MAXPREFIXLEN	20	/* max. length of fill prefix string */


/*********  Declaration of system variables and library functions  **********/

#ifdef lint
extern char    *strncpy (), *strcpy ();
extern char    *strcat (), *strncat ();
extern char    *sprintf ();
#endif

/* lintproofing macros
 */
#define Strncpy	(void) strncpy
#define Strcpy	(void) strcpy
#define Strcat	(void) strcat
#define Strncat	(void) strncat
#define Sprintf (void) sprintf
#define Printf	(void) printf
#define Putchar	(void) putchar
#define Putc	(void) putc
#define Fprintf	(void) fprintf
#define Fflush	(void) fflush
#define Bcopy(s, d, n)		bcopy ((char *)(s), (char *)(d), (int)(n))
#define Bzero(d, n)		bzero ((char *)(d), (int)(n))


/***********  Declaration of globally used Emacs functions  ******************/

extern char    *BrGetstr ();	/* get a string via typein w/prefix */
extern char    *GetFileName ();	/* get a filename with expansion and help */
extern char    *GetCStr ();	/* get string with length via typein */
extern char    *getstr ();	/* get a string via typein */
extern bufpos   getnum ();	/* get an integer via typein */
extern char    *getkey ();	/* get a key sequence via typein */

extern char    *SaveAbs ();	/* ret a ptr to a copy of the absolute
				 * filename
				 */
extern char    *savestr ();	/* save a copy of a string in core memory. */
extern char    *findfile ();	/* confirm a file through EPATH */
extern char    *shell ();	/* return the name of the user's shell */
/*extern int      YesP ();	/* universal getword filter predicate */
#define YesP	((int (*)()) NULL)

extern bufpos   StrToInt ();	/* minibuf.c */

/******* external declaration of global Emacs variables and buffers ********/

extern char     Err_buf[];
extern char     Msg_buf[];
extern SysIntVar Last_msg;
extern int      Emacs_Err;	/* nonzero if Err_buf represents an error */

/*************  terminal name-to-driver table entry ***********************/

/* struct termtype associates a terminal type, as specified in the TERM
 * environment variable, with the driver that is to be used with that
 * terminal.  This is used in config.c to define the table that specifies
 * which terminal driver to use for particular terminal types, and in
 * D.term/Trm.c to choose the terminal driver from that table.
 */

struct termtype {
    char   *name;		/* first part of the name */
    int    (*startup)();	/* driver's setup entry point */
    char   *driverName;		/* name of associated driver */
};

/******************  system-dependent name mapping  ***********************/

/* These mappings are designed to avoid collisions between identifiers due to
 * deficiencies in linkers, such as identifier length or indistinguishable
 * case problems.  These should really be incorporated into map.h somehow
 * (e.g.  D.vms/map.h), but there aren't enough of them to justify that quite
 * yet.
 */

 
