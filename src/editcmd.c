/* editcmd.c	    basic buffer editing commands
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module contains functions that perform basic editing tasks on
 * buffer contents, such as inserting characters, moving over characters
 * and lines, deleting characters and lines, etc.  These functions are
 * generally independent of the type of text contained in the buffer --
 * that is, they work the same in all major modes.
 *
 * This module contains the following sections:
 *
 *  self-insert		    keys that insert themselves into the buffer
 *			    and trigger auto-filling when appropriate
 *
 *  character operations    moving over, deleting, and transposing
 *			    characters
 *
 *  character spans	    moving over spans of character in a set
 *
 *  word operations	    moving over, deleting words as identified by
 *			    syntax tables
 *
 *  line operations	    moving over, deleting, creating new lines
 *
 *  buffer operations	    moving over, deleting entire contents of buffer
 *
 * Of these sections, only "character spans" and "word operations" should
 * attach any syntactic significance to the characters in the buffer; the
 * rest should be independent of any interpretation of the text.  We say
 * "should" because in practice other things have to know whether a
 * character is a line-terminator or not, etc., but the general intent
 * holds.
 *
 * HISTORY
 *	1-Jun-87  Yoshitaka Tokugawa (seismo!vortex!rena!toku) at dit, Japan.
 *	Add Kanji-code handling code.
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"

#include "Trm.h"		/* for FNcharWidths (used by IsGraphic) */
#include "DspTextFrame.h"	/* only for EOLchar, IsGraphic */
#include "exob.h"

#include "keyboard.h"		/* CMDlastKeyStruck */

#include "syntax.h"		/* syntax tables */
#include "undo.h"

/***************************************************************************\
* 									    *
*				self-insert				    *
* 									    *
\***************************************************************************/

/* This section contains commands that insert characters into the buffer as
 * they are typed.  Generally, they are bound directly to keys, and insert
 * the last key struck.  See also the digit function in pfxarg.c.
 */


/* AtEOLorEOB returns TRUE if the given bufpos (in the current buffer) lies
 * at the end of a line or at the end of the buffer.
 *
 * AtBOB returns TRUE if the given bufpos (in the current buffer) lies at
 * the beginning of the buffer.
 *
 * PastRightMargin returns TRUE if the given bufpos lies after the virtual
 * beginning of the buffer and the current column (given by CurCol) lies
 * past the right margin.  Note that this assumes that CurCol was
 * previously set; it is *not* recalculated from the given bufpos.
 *
 * CharTriggersAutoFill is TRUE if the given character should trigger the
 * autofill hook when typed at the end of a line past the right margin.
 *
 * IsBlank is true if the character is a space or a tab.
 */
#define AtEOLorEOB(p)		(p > NumCharacters || EndsTextLine(CharAt (p)))
#define AtBOB(p)		(p <= FirstCharacter)
#define PastRightMargin()	(CurCol > mode_cache.md_RightMargin)
#define CharTriggersAutoFill(c)	((c) > ' ')
#define IsBlank(c)		((c) == ' ' || (c) == '\t')

#if KANJI
visible int
GetKcharNum(sdot, edot)
register bufpos	sdot, edot;
{
    register int num = 0;

    while(sdot < edot) {
	num ++;
	if (Is2ByteChar(CharAt (sdot)))
	    sdot += 2;
	else
	    sdot++;
    }
    return (num);
}

