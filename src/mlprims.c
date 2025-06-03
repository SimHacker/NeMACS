/* mlprims.c	mlisp primitive functions
 *
 *		Copyright(c) 1985	Unipress Software, Inc.
 *
 * This module allows mlisp functions to inquire about their execution
 * environment, including the prefix argument, extension language
 * arguments, and interactiveness.  They may also examine the environment
 * of the function that called them, and call other functions with
 * artificially constructed environments.
 *
 * It has intimate knowledge of the exob execution stack (exobexec.h)
 * and compiled MLisp argument layout (mlcompile.h and mlargs.h).
 *
 * HISTORY
 * {3}	 3-Apr-85  Mike Gallaher (mg) at unipress
 * 	Commented out the line in WErrorOccurred that set Minibuf to
 * 	the  null  string.   This keeps  the error  messages from getting
 * 	blown away.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"	    /* DoFree only */

#include "keyboard.h"
#include "buffer.h"

#include "mlcompile.h"
#include "mldebug.h"
#include "mlgen.h"	    /* SuspendGeneration (WCallInteractively) */
#include "exob.h"

#include "DspTextFrame.h"    /* curWin */
#include "window.h"

#include "search.h"


visible boolean InsideErrorOccurred;	/* TRUE if the code being executed is
					 * inside an error-occurred function.
					 */

/* WProgN declares (i.e., allocates storage for and makes known) the local
 * variables whose names are given as arguments.  Executes the code given as
 * the argument.  After execution, releases the storage allocated to the local
 * variables.  Assumes that the first argument to be read (which is
 * potentially a local variable) is given by EI.ArgN/EI.Nis upon entry.
 *
 * Returns:	value returned by ExecCode
 *
 * Implicit inputs/outputs:
 *	EI		MLisp execution information
 *	Emacs_Err	TRUE if Emacs_Err was already TRUE when WProgN was
 *			entered, or if error occurred during execution
 *			of the code.
 */
visible WiredFunction
WProgN ()
{
    int             rv = 0;

    if (!ExecutingMLisp)
	error (Err_notinteractive);
    else {
	register VARIABLENAME *v;
	register int           LocalVArgN = ArgNum; /* remember where first
						     * local is
						     */
	while (v = VnameArg (ArgNum))
	    Declare (v, FALSE);
	rv = ExecCode (CurrentArg, ArgLimit);
	{
	    int saverr = Emacs_Err;
	    Emacs_Err = FALSE;

	    /* Release the storage allocated for the local variables */
	    for (; v = VnameArg (LocalVArgN); LocalVArgN++) {
		ReleaseLocalBinding (v);
	    }

	    Emacs_Err = (saverr ? saverr : Emacs_Err);
	}
    }
    return (rv);
}				/* WProgN */



/* WProgNArgs executes the arguments of the function that called it,
 * progn-style, starting with the n-th argument.
 */
hidden WiredFunction
WProgNArgs ()
{
    register int    rv = 0;
    int		    firstarg = NumericArg (1);

    if (Emacs_Err)
	return (0);
    InheritCallersEI ();
	if (HasArg (firstarg))
	    rv = WProgN ();
    RevertEI ();
    return (rv);
}


/* WCallInteractively calls the function given as argument as if it had been
 * invoked from the keyboard.  This works by fudging the execution environment
 * to make things look interactive, and then finally calling ExecuteBound to
 * invoke the function.
 */
hidden WiredFunction
WCallInteractively ()
{
    register        rv = 0;
    register struct exob *p = FunCallArg (1);

    if (p) {
	SaveInteractive ();
	    FakeInteractive ();
	    SuspendGeneration ();

		StepToNextArg ();
		EI.Arg1 = EI.ArgN;
		EI.Nis = 1;
		rv = ExecuteBound (p);

	    ResumeGeneration ();
	RestoreInteractive ();
    }
    return (rv);
}

hidden WiredFunction
WPassInteractiveness ()
{
    int   rv = 0;

    if (CallerIsInteractive) {
	(void) WCallInteractively ();
    } else {
	rv = EvalArg (1);
    }
    return (rv);
}


/* funcall executes the exob whose name is given with the remaining args.
 * e.g. (funcall "foo" 1 "bar") is equivalent to (foo 1 "bar").
 */
hidden WiredFunction
WFuncall ()
{
    register struct exob *exob;
    register int    rv;

    if ((exob = ProcArg (NULL)) == NULLEXOB)
	return (0);

    EI.FuncName = exob->b_name;
    StepToArgN (2);
    EI.Arg1 = EI.ArgN;
    EI.Nis = 1;
    InheritCallersPfxArg ();
    rv = ExecuteBound (exob);

    if (interactive && !Emacs_Err && !ResultIsVoid) {
	Sprintf (Msg_buf, Msg_commandreturn, exob->b_name);
	message (FALSE, Msg_buf);
	PrintResult ();
    }

    return (rv);
}


