/* syntax.c	Emacs routines to deal with syntax tables
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * HISTORY
 * {14}	 6-Mar-85  David Medinets (dm) at unipress
 * 	Added a new function called delete-syntax-table.
 * 
 * {13}	 6-Mar-85  David Medinets (dm) at unipress
 * 	Added a new function called list-syntax-tables.
 * 
 * {12}	 8-Feb-85  Mike Gallaher (mg) at unipress
 *	Made  the  format  of  the  dumped  syntax   table  look  pretty.
 *
 * {11} 14-Oct-84  David Medinets (dm) at unipress
 *	Put back the original ParenScan.
 *
 * {10}	 9-Oct-84  David Medinets (dm) at unipress
 *	Added a function called dot-in-comment  that will  return TRUE if
 *	the  dot is  inside a  comment as  defined by  the current syntax
 *	table.
 *
 * {9}	 4-Oct-84  David Medinets (dm) at unipress
 *	Added  a continutation  comment field  in the  SyntaxTable.  Also
 *	added the function cont-comment-string.   I haved  updated all of
 *	maclib to reflect the changes to modify-syntax-entry.
 *
 * {8}	 3-Oct-84  David Medinets (dm) at unipress
 *	Reformated ParenScan  function and  added comments.   Changed the
 *	code from DCL to make it more compact.
 *
 * {7}	 3-Oct-84  David Medinets (dm) at unipress
 *	Added functions to return a current begin and  end comment string
 *	based a named syntax table.
 *
 * {6}  Fri Sep 21 16:30:47 1984  John McLaughlin  (mcl at unipress)
 *	Add fixes from DCL to ParenScan (Digital Computer Limited)
 *
 * {5}  Fri Sep 21 14:45:14 1984  John McLaughlin  (mcl at unipress)
 *	made dump-syntax-table and get-syntax-entry do word completion
 *	on the syntax table name.  From Chris Turock.
 *
 * {4}  Thu Sep 20 23:10:53 1984  John McLaughlin  (mcl at unipress)
 *	fixed modify-syntax-entry when setting the actual entry to
 *	the new syntax the statement used mode_cache.md_syntax, I changed
 *	to bf_cur->b_mode.md_syntax.
 *
 * {3}  Thu Sep 20 23:10:10 1984  John McLaughlin  (mcl at unipress)
 *	added mlisp instruction get-syntax-entry
 *
 * {2}  Fri Sep 14 12:10:35 1984  John McLaughlin  (mcl at unipress)
 *	added the mlisp instruction get-syntax-table for the current
 *      table.
 *	CN #1009
 *
 * {1} 7-Sep-84  David Medinets (dm) at unipress
 *	The  function UseSyntaxTable()  always returns  zero.   So I have
 *	simplified the code to eliminate one  return  statement.  Instead
 *	of 'if (p == 0)' it is now 'if (p != 0)'.
 *
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "DspTextFrame.h"	/* DotLeft, EndsTextLine */
#include "keyboard.h"		/* for CMDcurGlobalMap */
#include "buffer.h"

#include "exob.h"

#include "syntax.h"
#include "search.h"	    /* to extern search */


SYNTAXTABLE     GlobalSyntaxTable;	/* This structure is filled in by the
					 * InitSyntax function.  Thereafter
					 * every new buffer starts out with
					 * this structure as its default
					 * syntax table.  Also, whenever a new
					 * syntax table is defined
					 * (use-syntax-table "foo") the new
					 * table will take a copy of
					 * everything in GlobalSyntaxTable.
					 */

hidden char	    **SyntaxTableNames;
hidden SYNTAXTABLE  *SyntaxTables[MaxSyntaxTables];

SysIntVar	    NumberOfSyntaxTables;


/***********************************************************************\
*                                                                       *
* 			   Syntax table names                           *
*                                                                       *
\***********************************************************************/

/* SyntaxTable NameSpace object
 *
 * name,item	<add-to-table>		-
 * name		<remove-from-table>	-
 * name		-> item			locate
 * index	-> item			BufNames[i]
 * name		-> index		getword
 * item		-> index		SyntaxTableIndex
 * typein	-> item			getsyntaxtable
 * typein	-> name			-
 * tables	-> list			DoListSyntaxTables
 *
 * Sorted		false
 * index		
 * LinkItemToName	true
 * LinkNameToItem	false
 */

/* locate returns the SYNTAXTABLE with the given name.
 * If it doesn't exist, creates it.
 */
