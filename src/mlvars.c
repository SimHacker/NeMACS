/* mlvars.c	routines that deal with MLisp variables
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "buffer.h"

#include "exob.h"

#include "DspTextFrame.h"

#define CSTR	TRUE
			    /* TRUE to enable counted string code instead of
			     * zero-terminated string code
			     */

/***************************************************************************\
* 									    *
* 		      Variable name table functions			    *
* 									    *
\***************************************************************************/

/* The variable name table is a pair of parallel arrays, VarNames and
   VarDesc, which hold the names and descriptors, respectively, of each
   Emacs variable.  It is similar to the "macro" (i.e., executable object)
   name table (see macros.c).  The function InitSymbols calls the SymsOfXxx
   function for each of the subsystem modules, and is guaranteed to be the
   only time that DefXxxVar's are done.

   Note that the names appear in the table in the order in which the
   DefXxxVar's are done at runtime -- they are not sorted, as is the macro
   name table.

   AllocVarTable    allocates storage for variable name table.  This must
		    be called before any DefIntVar's or DefStrVars are
		    done.

   DefIntVar	    makes an internal integer available as value of an Emacs
		    integer variable.  This is used to define "system" integer
		    variables, such as abbrev-mode.  This is actually a
		    macro defined in mlvars.h.

   DefStrVar	    makes an internal string available as value of an Emacs
		    string variable.  This is used to define "system" string
		    variables, such as mode-line-format.  This is actually a
		    macro defined in mlvars.h.

   CapVarTable	    called after all DefIntVar's and DefStrVar's have been
		    done.  This prepares the tables for use by
		    Lookup/Define.

   Lookup	    looks up the entry for a variable whose name is given,
		    returns its descriptor.

   Define	    creates a slot in the table for a new variable with the
		    given name and fills it in with the given descriptor.
 */

/************************  Namespace variables  *************************/

VARIABLENAME  **VarDesc;	/* The variable name table and the
				   corresponding descriptions. */
char          **VarNames;
long            NVars;		/* the number of variables declared */
long            VarTSize;	/* the size of the variable table */
VARIABLENAME  **NextInitVarDesc;/* Where to stick the next variable name and
				   descriptor when initializing Emacs. */
char          **NextInitVarName;


/**********************  Namespace functions  **************************/

/* MLisp Variables NameSpace object
 *
 * name,item	<add-to-table>		Define
 * name		<remove-from-table>	-
 * name		-> item			Lookup
 * index	-> item			VarNames[i]
 * name		-> index		getword (&VarNames,...)
 * item		-> index		VarNames [getword (&VarNames,...)]
 * typein	-> item			getvarname
 * tables	-> list			-
 *
 * Sorted		false
 * index		
 * LinkItemToName	true
 * LinkNameToItem	false
 */

/* AllocVarTable sets things up so that DefXxxVar may be used to create
 * string-name/VariableName associations for the "wired" Emacs variables.  The
 * DefXxxVar's are done by the SymsOfXxx functions in the subsystem modules;
 * InitSymbols calls all of them.  After all the DefXxxVar's have been done,
 * CapVarTable must be called to "cap off" the table to prepare it for use by
 * Lookup/Define.  Returns FAIL if memory allocation failed, SUCCEED
 * otherwise.
 */

visible int
AllocVarTable ()
{
    if (VarNames)	    /* if already allocated (this is warm start) */
	return (SUCCEED);
    VarTSize = 200;
    DoMalloc (VarNames, (char **), VarTSize * sizeof (char *),
	      return (FAIL), "main:VarNames");
    DoMalloc (VarDesc, (VARIABLENAME **), VarTSize * sizeof (VARIABLENAME *),
	      return (FAIL), "main:VarDesc");
    NVars = 0;
    return (SUCCEED);
}

visible
UnCapVarTable ()
{
    NextInitVarName = &VarNames[NVars];
    NextInitVarDesc = &VarDesc[NVars];
}

/* CapVarTable "caps off" the macro table to prepare it for use by
   Lookup/Define.  It must be called after all the DefXxxVar's have been
   done by the SymsOfXxx functions in the subsystem modules. */

visible
CapVarTable ()
{
    NVars = NextInitVarName - VarNames;
    VarNames[NVars] = NULLCHARP;
}


/* Lookup looks up the given variable name in the variable table VarNames,
 * and returns the VARIABLENAME descriptor associated with the variable
 * from the VarDesc table.  Returns NULLVARNAME if there is no such
 * variable in the table.
 *
 * Called by:	ResolveV
 *		DoSet
 */
visible VARIABLENAME *
Lookup (name)
register char  *name;
{
    register char  *p1, *p2;
    register int    i;

    /* Run down the list of Variable names and compare each with the given
       name. */
    for (i = 0; i < NVars; i++) {
	p1 = VarNames[i];
	p2 = name;
	while (*p2 && *p1 == *p2)
	    p1++, p2++;
	/* Formerly *p1 == 0 && *p2 == 0) */
	if ((*p1 | *p2) == 0)
	    return (VarDesc[i]);
    }
    return (NULLVARNAME);
}


/* Define defines a variable name given the string name and a pointer to
 * the descriptor record (VARIABLENAME).  The variable names and their
 * descriptors (VARIABLENAMEs) are stored in two parallel arrays, VarNames
 * and VarDesc, respectively.  The last entry in each table is always zero,
 * except when there are no entries in the table.  NVars is the number of
 * variables presently in the table (i.e., the number of entries presently
 * in the VarNames and VarDesc arrays).  VarTSize is the total number of
 * slots in the arrays.  The first time Define is called, an area of 50
 * slots will be initially malloc'ed for the tables.  If the tables grow to
 * capacity, Define will realloc the areas in increments of 50 slots.
 *
 * Implicit inputs/outputs:
 *	NVars		Number of variable name in VarNames and VarDesc
 *	VarNames	table of names of all defined variables
 *	VarDesc		table of VARIABLENAME descriptors 
 *	VarTSize	present capacity of VarNames and VarDesc
 *
 * Called by:
 *	mlvars.c$DoSet
 *	mlexec.c$ResolveV
 *	mlexec.c$SynVar
 *
 * LATER: this should be renamed to something like DefineVar
 */