visible int
GetKcharForArg (arg, n, k)
int		arg; /* the number of character for USERS */
register bufpos	n;
int		k;
{
    /* PrefixArg is the number of character which USER can see and KANJI code
     * uses 2byte for one character.  Therfore, PrefixArg is not equal to the
     * number of byte to be deleted!!
     */
    register bufpos ndot = n;	/* current position in buffer */
    register bufpos ltop;	/* top of line */
    register bufpos del;	/* the nummber of byte */
    register bufpos rest = arg;

    if(k > 0) {
	/* forward */
	while (rest > 0) {
	    if((ltop = ScanLine ((bufpos) ndot, 1)) <= ndot) {
		/* end of buffer */
		if(ltop == ndot) {
		    rest --;	/* last character is not '\n' */
		    if (rest > 0 && Is2ByteChar(CharAt(ndot)))
			ndot ++;
		    ndot += rest;
		}
		break;
	    }
	    while (rest > 0 && ndot < ltop) {
		rest --;
		if (Is2ByteChar(CharAt (ndot)))
		    ndot += 2;	/* KANJI code */
		else
		    ndot ++;	/* ASCII code */
	    }
	}
	return((int) (ndot - n));
    }
    /* backward */
    while (rest > 0) {
	register int num;
	ltop = ScanLine ((bufpos) (ndot-1), -1);
	if(ltop == ndot && ltop == FirstCharacter) {	/* top of buffer */
	    ndot -= rest;
	    break;
	}
	if ((num = GetKcharNum(ltop, ndot)) >= rest) {
	    ndot = ltop;
	    num -= rest;
	    while (num-- > 0)
		if (Is2ByteChar(CharAt(ndot)))
		    ndot += 2;
		else
		    ndot ++;
	    break;
	}
	ndot = ltop;
	rest -= num;
    }
    return((int) (n - ndot));
}
#else /* KANJI */

#   define GetKcharForArg(arg, n, k)	((bufpos) (arg))

#endif /* KANJI */


/* DflAutoFillHook performs the default auto-fill action.  It is called by
 * WSelfInsert when it is time to auto-wrap if no action has been installed
 * by set-auto-fill-hook.
 *
 * Scan backwards until reaching the start of buffer,
 * the start of line, or until reaching white space
 * before (or at) the right margin.
 */
hidden WiredFunction
DflAutoFillHook ()
{
    register bufpos p;

    while ((p = dot - 1) >= FirstCharacter) {
	register char   bfc;

	bfc = CharAt (p);	/* char before dot */
	if (EndsTextLine (bfc)) {	/* if just after newline, stop */
	    p = 0;
	    break;
	}
	if (IsGraphic (bfc)) {	/* if char takes up one display column */
	    TFdotCol--;		/* after a graphic, go back the easy way */
	    dot--;
	} else {
	    /* not printing, go back the hard way */
	    DotLeft (GetKcharForArg ((bufpos) 1, dot, -1));
	}
	if (IsBlank (bfc) && !PastRightMargin())
	    break;
    }
    /* Remove whitespace, insert newline, goto left margin and insert prefix
     * string, if any
     */
    if (p >= FirstCharacter) {
	(void) WDeleteWhiteSpace ();
	PrefixArg = 1;
	InsertAt (dot, EOLchar);
	DotRight ((bufpos) 1);
	SlideToCol ((int) mode_cache.md_LeftMargin);
	if (mode_cache.md_PrefixString[0])
	    InsStr (mode_cache.md_PrefixString);
    }
    (void) WEndOfLine ();
    return (0);
}


visible WiredFunction
WSelfInsert (c)
register int    c;
{
    register bufpos rep = PrefixArg;
#if KANJI
    static int	om_kstate;
#endif

    PrefixArg = 1;
    if (c < 0)
	c = CMDlastKeyStruck;
    if (CheckAbbrev (c))
	return (0);

    do {			/* prefix argument loop */
	/* First, trigger the autofill hook if we are inserting a graphic
	 * character at the end of line or buffer, and we are past right
	 * margin.
	 */
	if (CharTriggersAutoFill (c)) {
	    register bufpos p = dot;

	    if (/*AtEOLorEOB(p) &&*/ !AtBOB (p) && PastRightMargin ()) {
		if (bf_cur->b_AutoFillHook) {
		    (void) ExecuteBound (bf_cur->b_AutoFillHook);
		    if (ResultIsInteger && ResultInteger == 0)
			return (0);
		} else
		    (void) DflAutoFillHook ();
	    }
	}
	/* overwrite existing character if overwrite mode is on and we are not
	 * at newline or end of buffer.  Otherwise, just insert it.
	 */
#if KANJI
	if (mode_cache.md_Overwrite && !AtEOLorEOB (dot)) {
	    CHECKREADONLY ( return(0) );
	    RECORDOVERWRITE (dot, 1);
	    if (!om_kstate) {
		DelFrwd(dot, (bufpos) GetKcharForArg (PrefixArg, dot, 1));
		om_kstate = IsKanji(c);
	    } else
		om_kstate = FALSE;
	}
	InsertAt (dot, c);
#else
	if (mode_cache.md_Overwrite && !AtEOLorEOB (dot)) {
	    CHECKREADONLY ( return(0) );
	    RECORDOVERWRITE (dot, 1);
	    CharAt (dot) = c;
	    UPDATE_MODIFIED_BUFFER ();
	} else
	    InsertAt (dot, c);
#endif
	DotRight ((bufpos) 1);
    } while (--rep > 0);
    return (0);
}