hidden SYNTAXTABLE *
locate (name)
char           *name;
{
    register SYNTAXTABLE *p;
    register int    i = 0;

    if (STRNULL (name))
	return (NULLSYNTAXTABLE);

    while (i < NumberOfSyntaxTables)
	if (strcmp (SyntaxTableNames[i], name) == SAME)
	    return (SyntaxTables[i]);
	else
	    i++;

    if (NumberOfSyntaxTables >= MaxSyntaxTables) {
	error2 (Err_max, "syntax tables");
	return (NULLSYNTAXTABLE);
    }
    DoMalloc (p, (SYNTAXTABLE *), sizeof (SYNTAXTABLE),
	      return (NULLSYNTAXTABLE), "locate");

    /* Store a pointer to the space in the table list.
     */
    SyntaxTables[NumberOfSyntaxTables] = p;

    /* Copy the contents of GlobalSyntaxTable, sort of like a template.
     */
    *p = GlobalSyntaxTable;

    /* Move name of new table from static space to malloc'ed memory.
     */
    SyntaxTableNames[NumberOfSyntaxTables] = p->s_name = savestr (name);
    NumberOfSyntaxTables++;
    return (p);
}				/* locate */

hidden SYNTAXTABLE *
getsyntaxtable (prompt)
char *prompt;
{
    int i;
    
    /* no default, don't allow spaces, don't allow new */
    i = getword (&SyntaxTableNames, YesP, prompt, 
		 mode_cache.md_syntax->s_name, NULLCHARP, FALSE);

    return ( (i < 0) ? NULL : SyntaxTables[i]);
}

/* SyntaxTableIndex returns the integer index of the given SYNTAXTABLE
 * structure.  Returns -1 if the SYNTAXTABLE is not valid (not in the table).
 */
hidden int
SyntaxTableIndex (st)
SYNTAXTABLE *st;
{
    int i;

    for (i = 0; i < NumberOfSyntaxTables; i++) {
	if (SyntaxTables[i] == st)
	    return (i);
    }
    return (-1);
}


hidden int
DoListSyntaxTables ()
{
    char            lbuf[MAXDSPLINELEN + 1];
    int             i;

    for (i = 0; i < NumberOfSyntaxTables; i++) {
	Sprintf (lbuf, "%-25.25s\n", SyntaxTableNames[i]);
	InsStr (lbuf);
    }
    return (0);
}

hidden WiredFunction
WListSyntaxTables ()
{
    return ( UseTypeoutWindow ("*help*", DoListSyntaxTables) );
}


/* Returns to MLisp the name of the current syntax table. */
hidden WiredFunction
WCurrentSyntaxTable ()
{
    SetResultString (mode_cache.md_syntax->s_name, NOFREE);
    return (0);
}




/* use-syntax-table installs the given syntax table as the current buffer's
 * local syntax table.
 * turn on
 * syntax mode if it or the global syntax table is non-empty.  If the table
 * does not exist it will be created.
 */
hidden WiredFunction
WUseSyntaxTable ()
{
    register char  *p = getstr (TRUE, ": use-syntax-table ");
    SYNTAXTABLE *olds = mode_cache.md_syntax;

    if (!STRNULL (p)) {
	register SYNTAXTABLE *s = locate (p);

	if (s)
	    mode_cache.md_syntax = s;
    }
    if (HasArg (2)) {
	int rv;
	
	FreeResult ();		/* 24-Sep-88 mg */
	rv = WProgN ();
	mode_cache.md_syntax = olds;
	return (rv);
    }
    return (0);
}

/* WDeleteSyntaxTable
 *
 * NOTE: Any buffer using the syntax table that is being deleted will be
 * made to use the global-syntax-table.
 */
hidden WiredFunction
WDeleteSyntaxTable ()
{
    register BUFFER	  *b;
    register SYNTAXTABLE **q, *st;
    register char	 **p;
    register int	   i;

    if (NumberOfSyntaxTables <= 1) {
	error (Err_syn3);
	return (0);
    }
	
    st = getsyntaxtable (": delete-syntax-table ");
    if (!st) {
	error (Err_notvalidsyn);
	return (0);
    }
    if (st == &GlobalSyntaxTable) {
	error (Err_syn4);
	return (0);
    }
    i = SyntaxTableIndex (st);

    if (mode_cache.md_syntax == st)
	mode_cache.md_syntax = &GlobalSyntaxTable;
    for (b = buffers; b; b = b->b_next)
	if (b->b_mode.md_syntax == st)
	    b->b_mode.md_syntax = &GlobalSyntaxTable;

    p = &SyntaxTableNames[i];
    q = &SyntaxTables[i];
    for (; i < NumberOfSyntaxTables; i++) {
	p[0] = p[1];
	q[0] = q[1];
	p++;
	q++;
    }
    NumberOfSyntaxTables--;

    FreeResult ();
    SetResultInteger (NumberOfSyntaxTables);
    return (0);
}

hidden SYNTAXTABLE *dumpSyntaxTable;

#define DST_LINEFMT 	   "%-15s%c%8c%14s%11s%9c\n"
#define DST_TITLE "\n\
Characters   Kind  MatchParen BeginComment EndComment CommentAux\n"
#define DST_SEP \
"----------------------------------------------------------------\n"