visible
Define (name, desc)
char           *name;		/* pointer to variable name string */
VARIABLENAME   *desc;		/* pointer to variable descriptor */
{
    /* Enlarge the table if full, the VarTSize-1 is to leave room for the
       terminating zero entry. */
    if (NVars >= VarTSize - 1) {
	if (VarTSize == 0) {
	    /* If no variable names are in the table yet. */
	    VarTSize = 50;
	    DoMalloc (VarNames,
		      (char **), VarTSize * sizeof (*VarNames),
		      return, "Define:VarNames");
	    DoMalloc (VarDesc, (VARIABLENAME **), VarTSize * sizeof (*VarDesc),
		      return, "Define:VarDesc");
	} else {
	    VarTSize += 50;
	    DoRealloc (VarNames,
		       (char **), VarTSize * sizeof (*VarNames),
		       return, "Define:VarNames");
	    DoRealloc (VarDesc,
		       (VARIABLENAME **), VarTSize * sizeof (VarDesc),
		       return, "Define:VarDesc");
	}
    }
    VarNames[NVars] = name;
    VarDesc[NVars++] = desc;
    VarDesc[NVars] = NULLVARNAME;
    VarNames[NVars] = NULLCHARP;
}

/* VarIsBound is a predicate for use when getting variable names with
 * getword.  Restricts consideration to variables that currently are bound.
 */
hidden int
VarIsBound (n)
int             n;
{
    return (VarDesc[n]->v_binding != NULLBINDING);
}

/* getvarname reads a variable name as an MLisp string argument or, if invoked
 * interactively, from the minibuffer with completion.  It returns a pointer
 * to the variable's VARIABLENAME, or NULLVARNAME if it has not been declared.
 */
visible VARIABLENAME *
getvarname (prompt)
char *prompt;
{
    int	i;

    /* no default, don't allow spaces, don't allow new */
    i = getword (&VarNames, VarIsBound, prompt, NULLCHARP, NULLCHARP, FALSE);

    return ( (i < 0) ? NULLVARNAME : VarDesc[i]);
}


hidden WiredFunction
WSynonymVariable ()
{
    int             i;
    register VARIABLENAME *From_Desc;
    char           *To_Name;

    From_Desc = getvarname (": synonym-variable (existing name) ");
    if (!From_Desc)
	return (0);
    {
	char            msg_buf[MAXDSPLINELEN];

	Sprintf (msg_buf,
			": synonym-variable (existing name) %s (new name) ",
			From_Desc->v_name);
	if ((To_Name = getstr (FALSE, msg_buf)) == NULLCHARP)
	    return (0);
    }

    /* See if there is already a variable by that name. */
    for (i = 0; i < NVars && strcmp (VarNames[i], To_Name); ++i)
	continue;
    if (i >= NVars) {
	/* It's a new name, open up a space in VarNames/VarDesc for it. */
	Define (savestr(To_Name), From_Desc);
    }
    return (0);
}



/*******************************************************************\
* 								    *
*			Resolving bindings			    *
* 								    *
\*******************************************************************/

/* The functions in this section select the desired binding from the list of
 * bindings for a variable.  If the variable is buffer-specific, for instance,
 * they operate on the binding for the current buffer.
 *
 * The value of a variable is stored in a binding, which is simply a slot that
 * can hold a value (string, integer, marker, etc.).  A given variable name
 * may have several bindings, all of which are stored in a linked list.
 * Exactly which of these bindings you read when you evaluate the variable (or
 * change when you set the variable) depends on the context in which you
 * evaluate it.  For instance, if the variable is buffer-specific, each buffer
 * may potentially have its own binding for the variable.  The binding you get
 * is the one assigned to whatever your current buffer is.  However, a buffer
 * does not automatically get its own binding until the variable is set while
 * that buffer is current.  That setting creates a new "buffer-local" binding
 * for the variable in that buffer.  Buffer-specific variables have a special
 * binding which holds the default value.  If such a variable has no binding
 * of its own in a particular buffer, the default binding will be used.
 *
 * A binding may also be locally declared in an MLisp program, as is done
 * by progn.
 *
 *	ResBufSpec
 *
 *	ResDefault
 *
 *	ResBufSpecAssignment
 */


/* ResBufSpec finds buffer-specific (to the current buffer) binding for the
 * given root binding.  If the given BINDING is global, returns pointer to
 * it.  Otherwise, starts with the given BINDING and walks down the chain
 * of inner bindings to the buffer-specific binding for this buffer, or the
 * default binding for this variable, and returns pointer to it.
 *
 * Returns:	pointer to global BINDING, buffer-specific BINDING for
 *		  this buffer, or default BINDING.
 *		NULLBINDING if error occurred
 *
 * Called by:	ResBufSpecAssignment
 *		ExecCode
 *		Print
 */
visible BINDING *
ResBufSpec (b)
register BINDING *b;
{
    if (b->BufferSpecific) {
	while (b && !b->IsDefault && b->BufferSpecific
						 && b->b_LocalTo != bf_cur)
	    b = b->b_inner;
	/* This condition should never be true.  It means that the
	   buffer-specific binding had a null inner binding, or an inner
	   binding was not buffer-specific; i.e. the binding list got
	   trashed. */
	if (!b || !b->BufferSpecific) {
	    error (Err_mlisp3);
	    return (NULLBINDING);
	}
    }
    return (b);
}


/* ResDefault finds the default binding of the given root binding.  This is
   the binding from which the initial value of newly-created
   buffer-specific variables is taken.  If the given binding is that of a
   system variable, returns its default value if it is buffer-specific, or
   the global system value if not.  If it is MLisp defined, returns the
   default binding if it is buffer-specific, or the given root binding
   itself if not.  Returns NULLBINDING if the binding list is found to be
   corrupt.

    Called by:	GetDefault
*/

BINDING *
ResDefault (b)
register BINDING *b;
{
    while (b->b_inner && !b->IsDefault)
	b = b->b_inner;
    if (b->IsSystem && b->b_Default)
	b = b->b_Default;
    return (b);
}

/* ResBufSpecAssignment finds the current buffer's instance of the given
 * buffer-specific root binding with intent to set that binding later -- if
 * the buffer doesn't already have its own binding of the variable, one is
 * created for it.  This is done by checking the binding that the buffer
 * would read (as returned by ResBufSpec) and seeing if it is the default
 * value.  If it is, then the buffer has no binding of its own, so we
 * create a new, virgin binding, mark it as specific to the current buffer,
 * and link it in at the head of the list of bindings of the given
 * VARIABLENAME.  If the buffer already has its own binding, that is
 * returned.
 *
 * Returns:	NULLBINDING	if error from ResBufSpec
 *		pointer to buffer-specific BINDING (possibly newly created)
 * Called by:	PerformSet
 */
hidden BINDING *
ResBufSpecAssignment (b, v)
register BINDING *b;
register VARIABLENAME *v;
{
    /* NOTE: b is assumed to be BufferSpecific */
    if ((b = ResBufSpec (b)) == NULLBINDING)
	return (b);			    /* return NULLBINDING */
    if (b->IsDefault) {
	NewVarBinding (b, return (NULLBINDING), "ResBufSpecAssignment");
	b->IsSystem		= FALSE;
	b->BufferSpecific	= TRUE;
	b->IsDefault		= FALSE;
	b->b_LocalTo		= bf_cur;

	InstallVarBinding (b, v);   /* install at head of binding list */
    }
    return (b);
}



