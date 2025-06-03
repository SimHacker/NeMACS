/* search.c	low-level functions to find and replace strings in text buffers
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 *
 * This module contains the low-level functions that search for strings in
 * text buffers and replace them with other strings.
 *
 * The following functions are intended to be invoked by other modules:
 *
 *	search_compile	    Compiles a string into internal format.  The next
 *			    call to search with a null search string argument
 *			    will look for the most recently compiled string.
 *			    This is also invoked by search itself when it is
 *			    invoked with no argument.
 *
 *	search		    Places dot at the start of the string that matches
 *			    the given search string or RE.  If given a null
 *			    search string argument, looks for the string most
 *			    recently compiled by search_compile.
 *
 *	LookingAt	    Returns true if dot lies before a string that
 *			    matches the given RE.
 *
 *	CharCompare	    Returns true if the two given characters are
 *			    equivalent under the current setting of this
 *			    buffer's case-fold-search.
 *
 *	ReplaceTarget	    Replaces the single occurrence of the target
 *			    string most recently found by search with the
 *			    string set by the most recent
 *			    SetReplacementString.
 *
 * The following macros are defined in search.h for use by other modules:
 *
 *	SearchTargetFirst   gives the buffer position of the first character of
 *			    the string most recently found by search.
 *
 *	SearchTargetFollowing gives the buffer position of the character
 *			    following the string most recently found by search.
 *
 *	SearchTargetString  returns a pointer to the string most recently
 *			    sought by search as a null-terminated ASCII string
 *
 *	ReplacementString   returns a pointer to the string set by the most
 *			    recent SetReplacementString as a null-terminated
 *			    ASCII string.
 *
 *	TargetBracketCount  gives the number of meta-bracketed sub-RE's that
 *			    were found in the last search.
 *
 *	TargetBracketStart  returns the position within the buffer of the start
 *			    of the n'th meta-bracket match.
 *
 *	TargetBracketEnd    returns the position within the buffer of the end
 *			    of the n'th meta-bracket match.
 *
 * 					   
 * HISTORY
 * {5}	 9-Mar-88  Tp Brisco (brisco) at unipress
 *	Added code to implement the regular expression operator '+'
 *	meaning 'one or more'. This is the equivalent of "[exp][exp]*"
 *	and is coded as such. Changed search.h to make it easier to
 *	add new `magic' flags.
 * 
 * {4}	 4-Mar-85  David Medinets (dm) at unipress
 *	A change was made which allowed search  function to  show what it
 *	was they were looking for.   This  was too  much of  a good thing
 *	because the messages did not go away for  a while.   Jamie Watson
 *	has come up with the following:  after calling  DoDsp, do another
 *	message  call  with  a  null  string,  this will  make the search
 *	message disappear on the next screen refresh cycle.
 *
 * {3}	17-Jan-85  David Medinets (dm) at unipress
 *	This fix is from Eric S. Raymond: It means that Metabrackets
 *	will now be numbered correctly in a pattern with several
 *	[alternations | or-bars].
 *
 * {2}	James Gosling at Carnegie-Mellon University
 *	RE stuff hacked over extensively to correct a few major problems,
 *	mainly dealing with searching within the buffer rather than
 *	copying each line to a separate array.  Newlines can now appear
 *	in RE's.
 *
 * {1}	12-Aug-81 Tom London 
 *	include regular expressions as in ed.
 */

#include <ctype.h>		/* isupper, islower, isalpha */
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "DspTextFrame.h"	/* DotLeft, EndsTextLine */
#include "SysTty.h"		/* TTYslowTerminal */
#include "buffer.h"
#include "exob.h"		/* for interactive */
#include "keyboard.h"		/* for ReplayingKbdMacro */
#include "search.h"
#include "syntax.h"		/* for WordChar */


/*********************  interfaces to other modules  ********************/

extern boolean InsideReplaceString;	/* Set by PerformReplace when it
					 * begins and reset when it exits.
					 * This is used by the search function
					 * to see if it should update the
					 * display.
					 */

#if FULL_SEARCH
extern SysIntVar       ReplaceCase;	/* If true then replace and
					 * query-replace will modify the case
					 * conventions of the new string to
					 * match those of the old.
					 */
#endif


struct search_globals  ThisSearch;	/* Info used by most recent search */
struct search_globals *SavedSearch;	/* This points to a save area for a
					 * search descriptor block.  If it's
					 * non-null when a string is compiled
					 * then the old search descriptor is
					 * copied into *SavedSearch.  This is
					 * for use by folks like SaveSearch, so
					 * that they don't need to do any
					 * redundant copying.  See the
					 * SaveXxxSearch, etc. macros in
					 * search.h.
					 */

struct replace_globals ThisReplace;	/* info on most recent replace */
struct replace_globals *SavedReplace;	/* analogous to SavedSearch */



