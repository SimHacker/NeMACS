/* mlarith.c	MLisp arithmetic primitives
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Visible functions defined in mlarith.c
 *  InitArith
 *
 * Hidden functions
 *  CompareReturn   releases any memory used and sets up the MLisp
 *		    int return value.
 *  CompareSetup    sets up the variables to do a MLisp comparison. 
 *  GreaterEqual    do the work for the MLisp Greaterthan or equal
 *		    to (>=) operator.
 *
 *  and
 *  andequal
 *  bitand
 *  bitnot
 *  bitor
 *  divequal
 *  divide
 *  equal
 *  greater
 *  less
 *  lessequal
 *  lshiftequal
 *  max
 *  min
 *  minus
 *  minusequal
 *  minusminus
 *  mod
 *  modequal
 *  not
 *  notequal
 *  orequal
 *  plus
 *  plusequal
 *  plusplus
 *  questcolon
 *  rshiftequal
 *  mul
 *  mulequal
 *  xorequal
 *  shiftleft
 *  shiftright
 *  or
 *  xor
 *
 * HISTORY
 * {6}	 5-Apr-85  Mike Gallaher (mg) at unipress
 * 	Changed plusplus, minusminus, and AsgOp to use new MLisp variable
 * 	accessing  macros defined  in mlvars.h,  and to  reflect the fact
 * 	that GetArg1 now returns a BINDING * instead of an Expression *.
 * 
 * {5}	15-Mar-85  David Medinets (dm) at unipress
 * 	I found a really horrendous oversight.  It  seems that shiftleft,
 * 	mul, shiftright and xor all neglected  to check  the the status
 * 	of Emacs_Err.  This led to a horrible infinite loop if any errors
 * 	occurred during argument processing.
 * 
 * {4}	10-Jan-85  David Medinets (dm) at unipress
 *	GetArg1 used to accept a string to  tell it  what function called
 *	it, this is now done by the error function by reading the name of
 *	the calling function on the stack.
 *
 * {3}	15-Nov-84  David Medinets (dm) at unipress
 *	modified StringArg to return FAIL or  SUCCEED and  changed all of
 *	the places that it is called.
 *
 * {2}	10-Sep-84  Mike Gallaher (mg) at Unipress Software
 *	EvalArg - Installed fix from Bruce Dawson (modified as
 *      described in the master change log) to avoid  problems
 *      with mlisp code that in turn causes mlisp  code  to be
 *      compiled or loaded,  e.g.  invoking (load ...)  within
 *      a file is itself being loaded. CN #1008 
 *
 * {1}	10-Sep-84  Mike Gallaher (mg) at Unipress Software
 *	Installed fix from Spencer Thomas to keep area from being freed
 *	twice.  In CompareReturn(a) if a comparison got an error
 *	evaluating its second argument, and the first argument was a
 *	string valued variable, that could cause a double free because
 *	the old value was still in the global variable GLeftS,  making it
 *	think it needed to free it. CN #1005
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"	    /* DoFree only */

#include "buffer.h"
#include "DspTextFrame.h"	/* SaveWinOpt, RestoreWinOpt */

#include "exob.h"		/* for DefOperator */

/* ++ implements the `++' prefix operator in C.  It requires its arg to be
   a varname.  It returns the incremented value.  (friedl at kentvax) */
hidden WiredFunction
Wplusplus ()
{
    register BINDING *b;
    register bufpos n;

    if ((b = GetArg1 ()) != NULLBINDING) {
	n = GetIntVarVal (b);
	ResultInteger = ++n;
	SetIntVarVal (b, n);
    }
    return (0);
}

/* minusminus implements the -- prefix operator in C.  It requires its arg
   to be a varname.  It returns the decremented value.  (friedl at kentvax) */
hidden WiredFunction
Wminusminus ()
{
    register BINDING *b;
    register bufpos n;

    if ((b = GetArg1 ()) != NULLBINDING) {
	n = GetIntVarVal (b);
	ResultInteger = --n;
	SetIntVarVal (b, n);
    }
    return (0);
}

/* AsgOp
 *
 * This macro implements the assignment operator - just
 * like those in C.  They are of the form
 *
 *	(OP var e1 e2 ...)
 *
 * where all the expressions are optional.  All of them
 * return integer values (friedl at Kentvax).
 */
#define	AsgOp(OPNAME, OP) \
hidden int \
OPNAME()\
{\
register BINDING *b;\
	if ((b = GetArg1()) != NULLBINDING)\
	{\
	register bufpos n = GetIntVarVal(b);\
		while (!Emacs_Err && EI.ArgN < EI.ArgMax)\
	          n OP NumericArg(EI.Nis);\
		ResultInteger = n;\
		SetIntVarVal(b, n);\
	}\
	return(0);\
}