hidden WiredFunction
WInCallersEnvironment ()
{
    int   rv = 0;

    if (!ExecutingMLisp) {
	error (Err_notinteractive);
    } else if (ExecutionRoot.DynParent) {
	char *a, *l;
	register VARIABLENAME *v;
	register int           LocalVArgN = ArgNum;
#if 0
	bufpos		       pfxarg;
	int		       haspfx;
#endif

	SavePfxArg ();

	while (v = VnameArg (ArgNum))
	    Declare (v, FALSE);

	a = CurrentArg;
	l = ArgLimit;

#if 0
	pfxarg = CallersPfxArg;
	haspfx = CallerHasPfxArg;
#endif

	if (l > a) {
	    InheritCallersEI ();

		InheritCallersPfxArg ();
		if (CallerIsInteractive) {
		    SaveInteractive ();
			SuspendGeneration ();

			    FakeInteractive ();
#if 0
			    CallersPfxArg = pfxarg;
			    CallerHasPfxArg = haspfx;
#endif
			    rv = ExecCode (a, l);

			ResumeGeneration ();
		    RestoreInteractive ();
		} else {
		    rv = ExecCode (a, l);
		}

	    RevertEI ();
	}

	{
	    int saverr = Emacs_Err;
	    Emacs_Err = FALSE;

	    /* Release the storage allocated for the local variables */
	    for (; v = VnameArg (LocalVArgN); LocalVArgN++) {
		ReleaseLocalBinding (v);
	    }

	    Emacs_Err = (saverr ? saverr : Emacs_Err);
	}

	RestorePfxArg ();
    }

    return (rv);
}

hidden WiredFunction
WType ()
{
    int	    type;
    char   *typename;

    if (EvalArg (1) || Emacs_Err) {
	Emacs_Err = TRUE;
	return (0);
    }
    type = ResultType;
    FreeResult ();
    switch (type) {
    case IsMarker:
	typename = "marker";
	break;
    case IsInteger:
	typename = "integer";
	break;
    case IsString:
	typename = "string";
	break;
    case IsArray:
	typename = "array";
	break;
    case IsVoid:
	typename = "void";
	break;
    default:
	return (0);
    }
    SetResultString (typename, NOFREE);
    return (0);
}

/* WPassMLispArgs evaluates its third argument, passing to it a subrange of
 * the args that the function that called it was given itself, as specified by
 * the first and second arguments.  Negative arguments specify counting from
 * the end of the argument list.
 */
hidden WiredFunction
WPassMLispArgs ()
{
    register        rv = 0;
    register int	startn;
    register int	endn;
    register struct exob  *p;

    if (CallerIsInteractive) {
	StepToArgN (3);
	EI.Arg1 = EI.ArgN;
	EI.Nis = 1;
	return (WCallInteractively ());
    }

    startn = NumericArg (1);
    endn = NumericArg (2);

    if (p = FunCallArg (3)) {	    /* assignment */
	/* make our MLisp args be those of our MLisp caller
	 */
	
	InheritCallersArgs ();
	/* now adjust our MLisp args to some subrange of those.  The lower
	 * boundary, EI.Arg1, points at the first arg itself.  The upper
	 * boundary, points at the location just *after* the last arg; it is
	 * where the next arg would lie after the last one, if there were one.
	 */
	{
	    int  maxn;
	    StepToArgN (1000000);	    /* to end of arg list */
	    maxn = EI.Nis;		    /* record index of last arg */
	    if (endn <= 0)		    /* adjust desired last index */
		endn += maxn;
	    if (endn > maxn)
		endn -= maxn;
	    StepToArgN (endn + 1);	    /* move to just after that arg */
	    EI.ArgMax = EI.ArgN;	    /* set upper arg boundary there */

	    if (startn <= 0)	    /* adjust desired first index */
		startn += maxn;
	    if (startn >= maxn)
		startn -= maxn;
	    StepToArgN (startn);	    /* move to that arg */
	    EI.Arg1 = EI.ArgN;	    /* set lower arg boundary there */
	    EI.Nis = 1;
	    EI.FuncName = p->b_name;
	}
	rv = ExecuteBound (p);
    }
    return (rv);
}


/***************************************************************************\
* 									    *
* 		   Create new functions from arguments			    *
* 									    *
\***************************************************************************/

