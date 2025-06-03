/* mlvars.h    declarations for and about the MLisp variable sub-system
 *
 *		Copyright(c) 1986,1987	Unipress Software, Inc.
 *
 * This file uses pointers to structures defined in:
 *	marker.h    for MARKER
 *	buffer.h    for BUFFER
 */

/* +++ CONFIG +++ */

#define MLISPARRAYS	TRUE
				/* TRUE to compile code to handle arrays as
				 * MLisp primitive data types.  Affects
				 * mlargs.c, mlarith.c, mlexec.c, mlvars.c
				 */

#define MLISPRINGS	FALSE
				/* TRUE to compile code to allow all MLisp
				 * variables to be rings of values.  Affects
				 * mlargs.c, mlarith.c, mlexec.c, mlvars.c
				 */

/* --- CONFIG --- */

#define KINDS		int	/* The data types possible for MLisp values */
#define IsVoid		1
#define IsInteger	2
#define IsString	3
#define IsMarker	4
#if MLISPARRAYS
#   define IsArray	5
#endif

#define ArraySize   int		/* can't be bigger than a bufpos */

/* Expression
 *
 * A value that can be returned from the evaluation of a MLisp expression.
 * It would be nice to keep this orthogonal with the Binding abstraction,
 * but we must endow Expressions with knowledge of the distinction between
 * system variables and MLisp variables; we store the two different types
 * in different fields, hidden as much as possible by macros.
 * 
 *  exp_type	-> tells the kind of expression we are dealing with
 *  exp_int	-> the integer return value or the length of exp_string
 *  exp_string	-> pointer to a return string
 *  exp_marker	-> storage for return marker values
 *  exp_sysint	-> pointer to system integer variable
 *  exp_array	-> pointer to an MLisp array
 *  exp_refcnt	-> reference count for simple garbage collection.
 *  exp_release -> true if the string space is freeable.
 * LATER: make exp_int be a union of non-system int value and string length.
 */
typedef struct EXPRession {
    KINDS           exp_type;
    bufpos          exp_int;
    union {
	char           *v_string;
	struct marker  *v_marker;
	SysIntVar      *v_sysint;
#if MLISPARRAYS
        struct EXPRession *v_array;	/* geb (26) we can point to this. */
#endif
    }               exp_v;
#if MLISPRINGS
    struct EXPRession *exp_ringprev;
    struct EXPRession *exp_ringnext;
#endif
    int             exp_refcnt;
    unsigned char   exp_release;/* {2} */
} Expression;

#define NULLEXPR    ((Expression *) NULL)

#define exp_string  exp_v.v_string
#define exp_strlen  exp_int
#define exp_sysint  exp_v.v_sysint
#define exp_marker  exp_v.v_marker
#define exp_array   exp_v.v_array
#define exp_arsize  exp_int

/* Macros to reference expression fields.  These can be lhs, except for
 * ExpSysStrLen.  This doesn't lose us anything, since system string vars are
 * zero-terminated so it doesn't make sense to set their length anyway.
 */

#define ExpInteger(e)	    (e)->exp_int
#define ExpString(e)	    (e)->exp_string
#define ExpStrLen(e)	    (e)->exp_strlen
#define ExpSysInteger(e)    (*(e)->exp_sysint)
#define ExpSysString(e)	    (e)->exp_string
#define ExpSysStrLen(e)	    strlen(ExpSysString(e))
#define ExpMarker(e)	    (e)->exp_marker
#define ExpArray(e)	    (e)->exp_array
#define ExpArraySize(e)	    (e)->exp_arsize
#define ExpType(e)	    (e)->exp_type
#define ExpRelease(e)	    (e)->exp_release
#define ExpRefCnt(e)	    (e)->exp_refcnt

#if    FULL_EMACS
#   define ExpIntValue(sys, e)    ((sys) ? ExpSysInteger(e) : ExpInteger(e))
#else
#   define ExpIntValue(sys, e)    ExpSysInteger(e)
#endif