AsgOp (Wplusequal, +=);
AsgOp (Wminusequal, -=);
AsgOp (Wmulequal, *=);
AsgOp (Wdivequal, /=);
AsgOp (Wmodequal, %=);
AsgOp (Wandequal, &=);
AsgOp (Worequal, |=);
AsgOp (Wxorequal, ^=);
AsgOp (Wlshiftequal, <<=);
AsgOp (Wrshiftequal, >>=);
#undef	AsgOp

/* bit~ returns the binary complement [SWT/SJF]
 */
hidden WiredFunction
Wbitnot ()
{
    ResultInteger = ~NumericArg (1);
    return (0);
}

/* bit& returns the bitwise AND of the given arguments.
 * This is different from the logical product. [SJF]
 */
hidden WiredFunction
Wbitand ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax)
	result &= NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}

/* bit| returns the bitwise OR of the given arguments.  This is different
 * from the logical sum.  [SJF]
 */
hidden WiredFunction
Wbitor ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax)
	result |= NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}

/* max returns the largest of the set of arguments [SJF]
 */
hidden WiredFunction
Wmax ()
{
    register bufpos maxval = NumericArg (1), n;

    while (!Emacs_Err && EI.ArgN < EI.ArgMax) {
	n = NumericArg (EI.Nis);
	if (n > maxval)
	    maxval = n;
    }
    ResultInteger = maxval;
    return (0);
}

/* min returns the smallest of the set of arguments [SJF]
 */
hidden WiredFunction
Wmin ()
{
    register bufpos minval = NumericArg (1), n;

    while (!Emacs_Err && EI.ArgN < EI.ArgMax) {
	n = NumericArg (EI.Nis);
	if (n < minval)
	    minval = n;
    }
    ResultInteger = minval;
    return (0);
}

hidden WiredFunction
Wplus ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax)
	result += NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}

hidden WiredFunction
Wnot ()
{
    ResultInteger = !NumericArg (1);
    return (0);
}

hidden WiredFunction
Wminus ()
{
    register bufpos result = NumericArg (1);

    if (!Emacs_Err && EI.ArgN >= EI.ArgMax)
	result = -result;
    else
	while (!Emacs_Err && EI.ArgN < EI.ArgMax)
	    result -= NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}

hidden WiredFunction
Wmul ()
{
    register bufpos result = NumericArg (1);

    while (result && EI.ArgN < EI.ArgMax)
	result *= NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}

hidden WiredFunction
Wdivide ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax) {
	register bufpos denom = NumericArg (EI.Nis);

	if (denom == 0 && !Emacs_Err)
	    error (Err_divbyzero);
	else
	    result /= denom ? denom : 1;
    }
    ResultInteger = result;
    return (0);
}

hidden WiredFunction
Wmod ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax) {
	register bufpos denom = NumericArg (EI.Nis);

	if (denom == 0 && !Emacs_Err)
	    error (Err_modbyzero);
	else
	    result %= denom ? denom : 1;
    }
    ResultInteger = result;
    return (0);
}

hidden WiredFunction
Wshiftleft ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax)
	result <<= NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}

hidden WiredFunction
Wshiftright ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax)
	result >>= NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}

/* & evaluates each argument in turn.  Stops evaluating as soon as
 * an argument returns FALSE.  If all arguments are not false, 
 * AND returns the value of the last argument,  which is not necessarily
 * 1, but is gauranteed to be not FALSE.
 */
hidden WiredFunction
Wand ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax && result)
	result = NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}


/* | evaluates each argument in turn.  Stops evaluating when an argument
 * returns a value that is TRUE.  OR returns the value of this
 * argument, whatever it is.  If all arguments are FALSE, OR returns FALSE.
 */
hidden WiredFunction
Wor ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax && result == 0)
	result = NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}

hidden WiredFunction
Wxor ()
{
    register bufpos result = NumericArg (1);

    while (!Emacs_Err && EI.ArgN < EI.ArgMax)
	result ^= NumericArg (EI.Nis);
    ResultInteger = result;
    return (0);
}

#if MLISPARRAYS

/* ArrayCmp
 * Compares 2 arrays in the fashion of CompareSetup on an element by element
 * basis.  Returns +1,0,-1.  If one array is shorter than the other and the
 * elements that they have in common are equal then the result returned
 * reflects the longer of the two arrays as being greater.
 */