/* InsertLiteralCharacter inserts the given character into the current buffer
 * at dot.  It is invoked by the command dispatcher upon the next character
 * typed after QuoteNextCharacter has been called.
 */
visible
InsertLiteralCharacter (c)
int c;
{
#if	ABBREVS
    register int    abbrev = mode_cache.md_AbbrevOn;

    mode_cache.md_AbbrevOn = FALSE;
    (void) WSelfInsert (c);
    mode_cache.md_AbbrevOn = abbrev;
#else
    (void) WSelfInsert (c);
#endif
}


/* InsertCharacter Now works for (chars > DEL) - [friedl at kentvax]
 */
hidden WiredFunction
WInsertCharacter ()
{
    int          c = getnum (": insert-character ");	/* was "char" [SJF] */

    if (!Emacs_Err)
	(void) WSelfInsert (c);
    return (0);
}

/***********************************************************************\
* 								        *
* 			  Character operations			        *
* 								        *
\***********************************************************************/

hidden WiredFunction
WBackwardCharacter ()
{
    DotLeft (GetKcharForArg (PrefixArg, dot, -1));
    if (dot < FirstCharacter) {
	SetDot (FirstCharacter);
	error2 (Err_bufferbounds, "beginning");
    }
    return (0);
}

hidden WiredFunction
WForwardCharacter ()
{
    DotRight (GetKcharForArg (PrefixArg, dot, 1));
    if (dot > NumCharacters + 1) {
	SetDot (NumCharacters + 1);
	error2 (Err_bufferbounds, "end");
    }
    return (0);
}

hidden WiredFunction
WGotoCharacter ()
{
    register bufpos n = getnum (": goto-character ");

    if (!Emacs_Err) {
	if (n < 1)
	    n = 1;
	if (n > NumCharacters)
	    n = NumCharacters + 1;
#if KANJI
	if (dotstate(n) == -1) {
	    n--;
	    errorstr("Illeagal dot position. Decrement automatically.");
	}
#endif
	SetDot (n);
    }
    return (0);
}

hidden WiredFunction
WDeletePreviousCharacter ()
{
    register bufpos killnum = GetKcharForArg (PrefixArg, dot, -1);

    /* If we are already at the start of the buffer (or at the start of the
     * narrowed region), don't back up.
     */
    if (dot > FirstCharacter) {
	DelBack (dot, killnum);
	DotLeft (killnum);
    }
    return (0);
}

hidden WiredFunction
WDeleteNextCharacter ()
{
    DelFrwd (dot, GetKcharForArg(PrefixArg, dot, 1));
    return (0);
}

hidden WiredFunction
WTransposeCharacters ()
{
#if KANJI
    register int num = GetKcharForArg (2, dot, -1);
    register bufpos p1;

    if ((p1 = dot - (bufpos) num) >= FirstCharacter) {
	register bufpos	bd = p1;
	register char	s[2];

	if (Is2ByteChar(CharAt(bd)))
	    bd++;
	bd++;
	if (Is2ByteChar(s[0] = CharAt (bd))) {
	    bd++;
	    s[1] = CharAt (bd);
	    DelBack (dot, (bufpos) 2);
	    DotLeft (num);
	    InsCStr (s, 2);
	    DotRight (num-2);
	} else {
	    DelBack (dot, (bufpos) 1);
	    InsertAt (p1, s[0]);
	}
    }
#else /* KANJI */
    if (dot >= 3) {
#if SYS_V && SYS_XNX86 			/* code around compiler bug */
	register bufpos bd = dot - 1;
	register char   c = CharAt (bd);
#else
	register char   c = CharAt (dot - 1);
#endif

	DelBack (dot, (bufpos) 1);
	InsertAt ((bufpos) (dot - 2), c);
    }
#endif /* KANJI */
    return (0);
}

/***********************************************************************\
* 								        *
* 		    Dealing with spans of characters		        *
* 								        *
\***********************************************************************/

