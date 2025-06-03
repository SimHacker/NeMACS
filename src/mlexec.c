/* mlexec.c	routines dealing with execution of MLisp code
 *
 *		Copyright(c) 1985	Unipress Software, Inc.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "buffer.h"		/* CopyMark */
#include "exob.h"
#include "keyboard.h"		/* PrefixArg, ArgState */

#include "mlcompile.h"
#include "mldebug.h"


extern int ExecuteBound ();


/* ExecCode executes compiled code starting at the given pc up to (but not
 * including) hi.  hi=0 => execute only one expression.  I must apologise
 * for the size of this procedure.  It forms the heart of the interpreter
 * and I try, as much as possible, to keep down the procedure call
 * overhead.
 *
 * Returns:
 *	Value from wired function, which is called with arg -1
 *	Value from ExecuteBound(l->blink) if bound name
 *	if singlestepping
 *		Value from ExecuteBound
 *	else
 *		Value from EvalArg
 *
 */

/* pcs points to i-statement currently being executed */
#define pcs ((I_STATEMENT *) pc)

#define DEBUG	FALSE

/* SetupMLispArgs sets up the MLisp args in the current execution frame 
 * to point at the code lying between the given addresses pc and nextpc.
 * l is the linkprefix associated with the function call.
 */
#define SetupMLispArgs(l, pc, nextpc) if (NLINT) { \
	    EI.Arg1 = (char *) IStatementAfter (pc, l); \
	    EI.ArgN = EI.Arg1; \
	    EI.Nis = 1; \
	    EI.ArgMax = nextpc; \
	    EI.FuncName = StringAfter (l); \
} else

visible int
ExecCode (pc, hi)
register char  *pc;
register char  *hi;
{
    register int    ret = 0;	/* return value */
    register char  *nextpc;	/* pointer to next statement to execute */
    register LINKPREFIX *l;	/* linkprefix of this i-statement */
    struct ExecutionInformation	LEI;	/* saves EI for this instantiation */

    LEI = EI;
    if (hi == NULLCHARP)
	hi = pc + 1;
    for ( ;pc < hi;	pc = nextpc) {

	if (ret || Emacs_Err)  /* if something set a return value, or error */
	    break;
	nextpc = (char *) NextIStatement (pc); /* next object to execute */
#if DEBUG
	if (nextpc == pc) {
	    if (vfork () == SUCCEED) {
		(void) write (1, "Dumping the core of a clone ... \r\n", 19);
		sleep (1);
		(void) kill (getpid(), SIGQUIT);
		/*NOTREACHED*/
	    }
	    errorstr ("corrupted MLisp object code -- zero offset");
	    return (SUCCEED);
	}
#endif
	/* If the object is a number, set MLvalue to its value. */
	if (pcs->op == op_number) {
	    SetResultFree (FALSE);
	    SetResultInteger (((I_NUMBER *) pc)->val);
	    ResultString = NULLCHARP;   /* just being careful */
	    break;			/* exit the 'for' loop */
	}

	FreeResult ();	    /* 24-Sep-88 mg */

	/* op is not a number, so it must be something with an associated
	 * string that is described by a linkprefix.  Set up pointer l to the
	 * linkprefix associated with this i-statement.
	 */
	l = LinkPrefixOf (pc);
	switch (pcs->op) {
	case op_string:
	    SetResultCString (StringAfter (l), l->len, NOFREE);
	    break;
	case op_word:
	    {
		register BINDING *b;

		if (l->vlink == NULLVARNAME)
		    ResolveV (l);
		if ((b = l->vlink->v_binding) == NULLBINDING) {
		    error2 (Err_ubvar, l->vlink->v_name);
		    break;
		}
		if (b->BufferSpecific && (b = ResBufSpec (b)) == NULLBINDING)
		    break;
		ResultType = ExpType (b->b_exp);
		ResultInteger = ExpInteger (b->b_exp);
		/* rely on fact that ResultInteger is ResultLength */
		switch (ResultType) {
#if MLISPARRAYS
		case IsArray:
		    SetResultFree (TRUE);
		    ResultArray = ExpArray (b->b_exp);

		    ExpRefCnt (ResultArray) += 1;
		    break;
#endif
		case IsString:
		    DoMalloc (ResultString, (char *), ResultLength + 1,
			      return (0), "ExecCode");
		    Bcopy (ExpString (b->b_exp), ResultString,
			    ResultLength + 1);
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
		case IsVoid:
		    /* ResultType is already set to IsVoid */
		    break;
		default:
		    error2 (Err_bizaretype, l->vlink->v_name);
		}
		break;
	    }		/* case op_word */

	case op_call:
	    SetupMLispArgs (l, pc, nextpc);
	    if (l->func == NULLFUNC)
		ResolveB (l);
	    if (l->func == ExecuteBound)
		ret = ExecuteBound (l->blink);
	    else {
		if (ArgState == NoArg)
		    PrefixArg = 1;
		if (ArgState == PreparedArg)
		    ArgState = HaveArg;
		SetResultVoid ();
		ret = (*l->func) (-1);
		if (ArgState != PreparedArg)
		    ArgState = NoArg;
	    }
	    break; 		/* case op_call */

	case op_debugtrace:
	    {
		char           *lcurfile = CurrentFile;
		bufpos          lcurchar = CurrentChar;

		SetupMLispArgs (l, pc, nextpc);

		CurrentFile = EI.FuncName;
		CurrentChar = NumericArg (2);
		if (SingleStep) {
		    extern struct exob *SingleStepHook;

		    if (SingleStepHook == NULLEXOB)
			SingleStepHook = ExobOf ("single-step-handler");
		    if (SingleStepHook == NULLEXOB) {
			error (Err_mlisp1);
			SingleStep = FALSE;
		    } else {
			StepFile = CurrentFile;
			StepChar = CurrentChar;
			SingleStep = FALSE;
			ret = ExecuteBound (SingleStepHook);
			SingleStep = TRUE;
		    }
		} else	/* not SingleStep */
		    ret = EvalArg (1);

		CurrentFile = lcurfile;
		CurrentChar = lcurchar;
		break;
	    }			/* case op_debugtrace */
	}			/* switch (pcs->op) */
    }				/* for */

    EI = LEI;			/* restore EI for caller */
    return (ret);
}				/* ExecCode */
#undef pcs