/* DumpSyntaxTable dumps syntax table to buffer in human-readable format
 */
hidden int
DoDumpSyntaxTable ()
{
    register SYNTAXTABLE *p;
    register SYNTAXENTRY *ip, *jp;
    register int    i, j, jj;			    /* jj for Xenix bug */
    char            line[MAXDSPLINELEN + 1], c;
    char            cbuf[MAXDSPLINELEN + 1];

    p = dumpSyntaxTable;
    if (!p)
	return (0);

    InsStr ("Syntax table: ");
    InsStr (p->s_name);
    InsStr (DST_TITLE);
    InsStr (DST_SEP);

    for (i = 0; i <= LAST_CHAR; i = j + 1) {
	ip = &p->s_table[i];
	/* While the next char equals outer (in kind, type,etc..) cont to
	   loop. */
	for (j = i; j < LAST_CHAR; j++) {
	    jj = j + 1;			    /* Xenix bug */
	    jp = &p->s_table[jj];
	    if (ip->s_kind	  != jp->s_kind)	break;
	    if (ip->MatchingParen != jp->MatchingParen)	break;
	    if (ip->BeginComment  != jp->BeginComment)	break;
	    if (ip->EndComment    != jp->EndComment)	break;
	    if (ip->CommentAux    != jp->CommentAux)	break;
	}
	switch (ip->s_kind) {
	    case DullChar:	c = ' ';    break;
	    case WordChar:	c = 'w';    break;
	    case BeginParen:	c = '(';    break;
	    case EndParen:	c = ')';    break;
	    case PairedQuote:	c = '"';    break;
	    case PrefixQuote:	c = '\\';   break;
	}
	/* {12} */
	Sprintf (cbuf, i < SPACE || i >= DEL ? "'\\%03o" : "'%c", i);
	if (i != j)
	    Sprintf (cbuf + strlen (cbuf), j < SPACE || j >= 0x7f
			    ? "'-'\\%03o'" : "'-'%c'", j);
	else
	    Sprintf (cbuf + strlen (cbuf), "'");

	/* by now cbuf holds the characters to be described. */
	Sprintf (line,
			DST_LINEFMT,
			cbuf,
			c,
			ip->MatchingParen ? ip->MatchingParen : ' ',
			ip->BeginComment ? "Yes" : "No ",
			ip->EndComment ? "Yes" : "No ",
			ip->CommentAux ? ip->CommentAux : ' ');
	InsStr (line);
    }
    return (0);
}				/* DoDumpSyntaxTable */

hidden WiredFunction
WDumpSyntaxTable ()
{
    dumpSyntaxTable = getsyntaxtable (": dump-syntax-table ");
    return ( UseTypeoutWindow ("*syntax-table*", DoDumpSyntaxTable) );
}


#define SYNENTLEN   5

/* ModifySyntaxEntry changes the syntax table entry for the given set of
 * characters.
 */
hidden WiredFunction
WModifySyntaxEntry ()
{
    register char  *p;

    /* Checks the current syntax table for the buffer. */
    if (mode_cache.md_syntax == &GlobalSyntaxTable)
	error (Err_syn1);
    else if (p = getstr (FALSE, ": modify-syntax-entry ")) {
	SYNTAXENTRY     s;

	switch (*p++) {
	case ' ':
	case '-':   s.s_kind = DullChar;    break;
	case 'w':   s.s_kind = WordChar;    break;
	case '(':   s.s_kind = BeginParen;  break;
	case ')':   s.s_kind = EndParen;    break;
	case '"':   s.s_kind = PairedQuote; break;
	case '\\':  s.s_kind = PrefixQuote; break;
	default:    goto syntax_error;
	}
	if (strlen (p) < SYNENTLEN)
	    goto syntax_error;	/* {9} */

	s.MatchingParen = *p++;
	s.BeginComment = *p++ == '{';
	s.EndComment = *p++ == '}';
	s.CommentAux = *p++;
	while (*p) {
	    register int    c = CharMask (*p++), lim;	/* [SWT/SJF] */

	    if (*p != '-')
		lim = c;
	    else if (*++p)
		lim = CharMask (*p++);
	    else
		goto syntax_error;

	    while (c <= lim)
		mode_cache.md_syntax->s_table[c++] = s;	/* {4} */
	}
    }
    return (0);
syntax_error:
    error (Err_synerr);
    return (0);
}				/* ModifySyntaxEntry */



/* GetSyntaxEntry
 *
 */