/***************************************************************************\
* 									    *
* 				   Rings				    *
* 									    *
\***************************************************************************/

#if MLISPRINGS

hidden WiredFunction
WInsertRingValue ()
{
    VARIABLENAME *v;
    register BINDING *b;
    register Expression *pe, *ne;
    
    v = getvarname (": insert-into-ring ");
    if (Emacs_Err)	    /* if an error occurred reading the var name */
	return (0);

    b = v->v_binding;
    if (b == NULLBINDING)		/* if no binding already, create one */
	Declare (v, FALSE);
    b = ResBufSpec (b);

    /* Save the existing expr (soon to become the "previous" expr)
       and create a new expr for this BINDING. */
    pe = b->b_exp;
    NewExpr (ne, return(0), "ringexpr"); /* create a new expression in ne */
    b->b_exp = ne;

    /* Now set this binding to the result of evaluating the second arg */
    (void) PerformSet (v, 2, (char *) NULL, (bufpos) 0, FALSE, -1);
    /* If an error occurred, don't leave the new expr in the ring. */
    if (Emacs_Err) {
	b->b_exp = pe;
	DestroyExpr (ne);
	return (0);
    }

    /* Set up new expr as successor to previous one.  (The ringnext and
     * ringprev fields in a newly created expr point to that exp itself.)
     */
    ne->exp_ringprev		    = pe;   /* our prev is former current */
    ne->exp_ringnext		    = pe->exp_ringnext;	/* prev's next is
							 * now our next
							 */
    (pe->exp_ringnext)->exp_ringprev    = ne;	    /* we're our next's prev */
    pe->exp_ringnext		    = ne;	    /* we're our prev's next */

    b->RingSize++;

    return (0);
}

hidden WiredFunction
WDeleteRingValue ()
{
    VARIABLENAME *v = getvarname (": delete-from-ring ");
    register BINDING *b;
    register Expression *e;

    if (v == NULL)
	return (0);
    b = v->v_binding;
    if (b == NULL || b->RingSize <= 1)	/* no-op for degenerate ring */
	return (0);
    b = ResBufSpec (b);
    e = b->b_exp;
    (e->exp_ringprev)->exp_ringnext = e->exp_ringnext;
    (e->exp_ringnext)->exp_ringprev = e->exp_ringprev;
    b->b_exp = e->exp_ringnext;
    b->RingSize--;

    DestroyExpr (e);
    return (0);
}

hidden WiredFunction
WRotateRing ()
{
    VARIABLENAME       *v = getvarname (": rotate-ring ");
    register BINDING   *b;
    register int	count;
    boolean		backward = FALSE;

    if (v == NULLVARNAME)
	return (0);
    b = v->v_binding;
    if (b == NULLBINDING || b->RingSize <= 1)	/* no-op for degenerate ring */
	return (0);
    b = ResBufSpec (b);

    count = NumericArg (2);
    if (count < 0) {
	count = -count;
	backward = TRUE;
    }
    while (count-- > 0) {
	register Expression *e = b->b_exp;

#if MACH_APOLLO
	if (backward)
	    b->b_exp = e->exp_ringprev;
	else
	    b->b_exp = e->exp_ringnext;
	/* the following breaks the apollo sr9.2 compiler */
#else
	b->b_exp = backward ? e->exp_ringprev : e->exp_ringnext;
#endif
    }
    return (0);
}

hidden WiredFunction
WRingSize ()
{
    VARIABLENAME	*v = getvarname (": ring-size ");
    register BINDING	*b;
    int			 rv = 0;

    if (v && (b = v->v_binding)) {
	b = ResBufSpec (b);
	rv = (b ? b->RingSize : 0);
    }
    SetResultInteger (rv);
    return (0);
}
#endif /* MLISPRINGS */

/***********************************************************************\
* 								        *
* 		       MLisp Variable Declaration		        *
* 								        *
\***********************************************************************/

/* This section creates new bindings for variables if necessary, declaring
 * them to be buffer-specific or global.
 *
 *  Declare		    Ensures that the given VARIABLENAME has a
 *			    binding, creating one if necessary.
 *
 *  PerformDeclare	    Declares local or global variable named by
 *			    the MLisp args.
 *
 *  DeclareGlobal	    Declares global variables named by MLisp args
 *
 *  DeclareBufferSpecific   Declares local variables named by MLisp args
 */

/* Declare ensures that the given VARIABLENAME has a binding.  If
 * BufferSpecific is TRUE, makes the binding be buffer-specific.
 *
 * If the given variable is unbound, or is to be global, create a new
 * binding for it and add it at the head of the linked list of bindings for
 * that variable name.
 *
 * If the given variable is already bound and buffer-specific find its
 * innermost binding, and make it be the default value.  This will have
 * previously been the global value.
 *
 * Called by:	PerformSet
 *		PerformDeclare
 *		WProgN
 */

visible
Declare (v, BufferSpecific)
register VARIABLENAME *v;
boolean         BufferSpecific;
{
    register BINDING *b = v->v_binding;

    if (b == NULLBINDING || BufferSpecific == FALSE) {
	/* Variable is unbound or is to be declared global.  Allocate space
	   for binding and expression, add binding at the head of the
	   linked list of bindings for this variable name. */
	NewVarBinding (b, return, "Declare");
	b->IsSystem		    = FALSE;
	InstallVarBinding (b, v);
    } else {			/* already bound buffer-specific */
	while (b->b_inner)	/* find last binding in chain */
	    b = b->b_inner;
	if (b->IsSystem)	/* can't redeclare system variable */
	    return;
    }
    b->BufferSpecific = BufferSpecific;
    b->IsDefault = BufferSpecific;	/* set up global value as default */
}


/* PerformDeclare reads variable names as MLisp arguments.  If the variable
 * is unbound, or we are declaring a buffer-specific variable, calls
 * Declare to define the variable.  (Bound global variables will be
 * ignored.)
 *
 * Called by:	DeclareGlobal
 *		DeclareBufferSpecific
 */
hidden int
PerformDeclare (BufferSpecific)
boolean BufferSpecific;
{
    register VARIABLENAME *v;

    if (interactive) {
	error (Err_notinteractive);
	return;
    }
    while (v = VnameArg (ArgNum))
	if (v->v_binding == NULLBINDING || BufferSpecific)
	    Declare (v, BufferSpecific);
}

/*****************************  wired functions	  ***************************/

hidden WiredFunction
WDeclareGlobal ()
{
    PerformDeclare (FALSE);
    return (0);
}


hidden WiredFunction
WDeclareBufferSpecific ()
{
    PerformDeclare (TRUE);
    return (0);
}



/***************************************************************************\
* 									    *
* 			Getting values out of BINDINGS			    *
* 									    *
\***************************************************************************/


