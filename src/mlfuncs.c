/* mlfuncs.c	MLisp functions to handle environment enquiries
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 */

#include <ctype.h>
#include "config.h"

#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "stringdefs.h"		/* for sindex */

#include "DspTextFrame.h"	/* EndsTextLine */
#include "buffer.h"

#include "exob.h"
#include "mlcompile.h"		/* for I_STATEMENT (GetTtySomething) */


/****************************************************************************\
* 									     *
* 	    extension language string manipulation functions		     *
* 									     *
\****************************************************************************/


/* Substr evaluates (substr str pos n)
 */
hidden WiredFunction
WSubstr ()
{
    register bufpos pos = NumericArg (2);
    register bufpos n = NumericArg (3);
    register char  *p;

    if (StringArg (1) == SUCCEED) {
	if (pos < 0)
	    pos = ResultLength + 1 + pos;
	if (pos <= 0)
	    pos = 1;
	if (n < 0) {
	    n += ResultLength;
	    if (n < 0)
		n = 0;
	}
	if (pos + n - 1 > ResultLength) {
	    n = ResultLength + 1 - pos;
	    if (n < 0)
		n = 0;
	}
	DoMalloc (p, (char *), n + 1, return (0), "SubStr");
	Bcopy (ResultString + pos - 1, p, n);
	p[n] = '\0';
	FreeResult ();		/* release old value */
	SetResultCString (p, n, FREE);
	SetResultFree (TRUE);
    }
    return (0);
}



/* concat str [str] [str] ... concatenates its string arguments to form a
 * new string, which it leaves in the global Result expression.
 */
visible WiredFunction
WConcat ()
{
    /* evaluate the value of N for EI.ArgN */
    (void) StringArg (EI.Nis);

    if (!Emacs_Err && ArgsAreLeft () && ResultIsString) {
	register char  *p;
	register bufpos space = 100;
	register bufpos size = 0;

	DoMalloc (p, (char *), 100, return (0), "WConcat");
	do {
	    /* 100 bytes were allocated to begin with.  Check to see if more
	       is needed, if so then allocate 100 more bytes. */
	    if (size + ResultLength >= space) {
		space += ResultLength + 100;
		DoRealloc (p, (char *), space, return (0), "WConcat");
	    }
	    /* Move the string into the end of the space. */
	    Bcopy (ResultString, p + size, ResultLength);
	    /* Add the length of the string just stored. */
	    size += ResultLength;
	    FreeResult ();
	} while (ArgsAreLeft () && StringArg (EI.Nis) == SUCCEED);
	p[size] = '\0';
/*	FreeResult ();*/
	SetResultCString (p, size, FREE);
    }				/* if */
    return (0);
}				/* WConcat */


/* Length depends on the length of the string being stored in the integer
 * value field of MLvalue
 */
hidden WiredFunction
WLength ()
{
    if (StringArg (1) == SUCCEED) {
	FreeResult ();
	ResultType = IsInteger;
    }
    return (0);
}

/* WIndex evaluates (index big small [skip]).  Returns index of start of first
 * occurrence of small within big (numbering from 1) or zero if small doesn't
 * occur within big.  If the skip argument is present, starts scanning big
 * that many character positions from the beginning.  (index "foobarbazfoo"
 * "foo" 4) returns 10 and (index "aaaaa" "a" 2) returns 3.
 */
hidden WiredFunction
WIndex ()
{
    register char	*small;
    register bufpos	ind;
    register bufpos	skip = 0;

    if (StringArg (2) == SUCCEED) {
	/* Retain access to the second argument (small). */
	if (ResultFree) {
	    ResultFree = FALSE;
	    small = ResultString;
	}
	else
	    small = savestr (ResultString);
	FreeResult ();

	if (HasArg (3) && ((void) NumericArg (3), ! Emacs_Err))
	    skip = ResultInteger;

	if (StringArg (1) == SUCCEED) {
	    if (skip >= 0 && skip < ResultLength) {
		register char	*begin = ResultString + skip;
		register char	*sp = sindex (begin, small);

		ind = sp ? sp - ResultString + 1 : 0;
	    }
	    else
		ind = 0;
	    FreeResult ();
	    SetResultInteger (ind);
	}
	DoFree (small, "Index");
    }
    return (0);
}

/* simil <string 1> <string 2> returns an integer from zero to 100
 * that indicates the degree of similarity between the two strings.
 */
hidden WiredFunction
WSimil ()
{
    register char	*small;
    register int	ind;

    if (StringArg (2) == SUCCEED) {
	/* Retain access to the second argument (small). */
	if (ResultFree) {
	    ResultFree = FALSE;
	    small = ResultString;
	} else {
	    small = savestr (ResultString);
	    FreeResult ();
	}
	if (StringArg (1) == SUCCEED) {
	    ind = simil (ResultString, small);
	    FreeResult ();
	    SetResultInteger (ind);
	}
	DoFree (small, "WSimil");
    }
    return (0);
}