hidden WiredFunction
WGetSyntaxEntry ()
{				/* {3} */
    register SYNTAXTABLE *p;
    register SYNTAXENTRY *ip;
    char           *c, rc;
    char            msg_buf[MAXDSPLINELEN + 1];

    p = getsyntaxtable (": get-syntax-entry (from table) ");
    if (!p) {
	error (Err_syn2);
	return (0);
    }
    

    Sprintf (msg_buf,
		  ": get-syntax-entry from table: %.30s of character: ",
		    p->s_name);

    if ((c = getkey (CMDcurGlobalMap, msg_buf)) == NULL)
	return (0);
    ip = &p->s_table[*c];
    switch (ip->s_kind) {
	case DullChar:	rc = ' ';   break;
	case WordChar:	rc = 'w';   break;
	case BeginParen:	rc = '(';   break;
	case EndParen:	rc = ')';   break;
	case PairedQuote:	rc = '"';   break;
	case PrefixQuote:	rc = '\\';  break;
    }
    {
	register char  *s;

	DoMalloc (s, (char *), 2, return (0), "GetSyntaxEntry");
	s[0] = rc;
	s[1] = '\0';
	FreeResult ();
	SetResultCString (s, 1, FREE);
    }
    return (0);
}				/* GetSyntaxEntry */


/* Select one of the THREE versions of ParenScan! */

#if KANJI
#define	    UMD_PARENSCAN   FALSE	/* from Maryland */
#define	    V20_PARENSCAN   FALSE	/* from V2.0n */
#define	    JAG_PARENSCAN   TRUE	/* from jag@sun */
#else
#define	    UMD_PARENSCAN   FALSE	/* from Maryland */
#define	    V20_PARENSCAN   TRUE	/* from V2.0n */
#define	    JAG_PARENSCAN   FALSE	/* from jag@sun */
#endif

/* ParenScan
 *
 * Primitive function for paren matching.  Leaves dot at enclosing left
 * paren, or at top of buffer if none.  Stops at a zero-level newline if
 * StopAtNewline is set.  Returns (to MLisp) 1 if it finds a match, 0 if not
 */
#if UMD_PARENSCAN
/* Following version is from UMaryland.  It gets confused by comments
   inside of parens, though,  e.g.  ( ; comment ) in lisp mode.
 */
/* Bug:  if the stop-comment auxil character is also a quote, paren, or
   prefix quote, reverse scans will sometimes be wrong. */
hidden
ParenScan (StopAtNewline, forward)
boolean         StopAtNewline, forward;
{
    /* The Sun C compiler has an obscure bug that this function invokes */
#if !MACH_SUN
    register SYNTAXTABLE *s;
#else
    SYNTAXTABLE    *s;
#endif /* sun */
    register SYNTAXKINDS k;
    register int    c, ParenLevel = 0;
    register bufpos pc;		/* also used to hold a char */

    register boolean on_on = TRUE;
    char            parenstack[200];
    bufpos          SavedDot = dot;
    boolean         InString = FALSE, InComment = FALSE;
    int             MatchingQuote, delta = 1;

    SetResultInteger (0);
    if (StopAtNewline) {	/* Skip over whitespace */
	pc = dot - 1;
	if (forward)
	    while (pc < NumCharacters) {
		if ((c = CharAt (pc)) != ' ' && c != '\t' && !EndsTextLine (c))
		    break;
		pc++;
	    }
	else
	    while (pc > FirstCharacter) {
		if ((c = CharAt (pc)) != ' ' && c != '\t' && !EndsTextLine (c))
		    break;
		pc--;
	    }
	SetDot (pc + 1);
    }
    /* Scan through buffer until done or error */
    s = mode_cache.md_syntax;
    while (on_on && !Emacs_Err) {
	if (forward) {
	    if (dot > NumCharacters) {
		error2 (Err_nomatchparen, "close");
		SetDot (SavedDot);
		return (0);
	    }
	    DotRight (delta);
	    delta = 1;
	} else if (dot <= FirstCharacter) {
	    error2 (Err_nomatchparen, "open");
	    SetDot (SavedDot);
	    return (0);
	}
#if KANJI
	if (dotstate(dot - 1) == -1)
	    goto advance;
#endif
	c = CharMask (CharAt (dot - 1));

	/* If in a comment, see if we are now out.  If not in a comment, see
	   if we are now in.  The comparisons to forward account for the fact
	   that reverse scans start comments on seeing the end-comment
	   character, and end comments on seeing the start-comment character. */
	/* The bug is in here:  we should look at (dot-2) for two-character
	   end-comment strings when doing reverse scans, not at (dot-1).  I
	   don't think it's worth the effort. */
	if (InComment != forward && s->s_table[c].BeginComment ||
	    InComment == forward && s->s_table[c].EndComment) {
	    if ((pc = s->s_table[c].CommentAux) == 0) {
		InComment = !InComment;
		goto advance;
	    }
	    if (dot <= NumCharacters && pc == CharMask (CharAt (dot))) {
		if (forward)
		    delta++;
		InComment = !InComment;
		goto advance;
	    }
	}
	/* If in a comment, just continue on */
	if (InComment)
	    goto advance;
	/* See what kind of character we have.  Carefully check for quoted
	   quotes (and even for quoted quoters but no further; this takes
	   care of things like "'\''" and "'\\'"). */
	k = s->s_table[c].s_kind;
#if KANJI
	if ((dot > 2 && s->s_table[CharMask(CharAt (dot - 2))].s_kind == PrefixQuote &&
	    dotstate(dot - 2) != -1) &&
	    (dot == 3 || s->s_table[CharMask(CharAt (dot - 3))].s_kind != PrefixQuote &&
	    dotstate(dot - 3) != -1))
#else
	if (dot > 2 && s->s_table[CharAt (dot - 2)].s_kind == PrefixQuote &&
	    (dot == 3 || s->s_table[CharAt (dot - 3)].s_kind != PrefixQuote))
#endif
	    k = WordChar;
	if (k == PairedQuote) {
	    if (!InString)	/* start quotes */
		InString++, MatchingQuote = c;
	    else
	     /* end quotes (if it's the same quote) */ if (c == MatchingQuote)
		InString = FALSE;
	}
	if (EndsTextLine (c) && ParenLevel == 0 && StopAtNewline)
	    return (0);
	if (!InString && (k == EndParen || k == BeginParen)) {
	    if (forward == (k == BeginParen))	/* Push a paren */
		parenstack[ParenLevel++] = s->s_table[c].MatchingParen;
	    else {		/* Pop a paren */
		if (ParenLevel == 0)
		    on_on = FALSE;	/* Should maybe be error? */
		else {
		    if (parenstack[--ParenLevel] != c)
			error (Err_parenmismatch);
		    if (ParenLevel == 0 && !StopAtNewline)
			on_on = FALSE;
		}
	    }
	}
advance:
	if (!forward) {
	    DotLeft (delta);
	    delta = 1;
	}
    }
    ResultInteger = 1;
    return (0);
}
#endif /* UMD_PARENSCAN */