/* The arguments to a function are compiled into MLisp code as i-statements
 * that lie after the call to defun as if they were its arguments.  Once a
 * function call has been compiled, its arguments are there to stay.
 * Functions may be constructed from them, or from parts of them, just by
 * placing pointers to the relevant compiled MLisp argument in a boundname.
 * These next functions, defun and function-from-arg, use this method.
 */

/* This implements the MLisp "defun".  The functions to be defined are laid
 * out as "arguments" to the defun.  Each "argument" gives a function to be
 * defined, and appears as a call to the new function.  The body of the
 * defined MLisp function consists of the "arguments" of the defun'ed name,
 * which are the i-statements lying after it, up to the next "executable"
 * i-statement.
 *
 * At the moment, all function calls are preceded by debugging information
 * (when it is present at all).  The only exceptions are function "calls" that
 * are really arguments to defun.  The debugging information is omitted here
 * by the compiler when it notices that the token it just compiled is "defun".
 * A better way might be to have the compiler place the debugging information
 * here too -- in fact, have it *always* place it there, even when debugging
 * is off.  Then defun could be made to skip over the debugging information
 * before the function name, and that "debugging information" could be used to
 * record the source file in which the function was defined.
 */

hidden WiredFunction
WDefineFunction ()
{
    ExecutedDefun = TRUE;
    while (ArgsAreLeft ()) {
	register I_STATEMENT *pc 	= (I_STATEMENT *) EI.ArgN;
 	register I_STATEMENT *nextpc	= NextIStatement (pc);

	/* note the similarity to FunCallArg in this code */
	if (pc->op == op_call) {
	    register struct exob *b;
	    register LINKPREFIX *l;

#define FUNCTAGS FALSE
#if FUNCTAGS
	    SkipDebugStatement (l, is);
#else
	    l = LinkPrefixOf (pc);
#endif
	    /* ResolveB does a DefMac to define the name if necessary */
	    ResolveB (l);
	    b = l->blink;
	    if (b->b_type == WiredBound) {
		error2 (Err_alreadybound, b->b_name);
		return (0);
	    }
	    ReleaseExob (b);
	    b->b_type = MLispBound;
	    b->b_body.b_code.bc_start	= (char *) IStatementAfter (pc, l);
	    b->b_body.b_code.bc_end	= (char *) nextpc;
	}
	EI.Nis++;
	EI.ArgN = (char *) nextpc;
    }
    return (0);
}


/* WFuncFromArg defines a function with the given name whose body is the body
 * of its nth argument.
 */
hidden WiredFunction
WFuncFromArg ()
{
    register int n;
    register struct exob *b;

    /* with our own MLisp arguments */
    n = NumericArg (1);
    if (Emacs_Err)
	return (0);

    if (StringArg (2) != SUCCEED)
	return (0);

    b = NewOrUsedExob (ResultString);
    if (b->b_type == WiredBound) {
	error2 (Err_alreadybound, b->b_name);
	return (0);
    }

    /* b now has the boundname alloted to the given name, n is the number of
     * the arg out of which we are to create the function body.  Next, arrange
     * that the argument list is that of the function that called us.
     */
    {
	InheritCallersEI ();

	if (interactive)
	    return (0);
	StepToArgN (n);
	ExecutedDefun = TRUE;
	{
	    register I_STATEMENT *pc 	= (I_STATEMENT *) EI.ArgN;

	    if (pc->op == op_call) {
		ReleaseExob (b);
		b->b_type		    = MLispBound;
		b->b_body.b_code.bc_start  = (char *) pc;
		b->b_body.b_code.bc_end    = (char *) NextIStatement (pc);
	    }
	}
	RevertEI ();
    }
    return (0);
}

/***********************************************************************\
* 								        *
* 		      Inquire about MLisp arguments		        *
* 								        *
\***********************************************************************/

/* These primitives may be used to discover the token names of arguments
 * without evaluating them
 */
hidden WiredFunction
WArgQ ()
{
    register n;
    VARIABLENAME *vn;

    /* from our own first arg, get index of caller's arg we're to get */
    n = NumericArg (1);

    /* pretend our caller's MLisp arguments were our own */
    InheritCallersArgs ();

    vn = VnameArg (n);
    if (vn) {
	SetResultString (vn->v_name, NOFREE);
    }
    return (0);
}

/* WArgFuncName examines the nth argument.  If it is a call to a function,
 * returns the name of that function.  If not, returns a null (zero-length)
 * string.
 */
hidden WiredFunction
WArgFuncName ()
{
    register struct exob *b;
    char	       *s = "";
    int			n = NumericArg (1);

    InheritCallersArgs ();
    b = FunCallArg (n);
    if (b)
	s = b->b_name;
    SetResultString (s, NOFREE);
    return (0);
}