/* NewExpr creates a new expr and assigns a pointer to it in e.
 * If memory allocation fails, the statement given by fail is executed; tag
 * identifies the calling site for error messages.
 *
 * ReleaseExpr releases storage, if any, associated with the value
 * contained in an expr, but leaves the expr itself intact.
 *
 * DestroyExpr frees all storage associated with the expr and
 * frees the expr itself.
 */
#if MLISPRINGS
#define NewExpr(e, fail, tag)	if (NLINT) {\
    DoMalloc (e, (Expression *), sizeof (Expression), fail, tag);\
    e->exp_ringnext = e;\
    e->exp_ringprev = e;\
} else
#else
#define NewExpr(e, fail, tag)	if (NLINT) {\
    DoMalloc (e, (Expression *), sizeof (Expression), fail, tag);\
} else
#endif	/* MLISPRINGS */

#if 1
#   define ReleaseExpr(e) \
    	if (e && (ExpRelease(e) || --ExpRefCnt(e) <= 0)) DoRelease(e); else
#else
#   define ReleaseExpr(e) \
	    (e && (ExpRelease(e) || --ExpRefCnt(e) <= 0) ? DoRelease(e) : 0)
#endif

#define DestroyExpr(e)	if (NLINT) { \
    ReleaseExpr (e); \
    /*if (e) */ DoFree ((char *) e, "DestroyExpr"); \
} else

/***********************************************************************\
* 								        *
* 	      BINDING - a particular (name, value) binding	        *
* 								        *
\***********************************************************************/


/* If IsSystem is TRUE
 *	if string
 *	    b_exp->exp_string points to the first character of the string
 *	    value, which is assumed to be zero-terminated.
 *	if integer
 *	    b_exp->exp_sysint points to the value,  which is of type
 *	    SysIntVar.
 * If IsSystem is FALSE (ie, is MLisp-defined variable)
 *	if string
 *	    b_exp->exp_string points at first character of the string
 *	    value,  which is NOT zero terminated (it could potentially 
 *	    contain nulls,  but not all the code seems to know this).
 *	    b_exp->exp_strlen contains string length (32 bits).
 *	if integer
 *	    b_exp->exp_int contains integer value (32 bits).
 *
 * Fields:
 *	b_inner		-> the next inner binding for the same name.
 *	b_exp		-> the value held by this variable.
 *	b_LocalTo	-> the buffer that this binding is local to.
 *	b_Default	-> the default value for this system variable.
 *	IsSystem	-> TRUE iff this is a system variable.
 *	BufferSpecific	-> TRUE iff this is a buffer specific variable.
 *	IsDefault	-> TRUE iff this is the default value entry.
 */
struct Binding {
    struct Binding *b_inner;
    Expression     *b_exp;
    union {
	struct buffer  *bu_LocalTo;
	struct Binding *bu_Default;
    }               b;
    int		    RingSize;
    unsigned char   IsSystem;
    unsigned char   BufferSpecific;
    unsigned char   IsDefault;
    unsigned char   IsNotUsed;
};
typedef struct Binding BINDING;

#define NULLBINDING ((struct Binding *) NULL)

#define b_LocalTo   b.bu_LocalTo	/* for buffer-specific vars */
#define b_Default   b.bu_Default	/* for global vars */


/* A name for a variable with a pointer to its chain of interpretations.
 *  v_name	-> the name of the variable.
 *  v_binding	-> the most recent binding of this variable.
 */
typedef struct VariableName {
    char           *v_name;
    BINDING        *v_binding;
} VARIABLENAME;

#define NULLVARNAME ((struct VariableName *) NULL)

/***********************************************************************\
* 								        *
* 		  Macros for manipulating VARIABLENAMES		        *
* 								        *
\***********************************************************************/

/* NewVar creates a new VARIABLENAME with the given name, assigning its
 * address to the given pointer.  The VARIABLENAME's binding list is
 * initially empty.  If memory allocation fails the statement executed by
 * fail is executed.  tag identifies the place from which it is called in
 * error messages.
 */
#define NewVar(v, name, fail, tag) if (NLINT) {\
    DoMalloc (v, (VARIABLENAME *), sizeof (VARIABLENAME), fail, tag); \
    Define (v->v_name = savestr (name), v); \
    v->v_binding = NULL; \
} else

