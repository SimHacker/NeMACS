/* mlcompile.h	    definitions for MLisp compiled objects
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1983	James Gosling
 *
 * Files that must be included before this file:
 *      <sys/types.h>
 *	"config.h"
 *
 * This file uses pointers to structures defined in
 *	"exob.h"	struct exob
 *	"mlvars.h"	VariableName
 */


/************************************************************************\
* 									 *
* Emacs compiles to an interpretive byte code.  This byte code does not	 *
* contain special opcodes for any of the primitive operations, it	 *
* doesn't need them for performance.  There are only opcodes for	 *
* procedure calls and the leaf nodes: integers, strings and variables.	 *
* 									 *
* Strings, variables and procedure calls all use a `LinkPrefix' block.	 *
* The block may be right with the opcode (a `herestr') or it may be	 *
* somewhere else (a `remotestr').  `herestr's exist so that there is no	 *
* need for a seperate dictionary, and `remotestr's exist so that	 *
* opcodes can share LinkPrefix's.  Within one compiled module, no two	 *
* LinkPrefixes have the same string body.  LinkPrefixs have several	 *
* associated links: for example, if a LinkPrefix is used to reference a	 *
* variable, then the first time it is used the variable is looked up	 *
* and the appropriate link field will be filled in to point to it.	 *
* Subsequent uses don't need to do the lookup.  This is something like	 *
* a Multics dynamic link.						 *
* 									 *
* Each compiled operation contains an offset to the next opcode.  For a	 *
* procedure call, all the operands are laid out following the call and	 *
* preceeding the `next opcode'.  You can think of this as a polish	 *
* prefix organisation with the offset to the next opcode bounding the	 *
* arguments.								 *
* 									 *
\************************************************************************/

#define PYRMLOBJ	FALSE	/* set TRUE for Pyramid compatible .mo */

/* #undef ALIGNMENT		/* uncomment to force to 4 */
#ifndef ALIGNMENT
#   define ALIGNMENT 4
#endif

/* AlignedObject and AlignObject ensure that mlisp code is always accessed
 * and stored on the proper boundary for the machine.
*
 * AlignedObject    given a char pointer, returns a pointer that is aligned to
 *		    the next boundary above that pointer.
 *
 * AlignObject	    given a code_offset (an integer-type value, NOT a char
 *		    pointer), return the number of bytes that must be added to
 *		    the offset to make the total be a multiple of the
 *		    ALIGNMENT.
 */

#if    ALIGNMENT == 8
#   define	AlignedObject(obj) 	(((obj) + 8) & ~7)
#   if MACH_CRAY
#   define 	AlignObject(foo) 	((8 - (int) ((unsigned)(foo)>>61)) & 7)
#   else
#   define 	AlignObject(foo) 	((8 - (int) (foo)) & 7)
#   endif
    typedef long Short;
    typedef long Char;
#endif

#if    ALIGNMENT == 4
#   define	AlignedObject(obj) 	(((obj) + 4) & ~3)
#   define 	AlignObject(foo) 	((4 - (int) (foo)) & 3)
    typedef long Short;
    typedef short Char;
#endif

#if    ALIGNMENT == 2
#   define 	AlignedObject(obj) 	(((obj) + 2) & ~1)
#   define 	AlignObject(foo) 	((int) (foo) & 1)
    typedef short Short;
    typedef char Char;
#endif

/* Alignment 1 does not work.  Don't try it.  The original Gosling code
 * did the equivalent of Alignment 2.
 */
#if ALIGNMENT == 1
#   define		AlignedObject(obj)	obj
#   define		AlignObject(obj)	0
    typedef short Short;
    typedef char Char;
#endif

typedef long code_offset;	/* offset into block of compiled code */
typedef code_offset LinkOffset;	/* LinkPrefix offset within compiled code */


/*******************  Unique MLisp object file headers  *******************/

/* Compiled Emacs modules use these to identify themselves as such
 */