/*********************  Prefix argument functions  **********************/

hidden WiredFunction
WProvidePrefixArgument ()
{
    SetPfxArg (NumericArg (1), PreparedArg);
    return (Emacs_Err ? 0 : EvalArg (2));
}

hidden WiredFunction
WPassPrefixArgument ()
{
    InheritCallersPfxArg ();
    	
    return (EvalArg (1));
}

hidden WiredFunction
WReturnPrefixArgument ()
{
    SetPfxArg (getnum (": return-prefix-argument "), PreparedArg);
    return (0);
}

hidden WiredFunction
WPrefixArgumentLoop ()
{
    register int    rv = NULL;
    register bufpos ctr = CallersPfxArg;

    while (--ctr >= 0 && !Emacs_Err && rv == 0)
	rv = WProgN ();
    return (rv);
}


hidden WiredFunction
WNargs ()
{
    /* ExecutionRoot holds the arguments given to the function that called us.
     */
    register struct ExecutionInformation *e = &ExecutionRoot.EI;

    while (e->ArgN < e->ArgMax) {
#if SYS_XNX86
	char *n = e->ArgN;
	char *p = (char *) NextIStatement (n);
	e->ArgN = p;
#else
	e->ArgN = (char *) NextIStatement (e->ArgN);
#endif
	e->Nis++;
    }
    SetResultInteger (e->Nis - 1);
    return (0);
}

/* arg <i> [<prompt>] evaluates the i'th argument to the
 * current function or prompts if called interactivly
 */
hidden WiredFunction
WArg ()
{
    register bufpos i = NumericArg (1);
    int             rv;

    if (Emacs_Err)
	return (0);

    /* If our caller was invoked interactively, read from typein */
    if (CallerIsInteractive)
	return (WGetTtyString ());

    /* Otherwise our caller was itself invoked from MLisp.  Inherit its
     * execution environment and evaluate the specified argument.
     */
    InheritCallersEI ();
	rv = EvalArg ((int) i);
    RevertEI ();
    return (rv);
}

/********************  higher-level language primitives  ******************/

/* The remainder of the functions in this module are "higher level" than the
 * preceding ones in that they do not know the details of the argument
 * structure; they call WProgN or EvalArg et al to evaluate args for them.
 */


hidden WiredFunction
WErrorOccurred ()
{
    register int    rv;
    register int    LInsideErrorOccurred;
    register int    LSingleStep;
    extern int      InsideErrorOccurred;

    LInsideErrorOccurred = InsideErrorOccurred;	/* {8} */
    LSingleStep = SingleStep;
    InsideErrorOccurred = TRUE;
    rv = WProgN ();
    FreeResult ();
    SetResultInteger ((Emacs_Err != FALSE));
    Emacs_Err = FALSE;
    SingleStep |= LSingleStep;
    InsideErrorOccurred = LInsideErrorOccurred;	/* {8} */
    return (rv);
}

/* WSaveSearch invokes WProgN after arranging to save the previous compiled
 * search string should a new one be encountered.  It does part of what
 * WSaveExcursion does, but without its commitment to restoring the previous
 * buffer and position.  This uses macros in defined search.h to do the actual
 * saving and restoring of the search structures.
 */
hidden WiredFunction
WSaveSearch ()
{
    register int		rv;

    FastSaveSearch ();		/* NOTE: order is important here!!! */
    FastSaveReplace ();
    rv = WProgN ();
    FastRestoreReplace ();
    FastRestoreSearch ();

    return (rv);
}

/* WSaveExcursion ()
 *
 */
visible WiredFunction	/* used by WPopToBuffer */
WSaveExcursion ()
{
    register MARKER	*olddot = NewMark ();
    register MARKER	*oldmark = NULL;
    register BUFFER	*oldbuf = bf_cur;
    register int	rv;
    boolean		BufferVisible = curWin->w_buf == bf_cur;

    SetMark (olddot, bf_cur, dot);
    if (bf_cur->b_mark) {
	oldmark = NewMark ();
	SetMark (oldmark, bf_cur, ToMark (bf_cur->b_mark));
    }
    rv = WSaveSearch ();
    SetBfp (oldbuf);
    if (BufferVisible)
	WindowOn (bf_cur, FALSE);
    dot = ToMark (olddot);
    if (oldmark) {
	if (bf_cur->b_mark == NULL)
	    bf_cur->b_mark = NewMark ();
	SetMark (bf_cur->b_mark, bf_cur, ToMark (oldmark));
	DestMark (oldmark);
    }
    DestMark (olddot);
    return (rv);
}


