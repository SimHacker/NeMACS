/* mlargs.c	mlisp argument evaluation and inquiry
 *
 *		Copyright(c) 1985	Unipress Software, Inc.
 *
 * EvalArg	Evaluate the n'th arg.  Used by MLisp functions.
 * GetArg1	convert the first argument (a variable) to an MLisp function.
 * HasArg
 * NumericArg
 * ProcArg
 * StringArg
 * VnameArg
 *
 * HISTORY
 * {2}	 5-Apr-85  Mike Gallaher (mg) at unipress
 * 	Changed GetArg1 to return a BINDING * instead of an Expression *.
 * 
 * {1}	22-Feb-85  David Medinets (dm) at unipress
 *	When GetArg1 called StrToInt it did not check Emacs_Err to see if
 *	the arg was truly numeric.  It does now.
 *
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"
#include "keyboard.h"		/* ArgState */
#include "DspTextFrame.h"	/* only for TFcant1WinOpt */

#include "exobname.h"		/* only for ProcArg */
#include "exob.h"		/* for struct exob */
#include "mlcompile.h"


extern SysIntVar ShowFunctionInError;

Expression      GlobalValue;	/* Storage for the return from the last
				   expression. */

#define MAXINTSTRLEN	20	/* maximum length of integer representation */


/* GetArg1
 *
 * This routine will fetch and convert to an integer the first
 * MLisp argument, which must be a variable name (not
 * an expression).  The variable must be bound, and it must be numeric.
 * If it is a string, it is converted to a number.  Markers
 * aren't handled yet. It returns NULL if there is some problem
 * and the binding if all goes OK. (friedl at Kentvax)
 */
visible BINDING *
GetArg1 ()
{
    register VARIABLENAME *v;
    register BINDING *b;
    register Expression *e;
    register bufpos n;

    /* see if there is a variable name as an argument.  It is an error if
       it is missing. */
    if ((v = VnameArg (1)) == NULLVARNAME) {
	register int    save = ShowFunctionInError;

	ShowFunctionInError = TRUE;
	error (Err_arith1);
	ShowFunctionInError = save;
	return (NULLBINDING);
    }
    /* make sure the variable name is bound to something */
    if ((b = v->v_binding) == NULLBINDING) {
	error2 (Err_ubvar, v->v_name);
	return (NULLBINDING);
    }
    /* convert the variable value to integer (if necessary) */
    e = b->b_exp;
    switch (ExpType (e)) {
    case IsMarker:
	{
	    int             save = ShowFunctionInError;

	    ShowFunctionInError = TRUE;
	    error (Err_nomarkersyet);
	    ShowFunctionInError = save;
	    return (NULLBINDING);
	}
    case IsString:
	n = StrToInt (ExpString (e));
	if (Emacs_Err)
	    return (NULLBINDING);
	ReleaseExpr (e);
	ExpType (e) = IsInteger;
	ExpInteger (e) = n;
	/* intentional fall-through */
    case IsInteger:
	SetResultInteger (ExpInteger (e));	/* default value */
	return (b);
    default:
	{
	    int             save = ShowFunctionInError;

	    ShowFunctionInError = TRUE;
	    error (Err_numargexpected);
	    ShowFunctionInError = save;
	    return (NULLBINDING);
	}
    }
}


/* EvalArg evaluates the n'th argument.  Returns the completion code of the
 * expression, which will be 0 if it was successful.  negative numbers result
 * from beasts like exit-emacs, positive from errors.
 */
visible int
EvalArg (n)
register int    n;
{
    register int    rv;		/* return value */

    if (interactive) {
	error (Err_notinteractive);
	return (0);
    }
    StepToArgN (n);
    if (Emacs_Err || !ArgsAreLeft ()) {
	error2 (Err_noarg, n);
    } else {
	rv = ExecCode (CurrentArg, (char *) NULL);
	if (!Emacs_Err) {
	    /* An important effect is that EI.Nis is the next argument. */
	    StepToNextArg ();
	    return (rv);
	}
    }
    return (0);
}


