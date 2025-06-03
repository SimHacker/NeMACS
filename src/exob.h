/* exob.h	the general "executable object"
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * An exob is the fundamental executable object.  There are several types of
 * exobs, which in general fall into two categories:  code objects, which are
 * executed by an interpreter, and special objects, which bring about some
 * special action.
 *
 *	extlang code object an executable block of "compiled" interpreted 
 *			    code. Such code objects are produced by an
 *			    extension language from user-written source code.
 *			    Each extension language provides an interpreter
 *			    for the code objects it produces.  The MLisp code
 *			    object interpreter is mlexec.c$ExecCode.
 *	
 *	wired function	    compiled machine code linked into the Emacs image
 *			    Most of these are coded in C.  These can be
 *			    thought of as code objects whose "interpreter"
 *			    is invoked simply by passing control to their
 *			    entry point.
 *
 *	keyboard macro	    stored set of keystrokes.  Executing a keyboard
 *			    macro causes the keystrokes to be interpreted
 *			    as keyboard commands according to the current
 *			    local and global keymaps, exactly as if they
 *			    had been typed at that point.  These can be
 *			    thought of as code objects whose interpreter is
 *			    kbdmac.c$ExecStr.
 *
 *	keymap		    a special object.  Executing a keymap causes the
 *			    command dispatcher to use it as the local map
 *			    when the next command is read.
 *
 *	autoload	    a special object which is really a placeholder for
 * 			    a code object.  The body of an autoload object is
 * 			    the name of a "defining file", which contains
 * 			    extension language source code that defines
 * 			    (creates) code objects.  Loading the defining file
 * 			    causes its contents to be executed by the
 * 			    appropriate interpreter for its source language.
 * 			    The defining file in this case is presumed to
 * 			    create a new code object with the same name as the
 * 			    autoload object, in effect replacing the latter
 * 			    with a real code object of the same name.
 *			    If the defining file did not produce such a code
 * 			    object (i.e., if after executing it the exob is
 * 			    still an autoload object), an error is raised.
 *
 * An exob may be bound to a key or installed as a hook.  An exob is
 * executed by giving it as an argument to ExecuteBound, which invokes the
 * proper interpreter for it according to its type.  For instance, it
 * invokes ExecStr for keyboard macros, ExecCode for MLisp code objects,
 * and branches to the entry point of wired functions.
 *
 * Keymaps, which are themselves exobs, are in fact arrays of other exobs.
 * The keyboard command dispatcher (keyboard.c$ProcessKeys) looks up the
 * exob associated with a keystroke sequence and invokes ExecuteBound on
 * it.
 *
 * The phrase "boundname" is obsolete, and is being replaced by the word
 * "exob".  For now they are interchangable.
 *
 * Files that must be included before this file:
 *	"config.h"
 *
 * This file uses pointers to structures defined in:
 *	"keyboard.h"	    for struct keymap
 */
#ifndef ExobH

/* +++ CONFIG +++ */

#define	STATICINITUNION FALSE
				/* define this true if your compiler can
				 * statically initialize unions
				 */
#define	FUNCPEQCHARP    TRUE
				/* TRUE if function pointers are the same size
				 * as char pointers.
				 */

#define EXOBSTATS   FALSE
				/* TRUE to collect statistics on exob
				 * execution.
				 */
/* --- CONFIG --- */

/***************************************************************************\
* 									    *
*	    Exob    structure defining a general executable object	    *
* 									    *
\***************************************************************************/


/* BINDKIND identifies the type of exob.  These values are placed in the
 * b_type field of an Exob.  This is really an enumeration type, but we
 * have to implement it this way to pander to mentally bankrupt compilers.
 */
#define BINDKIND	short
#define WiredBound	1	/* a wired-in procedure */
#define MacroBound	2	/* a macro (string) */
#define MLispBound	3	/* an MLisp function */
#define AutoLoadBound	4	/* a function to be autoloaded */
#define KeyBound	5	/* bound to a keymap */
#define SynBound	6	/* synonym.  No boundname ever actually */
				/* has this type; it is only passed as */
				/* an argument to DefMac by SynFunc. */

struct exob {
    union {			    /* the "executable body" of the object */
	struct {			/* keyboard macro body */
	    char           *bm_body;
	    int             bm_len;
	} b_macro;
	struct {			/* "compiled" threaded code */
	    char           *bc_start;
	    char           *bc_end;
	} b_code;
	char           *b_autoload;	/* defining file to autoload */
	int             (*b_proc) ();	/* wired function */
	struct keymap  *b_keymap;	/* keymap */
    }               b_body;
    char           *b_name;	    /* name of exob in exob namespace */

    BINDKIND        b_type;	    /* type (function, macro, keymap, etc) */
    unsigned char   b_StepThrough;  /* TRUE to step through execution */
    unsigned char   b_Interactive;  /* TRUE if invokable interactively */
#if EXOBSTATS
    long	    b_ExecCount;    /* count of invocations */
#endif
};