/* GetDefault returns the expression in the default instance of the given
 * binding.  If the given variable is not buffer-specific, returns the
 * global instance.
 */
hidden WiredFunction
WGetDefault ()
{
    register VARIABLENAME *v = getvarname (": get-default ");
    register BINDING *b = NULLBINDING;

    if (v)
	b = v->v_binding;
    if (b == NULLBINDING)
	return (0);

    b = ResDefault (b);
    if (b == NULLBINDING)
	return (0);

    /* same code as in mlexec, to place variable value in global result */
    ResultType = ExpType (b->b_exp);
    ResultInteger = ExpInteger (b->b_exp);	/* rely on fact that
						   ResultInteger is
						   ResultLength */
    switch (ResultType) {
    case IsString:
	DoMalloc (ResultString, (char *), ResultLength + 1,
		  return (0), "GetDefault");
	Bcopy (ExpString (b->b_exp), ResultString, (int) ResultLength + 1);
	if (b->IsSystem)
	    ResultLength = strlen (ResultString);
	SetResultFree (TRUE);
	break;
    case IsInteger:
	SetResultFree (FALSE);
	ResultString = NULLCHARP;
	if (b->IsSystem)
	    ResultInteger = ExpSysInteger (b->b_exp);
	break;
    case IsMarker:
	SetResultFree (TRUE);
	ResultMarker = CopyMark (NewMark (), ExpMarker (b->b_exp));
	break;
#if MLISPARRAYS
    case IsArray:
	SetResultFree (TRUE);
	ResultArray = ExpArray (b->b_exp);

	ExpRefCnt (ResultArray) += 1;
	break;
#endif
    case IsVoid:
	break;
    default:
	error2 (Err_bizaretype, v->v_name);
    }
    return (0);
}

/*******************************************************************\
* 								    *
* 		      Assigning values to bindings		    *
* 								    *
\*******************************************************************/


/* PerformSet	    evaluates arg'th expression and assigns result 
 *		    to the given VARIABLENAME.
 *
 * DoSet	    evaluates string arg to get VARIABLENAME, calls PerformSet
 *		    to assign to it the result of the second arg.
 *
 * DoSetQ	    interprets arg as VARIABLENAME, calls PerformSet to
 *		    assign to it the result of the second arg.
 */

/* PerformSet assigns the arg'th expression to v.  If the variable has no
 * binding, then creates one if setting default.  If arg == 0, then the
 * string "svalue" will be used.
 *
 * Errors:	"Attempt to set the unbound variable <name>"
 *
 * Called by:	DoSet
 *		DoSetq
 */
#define SettingDefault		(setwhat != 0)
#define SettingOptionDefault	(setwhat < 0)
/*ARGSUSED*/
hidden int
PerformSet (v, arg, svalue, slength, setwhat, ArrayIndex)
register VARIABLENAME *v;
register int	arg;
char	       *svalue;
bufpos		slength;
int		setwhat;
ArraySize	ArrayIndex;
{
    register BINDING *b;
    register Expression *e;
    int rv = 0;

    b = v->v_binding;

#if	FULL_EMACS
    if (b == NULLBINDING) {
	/* setting default value for as-yet unbound variable
	 */
	if (SettingDefault) {
	    Declare (v, FALSE);
	    b = v->v_binding;
	}
    } else if (SettingOptionDefault) {
	/* binding is not null, so the option is already set; do nothing
	 */
	return (0);
    }
#endif
    if (!b) {
	error2 (Err_ubvar, v->v_name);
	return (0);
    }
#if	FULL_EMACS
    if (SettingDefault) {
	/* Find the first default binding for this variable.  If it is a
	 * system variable that has a default value, prepare to set that
	 * default binding.
	 */
	b = ResDefault (b);
    }
    e = b->b_exp;

    if (b->IsSystem)
#endif		/* FULL_EMACS */
    {
#if MLISPARRAYS
	if (ArrayIndex >= 0) {		    /* geb Watch for array indexing */
	    if (ExpType (e) != IsArray) {   /* geb Make sure we have array */
		error(Err_notarrayval);
		return (0);
	    }
	    e = ExpArray (e);		/* geb Now point to the array */
	    if (ArrayIndex > ExpArraySize (e)) { 
		error(Err_arrayindex);	/* geb Array index out-of-bounds */
		return (0);
	    }
	    e += ArrayIndex;		/* geb Point to array element */
	}
#endif /* MLISPARRAYS */

	/* Examine the expression to which we are to assign the new value
	 * (which we are about to evaluate).  If it is presently an integer,
	 * then we coerce the value we are about to read into a number via
	 * NumericArg, otherwise coerce it to a string via StringArg.
	 */
	if (ExpType (e) == IsInteger) {
	    ExpSysInteger (e) =		    /* assuming this can be lhs... */
#if	FULL_EMACS
		arg ? (rv = NumericArg (arg)) :
#endif
		StrToInt (svalue);
	} else
#if	FULL_EMACS
	if (arg == 0 || (rv = StringArg (arg)) == SUCCEED) {
	    int len = (arg ? ResultLength : strlen (svalue)) + 1;
	    if (len >= ExpStrLen(e))
		len = ExpStrLen(e) - 1;
	    Bcopy (arg ? ResultString : svalue,	  ExpString (e), len);
	    ExpString (e) [len] = '\0';	    /* zero term just in case */
#if 0 && CSTR
	    ExpStrLen (e) = len;
#endif
	}
	/* NumericArg and StringArg return negative value with Emacs_Err
	   set if the evaluator (EvalArg) returned negative, which
	   indicates that the session should exit.  We force Emacs_Err off
	   so that the condition won't be taken to be an error.  It
	   really isn't an error, but setting Emacs_Err is the only way
	   NumericArg can distinguish its return value from a normal
	   integer value. */
	if (rv < 0 && Emacs_Err) {
	    Emacs_Err = FALSE;
	    return (rv);
	}
	rv = 0;	    /* so we can return this later */

	/* In case we set any of the buffer-specific variables for the
	   current buffer in the cache, save them in the buffer's struct
	   buffer. */
	bf_cur->b_mode = mode_cache;
#else
	{
	    /* this needs to be fixed for minimacs - it's untested */
	    Bcopy (svalue, ExpString (e), ExpStrLen (e));
	    ExpString (e)[ExpStrLen (e) - 1] = '\0';
	}
#endif
	/* We may have just set a system variable that affects how the display
	 * is to look, so we disable a display optimization to allow the
	 * changes to become visible!
	 */
	TFSetCant1WinOpt (TRUE);
    }
#if	FULL_EMACS
    else {
	/* The variable we are setting is not a system variable.  Find
	 * (resolve) its active binding that we are to set.
	 */
	if (b->BufferSpecific && !SettingDefault) {
	    /* get this buffer's binding, create one if none already */
	    if ((b = ResBufSpecAssignment (b, v)) == NULLBINDING)
		return (0);
	    e = b->b_exp;
	}	
#if MLISPARRAYS
	if (ArrayIndex >= 0) {		/* geb Watch for array indexing */
	    if (ExpType (e) != IsArray) { /* geb Make sure we have array */
		error(Err_notarrayval);	/* geb */
		return (0);		/* geb */
	    }				/* geb */
	    e = ExpArray (e);		 /* geb Now point to the array */
	    if (ArrayIndex > ExpArraySize (e)) { /* geb Watch for bad index */
		error(Err_arrayindex);	/* geb */
		return (0);			/* geb */
	    }				/* geb */
	    e += ArrayIndex;		/* geb Point to array element */
	}				/* geb */
#endif /* MLISPARRAYS */
	/* Go ahead and evaluate the argument */
	if (arg == 0) {
	    ReleaseExpr (e);
	    ExpType (e)	    = IsString;
#if CSTR
	    DoMalloc (ExpString (e), (char *), slength + 1,
		      return (0), "PerformSet");
	    Bcopy (svalue, ExpString (e), slength);
	    ExpStrLen (e)   = slength;
	    ExpString (e) [slength]   = '\0';	/* zero-terminate it */
#else
	    ExpString (e)   = savestr (svalue);
	    ExpStrLen (e)   = strlen (svalue);
#endif
	    ExpRelease (e)  = TRUE;
	} else {
	    FreeResult ();	/* 24-Sep-88 mg */
	    if ((rv = EvalArg (arg)) || Emacs_Err)
		return (rv);

#if 0
	    if (e != b->b_exp) {/* 5-Apr-89 rehmi */
		ReleaseExpr (e);
	    }
#else
	    /* If we are setting the variable to its own string value, don't
	     * do anything, especially don't ReleaseExpr!
	     */
	    if (ExpType (e) == IsString
		    && ExpType (e) == ResultType 
		    && ExpString (e) == ResultString
		    && ExpInteger (e) == ResultInteger) {
		return (rv);
	    }
	    ReleaseExpr (e);
#endif
	    ExpType (e)	    = ResultType;   	/* copy the type */
	    ExpInteger (e)  = ResultInteger;    /* and the integer field,
						   which also happens to be
						   the string length and
						   array size field */

	    switch (ResultType) {
#if MLISPARRAYS
	    case IsArray:
		ExpArray (e) = ResultArray;
		ExpRefCnt (ExpArray (e)) += 1;
		ExpRelease (e) = TRUE;
		break;
#endif
	    case IsString:
		if (ResultFree) {
		    SetResultFree (FALSE);
		    ExpString (e) = ResultString;
		} else {
#if CSTR
		    DoMalloc (ExpString (e), (char *), ResultLength + 1,
			      return (0), "PerformSet");
		    Bcopy (ResultString, ExpString (e), ResultLength);
		    /* already set length, just above the switch */
		    ExpString (e) [ResultLength]   = '\0';
#else
		    ExpString (e) = savestr (ResultString);
#endif
		}
		ExpRelease (e) = TRUE;
		break;
	    case IsMarker:
		if (ResultFree) {
		    ExpMarker (e) = ResultMarker;
		    SetResultFree (FALSE);
		} else {
		    ExpMarker (e) = CopyMark (NewMark (), ResultMarker);
		}
		ExpRelease (e)	= TRUE;
		break;
	    default:
		ExpString (e)	= NULLCHARP;
		ExpRelease (e)	= FALSE;
	    }
	}
    }
#endif	/* FULL_EMACS */
    return (rv);
}