/* DeleteBlanks deletes blanks around dot.  If the arg is negative, deletes
 * blanks before dot only; if positive, deletes blanks after dot only; if
 * zero, deletes blanks before and after dot.
 */
visible
DeleteBlanks (dir)
int dir;		/* -1 before dot, 0 before and after dot, 1 after dot */
{
    register char   c;
    register bufpos p1, p2;

    p1 = dot;
    if (dir >= 0) {
	p2 = NumCharacters;
	while (p1 <= p2 && (c = CharAt (p1), IsBlank (c)))
	    p1++;
    }
    p2 = dot;
    if (dir <= 0) {
	while (--p2 >= FirstCharacter && ((c = CharAt (p2), IsBlank (c))))
	    continue;
	p2++;
    }
    SetDot (p2);
    if ((p1 -= p2) > 0)
	DelFrwd (dot, p1);
}

visible WiredFunction
WDeleteWhiteSpace ()
{
    int dir = 0;

    if (HasArg (1))
	dir = NumericArg (1);
    DeleteBlanks (dir);
    return (0);
}


hidden int
SpanBreakHelper (inex, direction)
char	*inex;
char	*direction;
{
    register bufpos	ndot;
    register char	*s;
    char		buf[50];

    Sprintf (buf, ": %s-string-%s ", inex, direction);
    s = getstr (FALSE, buf);
    if (STRNULL (s) || Emacs_Err)
	return (0);

    ndot = ScanChars (dot, s, *direction == 'f' ? TRUE : FALSE,
			*inex == 's' ? TRUE : FALSE);
    if (dot != ndot)
	SetDot (ndot);
    return (0);
}

hidden WiredFunction
WSpanStringForward ()
{
    return (SpanBreakHelper ("span", "forward"));
}

hidden WiredFunction
WSpanStringReverse ()
{
    return (SpanBreakHelper ("span", "reverse"));
}

hidden WiredFunction
WBreakStringForward ()
{
    return (SpanBreakHelper ("break", "forward"));
}

hidden WiredFunction
WBreakStringReverse ()
{
    return (SpanBreakHelper ("break", "reverse"));
}


/***********************************************************************\
* 								        *
* 			      Word operations			        *
* 								        *
\***********************************************************************/

/* This section is the only one in this file that attaches any syntactic
 * meaning to the characters in the buffer.  It might really belong in
 * another file, since the rest of the functions in this file deal with
 * "meaningless" quantities of text.
 */


/* SkipOver skips over various classes of characters.  Returns number of
 * chars skipped.
 *
 * punct = FALSE ==> skip nonpunctuation.
 * punct = TRUE  ==> skip punctuation.
 * incr = -1	 ==> skip backward.
 * incr =  1	 ==> skip forward.
 */
/* IsWord returns TRUE if the given character is considered to be a word
 * constituent in the current buffer's syntax table.
 */
#define IsWord(c)   (mode_cache.md_syntax->s_table[(c)].s_kind == WordChar)

hidden bufpos
SkipOver (punct, incr, sdot)
register boolean punct;
register int    incr;
bufpos          sdot;
{
    register bufpos n = 0;
#if KANJI
    register int    wtype = 0;

    if (!punct)
	wtype = (IsKanji(CharAt(sdot)))? 2 : (IsKana(CharAt(sdot)))? 1 : 0;
#endif

    if (incr < 0)
#if KANJI
	n = jdotarg (sdot, incr), sdot += jdotarg (sdot, incr);
#else
	sdot--;
#endif
#if KANJI
    while (InBufBounds (sdot) && !IsWord (CharMask (CharAt (sdot))) == punct) {
	if (wtype != ((IsKanji (CharAt (sdot))) 
			    ? 2
			    : (IsKana (CharAt (sdot))) ? 1 : 0)) {
	    if (incr < 0)
		n += jdotarg (sdot, 1);
	    break;
	}
	n += jdotarg (sdot, incr);
	sdot += jdotarg (sdot, incr);
    }
    if (incr < 0 && (!InBufBounds (sdot) ||
	(!punct && !IsWord (CharMask (CharAt (sdot))))))
	n++;
#else
    while (InBufBounds (sdot) && !IsWord (CharAt (sdot)) == punct) {
	sdot += incr;
	n += incr;
    }
#endif
    return (n);
}