#define NULLEXOB    ((struct exob *) NULL)

/* The EXOBPROC type is used by DefOperator to construct a statically
 * initialized structure that looks exactly like a struct exob.  If the
 * compiler can statically initialize unions, this is just the same as struct
 * exob.  Otherwise, we must define struct procexob, which is a unionless
 * version of struct exob that will hold only WiredBound type exobs.  However,
 * because it has no unions, it may be statically initialized.
 *
 * Note that this trick will not work if function pointers are not the same
 * size as char pointers, because this lookalike struct will not really look
 * like a struct exob.  In that case, set FUNCPEQCHARP FALSE so the operator
 * boundnames will be initialized at runtime, rather than being statically
 * initialized at compile/link time.
 */

#if     STATICINITUNION
    typedef struct exob EXOBPROC;
#   define InitProcExob(nm, proc)	{proc, nm, WiredBound, 0, 0, 0}
#else

struct procexob {
    int             (*b_proc) ();   /* ptr to the proc.  to which this name is
				     * bound
				     */
    char           *PadHack;	    /* I'm making the brash assumption that
				     * function pointers take as much room as
				     * character pointers.  If this isn't the
				     * case, compile with FUNCPEQCHARP FALSE.
				     */
    char           *b_name;	    /* name to which this exob is bound */
    BINDKIND        b_type;	    /* type of exob this is */
    unsigned char   b_StepThrough;
    unsigned char   b_Interactive;
#if EXOBSTATS
    long	    b_ExecCount;
#endif
};

    typedef struct procexob	EXOBPROC;
#   define InitProcExob(nm, proc)	{proc, 0, nm, WiredBound}

#endif	/* STATICINITUNION */

/***************************************************************************\
* 									    *
* 			  Defining wired functions			    *
* 									    *
\***************************************************************************/

/* A wired function is a C-coded function that is made accessible to the user
 * as a named Emacs function.  The C function returns zero to indicate
 * success, or negative to indicate that it thinks the current recursive edit
 * or session should exit.
 */

/* DefOperator constructs an exob pointing to the given C function, and
 * places it in the exob name space with the given name string.  See
 * exobname.c.
 */
#if	FUNCPEQCHARP
#   define DefOperator(nm, proc) { \
	      static EXOBPROC b = InitProcExob (nm, proc); \
	      *NewNames++ = (struct exob *) &b; }
#else
#   define DefOperator(nm, proc) { \
	      static struct exob b; \
	      b.b_name = nm; b.b_body.b_proc = proc; \
	      b.b_type = WiredBound; \
	      b.b_ExecCount = 0; \
	      *NewNames++ = &b; }
#endif

#define defproc(proc, nm)	DefOperator (nm, proc)

/* IntFunc and StrFunc define MLisp callable functions whose values  will
 * be the given integer  or  string,  respectively.  A  pointer  to  this
 * function can then be put in the b_proc field of an exob, using the
 * DefOperator macro. 
 * The code generated by these macros frequently confuses simple-minded
 * compilers (e.g. Xenix), so avoid using them...
 */

#define IntFunc(name,val)  hidden WiredFunction name() \
				{ SetResultInteger(val); return(0); }
#define StrFunc(name,val)  hidden WiredFunction name() \
				{ SetResultString(val,NOFREE); return(0); }



/*********************  macros to manipulate exobs  ********************/

/* ReleaseExob frees the storage allocated to the existing body of the exob.
 */
#define ReleaseExob(b) \
    switch (b->b_type) { \
	case MacroBound: \
	    DoFree (b->b_body.b_macro.bm_body, "ReleaseExob"); break;\
	case AutoLoadBound: \
	    DoFree (b->b_body.b_autoload, "ReleaseExob");  break; \
	case KeyBound:	    DeAllocMap (b->b_body.b_keymap);	break; }


/***************************************************************************\
* 									    *
* 		     externs for exob-related functions			    *
* 									    *
\***************************************************************************/


extern struct exob *NothingNode;    /* The non-procedure */
extern struct exob **LookupKeys (); /* Lookup a bound name given the sequence
				     * of keystrokes that is supposed to
				     * invoke it
				     */
extern struct exob **NewNames;	    /* points into the list of bound macro
				     * names; used for initialization
				     */
extern struct exob *ExobOf ();	    /* returns exob given its name as a
				     * string
				     */
extern struct exob *NewOrUsedExob ();

extern struct exob *DefMac ();	    /* associates a name with an exob */

extern char	 *ExobTypeName ();  /* returns descriptive name of exob type */

extern int	    ExecuteBound ();	/* execute a given Exob */

/***************************************************************************\
* 									    *
* 		      inclusion  of other header files			    *
* 									    *
\***************************************************************************/

#include "exobexec.h"	    /* definitions related to exob execution */

/*****************  extension-language-specific include files  **************/

#include "mlvars.h"
#include "mlargs.h"

#define ExobH
#endif	    /* ExobH */