/* VnameArg
 *
 * Returns the variable indicated by the nth argument.
 * Returns 0 if it isn't a variable.
 * Leaves the "next argument" pointer CurrentArg/EI.Nis pointing at the next
 * argument.
 */
visible VARIABLENAME *
VnameArg (n)
register int    n;
{
    register LINKPREFIX *l;

    if (interactive)
	return (NULLVARNAME);
    StepToArgN (n);
    if (Emacs_Err || !ArgsAreLeft() || !ArgIsWord ())
	return (NULLVARNAME);
    l = LinkPrefixOf (CurrentArg);
    if (l->vlink == NULLVARNAME)
	ResolveV (l);
    /* It is an important side effect that this steps to the next argument. */
    StepToNextArg ();
    return (l->vlink);
}

/* HasArg(n) returns TRUE iff the current function has an n'th
 * argument.  Nis & ArgN will be left positioned on it.
 */
visible boolean
HasArg (n)
register int    n;
{
    if (interactive)
	return (FALSE);
    StepToArgN (n);
    return (!Emacs_Err && ArgsAreLeft ());
}

/* ProcArg returns a pointer to an Exob that comes from looking
 * up the name of a procedure which is the next MLisp argument.
 */
visible struct exob *
ProcArg (prompt)
char           *prompt;
{
    if (ExecutingMLisp && ArgsAreLeft()) {
	if (ArgIsString()) {
	    register struct LinkPrefix *l;

	    l = LinkPrefixOf (CurrentArg);
	    if (l->func == NULLFUNC)
		ResolveB (l);
	    StepToNextArg ();
	    return (l->blink);
	} else {
	    struct exob *ex;

	    if (StringArg (ArgNum) != SUCCEED || Emacs_Err)
		return (NULL);
	    ex = ExobOf (ResultString);
	    if (ex == NULL)
		error2 (Err_options1, ResultString);
	    return (ex);
	}
    } else if (prompt) {
	int	i;

	/* no default, don't allow spaces, don't allow new */
	i = getword (&MacNames, YesP, prompt, NULLCHARP, NULLCHARP, FALSE);

	return ( (i < 0) ? NULL : MacBodies[i]);
    } else {
	error2 (Err_noarg, 1);
	return (NULL);
    }
    
}

/* FunCallArg expects the next argument to be a call to a function, and
 * extracts and returns the struct exob of the function called.  Returns NULL
 * if the function is not defined.  This uses a variant of the code in ProcArg
 * to get an Exob for the target function.
 */
visible struct exob *
FunCallArg (n)
int n;
{
    register I_STATEMENT *is;

    /* make is point at the i-statement that comprises the nth argument */
    StepToArgN (n);
    is = (I_STATEMENT *) EI.ArgN;

    if (ExecutingMLisp && ArgsAreLeft () &&
	(is->op == op_call || is->op == op_debugtrace)) {
	register LINKPREFIX *l;


	/* If the operator is an op_debugtrace, skip over it to get to the
	 * code it tags.  Make is point at the next executable i-statement (a
	 * function-call) and l point at its linkprefix.
	 */
	SkipDebugStatement (l, is);
	if (l->func == NULLFUNC)
	    ResolveB (l);
	return (l->blink);
    }
    return (NULLEXOB);
}

/* NumericArg
 *
 * Evaluates the n'th argument of the current function, returns
 * it as an integer.  If error occurred, returns with Emacs_Err set.
 *
 * Returns:	NULL	with Emacs_Err set if error evaluating arg, or
 *			if arg is not string,  int,  or marker
 *		nonzero	with Emacs_Err set if the argument returned
 *			nonzero, indicating that an error occurred.  If
 *			the value is negative, the argument thought that
 *			Emacs should exit.
 *		number	integer value if successful
 *		
 */