/***************************************************************************\
* 									    *
* 		 Macros for manipulating variable BINDINGS		    *
* 									    *
\***************************************************************************/

/* NewVarBinding allocates a new BINDING, complete with its own brand-new
 * expression, and assigns a pointer to it by b.  If memory allocation
 * fails, the statement given by fail is executed.  tag identifies the
 * place from which it was called in error messages.
 *
 * InstallVarBinding installs the given BINDING at the front of the list of
 * bindings for the given VARIABLENAME.
 *
 * ReleaseLocalBinding releases the storage assigned to the outermost (most
 * recent) binding of the given VARIABLENAME.
 */

#define NewVarBinding(b, fail, tag)  if (NLINT) {\
    DoMalloc (b, (BINDING *), sizeof (BINDING), fail, tag);\
    NewExpr (b->b_exp, fail, tag);\
    ExpType (b->b_exp)    = IsInteger;\
    ExpRefCnt (b->b_exp)  = 1;\
    ExpInteger (b->b_exp) = 0;\
    ExpString (b->b_exp)  = NULL;\
    b->RingSize		  = 1;\
} else

#define InstallVarBinding(b, v) if (NLINT) { \
    b->b_inner		    = v->v_binding; \
    v->v_binding	    = b; \
} else

#define ReleaseLocalBinding(v)	if (NLINT) { \
    register BINDING *b = v->v_binding; \
    if (b) { \
	DestroyExpr (b->b_exp); \
	b = b->b_inner; \
	DoFree ((char *) v->v_binding, "ReleaseLocalBinding"); \
	v->v_binding = b; \
    } \
} else


#define ReleaseAllBindings(v) if (NLINT) { \
    while (v->v_binding) \
	ReleaseLocalBinding (v); \
} else

/* Macros for reading and setting extension language variable values
 */

#define	    GetIntVarVal(b)	ExpIntValue ((b)->IsSystem, (b)->b_exp)

#define	    SetIntVarVal(b,n)	if ((b)->IsSystem) \
				    ExpSysInteger((b)->b_exp) = (n);\
				else \
				    ExpInteger((b)->b_exp) = (n)

/* The variable name table and the corresponding descriptions. */

extern VARIABLENAME **VarDesc;
extern char   **VarNames;
extern long     NVars;		/* the number of variables declared */
extern long     VarTSize;	/* the size of the variable table */

/* Where to stick the next variable name and descriptor when
   initializing Emacs. */
extern VARIABLENAME **NextInitVarDesc;
extern char   **NextInitVarName;

/* DefIntVar and DefStrVar create system variables and give them initial
 * values.  The macro SetSysDefault makes the next-to-last variable
 * defined be the default binding binding of the last variable defined.
 * So to create a system variable with a default, do something like
 *	DefIntVar("default-wrap-long-lines",     &DefaultWrapLongLines);
 *	DefIntVar("wrap-long-lines",             &MD_WRAPLONG);
 *	SetSysDefault;
 */
#define DefSysVar(name, e) \
    static VARIABLENAME v; static BINDING b; \
    *NextInitVarDesc++ = &v; \
    *NextInitVarName++ = v.v_name = name; \
    v.v_binding = &b; \
    b.b_exp = &e; \
    b.IsSystem = TRUE

#define DefIntVar(name, addr) { \
    static Expression e; \
    DefSysVar(name,e); \
    e.exp_type = IsInteger; \
    e.exp_sysint = (SysIntVar *) (addr); \
}

#define DefStrVar(name, addr) { \
    static Expression e; \
    DefSysVar(name, e); \
    e.exp_type = IsString; \
    e.exp_string =  addr; \
    e.exp_int = sizeof(addr); \
}

#define SetSysDefault \
  NextInitVarDesc[-1]->v_binding->b_Default = NextInitVarDesc[-2]->v_binding

#if FULL_EMACS
#define	    PrintExpValue(expr, system)	DoPrintExpValue(expr, system)
#else
#define	    PrintExpValue(expr, system)	DoPrintExpValue(expr)
#endif

extern VARIABLENAME *Lookup ();
extern VARIABLENAME *getvarname ();
extern BINDING *ResBufSpec ();