#if V20_PARENSCAN
/* Old version of ParenScan.
 * Bugs: doesn't correctly handle comments (it'll never
 * really handle them correctly...)
 */
hidden int
ParenScan (StopAtNewline, forward)
boolean         StopAtNewline, forward;
{
    register int    ParenLevel = 0;
    register char   c, pc;
    register int    on_on = TRUE;
/*    register int    extrv;	/* extension language return value */

    /* The Sun C compiler has an obscure bug that this function invokes */
#if MACH_SUN
    SYNTAXTABLE    *s = mode_cache.md_syntax;
#else
    register SYNTAXTABLE *s = mode_cache.md_syntax;
#endif
    register SYNTAXKINDS k;
    char            parenstack[MAXPARENNEST], MatchingQuote = 0;
    int             InString = 0;
    bufpos          SavedDot = dot;

/* bufpos	start = (forward ?(dot + 1) : dot); */

    parenstack[0] = 0;
    SetResultInteger (0);
    if (StopAtNewline) {
	register bufpos p1, p2, dp;

	p1 = dot - 1;
	p2 = forward ? NumCharacters : FirstCharacter;
	dp = (forward ? 1 : -1);
	while ((forward ? p1 < p2 : p1 > p2)
	       && ((c = CharAt (p1)) == ' ' || c == '\t' || EndsTextLine (c)))
	    p1 += dp;
	SetDot (p1 + 1);
    }
    while (on_on && !Emacs_Err) {
	if (forward) {
	    if (dot > NumCharacters) {
		SetDot (SavedDot);
		error2 (Err_nomatchparen, "close");
		return (0);
	    }
	    DotRight (1);
	}
	if (dot > 2)
	    pc = CharAt (dot - 2);
	else {
	    pc = 0;
	    if (dot <= FirstCharacter) {
		SetDot (SavedDot);
		error2 (Err_nomatchparen, "open");
		return (0);
	    }
	}
#if 1
	k = mode_cache.md_syntax->s_table[c = CharAt (dot - 1)].s_kind;
	if (mode_cache.md_syntax->s_table[pc].s_kind == PrefixQuote)
#else
	k = s->s_table[c = CharAt (dot - 1)].s_kind;
	if (s->s_table[pc].s_kind == PrefixQuote)
#endif
	    k = WordChar;
	if ((!InString || c == MatchingQuote) && k == PairedQuote) {
	    InString = !InString;
	    MatchingQuote = c;
	}
	if (InString && EndsTextLine (c))
	    return (0);
	if (StopAtNewline && EndsTextLine (c) && ParenLevel == 0)
	    return (0);
	if (!InString && (k == EndParen || k == BeginParen)) {
	    if ((forward == 0) == (k == EndParen)) {
		ParenLevel++;
		if (ParenLevel >= MAXPARENNEST) {
		    errorstr ("Too many levels of nested parentheses");
		    break;
		}
		parenstack[ParenLevel] = s->s_table[c].MatchingParen;
	    } else {
		if (ParenLevel > 0 && parenstack[ParenLevel] != c)
		    error (Err_parenmismatch);
		ParenLevel--;
	    }
#if 0
	    if (EndsTextLine (pc) && ParenLevel > 0 && dot != start) {
		errorstr ("Parenthesis context across function boundary");
		return (0);
	    }
#endif
	    if (ParenLevel < 0 || (ParenLevel == 0 && !StopAtNewline))
		on_on = FALSE;
	}
	if (!forward)
	    DotLeft (1);
    }
    SetResultInteger (TRUE);	/* redundantly sets type to integer - we
				   could just assign new value to
				   ResultInteger, but we're pretending we
				   don't know it is an lvalue */
    return (0);
}
#endif /* V20_PARENSCAN */