visible bufpos
NumericArg (n)
register int    n;
{
    register bufpos bn;
    int		    rv;

    if ((rv = EvalArg (n)) || Emacs_Err) {
	Emacs_Err = TRUE;
	return (rv);
    }
    switch (ResultType) {
    case IsInteger:
	return (ResultInteger);
    case IsString:		/* this is a cop-out */
	bn = StrToInt (ResultString);
	FreeResult ();
	ResultType = IsInteger;
	return (bn);
    case IsMarker:
	{
	    register BUFFER *old = bf_cur;

	    SaveWinOpt ();
		bn = ToMark (ResultMarker);
		FreeResult ();
		ResultType = IsInteger;
		SetBfp (old);
	    RestoreWinOpt ();
	    return (bn);
	}
    default:
	{
	    int             save = ShowFunctionInError;

	    ShowFunctionInError = TRUE;
	    error (Err_numargexpected);
	    ShowFunctionInError = save;
	    return (0);
	}
    }
}

/* SetIntValue sets the given variable to a value read from the minibuffer, if
 * interactive, or as extension language arguments.  If invoked from extension
 * language with no arguments, returns the current value of the variable.  If
 * invoked with one argument, sets the variable to that value and returns the
 * previous setting.  If invoked with additional arguments beyond the first,
 * executes them with the variable set to the first arg, then restores the
 * previous value.  This is similar to the way SetHook operates.
 */
visible int
SetIntValue (prompt, iv)
char *prompt;
int *iv;
{
    register int	new;
    register int	prev = *iv;
    register int	rv = 0;

    if (interactive || HasArg (1)) {
	new = getnum (prompt);
	if (!Emacs_Err) {
	    *iv = new;
	    if (HasArg (2)) {
		rv = WProgN ();
		*iv = prev;
	    }
	}
    }
    SetResultInteger (prev);
    return (rv);
}


/* StringArg
 *
 * Evaluate and return the n'th argument as a string in MLvalue.
 * Converts integers to decimal string representation, and markers to the
 * decimal string of their character position field.
 * 
 * Returns	SUCCEED if all is well
 *		nonzero	with Emacs_Err set if the argument returned
 *			nonzero, indicating that an error occurred.  If
 *			the value is negative, the argument thought that
 *			Emacs should exit.
 *		FAIL 	if EvalArg returned non-zero
 *			or MLvalue was not a valid type
 */
visible success
StringArg (n)
int             n;
{
    if (EvalArg (n) || Emacs_Err) {
	Emacs_Err = TRUE;
	return (FAIL);

    }
    switch (ResultType) {
    case IsMarker:
	{
	    register MARKER *m = ResultMarker;
	    register BUFFER *b = m ? m->m_buf : 0;

	    FreeResult ();
	    SetResultString (b ? b->b_name : "<Bizarre marker>", NOFREE);
	    break;
	}
    case IsInteger:
	{
	    static char     buf[MAXINTSTRLEN];

	    Sprintf (buf, "%ld", (long) ResultInteger);
	    SetResultString (buf, NOFREE);
	    break;
	}
    case IsString:
	break;
    default:
	return (FAIL);
    }
    return (SUCCEED);
}


#if MLISPARRAYS
/* ArrayArg				geb (26) Add this array fetching code
 *
 * Evaluate and return the n'th argument as an array in MLvalue.
 * Only array values are acceptable.
 * 
 * Returns	array, as *Expression, if all is well
 *		NULL 	if EvalArg returned non-zero
 *			or argument is not an array
 */
visible Expression *
ArrayArg (n)
int n;
{
    if (EvalArg (n) != SUCCEED || Emacs_Err)
	return (NULL);
    if (!ResultIsArray) {
	error (Err_notarrayval);
	return (NULL);
    }
    return (ResultArray);
}

#endif /* MLISPARRAYS */