/* DoSetQ sets the variable named by the first expression to the value of the
 * second expression.
 *
 * If the DflOrOption argument is nonzero, the default value of the variable
 * will be set:  if negative, it is an option setting and will only be done if
 * the variable has no binding already; if positive, the binding will always
 * be done.  If DflOrOption is zero, the variable must already have a binding,
 * and its global or topmost buffer-specific instance will be set.
 */
hidden int
DoSetQ (DflOrOption, Array)
int		DflOrOption;	/* -1 option, 0 non-default, 1 default */
boolean		Array;
{
    register VARIABLENAME *v = VnameArg (1);

    if (!v) {
	error2 (Err_arith1, "setq");
	return (0);
    }
#if MLISPARRAYS
    if (Array) {			/* geb (26) If doing an array */
	int ArrayIndex = NumericArg (2);/* geb (26) Get array index */
	if (Emacs_Err)
	    return (0);			/* geb (26) Watch for errors */
	if (ArrayIndex < 1) {		/* geb (26) Watch for bad index */
	    error (Err_arrayindex);	/* geb (26)   Tell user */
	    return (0);			/* geb (26)   Return */
	}
	return (PerformSet (v, 3, (char *) NULL, (bufpos) 0,
		DflOrOption, ArrayIndex));
    }
#endif
    return (PerformSet (v, 2, (char *) NULL, (bufpos) 0, DflOrOption, -1));
}


/* DoSet gets pointer to variable descriptor for a given variable (name
 * obtained by getstr).  If setting the default, will create new entry in
 * table if there is none already.  If not setting the default, the
 * variable must already have an entry in the table.  Then gets string
 * representing value to assign to variable, and calls PerformSet to do the
 * actual assignment.
 *
 * If the DflOrOption argument is nonzero, the default value of the variable
 * will be set:  if negative, it is an option setting and will only be done if
 * the variable has no binding already; if positive, the binding will always
 * be done.  If DflOrOption is zero, the variable must already have a binding,
 * and its global or topmost buffer-specific instance will be set.
 *
 * Returns:	0	always
 *
 * Called by:	Set
 *		SetDefault
 */
