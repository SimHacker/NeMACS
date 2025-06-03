/* searchcmd.c	commands to find and replace strings in text buffers
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module defines wired functions that call on the low-level search
 * library defined in search.c.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"
#include "buffer.h"
#include "DspTextFrame.h"	/* DotRight, SetDot */
#include "keyboard.h"		/* for MAPqueryReplace, CMDresult */
#include "exob.h"		/* for DefOperator */
#include "search.h"

/*******************  interfaces to other modules  ********************/

visible boolean InsideReplaceString;	/* Set by PerformReplace when it
					 * begins and reset when it exits.
					 * This is used by the search function
					 * to see if it should update the
					 * display.
					 */

visible SysIntVar       WatchReplaceString; /* If TRUE then the display will
					     * be updated every time a
					     * replacement is done.
					     */

#if FULL_SEARCH
visible SysIntVar       ReplaceCase;	/* If true then replace and
					 * query-replace will modify the case
					 * conventions of the new string to
					 * match those of the old.
					 */
#endif


/*******************  internally used variables  *********************/

/* These should be save and restored on all query-replaces.
 * maybe this should be  struct qrState?
 */
hidden int	    NumReplaced;    /* Number of replacements done by
				     * PerformReplace.  Returned by
				     * extension-language function
				     * number-of-replacements.
				     */

hidden bufpos	    qrOldDot;	    /* Position to which dot will be restored
				     * when the query-replace exits.
				     * This is first set to the position where
				     * dot was when the query-replace was
				     * started, but it may be set to the
				     * location of dot when the query-replace
				     * ends by QRnorepStayStop.  No other
				     * query-replace command changes it.
				     */
hidden boolean	    DontReplace;    /* Keeps QRreplace from replacing the
				     * target.  Reset to FALSE by QRfind so
				     * that a newly found target may be
				     * replaced.  Set to TRUE by QRreplace so
				     * that the target will not be replaced
				     * again.
				     */
hidden boolean	    qrRegExp;	    /* TRUE if the current query replace is a
				     * regular-expression.  This is passed to
				     * ReplaceTarget, which will honor '\1',
				     * etc.  in the replacement string if it
				     * is TRUE.
				     */

/***************************************************************************\
* 									    *
*			    Search and replace				    *
* 									    *
\***************************************************************************/

/* PerformReplace reads extension-language (or interactive) arguments and
 * performs a sweeping replace-string if query is FALSE, or enters
 * query-replace mode if query is TRUE.  If RE is true, then the search string
 * will be considered to be a regular expression and the replacement string
 * may contain \1, etc.
 *
 * Note that after the replacements are through, dot will be restored to where
 * it was before the arguments were evaluated, so the argument expressions may
 * move dot if they want to.  This should be considered to be a bizarre side
 * effect and should not be relied upon; it has been preserved to keep old
 * code from breaking for a very hard-to-diagnose reason.
 */
hidden int
PerformReplace (query, RE)
boolean query, RE;
{
    bufpos  LqrOldDot = qrOldDot;

    qrOldDot = dot;	    /* LATER: may want this to be a marker */
    {
	register char  *old, *new;

	old = getstr (FALSE, RE ? "Old pattern: " : "Old string: ");
	if (old == NULL || (search_compile (old, RE), Emacs_Err)
		|| (new = getstr (FALSE, "New string: ")) == NULL)
	    return (0);
	SetReplacementString (new);
    }

    NumReplaced = 0;
    InsideReplaceString = TRUE;
    qrRegExp = RE;

    if (query) {
	if (QRfind ()) {
	    PushLocalMap (&MAPqueryReplace);
		SaveBf ();
		    QRcontinue ();
		    (void) WRecursiveEdit ();
		RestoreBf ();
	    PopLocalMap ();
	}
    } else
	ReplaceAll ();

    if (NumReplaced) {
	Sprintf (Msg_buf, Msg_numreplaces, NumReplaced);
	message (FALSE, Msg_buf);
    } else
	error (Err_noreplaces);

    InsideReplaceString = FALSE;
    SetDot (qrOldDot);
    VoidResult ();

    qrOldDot = LqrOldDot;
    return (0);
}


/* ReplaceAll replaces all the occurrences after dot of the most recently
 * compiled search string with the string set by the most recent
 * SetReplacementString (done by PerformReplace).  It is invoked by
 * PerformReplace if the latter's 'query' argument is FALSE, and by the
 * replace-all-without-asking-further command in query-replace mode ('!' by
 * default).
 */
