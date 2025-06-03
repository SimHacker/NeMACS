/* errlog.c	routines for parsing an error log
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * These build a linked list of error locations which the user can walk down
 * with the (next-error) command. The entry points are ParseErb and NextErr.
 * The variable ErrorMessageFormat holds the RE template used to extract file
 * and line information. By default, it is set so that ParseErb will grok C
 * compiler error messages.
 *
 * HISTORY
 * {4}	10-May-85  Mike Gallaher (mg) at unipress
 * 	error-message-format had its default binding pointing at a string
 * 	in pure space,  so trying  to set  the default  value caused core
 * 	dump.  Fixed by creating static DflErrorMsgFmt array.  
 * 
 * {3}	25-Mar-85  Mike Gallaher (mg) at unipress
 * 	Set first character of compiled search  string to  0 after search
 * 	to avoid recompiling it each time.  - from Chris Torek
 * 
 *  {2}	13-Jan-85  Mike Gallaher (mg) at unipress
 * 	Moved ParseErrorMessagesInRegion from subproc.c to  errlog.c.  It
 * 	is defined only in full Emacs.  
 * 
 *  {1} 08-Sep-84  Mike Gallaher (mg) at Unipress Software
 *	Made changes from Eric Raymond for error message template
 *	feature.  Moved NextError() from subproc.c (why was it there??)
 *	to this file.
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "buffer.h"

#include "DspTextFrame.h"	/* curWin */

#include "exob.h"		/* for struct exob, DefOperator */
#include "search.h"

/* +++ CONFIG +++ */

#define CONFIGFNSTRING	KANJI
				/* TRUE to make the filename RE pattern
				 * externally accessible as an extension
				 * language variable.
				 */

/* --- CONFIG --- */


struct err {			/* a single error message */
    MARKER         *e_mess;	/* points to the error message */
    MARKER         *e_text;	/* points to the position in the text where
				   the compiler thinks the error is */
    struct err     *e_next;	/* the next error in the chain */
    struct err	   *e_prev;	/* the previous error in the chain */
};

#define NULLERR	    ((struct err *) NULL)

hidden struct err     *errors,		/* the list of all error messages */
               	      *ThisErr;	/* the current error */


/*
 * delete the error list
 */
hidden void
DelErl ()
{
    register struct err   *e;

    while (errors) {
	e = errors;
	DestMark (e->e_mess);
	DestMark (e->e_text);
	errors = e->e_next;
    }
}

#if	FULL_SEARCH

/* The following code supports the new error-message-format feature,
 * enabled only in full Emacs because it needs the meta-bracket stuff.
 * LATER: the filename search string could probably be made to use the new +
 * pattern matcher in the RE code.
 */

#define DflFnSearchString	"\\([0-9A-Za-z./_][-0-9A-Za-z./_]*\\)"
#define DFL_ERRFORMAT		"\"*%f\"*, line %l"

#define MAXERRFMTLEN	48
#define MAXTRANSFMTLEN	64

#if CONFIGFNSTRING
    hidden char	FnSearchString[MAXDFNTEPLLEN];
#else
#   define FnSearchString DflFnSearchString
#endif

hidden char     ErrorMessageFormat[MAXERRFMTLEN];

/* untranslated error template
 */
hidden char     errfind[MAXTRANSFMTLEN];    /* translated error template */
hidden int      eline, efile;	/* metabracket indexes for line and file */

/*
 * Translate special format marks in an error-template string - ESR
 */
hidden void
MakeErrTemplate (s, t)
char           *s, *t;
{
    int             ecount;

    eline = efile = ecount = 0;

    for (; *s; s++) {
	if (*s == '%') {
	    if (*++s == 'f' && !efile) {    /* pick up only the first %f */
		/* insert RE to match filename */
		Strcpy (t, FnSearchString);
		t += strlen (FnSearchString);
		efile = ++ecount;	/* efile gets 1 or 2 */
	    } else if (*s == 'l' && !eline) { /* pick up only the first %l */
		/* RE matches line # */
		Strcpy (t, "\\([0-9][0-9]*\\)");
		t += 15;
		eline = ++ecount;	/* eline gets 1 or 2 */
	    } else if (*s == '%') {	/* literal % */
		*t++ = '%';
	    } else {		/* % followed by [^fl] */
		*t++ = '%';
		*t++ = *s;
	    }
	} else if (*s == '\\') {
	    if (*++s != '(' && *s != ')') {
		*t++ = '\\';
		*t++ = *s;
	    }
	} else
	    *t++ = *s;
    }
    *t = 0;
}

#else	/* FULL_SEARCH */

#define errfind	    ", line "

#endif	/* FULL_SEARCH */

/*
 * Parse error messages from the current buffer from character pos to limit
 */