hidden
WordOperation (direction, delete)
int             direction, delete;
{
    register bufpos n, i;

    do {
	n = SkipOver (TRUE, direction, dot);	/* skip non-punctuation */
	i = SkipOver (FALSE, direction, (bufpos) (dot + n));
						/* skip punctuation */
	if (n += i, n == 0)
	    return;		/* if nothing to delete */
	if (direction < 0 && delete)
	    DelBack (dot, -n), DotLeft (-n);
	else if (delete)
	    DelFrwd (dot, n);
	else
	    DotRight (n);
    } while (--PrefixArg > 0 && !Emacs_Err);
}

visible WiredFunction
WForwardWord ()
{
    WordOperation (1, FALSE);
    return (0);
}

visible WiredFunction
WBackwardWord ()
{
    WordOperation (-1, FALSE);
    return (0);
}

hidden WiredFunction
WDeleteNextWord ()
{
    WordOperation (1, TRUE);
    return (0);
}

hidden WiredFunction
WDeletePreviousWord ()
{
    WordOperation (-1, TRUE);
    return (0);
}


/*******************************************************************\
* 								    *
* 			     Line operations			    *
* 								    *
\*******************************************************************/

/****************  moving within the current line  ******************/

visible WiredFunction
WBeginningOfLine ()
{
    SetDot (ScanLine (dot, -1));
    return (0);
}

/* DJH -- Don't back up at end of buffer */
visible WiredFunction
WEndOfLine ()
{
    register bufpos ndot = ScanLine (dot, 1);

    if (dot != ndot) {
    	register char c;

	SetDot (ndot);
	c = CharAt (ndot - 1);
	if (EndsTextLine (c))
	    (void) WBackwardCharacter ();
    }
    return (0);
}


/*********************  movement over lines  ****************************/

#define BIGCOL	    9999		/* longer than any reasonable text line */

hidden int
LineMove (up)
boolean up;
{
    register bufpos	ndot, n = PrefixArg;
    register boolean	merge = FALSE;
    static		lastcol;

    if (interactive) {
	CMDthisCommand = -17399;
	if (CMDthisCommand == CMDpreviousCommand)
	    merge = TRUE;
    }
    if (n == 0)
	return (0);
    if (n < 0) {
	n = -n;
	up = !up;
    }
    if (up)
	n = -n - 1;

    /* Set the goal column from the current column
     */
    if (!merge) {
	register bufpos	lim = NumCharacters + 1;
	register char	c = CharAt (dot);

	lastcol = (TrackEol && dot < lim && EndsTextLine (c)) ? BIGCOL : CurCol;
    }
    NextUnGuardedLine (ndot, dot, n);
    SetDotCol (ndot, 1);

    /* We are at beginning of line so MoveToCol will always get to lastcol
     */
    if (LineMoveExtendsColumn && lastcol != BIGCOL)
	ExtendToCol (lastcol);
    else
	MoveToCol (lastcol);
    return (0);
}

visible WiredFunction
WNextLine ()
{
    (void) LineMove (FALSE);
    return (0);
}

visible WiredFunction
WPreviousLine ()
{
    (void) LineMove (TRUE);
    return (0);
}

hidden WiredFunction
WGotoLine ()
{
    register bufpos want_line = PrefixArg;

    if (ArgState != HaveArg)
	want_line = getnum (": goto-line ");
    if (want_line <= 0)
	want_line = 1;
    if (!Emacs_Err)
	SetDot (ScanLine ((bufpos) 1, (int) (want_line - 1)));
    return (0);
}

hidden WiredFunction
WLineNumber ()
{
    int             line = CalcLineNumber (dot);

    if (interactive) {
	Sprintf (Msg_buf, Msg_linenumber, line);
	message (FALSE, Msg_buf);
    } else {
	SetResultInteger (line);
    }
    return (0);
}


/*****************  deleting lines and parts of lines ******************/