/* IntToHex converts the integer argument to upper case hex.  (friedl at
 * kentvax)
 */
hidden WiredFunction
WIntToHex ()
{
    register bufpos n = getnum (": int-to-hex ");
    register char  *s, *sp;

    FreeResult ();
    DoMalloc (s, (char *), 20, return (0), "IntToHex");
    sp = s;
    if (n == 0) {
	*sp++ = '0';
	*sp = '\0';
    } else {
	Sprintf (s, "%lx", (long) n);
	sp--;
	/* convert to uppercase hex */
	while (*++sp)
	    if (islower (*sp))
		*sp = toupper (*sp);
    }
    SetResultString (s, FREE);
    return (0);
}


hidden WiredFunction
WCharToString ()
{
    register char  *s;
    register bufpos n = getnum (": char-to-string ");

    DoMalloc (s, (char *), 2, return (0), "CharToString");
    FreeResult ();
    SetResultCString (s, 1, FREE);
    ResultString[0] = CharMask (n);
    ResultString[1] = '\0';
    return (0);
}

hidden WiredFunction
WStringToChar ()
{
    register char  *s;
    bufpos  len;

    s = GetCStr (&len, ": string-to-char ");
    FreeResult ();
    SetResultInteger (s ? (*s & 0xff) : 0);
    return (0);
}

hidden WiredFunction
WRegionToString ()
{
    register bufpos rs;		/* region size */
    register char  *rp;		/* new region pointer */
    register bufpos left, right;/* limits of region */

    if (bf_cur->b_mark == 0) {
	error (Err_nomark);
	return (0);
    }
    left = ToMark (bf_cur->b_mark);
    right = dot;
    if (right < left) {
	right = left;
	left = dot;
    }
    rs = right - left;
    if (left <= s1_cache && right > s1_cache)
	GapTo (left);
    DoMalloc (rp, (char *), (rs + 1), return (0), "RegionToString");
    Bcopy (&CharAt (left), rp, rs);
    rp[rs] = '\0';
    SetResultCString (rp, rs, FREE);
    return (0);
}


/***********************************************************************\
* 								        *
* 		       inquiring character values		        *
* 								        *
\***********************************************************************/

hidden WiredFunction
WPrevChar ()
{
    register boolean isbb;
    register unsigned rv;

    isbb = dot <= FirstCharacter;
    rv = isbb ? 0 : CharMask (CharAt (dot - 1));
    SetResultInteger (rv);
    return (0);
}

hidden WiredFunction
WFollChar ()
{
    register boolean isbb;
    register unsigned rv;

    isbb = dot > NumCharacters;
    rv = isbb ? 0 : CharMask (CharAt (dot));
    SetResultInteger (rv);
    return (0);
}

/***************************************************************************\
* 									    *
* 		    predicates for inquiring position			    *
* 									    *
\***************************************************************************/


/*******  predicates for inquiring position relative to line bounds  *******/

hidden WiredFunction
Wbolp ()
{
    register boolean isbb;

    isbb = dot <= FirstCharacter;
    if (!isbb) {
	register char c = CharAt (dot - 1);

	isbb = EndsTextLine (c);
    }
    SetResultInteger (isbb);
    return (0);
}

hidden WiredFunction
Weolp()
{
    register boolean iseol;

    iseol = dot > NumCharacters;
    if (!iseol) {
	register char c = CharAt (dot);

	iseol = EndsTextLine (c);
    }
    SetResultInteger (iseol);
    return (0);
}

/******  predicates for inquiring position relative to buffer bounds  *******/

hidden WiredFunction
Wbobp ()
{
    SetResultInteger (dot <= FirstCharacter);
    return (0);
}
hidden WiredFunction
Weobp ()
{
    SetResultInteger (dot > NumCharacters);
    return (0);
}

/***********************************************************************\
* 								        *
* 			  module initialization			        *
* 								        *
\***********************************************************************/

visible
SymsOfMLfuncs ()
{

    /* String functions */

    DefOperator ("char-to-string",	WCharToString);
    DefOperator ("concat",		WConcat);
    DefOperator ("index",		WIndex);
    DefOperator ("simil",		WSimil);
    DefOperator ("int-to-hex",		WIntToHex);	/* KSU */
    DefOperator ("length",		WLength);
    DefOperator ("string-to-char",	WStringToChar);
    DefOperator ("substr",		WSubstr);
    DefOperator ("region-to-string",	WRegionToString);

    /* character functions */

    DefOperator ("following-char",	WFollChar);
    DefOperator ("preceding-char",	WPrevChar);

    /* predicates */

    DefOperator ("bobp",		Wbobp);
    DefOperator ("bolp",		Wbolp);
    DefOperator ("eobp",		Weobp);
    DefOperator ("eolp",		Weolp);
}