#if JAG_PARENSCAN
hidden
ParenScan (StopAtNewline, forward)
{
    register int    ParenLevel = 0;
    register        c;
    register int    on_on = TRUE;
    register struct SyntaxEntry *ent;
    register SYNTAXTABLE *sintab = mode_cache.md_syntax;
    register SYNTAXKINDS k;
    char            parenstack[MAXPARENNEST], MatchingQuote = 0;
    int             InString = 0, SavedDot = dot;
/*- int				start = (forward ? (dot + 1) : dot); */

    parenstack[0] = 0;
    SetResultInteger (0);
    if (StopAtNewline) {
	register int    p1, p2, dp;

	p1 = dot - 1;
	p2 = forward ? NumCharacters : FirstCharacter;
	for (dp = (forward ? 1 : -1);
	     (forward ? p1 < p2 : p1 > p2) &&
	     ((c = CharAt (p1)) == ' ' || c == '\t' || EndsTextLine (c));
	     p1 += dp
	    )
	    continue;
	SetDot (p1 + 1);
    }
    if (forward)
	while (on_on && !Emacs_Err) {
	    if (dot > NumCharacters) {
		SetDot (SavedDot);
		error2 (Err_nomatchparen, "close");
		return (0);
	    }
	    DotRight (1);

#if KANJI
	    if (dotstate ((bufpos) (dot - 1)) == -1)
		continue;
#endif
	    c = CharMask(CharAt (dot - 1));
	    ent = &sintab->s_table[c];

	    k = ent->s_kind;
	    switch (k) {
	    case PrefixQuote:
		if (InString && dot < NumCharacters)
		    DotRight (1);
		else
		    goto forward_default;
		break;
	    case BeginParen:
		if (!InString)
		    parenstack[++ParenLevel] =
			sintab->s_table[c <= LAST_CHAR ? c : 'a'].MatchingParen;
		else
		    goto forward_default;
		break;
	    case EndParen:
		if (!InString) {
		    if (ParenLevel > 0 && parenstack[ParenLevel] != c)
			error (Err_parenmismatch);
		    ParenLevel--;
		    if (ParenLevel < 0 || (ParenLevel == 0 && !StopAtNewline))
			on_on = FALSE;
		    break;
		} else
		    goto forward_default;
	    case PairedQuote:
		if (!InString || c == MatchingQuote) {
		    InString = !InString;
		    MatchingQuote = c;
		    break;
		} else
		    goto forward_default;
	    default:
	forward_default:
		if (EndsTextLine (c) &&
		    (InString || StopAtNewline && ParenLevel <= 0))
		    return (0);
		if (ent->BeginComment && (ent->CommentAux <= ' '
				   || ent->CommentAux == CharAt (dot))) {
		    if (ent->CommentAux > ' ')
			DotRight (1);
		    while (dot < NumCharacters) {
			DotRight (1);
#if KANJI
			if (dotstate((bufpos) (dot - 1)) == -1)
			    continue;
#endif
			c = CharMask(CharAt (dot - 1));
			ent = &sintab->s_table[c];

			if (ent->EndComment && (ent->CommentAux <= ' '
				     || ent->CommentAux == CharAt (dot)))
			    break;
		    }
		    if (ent->CommentAux > ' ')
			DotRight (1);
		}
	    }
	}
    else
	while (on_on && !Emacs_Err) {
	    if (dot <= FirstCharacter) {
		SetDot (SavedDot);
		error2 (Err_nomatchparen, "open");
		return (0);
	    }
#if KANJI
	    if (dotstate ((bufpos) (dot - 1)) == -1)
		goto advance;
#endif
	    c = CharMask(CharAt (dot - 1));
	    if (InString) {
		register        backdot = dot;

		while (backdot > 2) {
		    register        lc;
#if KANJI
		    if (dotstate ((bufpos) (backdot - 2)) == -1) {
			backdot--;
			continue;
		    }
#endif
		    lc = CharMask (CharAt (backdot - 2));
		    if (sintab->s_table[lc].s_kind != PrefixQuote)
			break;
		    backdot--;
		}
		if (((backdot - dot) & 1) != 0)
#if KANJI
		    if (dotstate((bufpos) (dot - 2)) == -1)
			goto advance;
#endif
		    c = CharMask (CharAt (dot - 2));
	    }
	    k = (ent = &sintab->s_table[c])->s_kind;
	    switch (k) {
	    case PrefixQuote:
		break;
	    case EndParen:
		if (!InString)
		    parenstack[++ParenLevel] =
			ent->MatchingParen;
		else
		    goto reverse_default;
		break;
	    case BeginParen:
		if (!InString) {
		    if (ParenLevel > 0 && parenstack[ParenLevel] != c)
			error (Err_parenmismatch);
		    ParenLevel--;
		    if (ParenLevel < 0 || (ParenLevel == 0 && !StopAtNewline))
			on_on = FALSE;
		    break;
		} else
		    goto reverse_default;
	    case PairedQuote:
		if (!InString || c == MatchingQuote) {
		    InString = !InString;
		    MatchingQuote = c;
		    break;
		} else
		    goto reverse_default;
	    default:
	reverse_default:
		if (EndsTextLine (c)
			&& (InString || StopAtNewline && ParenLevel <= 0))
		    return (0);
		if (ent->EndComment && (ent->CommentAux <= ' '
				     || ent->CommentAux == CharAt (dot)))
		    if (!EndsTextLine (c)) {
			if (ent->CommentAux > ' ')
			    DotLeft (1);
			while (dot > FirstCharacter) {
			    DotLeft (1);

			    c = CharAt (dot - 1);
#if KANJI
			    if (dotstate((bufpos) (dot - 1)) == -1)
				continue;
#endif
			    c = CharMask (CharAt (dot - 1));
			    ent = &sintab->s_table[c];

			    if (ent->BeginComment && (ent->CommentAux <= ' '
				     || ent->CommentAux == CharAt (dot)))
				break;
			}
			if (ent->CommentAux > ' ')
			    DotLeft (1);
		    } else {	/* End of line, and a comment may end here */
			register        ldot = dot - 2;
			register        lineend = dot;
			register        seenqt = 0;

			while (ldot > FirstCharacter) {
#if KANJI
			    if (dotstate (ldot) == -1) {
				ldot--;
				continue;
			    }
#endif
			    c = CharMask(CharAt (ldot));
			    ent = &sintab->s_table[c];

			    if (EndsTextLine (c))
				break;
			    if (ent->s_kind == PairedQuote)
				seenqt = !seenqt;
			    if (ent->BeginComment && (ent->CommentAux <= ' '
			      || (ent->CommentAux == CharAt (ldot + 1)
#if KANJI
			      && dotstate((bufpos) (ldot + 1)) != -1))
#endif
			    ) {
				lineend = ldot + 2;
				seenqt = 0;
			    }
			    ldot--;
			}
			if (lineend != dot)
			    if (!seenqt)
				dot = lineend;
			    else {	/* Hard case: comment leader may
					   be in a character constant */
				/* seenqt means that there are an odd
				   number of PairedQuotes to the left of
				   the leftmost BeginComment.  This case
				   is essentially impossible to parse
				   correctly, so we'll ignore the possible
				   comment */
			    }
		    }
	    }
#if KANJI
advance:
#endif
	    DotLeft (1);
	}
    SetResultInteger (1);
    return (0);
}