hidden int
ArrayCmp (a1,a2)
Expression *a1, *a2;
{
    int             cnt1, cnt2;
    register Expression *LeftE;
    register char  *LeftS;
    register int    LeftI, RightI;
    register BUFFER *old = bf_cur;

    cnt1 = ExpArraySize (a1);
    cnt2 = ExpArraySize (a2);
    while (cnt1 > 0 && cnt2 > 0) {
	++a1;
	++a2;
	--cnt1;
	--cnt2;
	LeftE = NULLEXPR;
	LeftS = NULLCHARP;
	LeftI = ExpInteger (a1);
	switch (ExpType (a1)) {
	case IsInteger:
	    break;
	case IsString:
	    LeftS = ExpString (a1);
	    break;
	case IsArray:
	    LeftE = ExpArray (a1);
	    break;
	case IsMarker:
	    {
		SaveWinOpt ();
		    LeftI = ToMark (ExpMarker (a1));
		    SetBfp (old);
		RestoreWinOpt ();
	    }
	    break;
	default:
	    error (Err_arith2);
	    return (0);
	}

	/* If one argument is an array and the other is not then we have a
	 * problem and we must return an error.
	 */
	if ((LeftE && ExpType (a2) != IsArray) ||
	    (!LeftE && ExpType (a2) == IsArray)) {
	    error (Err_cmpnarray);	/* We cannot do this. */
	    return (0);
	}
	if (LeftE) {
	    int             val;

	    val = ArrayCmp (LeftE, ExpArray (a2));
	    if (val)
		return (val);
	    continue;
	}
	/* If the first arg is a string and the second arg is an integer or
	 * marker then convert the first arg to integer.
	 */
	if (LeftS && (ExpType (a2) == IsInteger || ExpType (a2) == IsMarker)) {
	    LeftI = atoi (LeftS);
	    LeftS = NULL;
	}
	/* If the first argument is integer and the second is string then
	 * convert the second arg to integer.
	 */
	if (LeftS == NULL && ExpType (a2) == IsString) {
	    RightI = atoi (ExpString (a2));
	} else if (ExpType (a2) == IsInteger) {
	    RightI = ExpInteger (a2);
	} else if (ExpType (a2) == IsMarker) {
	    SaveWinOpt ();
		RightI = ToMark (ExpMarker (a2));
		SetBfp (old);
	    RestoreWinOpt ();
	}
	if (LeftS) {
	    int             val;

	    val = strcmp (LeftS, ExpString (a2));
	    if (val)
		return (val);
	} else if (LeftI - RightI)
	    return (LeftI - RightI);
    }
    if (cnt1 > cnt2)
	return (1);
    if (cnt1 < cnt2)
	return (-1);
    return (0);
}

#endif /* MLISPARRAYS */



static char    *GLeftS;		/* Left string operand to a comparison
				 * operator.
				 */
bufpos          GLeftI;		/* Left integer operand to a comparison
				 * operator.
				 */

/* CompareSetup sets up to do a comparison operator.  Returns zero if the
 * operands are the same, negative if first is less than second, or positive
 * if first is greater than second.  Comparison is lexicographic if both
 * operands are strings, numeric otherwise.
 */