hidden int
DoSet (DflOrOption, Array)
int		DflOrOption;	/* -1 option, 0 non-default, 1 default */
boolean		Array;
{
    register VARIABLENAME *v;
    char	    msg_buf[MAXDSPLINELEN];
    int		    ArrayIndex = -1;	    /* geb (26) Add index holder. */

#if     FULL_EMACS
    if (DflOrOption) {		/* setting a default value */
	register char  *name;

#if MLISPARRAYS
	name = getstr (TRUE, (Array ? ": set-array-default " : ": set-default "));
#else
	name = getstr (TRUE, ": set-default ");
#endif

	if (STRNULL (name))
	    return (0);
	/* if not declared already, allocate a VARIABLENAME for the variable
	   and define it */
	if ((v = Lookup (name)) == NULLVARNAME) {
	    NewVar (v, name, return(0), "DoSet");
	}
    } else
#endif	/* FULL_EMACS */
    /* Not setting default value.  Get the variable name and look it up in
       the table.  The variable must exist in the table already. */
    {
#if MLISPARRAYS
	register char *prompt = Array ? ": set-array " : ": set ";
#else
	register char *prompt = ": set ";
#endif
	v = getvarname (prompt);
	if (v == NULLVARNAME)
	    return (0);
    }
#   if MLISPARRAYS
    /*
     * Get array index if doing arrays.
     */
    if (Array) {
	Sprintf(msg_buf, ": set-array%s %s ",
			DflOrOption ? "-default" : "", v->v_name );
	ArrayIndex = getnum (msg_buf);	    /* geb Get array index */
	if (Emacs_Err)
	    return (0);
	if (ArrayIndex < 1) {		    /* geb Check for bad index */
	    error(Err_arrayindex);
	    return(0);
	}
	Sprintf(msg_buf, ": set-array%s %s %d ",
		      DflOrOption ? "-default" : "", v->v_name, ArrayIndex );
    } else				    /* geb Create non-array prompt */
#   endif /* MLISPARRAYS */
#   if	FULL_EMACS
    Sprintf (msg_buf, ": set%s %s ", DflOrOption ? "-default" : "", v->v_name);
#   else
    Sprintf (msg_buf, ": set %s ", v->v_name);
#   endif

    {
	register char *p;
	bufpos len;

	p = GetCStr (&len, msg_buf);

	/* Now v = VARIABLENAME descriptor derived from first arg
	 * p = string representing value returned by second arg
	 */
	if (!(STRNULL (p)))
	    return (PerformSet (v, 0, p, len, DflOrOption, ArrayIndex));
    }
    return (0);
}				/* DoSet */


/*****************************  Wired functions  *************************/

/* The setq functions.
 *	SetQ and SetQDefault calls DoSetQ which calls PerformSet.
 */
hidden WiredFunction
WSetQ ()
{
    return (DoSetQ (0, FALSE));	    /* not default, not array */
}


hidden WiredFunction
WSetQDefault ()
{
    return (DoSetQ (1, FALSE));  /* non-option default, not array */
}

hidden WiredFunction
WSetQOptionDefault ()
{
    return (DoSetQ (-1, FALSE));  /* option default, not array */
}

#if MLISPARRAYS
hidden WiredFunction
WSetQArray ()
{
    return (DoSetQ (0, TRUE));   /* not default, array */
}

hidden WiredFunction
WSetQArrayDefault()
{
    return (DoSetQ (1, TRUE));   /* non-option default, array */
}
#endif /* MLISPARRAYS */

/* The set functions.
 *	Set and SetDefault call DoSet, which calls PerformSet
 */

visible WiredFunction
WSetDefault ()
{
    return (DoSet (1, FALSE));		/* non-option default, not array */
}

hidden WiredFunction
WSet ()
{
    return (DoSet (FALSE, FALSE));	/* not default, not array */
}

#if MLISPARRAYS
hidden WiredFunction
WSetArrayDefault ()
{
    return (DoSet (TRUE, TRUE));	/* non-option default, array */
}

hidden WiredFunction
WSetArray ()
{
    return (DoSet (FALSE, TRUE));	/* not default, array */
}
#endif
  

/***********************************************************************\
* 								        *
* 			      MLisp Arrays			        *
* 								        *
\***********************************************************************/


#if MLISPARRAYS

/* Array is called from MLisp to get a value out of an array. */
hidden WiredFunction
WArray ()
{
    int             ArrayIndex;
    register Expression *e, *val;

    e = ArrayArg (1);			/* Get the array argument */
    if (e == NULLEXPR)			/* Return if error evaluating it */
	return (0);
    SetResultFree (FALSE);		/* Don't release array until done */
    ArrayIndex = NumericArg (2);	/* Get the array index he wants. */
    if (Emacs_Err)
	goto freearray;
    if (ArrayIndex < 1 || ArrayIndex > ExpArraySize (e)) {
	error (Err_arrayindex);		/* Index is invalid. */
	goto freearray;
    }
    val = e + ArrayIndex;		/* Get pointer to return value. */
    ResultType	    = ExpType (val);	/* Copy the value type. */
    ResultInteger   = ExpInteger (val);	/* Copy the int field, which also
					   happens to be the string length
					   field and the array size field. */
    switch (ResultType) {		/* Dispatch on type field. */
    case IsInteger:
	ResultString = "";
	SetResultFree (FALSE);
	break;
    case IsArray:
	ResultArray = ExpArray (val);
	ExpRefCnt (ResultArray) += 1;
	SetResultFree (TRUE);
	break;
    case IsString:
#if CSTR
	/* ResultLength was set above, just before the switch */
	DoMalloc (ResultString, (char *), ResultLength + 1,
		  return (0), "Array");
	Bcopy (ExpString (val), ResultString, ResultLength);
	ResultString[ResultLength] = '\0';
	SetResultFree (TRUE);
#else
	SetResultString (savestr (ExpString (val)), FREE);
#endif
	break;
    case IsMarker:
	SetResultMarker (CopyMark (NewMark (), ExpMarker (val)), FREE);
	break;
    default:
	Strcpy (Err_buf, Msg_bizarreresult);
	error (Err_see_errbuf);
    }
freearray:
    FreeArray (e);			/* Release the array reference. */
    return (0);				/* Return array elem in MLvalue. */
}

/* CArraySize is called from MLisp to get the upper bound on an array. */
hidden WiredFunction
WCArraySize ()
{
    register Expression *e;
    ArraySize            size;

    e = ArrayArg (1);		/* Get the array argument. */
    if (e == NULLEXPR)		/* Return error if arg caused error, */
	return (0);		/*   or if result was not array */
    size = ExpArraySize (e);	/* Get the size. */
    FreeResult ();		/* Release array value. */
    SetResultInteger (size);	/* Return the integer. */
    return (0);
}

/*							geb Add routine
 * NewArray is called from MLisp to create an array value with length N.
 */
hidden WiredFunction
WNewArray ()
{
    register Expression *e;
    register ArraySize   i;

    i = getnum (" : new-array ");	/* Get number of elements desired. */
    if (Emacs_Err)
	return (0);
    if (i < 0) {			/* We must have at least 0. */
	error (Err_arraysize);
	return (0);
    }
    DoMalloc (e, (Expression *), (i + 1) * (sizeof (Expression)),
		return (0), "NewArray");

    /* The zero-th slot in the array is the "upper index bound entry", or
       "base entry".  Give it a strange (Void) type and set its array size
       field to the number of element slots. */
    ExpType (e)		= IsVoid;
    ExpArraySize (e)	= i;
    ExpString (e)	= NULLCHARP;
    ExpRefCnt (e)	= 1;
    ExpRelease (e)	= TRUE;

    /* Set the MLisp return value to point to the base entry */
    SetResultArray (e, i);
    SetResultFree (TRUE);
    SetResultRefCnt (1);

    /* Set all elements to 0 integer */
    while (i--) {
	++e;
	ExpType (e)	= IsInteger;
	ExpInteger (e)	= 0;
	ExpString (e)	= NULLCHARP;
	ExpRefCnt (e)	= 0;
	ExpRelease (e)	= FALSE;
    }
    return (0);
}