/*********************  internally used variables  *********************/

#if	FULL_SEARCH

#define do_nothing	1
#define UPPER		2
#define First		3
#define FirstAll	4

typedef char TranslateTable[0400];

static TranslateTable CaseFoldTRT;	/* folds upper to lower case */
static TranslateTable StandardTRT;	/* the identity TRT */
static TranslateTable WordTRT;		/* folds upper to lower case and
					 * punctuation to blanks
					 */
#   define CHOOSETRANSLATIONTABLE() \
	ThisSearch.TRT = mode_cache.md_FoldCase ? CaseFoldTRT : StandardTRT

#else /* FULL_SEARCH */

#   define CHOOSETRANSLATIONTABLE()

#endif /* FULL_SEARCH */

/***************************************************************************\
* 									    *
* 			Lowest-level search functions			    *
* 									    *
\***************************************************************************/

/* This section contains functions that are only called internally by
 * functions in the next section (search).
 * 
 *  search_compile
 *  execute
 *
 * The following are only called internally by the above functions:
 *
 *  advance
 *  backref
 *  cclass
 *  place
 */

/*****************  functions internal to this section  ********************/

/* advance the match of the regular expression starting at ep along the string
 * lp, simulates an NDFSA
 */
hidden int
advance (lp, ep)
register bufpos lp;
register char  *ep;
{
#if	FULL_SEARCH
    register bufpos curlp;
    int             i;
    register char  *trt = ThisSearch.TRT;
    int numchars    = NumCharacters;	    /* assume this won't change! */

#if KANJI
    register int    cc;

    if (dotstate (lp) == -1)
	return (0);
#endif /* KANJI */

    while (((i = *ep) & STAR) || (i & PLUS) || lp <= numchars || i == CKET || i == EBUF)
#else
    while (lp <= numchars)
#endif
	switch (*ep++) {
	case CEOF:
	    ThisSearch.loc2 = lp;
	    return (1);
#if	!FULL_SEARCH
	case CCHR:
	    if (*ep++ != CharAt (lp))
		return (0);
	    lp++;
	    continue;
#if KANJI
	case KCHR:
	    if (*ep != CharAt (lp) || ep[2] != CharAt ((lp + 1)))
		return (0);
	    lp += 2;
	    ep += 3;
	    continue;
#endif
#else
	case CCHR:
#if KANJI
	    if (Is2ByteChar (CharAt (lp)))
		return (0);
#endif
	    if (trt[CharMask (*ep++)] != trt[CharMask (CharAt (lp))])
		return (0);
	    lp++;
	    continue;
#if KANJI
	case KCHR:
	    if (*ep != CharAt(lp) || ep[2] != CharAt((lp + 1)))
		return (0);
	    lp += 2;
	    ep += 3;
	    continue;
#endif /* KANJI */
	case CDOT:
#if KANJI
	    if (Is2ByteChar(CharAt(lp)))
		lp++;
#endif /* KANJI */
	    {
	    	register char c = CharAt (lp);
		if (EndsTextLine (c))
		    return (0);
	    }
	    lp++;
	    continue;
	case CDOL:				/* match eob too -mg */
	    if (lp > numchars)
	        continue;
	    {
		register char c = CharAt (lp);
		if (EndsTextLine (c))  
		    continue;
	    }
	    return (0);
	case CIRC:
	    if (lp <= FirstCharacter)
	        continue;
	    {
		register char c = CharAt (lp - 1);
		if (EndsTextLine (c))
		    continue;
	    }
	    return (0);
	case BBUF:
	    if (lp <= FirstCharacter)
		continue;
	    return (0);
	case EBUF:
	    if (lp > numchars)
		continue;
	    return (0);
	case BDOT:
	    if (lp <= dot)
		continue;
	    return (0);
	case EDOT:
	    if (lp == dot)
		continue;
	    return (0);
	case ADOT:
	    if (lp >= dot)
		continue;
	    return (0);
	case WORD:
	    if (CharIs (CharMask (CharAt (lp)), WordChar)) {
		lp++;
		continue;
	    }
	    return (0);
	case NWORD:
	    if (!CharIs (CharMask (CharAt (lp)), WordChar)) {
		lp++;
		continue;
	    }
	    return (0);
	case WBOUND:
	    if (lp <= FirstCharacter 
		|| !CharIs (CharMask (CharAt (lp -1)), WordChar) 
			!= (lp > numchars)
		|| !CharIs (CharMask (CharAt (lp)),WordChar))
		continue;
	    return (0);
	case NWBOUND:
	    if (lp <= FirstCharacter 
		|| !CharIs (CharMask (CharAt (lp - 1)), WordChar)
			== (lp > numchars)
		|| !CharIs ( CharMask (CharAt (lp)), WordChar))
		continue;
	    return (0);
	case CCL:
#if KANJI
	    cc = CharMask (CharAt (lp));
	    if (Is2ByteChar(cc)) {
		lp++;
		cc = (cc << 8) | CharMask (CharAt(lp));
	    }
	    if (cclass(ep, cc, 1)) {
#else
	    if (cclass (ep, CharAt (lp), 1)) {
#endif /* KANJI */
		ep += *ep;
		lp++;
		continue;
	    }
	    return (0);
	case NCCL:
#if KANJI
	    cc = CharMask (CharAt (lp));
	    if (Is2ByteChar(cc)) {
		lp++;
		cc = (cc << 8) | CharMask (CharAt(lp));
	    }
	    if (cclass(ep, cc, 0)) {
#else
	    if (cclass (ep, CharAt (lp), 0)) {
#endif /* KANJI */
		ep += *ep;
		lp++;
		continue;
	    }
	    return (0);

	case CBRA:
	    ThisSearch.braslist[CharMask (*ep++)] = lp;
	    continue;

	case CKET:
	    ThisSearch.braelist[CharMask (*ep++)] = lp;
	    continue;

	case CBACK:
	    if (ThisSearch.braelist[i = CharMask (*ep++)] == 0)
		error (Err_badbraces);
	    if (backref (i, lp)) {
		lp += ThisSearch.braelist[i]
		    - ThisSearch.braslist[i];
		continue;
	    }
	    return (0);

	case CBACK | PLUS: /* {5} */
	    if (ThisSearch.braelist[i = CharMask (*ep++)] == 0)
		error (Err_badbraces);
	    curlp = lp;
	    if (backref (i, lp)) {
		lp += ThisSearch.braelist[i]
		    - ThisSearch.braslist[i];
	    }
	    else return (0);
	    if (lp > curlp) {
		if (!advance(lp, ep))
		    return (0);
		lp -= ThisSearch.braelist[i]
		    - ThisSearch.braslist[i];
	    } ep--;
	    /* FALL THROUGH */
	case CBACK | STAR:
	    if (ThisSearch.braelist[i = CharMask (*ep++)] == 0)
		error (Err_badbraces);
	    curlp = lp;
	    while (backref (i, lp)) {
		lp += ThisSearch.braelist[i]
		    - ThisSearch.braslist[i];
	    }
	    while (lp >= curlp) {
		if (advance (lp, ep))
		    return (1);
		lp -= ThisSearch.braelist[i]
		    - ThisSearch.braslist[i];
	    }
	    continue;

	case CDOT | PLUS: /* {5} */
	    curlp = lp;
	    if (lp++ <= numchars) {
		register char c = CharAt (curlp);
		if (EndsTextLine(c))
		    return (0);
	    }
	    /* FALL THROUGH */
	case CDOT | STAR:
	    curlp = lp;
	    while (lp++ <= numchars) {
		register char c = CharAt (lp - 1);
		if (EndsTextLine (c))
		    break;
	    }
	    goto star;

	case WORD | PLUS: /* {5} */
	    curlp = lp;
	    if (lp++ <= numchars 
		    && !CharIs (CharMask (CharAt (curlp)), WordChar))
		return (0);
	    /* FALL THROUGH */
	case WORD | STAR:
	    curlp = lp;
	    while (lp++ <= numchars 
		    && CharIs (CharMask (CharAt (lp - 1)), WordChar))
		continue;
	    goto star;

	case NWORD | PLUS: /* {5} */
	    curlp = lp;
	    if (lp++ <= numchars 
		    && CharIs (CharMask (CharAt (curlp)), WordChar))
		return (0);
	    /* FALL THROUGH */
	case NWORD | STAR:
	    curlp = lp;
	    while (lp++ <= numchars
		    && !CharIs (CharMask (CharAt (lp - 1)), WordChar))
		continue;
	    goto star;

	case CCHR | PLUS: /* {5} */
	    curlp = lp;
	    if (lp++ <= numchars) {
#if KANJI
		if (Is2ByteChar(CharAt(curlp)))
		    break;
#endif
		if (trt[CharMask (CharAt ((curlp)))] != trt[CharMask (*ep)])
		    return (0);
	    }
	    /* FALL THROUGH */
	case CCHR | STAR:
	    curlp = lp;
	    while (lp++ <= numchars) {
#if KANJI
		if (Is2ByteChar(CharAt(lp - 1)))
		    break;
#endif
		if (trt[CharMask (CharAt ((lp - 1)))] != trt[CharMask (*ep)])
		    break;
	    }
	    ep++;
	    goto star;
#if KANJI
	case KCHR | PLUS: /* {5} */
	    curlp = lp;
	    if (! (lp <= numchars && CharAt (lp) == *ep
		   && CharAt((lp + 1)) == *(ep + 2)))
		   return (0);
	    /* FALL THROUGH */
	case KCHR | STAR:
	    curlp = lp;
	    while (lp <= numchars && CharAt(lp) == *ep
		   && CharAt((lp + 1)) == *(ep + 2))
		lp += 2;
	    ep += 3;
	    lp ++;
	    goto star;
#endif  /* KANJI */

	case CCL | PLUS:
	case NCCL | PLUS: /* {5} */
	    curlp = lp;
#if KANJI
	    if (lp++ > numchars)
		return (0);
	    cc = CharMask (CharAt (curlp));
	    if (Is2ByteChar(cc)) {
		cc = (cc << 8) | CharMask (CharAt (lp));
		lp++;
	    }
	    if (!cclass(ep, cc, ep[-1] == (CCL | PLUS)))
		return (0);
	    if (cc & 0xff00)
		lp--;
#else /* KANJI */
	    if (! (lp + 1 <= numchars
		&& cclass(ep, CharMask (CharAt (lp)), ep[-1] == (CCL | PLUS))))
		return (0);
#endif /* KANJI */
	    /* FALL THROUGH */
	case CCL | STAR:
	case NCCL | STAR:
	    curlp = lp;
#if KANJI
	    do {
		if (lp++ > numchars)
		    break;
		cc = CharMask (CharAt(lp - 1));
		if (Is2ByteChar(cc)) {
		    cc = (cc << 8) | CharMask (CharAt(lp));
		    lp++;
		}
	    } while (   cclass(ep, cc, ep[-1] == (CCL | STAR))
		     || cclass(ep, cc, ep[-1] == (CCL | PLUS)))
	    if (cc & 0xff00)
		lp--;
#else /* KANJI */
	    while (lp++ <= numchars
		   && cclass (ep, CharMask (CharAt (lp - 1)),
				    (ep[-1] == (CCL | STAR)?
					(ep[-1] == (CCL | STAR))
					:(ep[-1] == (CCL | PLUS)))));

#endif /* KANJI */
	    ep += *ep;
	    goto star;

    star:  do {
		lp--;
#if KANJI
		if (dotstate(lp) == -1)
		    lp--;
#endif
		if (advance (lp, ep))
		    return (1);
	    } while (lp > curlp);
	    return (0);
#endif	/* FULL_SEARCH */
	default:
	    error (Err_internal1);
	}
#if	FULL_SEARCH
    if (*ep == CEOF || *ep == CDOL)
#else
    if (*ep == CEOF)
#endif
    {
	ThisSearch.loc2 = lp;
	return (1);
    }
    return (0);
}

#if	FULL_SEARCH
hidden int
backref (i, lp)
register int    i;
register bufpos lp;
{
    register bufpos bp;

    bp = ThisSearch.braslist[i];
    while (lp <= NumCharacters && CharAt (bp) == CharAt (lp)) {
	bp++;
	lp++;
	if (bp >= ThisSearch.braelist[i])
	    return (1);
    }
    return (0);
}

hidden int
cclass (set, c, af)
register char  *set;
register int    c;
{
    register int    n;
    register char  *trt = ThisSearch.TRT;
#if KANJI
    register int	cc;
#endif

    if (c == 0)
	return (0);
    n = *set++;
#if KANJI
    /*
     * Note that KANJI implementation does range check in this
     * routine rather than compile(). This method is same with
     * the one done in ex_rc.c and code is same, too.
     */
    while (--n) {
	if (n > 2 && set[1] == '-') {
	    /*
	     * ANK and range specifier (-) has appeared
	     */
	    register int	upper;

	    upper = CharMask (set[2]);
	    if (Is2ByteChar(upper)) {
		upper = (upper << 8) | CharMask (set[3]);
		set++, n--;
	        if (c >= CharMask (set[0]) && c <= upper)
		    return (af);
	    } else {
	        if (trt[c] >= trt[CharMask (set[0])] && trt[c] <= trt[upper])
		    return (af);
	    }
	    set += 3;
	    n -= 2;
	} else if (n > 3 && Is2ByteChar(*set) && set[2] == '-') {
	    /*
	     * KANJI and range specifier (-) has appeared
	     */
	    register int	lower, upper;

	    lower = (CharMask (set[0]) << 8) | CharMask (set[1]);
	    upper = CharMask (set[3]);
	    if (Is2ByteChar(upper)) {
		upper = (upper << 8) | CharMask (set[4]);
		set++, n--;
	        if (c >= lower && c <= upper)
		    return (af);
	    } else {
	        if (trt[c] >= trt[lower] && trt[c] <= trt[upper])
		    return (af);
	    }
	    set += 4;
	    n -= 3;
	} else {
	    cc = CharMask (*set++);
	    if (Is2ByteChar(cc)) {
		n--;
		cc = (cc << 8) | CharMask (*set++);
	        if (cc == c)
		    return (af);
	    } else {
	        if (trt[cc] == trt[c])
		    return (af);
	    }
	}
    }
#else /* KANJI */
    while (--n)
	if (trt[*set++] == trt[c])
	    return (af);
#endif /* KANJI */
    return (!af);
}

hidden
place (l1, l2)
register bufpos l1, l2;
{
    while (l1 < l2) {
	InsertAt (dot, CharAt (l1));
	DotRight (1);
	l1++;
    }
}

#endif	/* FULL_SEARCH */

/*****************  functions called by the next section  ******************/

/* search_compile compiles the given regular expression into a [secret]
 * internal format
 */
/*ARGSUSED*/
visible
search_compile (strp, RE)
char           *strp;
int             RE;
{
    register char  *ep = ThisSearch.expbuf;
    register char  *eep = &ThisSearch.expbuf[ESIZE];
    register int    c;
    int             errtype;
#if KANJI
    /*
     * state flag tells the current state of character
     *
     *	0: Non KANJI
     *	1: KANJI 1st byte
     *	2: KANJI 2nd byte
     */
    register int	state = 0;
#endif /* KANJI */

#if	FULL_SEARCH
    char          **alt = ThisSearch.alternatives;
    char            bracket[NBRA], *bracketp;
    int             cclcnt;
    char           *lastep;


    bracketp = bracket;
    *alt++ = ep;
#endif	/* FULL_SEARCH */


    /* if strp is null then the current string is null.  Now check the last
     * search, if that is also null then we have nothing to compile so print
     * the error message.  If the last search exists then leave because it is
     * already compiled.
     */
    if (*strp == '\0') {
	if (*ep == '\0')
	    error (Err_nullsrchstr);
	return;
    }
    StashSearch ();
#if	FULL_SEARCH
    /* copy the uncompiled string into the asciibuf. */
    Strncpy (ThisSearch.asciibuf, strp, MAXSEARCHSIZE);
    ThisSearch.nbra = 0;
    lastep = NULL;
#endif

#define CERROR(x)   { errtype = x; goto cerror; }

    for (;;) {
	if (ep >= eep)
	    CERROR (Err_longstring);
	c = *strp++;
	if (c == 0) {
#if	FULL_SEARCH
	    if (bracketp != bracket)
		CERROR (Err_badmetabrax);
	    *alt++ = 0;
#endif
	    *ep++ = CEOF;
	    return;
	}
#if	FULL_SEARCH
#   if KANJI
	state = nstate(state, c);
	if (c != '*' && c != '+' && state != 2)
#   else
	if (c != '*' && c!= '+')
#   endif
	    lastep = ep;
#   if KANJI
	if (state) {	/* KANJI character */
	    *ep++ = KCHR;
	    *ep++ = c;
	    continue;
	}
#   endif
	if (!RE)
#endif
	{
	    *ep++ = CCHR;
	    *ep++ = c;
	}
#if	FULL_SEARCH
	else
	    switch (c) {
	    case '\\':
#if KANJI
		state = nstate(state, c = *strp++);
		switch(c) {
#else
		switch (c = *strp++) {
#endif
		case '(':
		    if (ThisSearch.nbra >= NBRA)
			CERROR (Err_maxmetas);
		    *bracketp++ = ThisSearch.nbra;
		    *ep++ = CBRA;
		    *ep++ = ThisSearch.nbra++;
		    break;
		case '|':
		    if (bracketp > bracket)
			CERROR (Err_badmetabrax);	/* Alas! */
		    ThisSearch.nbra = 0;	/* {3} */
		    *ep++ = CEOF;
		    *alt++ = ep;
		    break;
		case ')':
		    if (bracketp <= bracket)
			CERROR (Err_badmetabrax);
		    *ep++ = CKET;
		    *ep++ = *--bracketp;
		    break;
		case '<':
		    *ep++ = BDOT;
		    break;
		case '=':
		    *ep++ = EDOT;
		    break;
		case '>':
		    *ep++ = ADOT;
		    break;
		case '`':
		    *ep++ = BBUF;
		    break;
		case '\'':
		    *ep++ = EBUF;
		    break;
		case 'w':
		    *ep++ = WORD;
		    break;
		case 'W':
		    *ep++ = NWORD;
		    break;
		case 'b':
		    *ep++ = WBOUND;
		    break;
		case 'B':
		    *ep++ = NWBOUND;
		    break;
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		    *ep++ = CBACK;
		    *ep++ = c - '1';
		    break;
		default:
#if KANJI
		    *ep++ = state ? KCHR : CCHR;
#else
		    *ep++ = CCHR;
#endif
		    if (c == '\0')
			CERROR (Err_badsrchstr);
		    *ep++ = c;
		    break;
		}
		break;
	    case '.':
		*ep++ = CDOT;
		continue;
	    case '*':
		if (lastep == 0 || *lastep == CBRA || *lastep == CKET ||
		    *lastep == CIRC || BBUF <= *lastep && *lastep <= ADOT ||
		    (*lastep & STAR) || *lastep > NWORD)
		    goto defchar;
		*lastep |= STAR;
		continue;
            case '+':
                if (lastep == 0 || *lastep == CBRA || *lastep == CKET ||
                    *lastep == CIRC || BBUF <= *lastep && *lastep <= ADOT ||
                    (*lastep & STAR) || *lastep > NWORD)
                    goto defchar;
                *lastep |= PLUS;
                continue;
	    case '^':
		if (ep != ThisSearch.expbuf && ep[-1] != CEOF)
		    goto defchar;
		*ep++ = CIRC;
		continue;
	    case '$':
		if (*strp != 0 && (*strp != '\\' || strp[1] != '|'))
		    goto defchar;
		*ep++ = CDOL;
		continue;
	    case '[':
		*ep++ = CCL;
		*ep++ = 0;
		cclcnt = 1;
#if KANJI
		state = nstate(state, c = *strp++);
		if (c == '^') {
#else
		if ((c = *strp++) == '^') {
#endif
		    c = *strp++;
#if KANJI
		    state = nstate(state, c);
#endif
		    ep[-2] = NCCL;
		}
#if KANJI
		/*
		 * next loop was replaced by one
		 * that comes from Berklay ex_rc.c
		 */
		if (c == ']')
		    CERROR (Err_badsrchstr);
		while (c != ']' || state) {
		    if (c == '\n' || c == '\0')
			CERROR (Err_badsrchstr);
		    *ep++ = c;
		    cclcnt++;
		    if (ep >= eep)
			CERROR (Err_sclasstoobig);
		    state = nstate(state, c = *strp++);
		}
#else /* KANJI */
		do {
		    if (c == '\0')
			CERROR (Err_badsrchstr);
		    if (c == '-' && ep[-1] != 0) {
			if ((c = *strp++) == ']') {
			    *ep++ = '-';
			    cclcnt++;
			    break;
			}
			while (ep[-1] < c) {
			    /* Ridiculous!  This should be reflected in the
			       compiled form! */
			    *ep = ep[-1] + 1;
			    ep++;
			    cclcnt++;
			    if (ep >= eep)
				CERROR (Err_sclasstoobig);
			}
		    }
		    *ep++ = c;
		    cclcnt++;
		    if (ep >= eep)
			CERROR (Err_sclasstoobig);
		} while ((c = *strp++) != ']');
#endif /* KANJI */

		lastep[1] = cclcnt;
		continue;
	defchar:
	    default:
		*ep++ = CCHR;
		*ep++ = c;
	    }
#endif	/* FULL_SEARCH */
    }
cerror:
#if	FULL_SEARCH
    ThisSearch.expbuf[0] = '\0';
    ThisSearch.nbra = 0;
    error (errtype);
#else
    error (Err_longstring);
#endif
}

#if KANJI
/*
 * Determine the next state
 */

hidden int
nstate(state, c)
register	int state, c;
{
    if (state == 1)	/* Kanji 1st byte */
	state++;
    else		/* ANK or Kanji 2nd byte */
	state = Is2ByteChar(c)? 1 : 0;
    return (state);
}

#endif /* KANJI */


/* execute checks to see whether the most recently compile'd regular
 * expression matches the string starting at addr in the buffer.  The search
 * match is performed in the current buffer.  fflag is true iff we're doing a
 * forward search.
 *
 * Returns:	-1  if given address addr is 0
 *		    or pattern not found (?)
 *		length of found string
 */
hidden bufpos
execute (fflag, addr)
bufpos          addr;
{
    register bufpos p1 = addr;
    register int    c;
    register int    incr = fflag ? 1 : -1;
    register bufpos numchars = NumCharacters;	    /* assume won't change! */
    register bufpos firstchar = FirstCharacter;	    /* assume won't change! */

#if	FULL_SEARCH
    register char  *trt = ThisSearch.TRT;

    for (c = 0; c < NBRA; c++) {
	ThisSearch.braslist[c] = 0;
	ThisSearch.braelist[c] = 0;
    }
#endif
    if (addr == 0)
	return (-1);
#if	FULL_SEARCH
    if (ThisSearch.expbuf[0] == CCHR && !ThisSearch.alternatives[1]) {
	/* fast check for first character */
#if KANJI
	c = CharMask (trt [CharMask (ThisSearch.expbuf[1])]);
#else
	c = trt[ThisSearch.expbuf[1]];
#endif /* KANJI */
#else
	c = ThisSearch.expbuf[1];
#endif
	do {
#if	FULL_SEARCH
#if	KANJI
	    if ((trt[CharMask (CharAt (p1))] == c)
#else
	    if ((trt[CharAt (p1)] == c)
#endif /* KANJI */
#else
	    if ((CharAt (p1) == c)
#endif
		&& advance (p1, ThisSearch.expbuf)) {
		ThisSearch.loc1 = p1;
		return (ThisSearch.loc2 - ThisSearch.loc1);
	    }
	    p1 += incr;
	} while (p1 <= numchars && p1 >= firstchar && !Emacs_Err);
	return (-1);
#if	FULL_SEARCH
#if KANJI
    /*
     * In case of KANJI code
     */
    } else if (ThisSearch.expbuf[0] == KCHR && !ThisSearch.alternatives[1]) {
	short	k, j;

	k = (ThisSearch.expbuf[1] << 8) | CharMask (ThisSearch.expbuf[3]);
	do {
	    j = (CharAt (p1) << 8) | CharMask (CharAt ((p1 + 1)));
	    if (j == k) {
		if (advance(p1, ThisSearch.expbuf)) {
		    ThisSearch.loc1 = p1;
		    return (ThisSearch.loc2 - ThisSearch.loc1);
		}
	    }
	    if (Is2ByteChar(CharAt(p1)))
		p1 += incr;
	    p1 += incr;
	} while (p1 <= numchars && p1 >= firstchar);
	return (-1);
#endif /* KANJI */
    } else			/* regular algorithm */
	do {
	    register char **alt = ThisSearch.alternatives;
	    register char *i;	/* this loop is executed very often */

	    while (i = *alt++)
		if (advance (p1, i)) {
		    ThisSearch.loc1 = p1;
		    return (ThisSearch.loc2 - ThisSearch.loc1);
		}
	    p1 += incr;
	} while (p1 <= numchars && p1 >= firstchar && !Emacs_Err);
    return (-1);
#endif
}

/***************************************************************************\
* 									    *
* 			 Higher-level search functions			    *
* 									    *
\***************************************************************************/

/* These are accessible to other modules.  They call upon the lower-level
 * search functions defined in the last section.
 *
 *  search
 *  LookingAt
 *  CharCompare
 */

/* search finds the occur'th occurrence of string s in the current buffer,
 * starting at dot, leaving dot at the end (if forward) or beginning
 * (if reverse) of the found string.
 *
 * Returns  FAIL	if Emacs_Err was set or given string was null
 *	    NULL	if string was not found
 *	    position of string if it was found
 */
visible bufpos
search (s, occur, Dot, RE)
char           *s;
int             occur;
bufpos          Dot;
boolean         RE;
{
    register bufpos pos = Dot;	/* starting position of search */
    register bufpos matl;	/* length of found string (match-length) */

    CHOOSETRANSLATIONTABLE ();
    if (s == NULL)
	return (FAIL);
    (void) search_compile (s, RE);
    if (interactive && !ReplayingKbdMacro () && !Emacs_Err) {
	extern SysIntVar WatchReplaceString;
	if (!TTYslowTerminal) {
	    if (!InsideReplaceString || WatchReplaceString) {
		message (TRUE, ThisSearch.asciibuf);
		DoDsp (TRUE);
		message (FALSE, "");	    /* {4} */
	    }
	}
    }
    while (!Emacs_Err && occur) {
	bufpos          execute ();

	if (occur < 0) {			/* if searching backwards */
	    if (pos <= FirstCharacter)
		return (0);
	    if ((matl = execute (0, (bufpos) (pos - 1))) < 0)
		return (0);
	    occur++;
	    pos = ThisSearch.loc1;		/* position at first char of
						   found string */
	} else {				/* searching forward */
	    if (pos > NumCharacters)
		return (0);
	    if ((matl = execute (1, pos)) < 0)
		return (0);
	    occur--;
	    pos = ThisSearch.loc1 + matl;	/* pos at last char of found
						   string */
	}
    }
    return (Emacs_Err ? FAIL : pos);
}

/* LookingAt returns TRUE iff the character lying immediately after dot match
 * the given RE.  Sets SearchTargetFirst to the position of dot.
 */
visible boolean
LookingAt (s)
char *s;
{
    register char **alt = ThisSearch.alternatives;
    register int    rv = FALSE;

    CHOOSETRANSLATIONTABLE ();
    (void) search_compile (s, 1);
    while (*alt && !Emacs_Err)
	if (rv = advance (dot, *alt++))
	    break;
    ThisSearch.loc1 = dot;
    return (rv);
}

/* CharCompare returns true if the given characters are equivalent under the
 * current setting of case-fold-search.
 */
visible boolean
CharCompare (a, b)
int a, b;
{
    register char  *trt;

    trt = CHOOSETRANSLATIONTABLE ();
    return (trt[a] == trt[b]);
}


/***************************************************************************\
* 									    *
*			    Replacement					    *
* 									    *
\***************************************************************************/


/* ReplaceTarget replaces the last string found in the buffer with the string
 * set by the most recent SetReplaceString.
 */
ReplaceTarget (RE)
boolean RE;
{
#if	FULL_SEARCH || FULL_SEARCH
    int             action = do_nothing;
#endif

#if FULL_SEARCH
    if (ReplaceCase) {
	register bufpos i;
#if KANJI
	register int	lc;
#else 
	register char   lc;
#endif /* KANJI */
	int             BegOfStr, BegOfWord;

	BegOfStr = 1;
	i = ThisSearch.loc1;
	BegOfWord = i <= FirstCharacter
	    || !isalpha (CharMask (CharAt (i - 1)));
	while (i < ThisSearch.loc2) {
	    if (isalpha (lc = CharMask (CharAt (i)))) {
		if (isupper (lc)) {
		    if (BegOfStr)
			action = First;
		    else if (BegOfWord && action != UPPER)
			action = FirstAll;
		    else
			action = UPPER;
		} else if (action == UPPER
		   || action == FirstAll && BegOfWord) {
		    action = do_nothing;
		    break;
		}
		BegOfStr = 0;
		BegOfWord = 0;
	    } else
		BegOfWord = 1;
	    i++;
	}
    }
#endif	/* FULL_SEARCH */
#if FULL_SEARCH
    {
	int             BegOfStr, BegOfWord;
	register char  *p;
	register unsigned char lc;
	unsigned char   prefix = FALSE;

	BegOfStr = 1;
#if SYS_V && SYS_XNX86
	BegOfWord = dot <= FirstCharacter;
	if (!BegOfWord) {
	    bufpos bd = dot - 1;
	    unsigned char c = CharMask (CharAt (bd));
	    BegOfWord = !isalpha (c);
	}
#else
	BegOfWord = dot <= FirstCharacter
	    || !isalpha (CharMask (CharAt (dot - 1)));
#endif
	for (p = ReplacementString; lc = *p++;) {
	    if (action != do_nothing && prefix == FALSE
		&& isalpha (lc)) {
		if (islower (lc) && (action == UPPER
			|| action == FirstAll && BegOfWord
			|| action == First && BegOfStr))
		    lc = toupper (lc);
		BegOfWord = 0;
		BegOfStr = 0;
	    } else
		BegOfWord = 1;
	    /*
	     * Tricky part here. ("bash" == "backslash")
	     * "prefix" means "escaped" with a bash.
	     * 
	     * If we've got a bash, and we haven't just seen a bash
	     *	 then set prefix true
	     * else if we see a '&' and it's not escaped,
	     *	 then insert previous pattern matched into text
	     * else if lc is a number, and is escaped,
	     *	 then insert the N'th previous bracketed expression
	     * otherwise
	     *	 we've got an escaped or regular character, so just put it in.
	     *
	     * Prefix is set on one time through the loop, then
	     * the next time it is used to modify the meaning of the
	     * current character (`escaped') and then set back to false.
	     * RE is just a bool of whether we are a regular expression
	     * or a literal expression (TRUE = re, FALSE = lit).
	     */
	    if (lc == '\\' && RE && prefix == FALSE)
		prefix = TRUE;
	    else if (lc == '&' && RE && prefix == FALSE)
		place (ThisSearch.loc1, ThisSearch.loc2);
	    else if (lc >= '1' && prefix == TRUE
		     && lc < (ThisSearch.nbra + '1')) {
		    place (ThisSearch.braslist[lc - ('1')],
			   ThisSearch.braelist[lc - ('1')]);
		    prefix = FALSE;
		} else {
		    prefix = FALSE;
		    InsertAt (dot, (int) CharMask (lc));
		    DotRight (1);
	    }
	}
     }
#else	/* not FULL_SEARCH */
    {
	register char  *p;
	register unsigned char lc;

	for (p = ReplacementString; lc = *p++;) {
	    InsertAt (dot, (int) CharMask (lc));
	    DotRight (1);
	}
    }
#endif	/* FULL_SEARCH */
    if (ThisSearch.loc1 == ThisSearch.loc2)
	DotRight (1);
    else {
	DotLeft (ThisSearch.loc2 - ThisSearch.loc1);
	DelBack (ThisSearch.loc2,
	    (bufpos) (ThisSearch.loc2 - ThisSearch.loc1));
    }
}



/***********************************************************************\
* 								        *
* 			     Module initialization		        *
* 								        *
\***********************************************************************/

/* InitSrch sets up translation tables
 */
visible
InitSrch ()
{
#if	FULL_SEARCH
    register int    i;

    for (i = 0; i < 0400; i++) {
	StandardTRT[i] = CaseFoldTRT[i] = i;
	WordTRT[i] = ' ';
    }
    for (i = 'A'; i <= 'Z'; i++)
	WordTRT[i + ('a' - 'A')] = WordTRT[i] = CaseFoldTRT[i] = i + ('a' - 'A');
    for (i = '0'; i <= '9'; i++)
	WordTRT[i] = i;
#endif
}

