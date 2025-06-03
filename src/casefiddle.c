/* casefiddle.c	    alphabetic case changing commands
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Emacs routines to play with the case of words (invert; set upper;
 * set lower; capitalize).
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"

#include "exob.h"		/* for DefOperator */
#include "keyboard.h"		/* PrefixArg */

#include "DspTextFrame.h"

#include "syntax.h"

/* Perform a case translation on the region from character "first" to
   character "last".
	mode=0 => invert
	mode=1 => upper
	mode=2 => lower
	mode=3 => capitalize(upper case first letter; lower case rest)
 */
hidden
CaseFiddle (first, last, mode)
register bufpos first, last;
register int    mode;
{
    register char  *p;
    register int    firstlet = 1;

    while (first < last) {
	p = &CharAt (first);
	first++;
#if KANJI
	if (IsKanji(*p)) {
	    first++;
	    continue;
	}
#endif
	if (!CharIs (*p, WordChar))
	    firstlet = 1;
	else {
	    if (isalpha (*p))
		if (mode == 0 ||
			(isupper (*p) ? mode == 2 || mode == 3 && !firstlet
				      : mode == 1 || mode == 3 && firstlet)) {
		    InsertAt ((bufpos) (first - 1), *p ^ 040);
		    DelFrwd (first, (bufpos) 1);
		}
	    firstlet = 0;
	}
    }
    modified_buffer_cache++;
}

hidden
CaseWord (mode)
{
    register bufpos olddot = dot, left = PrefixArg;

    if (dot <= NumCharacters)
	DotRight (1);
    PrefixArg = 1;
    (void) WBackwardWord ();
    TFSetCant1LineOpt (TRUE);
    PrefixArg = left;
    left = dot;
    (void) WForwardWord ();
    CaseFiddle (left, dot, mode);
    SetDot (olddot);
}

hidden
CaseRegion (mode)
{
    register bufpos left, right = dot;

    if (bf_cur->b_mark == NULLMARKER)
	error (Err_nomark);
    else {
	left = ToMark (bf_cur->b_mark);
	if (left > right) {
	    right = left;
	    left = dot;
	}
	CaseFiddle (left, right, mode);
    }
}

hidden WiredFunction
WCaseWordInvert ()
{
    CaseWord (0);
    return (0);
}

hidden WiredFunction
WCaseWordUpper ()
{
    CaseWord (1);
    return (0);
}

hidden WiredFunction
WCaseWordLower ()
{
    CaseWord (2);
    return (0);
}

hidden WiredFunction
WCaseWordCapitalize ()
{
    CaseWord (3);
    return (0);
}

hidden WiredFunction
WCaseRegionInvert ()
{
    CaseRegion (0);
    return (0);
}

hidden WiredFunction
WCaseRegionUpper ()
{
    CaseRegion (1);
    return (0);
}

hidden WiredFunction
WCaseRegionLower ()
{
    CaseRegion (2);
    return (0);
}

hidden WiredFunction
WCaseRegionCapitalize ()
{
    CaseRegion (3);
    return (0);
}

visible
SymsOfCase ()
{
    DefOperator ("case-region-capitalize", WCaseRegionCapitalize);
    DefOperator ("case-region-invert",	WCaseRegionInvert);
    DefOperator ("case-region-lower",	WCaseRegionLower);
    DefOperator ("case-region-upper",	WCaseRegionUpper);
    DefOperator ("case-word-capitalize", WCaseWordCapitalize);
    DefOperator ("case-word-invert",	WCaseWordInvert);
    DefOperator ("case-word-lower",	WCaseWordLower);
    DefOperator ("case-word-upper",	WCaseWordUpper);
}