/* SubArray is called from MLisp to create a sub-range array value from
   another array. */
hidden WiredFunction
WSubArray ()
{
    register Expression *e;	    /* To hold array value */
    register Expression *newe;	    /* Used for the new array */
    ArraySize            start;	    /* Subarray starting position */
    ArraySize            length;    /* Subarray length */

    e = ArrayArg (1);		    /* Get array value */
    SetResultFree (TRUE);	    /* Don't release the expr until done */
    if (Emacs_Err)
	return (0);		    /* Report errors */
    start = NumericArg (2);	    /* Get starting position */
    if (Emacs_Err)
	return (0);		    /* Report errors */
    length = NumericArg (3);	    /* Get length of subarray */
    if (Emacs_Err)
	return (0);		    /* Report errors */
    if (start < 0)
	start += ExpArraySize (e);  /* Neg. start means add array length */
    if (length < 0)
	length += ExpArraySize (e); /* Neg. len. means add array length */
    if (start < 0) {		    /* Still neg. means bad value. */
	error (Err_arrayindex);
	return (0);
    }
    if (start > 0)
	--start;		    /* Make the start begin at 0 */
    if (start + length > ExpArraySize (e))
	length = ExpArraySize (e) - start;
    DoMalloc (newe, (Expression *), (length + 1) * sizeof (Expression),
	      return (0), "SubArray");

    /* set up the upper-bound index entry as the zero-th array "element" */
    ExpRefCnt (newe)	= 1;
    ExpType (newe)	= IsVoid;
    ExpArraySize (newe)	= length;

    SetResultArray (newe, length);

    SetResultFree (TRUE);
    SetResultRefCnt (1);

    e += start;			    /* Advance to short of 1st element */
    while (length--) {		    /* Loop over common portion */
	*++newe = *++e;		    /* Copy next array element */
	switch (ExpType (newe)) {
	case IsArray:		    /* Incr array reference count. */
	    ExpRefCnt (ExpArray (newe)) += 1;
	    ExpRelease (newe)	= TRUE;
	    break;
	case IsString:		    /* Get new copy of string value. */
#if CSTR
	    DoMalloc (ExpString (newe), (char *), ExpStrLen (e) + 1,
		      return (0), "PerformSet");
	    Bcopy (ExpString (e), ExpString (newe), ExpStrLen (e));
	    ExpString (newe) [ExpStrLen (e)] = '\0';
#else
	    ExpString (newe)	= savestr (ExpString (newe));
#endif
	    ExpRelease (newe)	= TRUE;
	    break;
	case IsMarker:		    /* Get new copy of marker value. */
	    ExpMarker (newe)	= CopyMark (NewMark (), ExpMarker (newe));
	    ExpRelease (newe)	= TRUE;
	    break;
	default:		    /* Make sure pointer fields empty. */
	    ExpString (e)   = NULLCHARP;
	    ExpRelease (e)  = FALSE;
	}
    }
    return (0);
}


/***************************************************************************\
* 									    *
* 	    Printing variable values in human-readable format		    *
* 									    *
\***************************************************************************/


/************************  Printing array values  *************************/

/* ArrayInsert is used by DoViewArray to insert a printable representation of
   the array's contents into the current buffer.
   LATER: This should be made to produce MLisp that can be used to
   reconstruct the array.
 */
hidden
ArrayInsert (e,indent)
Expression *e;
int indent;
{
    MARKER         *m;
    int             length = ExpArraySize (e);	/* Length of array. */
    int             i;
    int             itemnumber;
    char            buf[100];	/* A place to generate strings. */

    for (itemnumber = 1; itemnumber <= length; itemnumber++) {
	++e;				  /* Advance to next array element. */
	for (i = 1; i <= indent; i++)	  /* Loop for line indentation. */
	    InsCStr ("    ", (bufpos) 4); /* 4 spaces at a time. */
	Sprintf (buf, "%.3d| ", itemnumber);	/* Put out the item
							   number. */
	InsStr (buf);
	switch (ExpType (e)) {	/* Dispatch on element data type. */
	case IsArray:		/* Arrays are announced and then we */
	    InsCStr ("<array value>\n", (bufpos) 14);	/* recurse. */
	    ArrayInsert (ExpArray (e), indent + 1);
	    break;
	case IsInteger:	/* Convert integers and insert them. */
	    Sprintf (buf, "%d\n", ExpInteger (e));
	    InsStr (buf);
	    break;
	case IsString:		/* Simply insert strings. */
	    InsStr (ExpString (e));
	    InsCStr ("\n", (bufpos) 1);
	    break;
	case IsMarker:		/* Insert markers like they print. */
	    m = ExpMarker (e);
	    if (m) {
		register BUFFER *old = bf_cur;

		Sprintf (buf, Msg_marker, m->m_buf->b_name, ToMark (m));
		SetBfp (old);
		InsStr (buf);
		InsCStr ("\n", (bufpos) 1);
	    } else
		InsCStr ("0\n", (bufpos) 2);
	    break;
	case IsVoid:		/* This shouldn't ever happen. */
	    InsStr (Msg_void);
	    InsCStr ("\n", (bufpos) 1);
	    break;
	default:		/* This is bizzare. */
	    InsStr (Msg_bizarreresult);
	    InsCStr ("\n", (bufpos) 1);
	}
    }
}


#define VIEWARRAYBUF	"view-array"
Expression *ViewedArray;	/* used by ViewArray to pass the array
				   to be displayed to DoViewArray */

/* DoViewArray inserts the representation of the contents of the array
   into the current buffer. */
hidden int
DoViewArray ()
{
    ArrayInsert (ViewedArray, 0);
    return (0);
}

/* ViewArray evaluates its MLisp argument.  If it is an array, it
   displays a printable representation of that array in a typeout window. */
hidden WiredFunction
WViewArray ()
{
    if (interactive) {
	extern int	 ExecuteMLispString ();
	char		*s = getstr (FALSE, ": view-array ");

	if (!s)		/* If ^G typed. */
	    return (0);
	(void) ExecuteMLispString (s, (bufpos) strlen (s), "", (bufpos) 1);
	if (Emacs_Err)		/* See if user's reply succeeded. */
	    return (0);
	if (!ResultIsArray) {	/* See if user's reply was array. */
	    error (Err_notarrayval);	/* It wasn't. */
	    return (0);
	}
	ViewedArray = ResultArray;   /* Get the array to dump. */
    } else
	ViewedArray = ArrayArg (1);  /* Get the array to dump. */
    if (Emacs_Err)
	return (0);		/* Report errors */

    return ( UseTypeoutWindow (VIEWARRAYBUF, DoViewArray) );
}