visible int
ParseErb (pos, limit)
register bufpos pos;
bufpos          limit;
{
    register BUFFER *erb = bf_cur;
    char            old_fn[PATHLEN + 1];
    bufpos          old_ln = -1;

    DelErl ();
#if	FULL_SEARCH
    MakeErrTemplate (ErrorMessageFormat, errfind);
#endif
    for (;;) {
	register bufpos ln = 0;
	register bufpos fnend;
	register char  *p, c;
	char            fn[PATHLEN + 1];
	bufpos          fnl = 0;
	bufpos          bol;

	SetBfp (erb);
#if	FULL_SEARCH
	pos = search (errfind, 1, pos, TRUE);
#else
	pos = search (errfind, 1, pos, FALSE);
#endif
	/* Set the search string to null so the next time around the search
	 * will re-use the compiled search string compiled by the first
	 * search.
	 */
	errfind[0] = '\0';
	if (pos <= 0 || pos >= limit) {
	    ThisErr = NULLERR;
	    return (errors != 0);
	}
#if	FULL_SEARCH
	if (TargetBracketCount < 2)
	    return (errors != 0);
	fnend = TargetBracketStart (efile);
	fnl = TargetBracketEnd (efile) - fnend;
	pos = TargetBracketStart (eline);
#else	/* FULL_SEARCH */
	fnend = pos - sizeof (errfind) - 1;
#endif	/* FULL_SEARCH */
	/* scan the line number */
	while (pos <= NumCharacters && (c = CharAt (pos), isdigit (c))) {
	    pos++;
	    ln = ln * 10 + c - '0';
	}
	if (ln == 0)		/* line number of 0 not OK */
	    continue;

#if	    MINIMACS
	if (CharAt (fnend) == '"')
	    quoted++, fnend--;
	while (fnend >= 1) {
	    c = CharAt (fnend);
	    if (quoted) {
		if (c == '"') {
		    fnend++;
		    break;
		}
	    } else if (c <= ' ') {
		fnend++;
		break;
	    }
	    fnl++;
	    if (fnend <= 1)
		break;
	    fnend--;
	}
#endif	/* MINIMACS */
	/* get the new filename */
	if (fnl == 0)
	    continue;
	for (p = fn; --fnl >= 0; fnend++)
	    *p++ = CharAt (fnend);
	*p++ = 0;

	/* don't do extra work if location hasn't changed */
	if (old_ln == ln && strcmp (old_fn, fn) == 0)
	    continue;

	old_ln = ln;
	Strcpy (old_fn, fn);

	/* visit the new error location */
	bol = ScanLine (fnend, -1);
	{
	    success rv;

	    SaveSearchGlobals ();
	    rv = VisitFile (fn, FALSE, FALSE);
	    RestoreSearchGlobals ();
	    if (rv != SUCCEED)
		continue;
	}
	{
	    register struct err *e;
	    DoMalloc (e, (struct err *), sizeof (struct err), return (0),
			"ParseErb");
	    if (errors) {
		ThisErr->e_next = e;
		e->e_prev = ThisErr;
		ThisErr = e;
	    } else {
		errors = ThisErr = e;
		e->e_prev = NULL;
	    }
	}
	ThisErr->e_next = NULLERR;
	ThisErr->e_mess = NewMark ();
	ThisErr->e_text = NewMark ();
	SetMark (ThisErr->e_mess, erb, bol);
	SetMark (ThisErr->e_text, bf_cur, ScanLine ((bufpos) 1, (int)(ln-1)));
#if	FULL_SEARCH
	pos = SearchTargetFollowing;
#endif	/* FULL_SEARCH */
    }
}

#if	FULL_EMACS
/*
 * Parse all of the error messages found in a region
 */
hidden WiredFunction
WParseErrorMessagesInRegion ()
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
	(void) ParseErb (left, right);
    }
    return (0);
}

#endif	/* FULL_EMACS */

/* NextErr moves to the next error message in the log if direction is positive
 * backward if direction is negative, or replaces dot at the last error site
 * visited if direction is zero.  Used by PreviousError and NextError.
 * Return values are backwards!  Nobody uses them anyway...
 */
hidden success
NextErr (direction)
int direction;
{
    register bufpos n;

    if (!errors) {
	error (Err_noerrors);
	return (FAIL);
    }
    if (ThisErr == NULLERR)
	ThisErr = errors;
    else {
	if (direction > 0) {
	    ThisErr = ThisErr->e_next;
	} else if (direction < 0) {
	    ThisErr = ThisErr->e_prev;
	}

	if (ThisErr == NULLERR) {
	    error (Err_nomoreerrors);
	    return (FAIL);
	}
    }

    n = ToMark (ThisErr->e_mess);
    WindowOn (bf_cur, TRUE);
    SetDot (n);
    SetMark (curWin->w_start, bf_cur, dot);
    n = ToMark (ThisErr->e_text);
    WindowOn (bf_cur, FALSE);
    SetDot (n);

    return (SUCCEED);
}

/*************************  Wired functions  *************************/

hidden WiredFunction
WNextError ()
{
    (void) NextErr (1);
    return (0);
}

WiredFunction
WPrevError()
{
    (void) NextErr(-1);
    return(0);
}

WiredFunction
WCurrError()
{
    (void) NextErr(0);
    return(0);
}
 

visible
SymsOfErrlog ()
{
    DefOperator ("next-error",		WNextError);
    DefOperator ("previous-error",	WPrevError);
    DefOperator ("current-error",	WCurrError);

#if	FULL_EMACS
    DefOperator ("parse-error-messages-in-region",WParseErrorMessagesInRegion);
#endif
#if	FULL_SEARCH
    Strcpy (ErrorMessageFormat, DFL_ERRFORMAT);
    DefStrVar ("_error-message-format",	ErrorMessageFormat);
#endif
#if CONFIGFNSTRING
    (void) strcpy (FnSearchString, DflFnSearchString);
    DefStrVar ("filename-search-format", FnSearchString);
#endif
}