hidden
ReplaceAll ()
{
    for (;;) {
	bufpos          np = search ("", 1, dot, qrRegExp);

	if (np <= 0)
	    break;
	SetDot (np);
	ReplaceTarget (qrRegExp);
	NumReplaced++;
    }
}

/***********************  Query-replace primitives   **************************/

/* The following are invoked by the special-purpose query-replace wired
 * functions in the next section.
 */

/* QRadjustDot  if the search found a zero-length string, move forward one.
 * This is invoked by WQRxxx functions below that do not replace the target.
 * The WQRxxx functions that do replace the target don't need to call this
 * because this action is done for them by ReplaceTarget.
 */
#define QRadjustDot() \
	    if (SearchTargetFirst == SearchTargetFollowing) DotRight (1); else

/* QRfind finds the next occurrence of the search string previously compiled
 * (via search_compile).  Returns TRUE if the target is found, FALSE if not.
 * This is invoked initially when entering query-replace, and within
 * query-replace when moving to the next occurrence (' ' and 'n').
 */
hidden boolean
QRfind ()
{
    bufpos          np = search ("", 1, dot, qrRegExp);

    if (np > 0) {
	SetDot (np);
	DontReplace = FALSE;	/* haven't replaced this target yet */
	return (TRUE);
    } else {
	return (FALSE);
    }
}

/* QRreplace replaces the last target found with the replacement string (set by
 * the most recent SetReplacementString in PerformReplace), unless DontReplace
 * was set by QRrepStay, indicating that the target has already been replaced
 * but that dot has been left sitting after it.
 */
hidden
QRreplace ()
{
    if (!DontReplace) {
	ReplaceTarget (qrRegExp);
	NumReplaced++;
	DontReplace = TRUE;	    /* don't allow replacement again */
    }
}

/* QRcontinue is invoked by the QR wired functions when they want
 * to remain in query-replace-mode.
 */
hidden
QRcontinue ()
{
    message (FALSE, Msg_query);
}

/* QRhelp is passed to UseTypeoutWindow when the user asks for help inside a
 * query-replace.  It inserts query-replace help message into current buffer.
 */
hidden
QRhelp()
{
    InsStr (Msg_queryoptions);
    return (0);	    /* must return 0 because we're given to UseTypeoutWindow */
}

/* QRrecurse is invoked from within a query-replace when the user asks for a
 * recursive edit.
 */
hidden
QRrecurse ()
{
    struct marker  *m = NewMark ();

    SaveSearchGlobals ();
    SetMark (m, bf_cur, (bufpos) SearchTargetFollowing);    /* was First */
    message (FALSE, Msg_querytoresume);
    (void) WRecursiveEdit ();
    SetDot (ToMark (m));
    DestMark (m);
    WindowOn (bf_cur, FALSE);
    message (FALSE, Msg_queryresumeing);
    RestoreSearchGlobals ();
}

/************  special-purpose query-replace wired functions ***************/

/* The following are special wired functions that are installed in the
 * query-replace keymap.  They all invoke one or more of the query-replace
 * primitives defined in the last section.  If they want to exit query-replace
 * mode (e.g., 'q' or '!') they return FAIL so that the key command dispatcher
 * will exit the query-replace-mode recursive edit.  If they want to remain in
 * query-replace-mode (e.g., 'n', ' ', or ',') they call QRcontinue and return
 * 0.  The names of the functions here reflect what action they perform in
 * query-replace mode as follows:
 *
 *	'rep'		Replaces the target with the replacement string
 *			(unless this target has already been replaced by ','
 *			-- see variable DontReplace).
 *	'norep'		Doesn't try to replace the target.
 *	'Revert'	Restores dot to where it was before query-replace.
 *	'Stay'		Leaves dot after the last target found.
 *	'Move'		Moves dot to the next target.
 *	'Stop'		Exits query-replace mode.
 */

visible WiredFunction
WQRrepAll ()		    /* '!' */
{
    QRreplace ();		/* replace this one */
    ReplaceAll ();		/* and go do the rest quickly. */
    return (FAIL);		/* exit the recursive edit */
}

visible WiredFunction
WQRrepRevertStop ()	    /* '.' */
{
    QRreplace ();
    return (FAIL);		/* exit the recursive edit */
}

visible WiredFunction	    /* '=' */
WQRnorepStayStop ()
{
    qrOldDot = dot;		/* stay right where we are */
    QRadjustDot ();
    return (FAIL);		/* exit the recursive edit */
}

visible WiredFunction
WQRnorepRevertStop2 ()	    /* ESC */
{
    QRadjustDot ();
    return (FAIL);		/* exit the recursive edit */
}