hidden WiredFunction
WSaveWindowExcursion ()
{
    struct screensave screen;
    int             rv;
    BUFFER         *oldbuf = bf_cur;
    FrameIndex	    oldfi = curFrameIndex;

    SaveScreen (&screen);

    rv = WSaveSearch ();

    SwitchFrame (oldfi);
    RestoreScreen (&screen);
    DestScrSave (&screen);

    /* This looks funny, but may need doing if we were in a temp-use-buffer
     * before we started the save-window-excursion.
     */
    if (oldbuf != bf_cur)
	SetBfp (oldbuf);
    return (rv);
}


hidden WiredFunction
WIf ()
{
    register int    i;

    for (i = 1; !Emacs_Err && HasArg (i + 1); i += 2)
	if (NumericArg (i))
	    return (!Emacs_Err ? EvalArg (i + 1) : 0);
    return (HasArg (i) && !Emacs_Err ? EvalArg (i) : 0);
}

#define ExpIsNonZeroInt(b)   (ExpType(b) == IsInteger && ExpInteger(b))

hidden WiredFunction
WWhile ()
{
    register int    rv = 0;

    /* EvalArg returns zero for a successful result. */
    while (!Emacs_Err && !rv && !(rv = EvalArg (0)) 
	    && ExpIsNonZeroInt (MLvalue))
	while (!rv && ArgsAreLeft () && !Emacs_Err)
	    rv = EvalArg (ArgNum);
    return (rv);
}


hidden WiredFunction
WInsertString ()
{
    if (ExecutingMLisp) {
	while (!Emacs_Err && ArgsAreLeft ()) {
	    if (StringArg (ArgNum) == SUCCEED) {
		(void) InsCStr (ResultString, ResultLength);
		VoidResult ();
	    }
	}
    } else {
	register char  *s;
	bufpos	len;

	if ((s = GetCStr (&len, ": insert-string ")) == NULL)
	    return (0);
	InsCStr (s, len);
    }
    return (0);
}





/* NoValue and Nothing
 *
 * While WNoValue and Nothing may look like the same function, it is
 * critical that they be different -- they must have different
 * addresses 
 */


/* (novalue) acts like a non-existant value,
 * useful for returning from MLisp
 * functions.
 */
hidden WiredFunction
WNoValue ()
{
    return (0);
}

/*
 * (nothing) acts like a non-existent value,
 * useful for returning from MLisp functions.
 * It acts as a non-function when bound.
 */
hidden WiredFunction
WNothing ()
{
    return (0);
}

/*
 * Throw away any expression evaluation so that
 * the current function returns no value
 */
#if !INLINEVoidResult
visible
VoidResult ()
{
    FreeResult ();
    SetResultVoid ();
}

#endif


visible
SymsOfMLprims ()
{
#if    FULL_EMACS
    DefOperator ("defun",		WDefineFunction);
    DefOperator ("function-from-arg",	WFuncFromArg)

    DefOperator ("progn",		WProgN);
    DefOperator ("arg",			WArg);
    DefOperator ("progn-args",		WProgNArgs);
    DefOperator ("call-interactively",	WCallInteractively);

    DefOperator ("pass-interactiveness", WPassInteractiveness);
    DefOperator ("funcall",		WFuncall);
    DefOperator ("in-callers-environment", WInCallersEnvironment);
    DefOperator ("pass-mlisp-args",	WPassMLispArgs)

    DefOperator ("prefix-argument-loop", WPrefixArgumentLoop);
    DefOperator ("provide-prefix-argument", WProvidePrefixArgument);
    DefOperator ("pass-prefix-argument", WPassPrefixArgument);
    DefOperator ("return-prefix-argument", WReturnPrefixArgument);

    DefOperator ("nargs",		WNargs);
    DefOperator ("argq",		WArgQ);
    DefOperator ("name-of-arg",		WArgFuncName);

    DefOperator ("type",		WType);

    DefOperator ("if",			WIf);
    DefOperator ("while",		WWhile);

    DefOperator ("save-excursion",	WSaveExcursion);
    DefOperator ("save-window-excursion", WSaveWindowExcursion);
    DefOperator ("save-search",		WSaveSearch);
    DefOperator ("error-occurred",	WErrorOccurred);

    DefOperator ("novalue",		WNoValue);
    DefOperator ("nothing",		WNothing); 
					    /* must match next     line ** */
    NothingNode = NewNames[-1];		    /* must match previous line ** */

    /* these probably should go in some other module */
    DefOperator ("insert-string",	WInsertString);

#endif /* FULL_EMACS */
}