#endif	/* MLISPARRAYS */


/**************  Printing simple (non-array) variables  ****************/

/* Copies a printed representation of the given BINDING's value into the
   given string buffer */
visible
StuffVarValue (b, lbuf)
BINDING        *b;
char           *lbuf;
{
    register int    system = b->IsSystem;
    Expression     *v;

    v = b->b_exp;
    switch (ExpType (v)) {
    case IsInteger:
	Sprintf (lbuf, Msg_number, (long) ExpIntValue (system, v));
	break;
    case IsString:
	Sprintf (lbuf, Msg_quotedstring, ExpString (v));
	break;
#if	FULL_EMACS
    case IsMarker:
	{
	    register MARKER *m = ExpMarker (v);

	    if (m) {
		register BUFFER *old = bf_cur;

		Sprintf (lbuf, Msg_marker,
				m->m_buf->b_name, (long) ToMark (m));
		SetBfp (old);
	    }
	    break;
	}
#endif	/* FULL_EMACS */
    case IsVoid:
	Sprintf (lbuf, Msg_void);
	break;
    default:
	Sprintf (lbuf, Msg_bizarreresult);
	break;
    }
}


/* Print value of MLisp variable in minibuf
 */
hidden WiredFunction
WPrint ()
{
    VARIABLENAME   *vname;

    if (!interactive) {
	error (Err_interactiveonly);
	return (0);
    }
    if (!VarNames) {
	error (Err_novariables);
	return (0);
    }
    vname = getvarname (": print ");
    if (vname) {
	register BINDING *b = vname->v_binding;

#	if	FULL_EMACS
	if (b && b->BufferSpecific)	/* {2} */
	    b = ResBufSpec (b);
#	endif
	/* below used to be b <= 0, but comparing pointers to NULL (except for
	 * zeroness) is not cool...  sure hope *VarDesc->v_binding and
	 * b->b_exp can't have negative valued pointers...  -mg
	 *
	 * assert((int) b >= 0 && (int) (b->b_exp) >= 0)
	 */
	if ((b == NULLBINDING) || (b->b_exp == NULLEXPR)) {	/* {1} */
	    error2 (Err_mlisp4, vname->v_name);
	    return (0);
	}
	Sprintf (Msg_buf, Msg_print, vname->v_name);
	message (FALSE, Msg_buf);
	PrintExpValue (b->b_exp, (int) b->IsSystem);
	Msg_buf[0] = '\0';
	VoidResult ();
    }
    return (0);
}



/* DoPrintExpValue
 */
#if	FULL_EMACS
visible
DoPrintExpValue (v, system)
int             system;
#else
DoPrintExpValue (v)
#endif
register Expression *v;

{
    switch (ExpType (v)) {
#if MLISPARRAYS
    case IsArray:				/* geb print array value */
	Sprintf (Msg_buf, "<array value>" );	/* geb */
	break;					/* geb */
#endif

    case IsInteger:
#if    FULL_EMACS
	Sprintf (Msg_buf, Msg_number,
		        (long) (system ? ExpSysInteger (v) : ExpInteger (v)));
#else
	Sprintf (Msg_buf, Msg_number, (long) ExpSysInteger (v));
#endif
	break;
    case IsString:
	Sprintf (Msg_buf, Msg_quotedstring, ExpString (v));
	break;
#if	FULL_EMACS
    case IsMarker:
	{
	    register MARKER *m = ExpMarker (v);

	    if (m) {
		register BUFFER *old = bf_cur;

		Sprintf (Msg_buf, Msg_marker, m->m_buf->b_name,
				(long) ToMark (m));
		SetBfp (old);
		break;
	    }
	}
#endif	/* FULL_EMACS */
    case IsVoid:
	message (TRUE, Msg_void);
	return;
    default:
	message (TRUE, Msg_bizarreresult);
	return;
    }
    message (TRUE, Msg_buf);
}

/***********************************************************************\
* 								        *
* 		      Miscellaneous wired functions		        *
* 								        *
\***********************************************************************/


hidden WiredFunction
WIsBufferSpecific ()
{
    VARIABLENAME *v = getvarname (": is-buffer-specific ");

    if (v) {
	register BINDING   *b = v->v_binding;
	register boolean    rv;

	if (!b)
	    return (0);
	if (b->IsSystem)
	    rv = (b->b_Default != NULLBINDING);
	else
	    rv = (b->BufferSpecific || b->IsDefault);
	SetResultInteger (rv);
    }
    return (0);
}


/* IsBound returns TRUE to MLisp if all the given variables have a binding. */
hidden WiredFunction
WIsBound ()
{
    register VARIABLENAME *v;
    boolean		   rv = TRUE;

    while (ArgsAreLeft () && !Emacs_Err) {
	if (!(v = VnameArg (ArgNum))) {
	    error (Err_mlisp2);
	    break;
	}
	if (!v->v_binding) {
	    rv = FALSE;
	    break;
	}
    }
    SetResultInteger (rv);
    return (0);
}


/***************************************************************************\
* 									    *
* 		 MLisp variable subsystem initialization		    *
* 									    *
\***************************************************************************/


visible
SymsOfMLvars ()
{
#if    FULL_EMACS
    DefOperator ("declare-global",	WDeclareGlobal);
    DefOperator ("declare-buffer-specific", WDeclareBufferSpecific);
    DefOperator ("get-default",		WGetDefault);
    DefOperator ("is-buffer-specific",	WIsBufferSpecific);
    DefOperator ("is-bound",		WIsBound);
    DefOperator ("set-default",		WSetDefault);
    DefOperator ("setq",		WSetQ);
    DefOperator ("setq-default",	WSetQDefault);
    DefOperator ("setq-option-default",	WSetQOptionDefault);
    DefOperator ("synonym-variable",	WSynonymVariable);
#endif /* FULL_EMACS */
    DefOperator ("print",		WPrint);
    DefOperator ("set",			WSet);

#if MLISPARRAYS
    DefOperator ("set-array",		WSetArray);
    DefOperator ("set-array-default",	WSetArrayDefault);
    DefOperator ("setq-array",		WSetQArray);
    DefOperator ("setq-array-default",	WSetQArrayDefault);
    DefOperator ("new-array",		WNewArray);
    DefOperator ("array-size",		WCArraySize);
    DefOperator ("array",		WArray);
    DefOperator ("subarray",		WSubArray);
    DefOperator ("view-array",		WViewArray);
#endif /* MLISPARRAYS */
#if MLISPRINGS
    DefOperator ("rotate-ring",		WRotateRing);
    DefOperator ("delete-from-ring",	WDeleteRingValue);
    DefOperator ("insert-into-ring",	WInsertRingValue);
    DefOperator ("ring-size",		WRingSize);
#endif
}