visible WiredFunction
WQRnorepRevertStop ()	    /* 'q' or Ctl(G) */
{
    return (FAIL);		/* exit the recursive edit */
}

visible WiredFunction
WQRrepMove ()		    /* ' ' */
{
    QRreplace ();
    if (QRfind ()) {
	QRcontinue ();
	return (0);
    } else {
	return (FAIL);		/* exit the recursive edit */
    }
}

visible WiredFunction
WQRnorepMove ()		    /* 'n' or DEL */
{
    QRadjustDot ();
    if (QRfind ()) {
	QRcontinue ();
	return (0);
    } else {
	return (FAIL);		/* exit the recursive edit */
    }
}

visible WiredFunction
WQRnorepRecurse ()	    /* Ctl (R) */
{
    QRrecurse ();
    QRcontinue ();
    return (0);
}

visible WiredFunction
WQRrepStay ()		    /* ',' */
{
    QRreplace ();
    QRcontinue ();
    return (0);
}

visible WiredFunction
WQRnorepHelp ()		    /* '?' */
{
    (void) UseTypeoutWindow ("*help*", QRhelp);
    QRcontinue ();
    return (0);
}


/***********************************************************************\
* 								        *
* 				Wired Functions			        *
* 								        *
\***********************************************************************/

/* The following are installed as wired functions which call upon the
 * functions defined in the previous sections.
 */

/*********************  replace string  *********************************/

#if FULL_SEARCH
hidden WiredFunction
WReReplaceString ()
{
    (void) PerformReplace (0, 1);
    return (0);
}

hidden WiredFunction
WReQueryReplaceString ()
{
    (void) PerformReplace (1, 1);
    return (0);
}
#endif

hidden WiredFunction
WReplaceString ()
{
    (void) PerformReplace (0, 0);
    return (0);
}

hidden WiredFunction
WQueryReplaceString ()
{
    (void) PerformReplace (1, 0);
    return (0);
}


/**************************  find string  ********************************/

/* SearchReverse and SearchForward call search to find a string
 * read via getstr.  If search returns FAIL (meaning that Emacs_Err was set
 * or the given string was zero) they ignore it and do nothing.
 */
hidden WiredFunction
WSearchReverse ()
{
    register bufpos np;

    if (PrefixArg <= 0)
	PrefixArg = 1;
    np = search (getstr (FALSE, "Reverse search for: "),
		 (int) -PrefixArg, dot, FALSE);
    if (np == 0)
	error2 (Err_notfound, SearchTargetString);
    else if (np > 0)
	SetDot (np);
    VoidResult ();				/* 24-Sep-88 mg */
    return (0);
}

hidden WiredFunction
WSearchForward ()
{
    register bufpos np;

    if (PrefixArg <= 0)
	PrefixArg = 1;
    if (np = search (getstr (FALSE, "Search for: "),
		     (int) PrefixArg, dot, FALSE)) {
	if (np > 0)
	    SetDot (np);
    } else
	error2 (Err_notfound, SearchTargetString);
    VoidResult ();				/* 24-Sep-88 mg */
    return (0);
}

#if	FULL_SEARCH
/*
 * ReSearchReverse and ReSearchForward call search to find a string
 * read via getstr.  If search returns FAIL (meaning that Emacs_Err was set
 * or the given string was zero) they ignore it and do nothing.
 */
hidden WiredFunction
WReSearchReverse ()
{
    register bufpos np;

    if (PrefixArg <= 0)
	PrefixArg = 1;
    np = search (getstr (FALSE, "Reverse RE search for: "),
		 (int) -PrefixArg, dot, TRUE);
    if (np == 0)
	error2 (Err_notfound, SearchTargetString);
    else if (np > 0)
	SetDot (np);
    VoidResult ();				/* 24-Sep-88 mg */
    return (0);
}

hidden WiredFunction
WReSearchForward ()
{
    register bufpos np;

    if (PrefixArg <= 0)
	PrefixArg = 1;
    np = search (getstr (FALSE, "RE Search for: "), (int) PrefixArg, dot, 1);
    if (np == 0)
	error2 (Err_notfound, SearchTargetString);
    else if (np > 0)
	SetDot (np);
    VoidResult ();				/* 24-Sep-88 mg */
    return (0);
}


/* WRegionAroundMatch puts dot and mark around the region matched by the n'th
 * parenthesised expression from the last search (n == 0 => the whole thing)
 */