hidden int
CompareSetup ()
{
    register BUFFER *old = bf_cur;
    register char  *LeftS = NULL;
    register bufpos LeftI;
#if MLISPARRAYS
    register Expression *LeftE = NULLEXPR;
#endif

    if (EvalArg (1) || Emacs_Err)
	return (0);
    LeftI = ResultInteger;
    switch (ResultType) {
    case IsInteger:
	break;
    case IsString:
	/* If the string was allocated from free memory then fine; otherwise
	 * allocate space and copy.
	 */
	if (ResultFree) {
	    LeftS = ResultString;
	    SetResultFree (FALSE);
	} else
	    LeftS = savestr (ResultString);
	break;
#if MLISPARRAYS
    case IsArray:
	/* If the array was allocated from free memory then use it straight,
	 * else copy it.
	 */
	if (ResultFree) {
	    LeftE = ResultArray;
	    SetResultFree (FALSE);
	} else {
	    LeftE = ResultArray;
	    ExpRefCnt (LeftE) += 1;
	}
	break;
#endif
    case IsMarker:
	{
	    SaveWinOpt ();			/* ToMark may set this */
		LeftI = ToMark (ResultMarker);
		FreeResult ();
		SetBfp (old);
	    RestoreWinOpt ();
	}
	break;
    default:
	error (Err_arith2);
    }

    /* EvalArg places the arguments one at a time into MLvalue.  If there is a
     * problem with the second argument free the allocated space and leave.
     */
    if (EvalArg (2) || Emacs_Err) {
#if MLISPARRAYS
	if (LeftE)
	    FreeArray (LeftE);
#endif
	if (LeftS)
	    DoFree (LeftS, "CompareSetup");
	return (0);
    }
#if MLISPARRAYS
    /* If one argument is an array and the other is not then we have a problem
     * and we must return an error.
     */
    if ((LeftE && ResultType != IsArray) ||
	(!LeftE && ResultType == IsArray)) {
	if (LeftE)
	    FreeArray (LeftE);
	if (LeftS)
	    DoFree (LeftS, "CompareSetup");
	error (Err_cmpnarray);	/* We cannot do this. */
	return (0);
    }
    if (LeftE) {
	int             val;

	val = ArrayCmp (LeftE, ResultArray);
	FreeArray (LeftE);
	return (val);
    }
#endif
    /* If the second arg is an integer or marker then convert the first arg to
     * integer.
     */
    if ((ResultIsInteger || ResultIsMarker) && LeftS) {
	if (!isdigit (*LeftS))
	    return (-1);		/* not the same */
	LeftI = atoi (LeftS);
	DoFree (LeftS, "CompareSetup");
	LeftS = 0;
    }

    /* If the first argument is integer and the second is string then convert
     * the second arg to integer.
     */
    if (LeftS == NULLCHARP && ResultIsString) {
	int i;

	if (!isdigit (*ResultString))
	    return (-1);		/* not the same */
	i = atoi (ResultString);
	FreeResult ();		/* 24-Sep-88 mg */
	SetResultInteger (i);
    }
    if (ResultIsMarker) {
	register bufpos n;
	SaveWinOpt ();
	    n = ToMark (ResultMarker);
	    FreeResult ();
	    SetBfp (old);
	RestoreWinOpt ();
	SetResultInteger (n);
    }

    GLeftS = LeftS;
    GLeftI = LeftI;
    return (GLeftS && ResultString 	? strcmp (GLeftS, ResultString)
		    			: GLeftI - ResultInteger);
}

/* CompareReturn releases any memory used and sets up the MLisp int return
 * value.
 */
hidden int
CompareReturn (val)
int             val;
{
    FreeResult ();
    if (GLeftS)
	DoFree (GLeftS, "CompareReturn");
    /* {1} zero the pointer so we won't try to free it again later */
    GLeftS = NULL;
    SetResultInteger (val);
}

hidden WiredFunction
Wequal ()
{
    CompareReturn (CompareSetup () == 0);
    return (0);
}

hidden WiredFunction
Wnotequal ()
{
    CompareReturn (CompareSetup () != 0);
    return (0);
}

hidden WiredFunction
Wless ()
{
    CompareReturn (CompareSetup () < 0);
    return (0);
}

hidden WiredFunction
Wlessequal ()
{
    CompareReturn (CompareSetup () <= 0);
    return (0);
}

hidden WiredFunction
Wgreater ()
{
    CompareReturn (CompareSetup () > 0);
    return (0);
}

hidden WiredFunction
WGreaterEqual ()
{
    CompareReturn (CompareSetup () >= 0);
    return (0);
}

visible
SymsOfMLarith ()
{
    /* This next block of statements was added by SJF. */
    DefOperator ("+=",			Wplusequal);
    DefOperator ("-=",			Wminusequal);
    DefOperator ("*=",			Wmulequal);
    DefOperator ("/=",			Wdivequal);
    DefOperator ("%=",			Wmodequal);
    DefOperator ("bit&=",		Wandequal);
    DefOperator ("bit|=",		Worequal);
    DefOperator ("^=",			Wxorequal);
    DefOperator (">>=",			Wrshiftequal);
    DefOperator ("<<=",			Wlshiftequal);
    DefOperator ("++",			Wplusplus);
    DefOperator ("--",			Wminusminus);
    DefOperator ("min",			Wmin);
    DefOperator ("max",			Wmax);
    DefOperator ("bit&",		Wbitand);
    DefOperator ("bit|",		Wbitor);
    DefOperator ("~",			Wbitnot);

    DefOperator ("+",			Wplus);
    DefOperator ("-",			Wminus);
    DefOperator ("*",			Wmul);
    DefOperator ("/",			Wdivide);
    DefOperator ("%",			Wmod);
    DefOperator ("<<",			Wshiftleft);
    DefOperator (">>",			Wshiftright);
    DefOperator ("&",			Wand);
    DefOperator ("|",			Wor);
    DefOperator ("^",			Wxor);
    DefOperator ("=",			Wequal);
    DefOperator ("!=",			Wnotequal);
    DefOperator ("<",			Wless);
    DefOperator ("<=",			Wlessequal);
    DefOperator (">",			Wgreater);
    DefOperator (">=",			WGreaterEqual);
    DefOperator ("!",			Wnot);
}