#endif /* JAG_PARENSCAN */



/* backward-balenced-paren-line
 *
 * Primitive function for  lisp  indenting.  Searches  backward 
 * till it finds the matching left paren, or a line that begins 
 * with  zero  paren-balance.  Returns   the   paren  level  at
 * termination to mlisp.
 */
hidden WiredFunction
WBackwardParenBL ()
{
    (void) ParenScan (TRUE, FALSE);
    return (0);
}


/* backward-paren
 *
 * Searches backward until it find the matching left paren
 */
hidden WiredFunction
WBackwardParen ()
{
    (void) ParenScan (FALSE, FALSE);
    return (0);
}

/* forward-balenced-paren-line
 */
hidden WiredFunction
WForwardParenBL ()
{
    (void) ParenScan (TRUE, TRUE);
    return (0);
}

/* forward-paren
 * Searches forward until it find the matching left paren
 */
hidden WiredFunction
WForwardParen ()
{
    (void) ParenScan (FALSE, TRUE);
    return (0);
}



/* CommentString
 *
 * Sets MLvalue to the begin comment string (*str == 'b') or the end
 * comment string (*str == 'e') in the given syntax table.
 * Returns  null string if invalid table name given or comment string not set.
 */
hidden
CommentString (str, p)
char           *str;
struct SyntaxTable  *p;
{
    static char     buf[3];
    register int    i;
    register char		 c;
    register struct SyntaxEntry *sep;