/* ResolveV resolves a variable reference (snaps a link in compiled code)
 * implied by the given link prefix.  The first time a compiled variable
 * reference is used, the string immediately follows the linkprefix in the
 * byte stream.  The vlink field in its linkprefix will be filled in with a
 * pointer to the variable name.
 *
 * Called by:	VnameArg		(arithmetic.c)
 *		ExecCode		(mlexec.c)
 */
visible
ResolveV (l)
register LINKPREFIX *l;
{
    /* If this link names a variable then vlink must point to it.  If there
       is already a link, then we're done.  Otherwise, create a new
       VARIABLENAME with the name in the linkprefix. */
    if (l->vlink || (l->vlink = Lookup (StringAfter (l))))
	return;
    {
	register VARIABLENAME *v;

	NewVar (v, StringAfter (l), return, "ResolveV");
	l->vlink = v;
    }
}



/* ResolveB resolves a procedure reference (snaps a link in compiled code)
 */
visible
ResolveB (l)
register LINKPREFIX *l;
{
    register char  *name;

    name = StringAfter (l);
    l->blink = NewOrUsedExob (name);
    l->func = (l->blink == NULLEXOB || l->blink->b_type != WiredBound)
		    ? ExecuteBound 
		    : l->blink->b_body.b_proc;
    return;
}


#if MLISPARRAYS
/* FreeArray
 *
 * Free the contents of the Emacs Array pointed to by e.  We go down the array
 * and free each data element.  We then free the array.
 *
 *  Returns: A pointer to an old array.
 */
visible
FreeArray(e)
Expression *e;
{
    register Expression *expr;
    register int i;

    if (e == NULLEXPR)
	return;				/* We don't really exist? */
    if ((ExpRefCnt (e) -= 1) > 0)
	return;				/* We aren't the last reference. */
    i = ExpArraySize (e);		/* Number of array elements. */
    expr = e + 1;			/* First array data element. */
    while( i-- ) {
	ReleaseExpr(expr);		/* Release data element. */
	expr++;				/* Next data element. */
    }
    DoFree ((char *) e, "FreeArray");	/* Free the array. */
}
#endif /* MLISPARRAYS */


/* DoRelease releases the storage associated with an expression
 */
visible
DoRelease (e)
register Expression *e;
{
    if (ExpRelease (e)) {
	switch (ExpType (e)) {
	case IsString:
	    DoFree (ExpString (e), "DoRelease");
	    ExpString (e) = NULLCHARP;
	    break;
	case IsMarker:
	    DestMark (ExpMarker (e));
	    ExpMarker (e) = 0;
	    break;
#if MLISPARRAYS
	case IsArray:
	    FreeArray(ExpArray (e));
	    ExpArray (e) = NULLEXPR;
	    break;
#endif
	default:
	    break;
	}
	ExpRelease (e) = FALSE;
    }
}