#if PYRMLOBJ
#   define MLObjMagic	0743
#   define MLObjMajor	0x19c1
#   define MLObjMinor	0x9067

    typedef struct {
	int		magic;
	short           objmajor;
	short           objminor;
    } MLObjHeader;

#   define EmacsMagic	{ MLObjMagic, MLObjMajor, MLObjMinor }
#   define IsMLMagic(m)	((m).magic == MLObjMagic)
#else
#   define EmacsMagic	(0x1e0 + 16*(BIGENDIAN) + ALIGNMENT)
#   define IsMLMagic(m)	((m) == EmacsMagic)
    typedef Short MLObjHeader;
#endif


/*****************************************************************************\
*									      *
* 	Macros for getting at parts of the MLisp object code structures	      *
*									      *
\*****************************************************************************/

/*
 *  StringAfter	    points to the string following given linkprefix
 *
 *  LinkPrefixOf    points at linkprefix of a given i-statement.  If the
 * 		    statement is a herestr, the linkprefix immediately
 * 		    follows it in the bytestream.  If it is a remotestr,
 * 		    the linkprefix will be at the position given by the
 * 		    offset in the str field.
 *
 *  SkipDebugStatement accepts two lvalues, LINKPREFIX *l and
 *		    ISTATEMENT *is.  If is points at a debugging i-statement,
 *		    it is advanced to the i-statement just after it (which
 *		    is supposed to be a function call).  l is left set to
 *		    the linkprefix of that i-statement.
 *
 *  IStatementAfter points at the i-statement lying after given one.
 *		    Requires the given statement's linkprefix as well.
 *
 *  NextIStatement  points at next executable i-statement after given one
 *
 *  SetIStatementNext sets up the given i-statement so that its "next
 *		    executable i-statement" will be the one at which pc
 *		    now points.
 *
 * Compiled MLisp code is stored in a block of memory that is accessed by
 * specifying an offset into the block.  These offsets are of type
 * code_offset.
 *
 *  PtoCO	    Given a char * pointing into the code block currently
 *		    being built, return the code_offset that refers to that
 *		    location.
 * 
 *  COtoP	    Given a code_offset into the code block currently being
 *		    built, return a char * pointing at that location.
 */

#if MACH_CRAY
/* The Cray has horribly misbehaved char pointers.  Pointer arithmetic (i.e.,
 * adding integer offsets to pointers) works properly for variables of type
 * char *, but not with other pointers that are cast to char *!  Thus,
 *
 *	char *cp, *cp1;
 *	int *ip;
 *	cp1 =		cp  + 1;    works; cp1 points at char after *cp 
 *	cp1 = ((char *)	ip) + 1;    fails; cp1 points at char at *(cp+8)
 *
 * To get around this, the macros don't try to do arithmetic on cast pointers,
 * but instead call on functions defined in mlcompile.c that do the
 * calculations with pointers of the proper types.
 */
extern char		    *_StringAfter ();
extern struct LinkPrefix    *_LinkPrefixOf ();
extern struct i_statement   *_IStatementAfter ();
extern struct i_statement   *_NextIStatement ();
extern code_offset	     _PtoCO ();
extern			     _SetIStatementNext ();

#define StringAfter(l)		_StringAfter((char *) l)
#define LinkPrefixOf(is)	_LinkPrefixOf((char *)is)
#define IStatementAfter(is,l)	_IStatementAfter ((char *) is, \
						  (struct LinkPrefix *) l)
#define NextIStatement(pc)	_NextIStatement( (char *) pc)
#define SetIStatementNext(is)	_SetIStatementNext ( (char *) is)

#define PtoCO(p)		_PtoCO ((char *) p)
#define COtoP(co)		((code_offset)(co) + code)

#else

#define StringAfter(l)	((char *) l + sizeof(*l))

#define LinkPrefixOf(is) (struct LinkPrefix *) \
	 (((char *)(is)) + (((struct i_statement *)(is))->ophere \
					? sizeof (struct i_statement) \
					: ((struct i_remotestr *)(is))->linkoffset))