    buf[0] = '\0';		/* zero out the buffer each time */
    buf[1] = '\0';
    buf[2] = '\0';
    if (!p) {
	p = getsyntaxtable (":_table ");
	if (!p)
	    return;
    }
    sep = p->s_table;

    if (*str == 'b') {
	for (i = 0; i <= LAST_CHAR; i++, sep++) {
	    if (sep->BeginComment) {
		buf[0] = i;
		if ((c = sep->CommentAux) != ' ')
		    buf[1] = c;
		break;	/* for */
	    }
	}
    } else {
	for (i = 0; i <= LAST_CHAR; i++, sep++) {
	    if (sep->EndComment) {
		buf[0] = i;
		if ((c = sep->CommentAux) != ' ')
		    buf[1] = c;
		break;	/* for */
	    }
	}
    }
    SetResultString (buf, NOFREE);
    return;
}				/* CommentString */



hidden WiredFunction
WBeginCommentString ()
{
    CommentString ("begin", (SYNTAXTABLE *) NULL);
    return (0);
}


hidden WiredFunction
WEndCommentString ()
{
    CommentString ("end", (SYNTAXTABLE *) NULL);
    return (0);
}



/* WDotInComment
 *
 * Function to return TRUE or FALSE  depending  on  whether
 * or not you are inside  a  comment.  This checks  to  see
 * if you are also inside a quoted string.  If you are then
 * you are not in a comment. {10}
 */
hidden WiredFunction
WDotInComment ()
{
    register bufpos p, q, SavedDot = dot;

    SaveSearchGlobals ();
    CommentString ("begin", mode_cache.md_syntax);
    if (!ResultLength) {
	if (interactive)
	    error2 (Err_nullcomment, "beginning");
	ResultType = IsInteger;
	goto dcexit;
    }
    p = search (ResultString, -1, SavedDot, FALSE);

    CommentString ("end", mode_cache.md_syntax);
    if (!ResultLength) {
	if (interactive)
	    error2 (Err_nullcomment, "ending");
	ResultType = IsInteger;
	goto dcexit;
    }
    q = search (ResultString, -1, SavedDot, FALSE);

    /* p   = pos of begining comment string. 
     * q   = pos of end comment string.
     * CE  = the begining comment string.
     * CB  = the ending comment string.
     * DOT = the current position of dot. 
     *
     * FALSE 
     *	if p < q < SavedDot THEN    
     *	    CB CE DOT 
     *	if q==-1 and p==-1  THEN 
     *	    DOT CB CE 
     * TRUE 
     *	if q < p THEN
     *	    CE CB DOT 
     *	if q==-1 and p THEN
     *	    CB DOT CE
     */
    SetResultInteger (p > q);
dcexit:
    RestoreSearchGlobals ();
    SetDot (SavedDot);
    return (0);
}				/* DotInComment */




/***********************************************************************\
*                                                                       *
* 			Module initialization                           *
*                                                                       *
\***********************************************************************/

visible
InitSyntax ()
{
    register int    i;

    GlobalSyntaxTable.s_name = "global-syntax-table";
    for (i = 0; i <= LAST_CHAR; i++)
	GlobalSyntaxTable.s_table[i].s_kind 
	    = (isalnum (i) || i > 0x7f) ? WordChar : DullChar;

    DoMalloc (SyntaxTableNames, (char **),
		MaxSyntaxTables * sizeof (char **), return, "InitSyntax");
    SyntaxTableNames[0] = GlobalSyntaxTable.s_name;
    SyntaxTables[0] = &GlobalSyntaxTable;
    NumberOfSyntaxTables = 1;
}

visible
SymsOfSyntax ()
{
    DefOperator ("backward-balanced-paren-line",    WBackwardParenBL);
    DefOperator ("backward-paren",		    WBackwardParen); /* APW */
    DefOperator ("begin-comment-string",    WBeginCommentString);   /* {7} */
    DefOperator ("current-syntax-table",    WCurrentSyntaxTable);   /* {2} */
    DefOperator ("delete-syntax-table",	    WDeleteSyntaxTable);    /* {13} */
    DefOperator ("sense-dot-in-comment",    WDotInComment);	    /* {10} */
    DefOperator ("dump-syntax-table",	    WDumpSyntaxTable);
    DefOperator ("end-comment-string",	    WEndCommentString);	    /* {7} */
    DefOperator ("forward-balanced-paren-line", WForwardParenBL);
    DefOperator ("forward-paren",	    WForwardParen);
    DefOperator ("get-syntax-entry",	    WGetSyntaxEntry);
    DefOperator ("&list-syntax-tables",	    WListSyntaxTables);
    DefOperator ("modify-syntax-entry",	    WModifySyntaxEntry);
    DefOperator ("use-syntax-table",	    WUseSyntaxTable);
}