hidden WiredFunction
WRegionAroundMatch ()
{
    register bufpos n = getnum (": region-around-match ");
    register bufpos lo, hi;

    if (Emacs_Err)	    /* if getnum was aborted or otherwise failed */
	return (0);

    if (n < 0 || n > TargetBracketCount) {
	error (Err_outofbounds);
	return (0);
    }
    if (n == 0)
	lo = SearchTargetFirst, hi = SearchTargetFollowing;
    else
	lo = TargetBracketStart (n), hi = TargetBracketEnd (n);
    SetDot (lo);
    (void) WSetMark ();
    SetDot (hi);
    return (0);
}
#endif	/* FULL_SEARCH */



/*********************  extension language functions ************************/

#if	EXTLANG

IntFunc (WNumberOfReplacements, NumReplaced);

/* Quote transforms the given string so it doesn't contain reg-expr chars
 */
hidden WiredFunction
WQuote ()
{
    register char  *p, *cp, *s;
    bufpos    size;

    s = GetCStr (&size, ": quote ");
    if (s == NULL)
	return (0);
    for (cp = s; *cp; cp++) {
	if (*cp == '[' || *cp == ']' || *cp == '*' || *cp == '+' || *cp == '.'
	    || *cp == '\\' || (*cp == '^' && cp == s)
	    || (*cp == '$' && *(cp + 1) == '\0'))
	    size++;
    }
    DoMalloc (p, (char *), size + 1, return (0), "Quote");
    for (cp = p; *s;) {
	if (*s == '[' || *s == ']' || *s == '*' || *s == '+' || *s == '.'
	    || *s == '\\' || (*s == '^' && cp == p)
	    || (*s == '$' && *(s + 1) == '\0')) {
	    *cp++ = '\\';
	    *cp++ = *s++;
	} else
	    *cp++ = *s++;
    }
    *cp = 0;
    FreeResult ();
    SetResultCString (p, size, FREE);
    return (0);
}

/*
 * Compare two chars according to case-fold   APW 1/81
 */
hidden WiredFunction
WCharCompare ()
{
    register int a = (int) NumericArg (1);
    register int b = (int) NumericArg (2);

    SetResultInteger (CharCompare (a, b));
    return (0);
}

/* WLookingAt returns true to the extension language iff the characters lying
 *   immediately after dot match the given RE.
 */
hidden WiredFunction
WLookingAt ()
{
    register char  *s = getstr (FALSE, ": looking-at ");

    if (s != NULL)
	SetResultInteger (LookingAt (s));
    return (0);
}

#endif	/* EXTLANG */

/***************************************************************************\
* 									    *
* 			     Module Initialization			    *
* 									    *
\***************************************************************************/


visible
SymsOfSrchCmd ()
{
#if FULL_SEARCH
    WatchReplaceString = FALSE;
    DefIntVar ("watch-during-replace-string",	&WatchReplaceString);

    ReplaceCase = FALSE;
    DefIntVar ("replace-case",			&ReplaceCase);

    DefOperator ("looking-at",			WLookingAt);
    DefOperator ("re-query-replace-string",	WReQueryReplaceString);
    DefOperator ("re-replace-string",		WReReplaceString);
    DefOperator ("re-search-forward",		WReSearchForward);
    DefOperator ("re-search-reverse",		WReSearchReverse);
    DefOperator ("region-around-match",		WRegionAroundMatch);
#endif
#if EXTLANG
    DefOperator ("c=",				WCharCompare);
    DefOperator ("number-of-replacements",	WNumberOfReplacements);
    DefOperator ("quote",			WQuote);
#endif
    DefOperator ("query-replace-string",	WQueryReplaceString);
    DefOperator ("replace-string",		WReplaceString);
    DefOperator ("search-forward",		WSearchForward);
    DefOperator ("search-reverse",		WSearchReverse);

    /* special-purpose wired functions for query-replace keymap */

    DefOperator ("#QR-replace-all",		WQRrepAll);
    DefOperator ("#QR-replace-revert-stop",	WQRrepRevertStop);
    DefOperator ("#QR-noreplace-stay-stop",	WQRnorepStayStop);
    DefOperator ("#QR-noreplace-revert-stop2",	WQRnorepRevertStop2);
    DefOperator ("#QR-noreplace-revert-stop",	WQRnorepRevertStop);
    DefOperator ("#QR-replace-move",		WQRrepMove);
    DefOperator ("#QR-noreplace-move",		WQRnorepMove);
    DefOperator ("#QR-noreplace-recurse",	WQRnorepRecurse);
    DefOperator ("#QR-replace-stay",		WQRrepStay);
    DefOperator ("#QR-noreplace-help",		WQRnorepHelp);
}