#define IStatementAfter(is,l) (struct i_statement *) \
	(((char *) (is)) + (((struct i_statement *)(is))->ophere \
			? sizeof (struct i_herestr) + AlignedObject (l->len) \
			: sizeof (struct i_remotestr)))

#define SkipDebugStatement(l, is)   l = LinkPrefixOf (is); \
				    if (is->op == op_debugtrace) { \
					is = IStatementAfter (is, l); \
					l = LinkPrefixOf (is); }

#define NextIStatement(pc) \
	(struct i_statement *)((char *)(pc)+((struct i_statement *)(pc))->next)

#   if SYS_XNX86
#	define SetIStatementNext(is)	if (NLINT) { \
	    I_STATEMENT *ip = (I_STATEMENT *) (is); \
	    ip->next = pc - (char *) ip; \
	} else
#   else
#	define SetIStatementNext(is) ((I_STATEMENT *) (is))->next = pc - (is)
#   endif

#define PtoCO(p)    (code_offset) (((char *) (p)) - code)
#define COtoP(co)   ((code_offset)(co) + code)

#endif	    /* MACH_CRAY */


/****************************************************************************\
*									     *
* 		      Compiled expressions (i-statements)		     *
*									     *
\****************************************************************************/

#define op_string     1		/* A string constant node */
#define op_word       2		/* A variable */
#define op_number     3		/* An integer */
#define op_call       4		/* A procedure call */
#define op_debugtrace 5		/* Some debugging information */
#define op_libinfo    6		/* LIBINFO (filename and time stamp) {3} */

/* LinkPrefix stores pointers to named objects.  The pointers are initially
 * empty, and will be filled in ("snapped") by looking up the name in the
 * proper dictionary (namespace) for the object the first time the object is
 * referenced.  (This is a multics-style dynamic link.)  All procedure,
 * variable and string references point to one of these beasts.  NOTE:  any
 * combination of the three links may be validly snapped to point to
 * something.
 *
 * func     if this link names a wired proc then this will point to it.
 * blink    if this link names a user  proc then this will point to it.
 * vlink    if this link names a variable then this will point to it.
 * len      the length of the name. The name will immediately follow 
 *          this structure in storage.
 */
typedef struct LinkPrefix {
    int			  (*func) ();
    struct exob		   *blink;
    struct VariableName	   *vlink;
#if PYRMLOBJ
    short		    len;
    short		    lpfxpad;
#else
    Short		    len;
#endif
} LINKPREFIX;


/* i_statement stores a component of an expresssion (a string, variable,
 * or function call).
 *
 * next      the offset of the next compiled thing.
 * op        the opcode.
 * ophere    TRUE if the LinkPrefix used by this block immediately 
 *           follows the block.  If the block is remote then the 
 *           offset to the block will be in 'str'. 
 *	     Undefined for things that don't have linkprefixes (i.e.,
 *	     I_NUMBERs).
 */
typedef struct i_statement {
    LinkOffset      next;		/* was code_offset */
    Char            op;
    Char            ophere;
} I_STATEMENT;

typedef struct i_remotestr {
    struct i_statement i_s;
#if PYRMLOBJ
    short           str;
    short           irempad;
#else
    Short           linkoffset;
#endif
} I_REMOTESTR;

typedef struct i_herestr {
    struct i_statement i_s;
    struct LinkPrefix link;
} I_HERESTR;

typedef struct i_number {		/* An integer */
    struct i_statement i_s;
    long            val;
} I_NUMBER;



/***************************************************************************\
*									    *
* 			External variable declarations			    *
*									    *
\***************************************************************************/

extern int      ExecutedDefun;	/* This is used in lieu of a real garbage
				   collector for compiled code.  If a
				   compiled chunk executes without doing any
				   defuns, then its space will be released.
				   This is so that execute-mlisp-buffer's
				   can be done more freely */