hidden WiredFunction
WKillToEndOfLine ()
{
    register bufpos	nd;
    register bufpos	count = PrefixArg;
    register boolean	merge = FALSE;
    register BUFFER    *bf;

    if (interactive) {
	CMDthisCommand = -17398;
	if (CMDthisCommand == CMDpreviousCommand)
	    merge = TRUE;
    }
    do {
	PrefixArg = 1;
	nd = dot;
	if (count == 0) {
	    (void) WBeginningOfLine ();
	    nd = dot - nd;
	    if (nd >= 0)
		nd = 1;
	} else {
	    (void) WEndOfLine ();
	    nd = dot - nd;
	    if (nd <= 0)
		nd = -1;
	}
	bf = DelToBuf (-nd, merge, 1, "Kill buffer");
	merge = TRUE;
    } while (--count > 0);
    if (bf)
	    bf->b_mode.md_NeedsCheckpointing = FALSE;
    return (0);
}

/* do a backspace for each character in the buffer.  It's useful
 * to bind to ^U in the minibuffer.  No guarantees are made in
 * regards to the optimality of this routine. [friedl at kentvax]
 */
hidden WiredFunction
WKillInput ()
{
    register int killnum;

    while (dot > FirstCharacter) {
	killnum = GetKcharForArg (1, dot, -1);
	DelBack (dot, (bufpos) killnum);
	DotLeft (killnum);
    }
    return (0);
}


/********************  creating new lines  ********************/

hidden WiredFunction
WNewline ()
{
    if (mode_cache.md_Overwrite) {
	(void) WNextLine ();
	(void) WBeginningOfLine ();
    } else {
	(void) WSelfInsert (EOLchar);
    }
    return (0);
}

hidden WiredFunction
WNewlineAndIndent ()
{
    register int    DC = CurIndent (dot);

    (void) WSelfInsert (EOLchar);
    SlideToCol (DC);
    return (0);
}

hidden WiredFunction
WNewlineAndBackup ()
{
    register bufpos larg = GetKcharForArg (PrefixArg, dot, -1);

    (void) WSelfInsert (EOLchar);	/* SelfInsert zeros PrefixArg... */
    DotLeft (larg);
    return (0);
}

/********  movement over and deleting contents of entire buffer  ********/

visible WiredFunction
WBeginningOfFile ()
{
    SetDot (FirstCharacter);
    return (0);
}

visible WiredFunction
WEndOfFile ()
{
    SetDot (NumCharacters + 1);
    return (0);
}


/***********************************************************************\
* 								        *
* 			  module initialization			        *
* 								        *
\***********************************************************************/

visible
SymsOfEditCmd ()
{
    /* self inserting characters (see also "digit") */
    DefOperator ("self-insert",		WSelfInsert);
    DefOperator ("insert-character",	WInsertCharacter);

    /* character operations */
    DefOperator ("backward-character",	WBackwardCharacter);
    DefOperator ("forward-character",	WForwardCharacter);
    DefOperator ("goto-character",	WGotoCharacter);
    DefOperator ("delete-previous-character", WDeletePreviousCharacter);
    DefOperator ("delete-next-character", WDeleteNextCharacter);
    DefOperator ("transpose-characters", WTransposeCharacters);

    /* character spans */
    DefOperator ("break-string-forward", WBreakStringForward);
    DefOperator ("span-string-forward", WSpanStringForward);
    DefOperator ("break-string-reverse", WBreakStringReverse);
    DefOperator ("span-string-reverse", WSpanStringReverse);
    DefOperator ("delete-white-space",	WDeleteWhiteSpace);

    /* word operations */
    DefOperator ("forward-word",	WForwardWord);
    DefOperator ("backward-word",	WBackwardWord);
    DefOperator ("delete-previous-word", WDeletePreviousWord);
    DefOperator ("delete-next-word",	WDeleteNextWord);

    /* line operations */
    DefOperator ("beginning-of-line",	WBeginningOfLine);
    DefOperator ("end-of-line",		WEndOfLine);
    DefOperator ("goto-line",		WGotoLine);	/* SJF */
    DefOperator ("current-line-number", WLineNumber);

    DefOperator ("next-line",		WNextLine);
    DefOperator ("previous-line",	WPreviousLine);

    DefOperator ("kill-to-end-of-line", WKillToEndOfLine);
    DefOperator ("_kill-input",		WKillInput);    /* friedl */

    DefOperator ("newline",		WNewline);
    DefOperator ("newline-and-backup",	WNewlineAndBackup);
    DefOperator ("newline-and-indent",	WNewlineAndIndent);

    /* entire buffer contents */
    DefOperator ("beginning-of-file",	WBeginningOfFile);
    DefOperator ("end-of-file",		WEndOfFile);
}
