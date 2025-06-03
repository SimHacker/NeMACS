/* columns.c	routines to deal with display column numbering
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * SlideToCol	inserts whitespace to move dot to given column
 *
 * MoveToCol	moves dot forward to given column or end of line
 * 
 * CurIndent	Calculates the indentation of the current line.
 */

#include "config.h"
#include "defs.h"

#include "buffer.h"
#include "exob.h"		/* for DefOperator, and for mlargs.h */

#include "Trm.h"		/* for FNcharWidths (used by IsGraphic) */
#include "DspTextFrame.h"	/* GetDspTabSize */



/* code around bug in Sun 3.0 optimizer */
#if MACH_SUN
#    define register
#endif

/* SlideToCol inserts tabs and spaces until we're out to at least column n.
 * If the variable tabs-use-only-spaces is TRUE, then don't use any tabs.
 */
visible
SlideToCol (n)
{
    register int    col;
    register int    ncol;

    TFtabSize = GetDspTabSize ();

    col = CurCol;
    if (col >= n)
	return;

    if (DeleteSpacesInsideTabs) {
	DeleteBlanks (-1);	    /* delete blanks before dot */
	col = CurCol;
    }
    if (!TabsUseOnlySpaces && TFtabSize > 0) {
	while ((ncol = ((col - 1) / TFtabSize + 1) * TFtabSize + 1) <= n) {
	    (void) WSelfInsert ('\t');
	    col = ncol;
	}
    }
    while (col < n) {
	(void) WSelfInsert (' ');
	col++;
    }
    SetDotCol (dot, col);	/* "dot=dot" redundancy is optimized away */
}

/* MoveToCol moves dot forward until it reaches the given display column or
 * the end of the buffer text line.  This should be made to use NextColumn...
 */
visible
MoveToCol (destcol)
int destcol;
{
    register int	col;
    register int	c;
    register bufpos	lim = NumCharacters + 1;
    register bufpos	ndot;
    register TextFrame *tf = curTextFrame;

    col = CurCol;
    ndot = dot;

    tf->tf_tabSize = GetDspTabSize ();	/* so NextColumn works */

    while (col < destcol && ndot < lim) {
	c = CharAt (ndot);
	if (EndsTextLine (c))
	    break;
	NextColumn (tf, c, col);    /* macro; sets col */
	ndot++;
    }
    SetDotCol (ndot, col);	/* set new value of dot and its new column */
}

/* ExtendToCol moves dot to the given column, adding spaces (and tabs, if not
 * tabs-use-only-spaces) inside a tab or at end of line if necessary.
 */
visible
ExtendToCol (destcol)
int destcol;
{
    MoveToCol (destcol);
    if (CurCol != destcol) {
	DeleteBlanks (-1);	    /* delete blanks before dot */
	SlideToCol (destcol);
    }
}


/* CurIndent calculates the display column of the first non-blank character in
 * the current display line.
 */
visible int
CurIndent (bp)
bufpos bp;
{
    register bufpos p = ScanLine (bp, -1);
    register int    col = 1;
    register int    tabsize;
    register bufpos lim = NumCharacters;

    tabsize = TFtabSize = GetDspTabSize ();

    while (p <= lim) {
	register char   c = CharAt (p);

	if (c == '\t' && tabsize > 0)
	    col = ((col - 1) / tabsize + 1) * tabsize + 1;
	else if (c == SPACE)
	    col += 1;
	else
	    break;
	p++;
    }
    return (col);
}



/***************************************************************************\
* 									    *
* 			      Wired Functions				    *
* 									    *
\***************************************************************************/



hidden WiredFunction
WSlideToColumn ()
{
    register int n = (int) getnum (": slide-to-column ");

    if (!Emacs_Err)
	SlideToCol (n);
    VoidResult ();	    /* so we may be used in insert-string */
    return (0);
}

hidden WiredFunction
WSlideToCommentColumn ()
{
    bf_cur->b_mode.md_LeftMargin = mode_cache.md_LeftMargin
		   = CurCol == 1 ? 1 : mode_cache.md_CommentColumn;
    SlideToCol ((int) mode_cache.md_LeftMargin);
    return (0);
}

hidden WiredFunction
WMoveToColumn ()
{
    register int n = (int) getnum (": move-to-column ");

    if (!Emacs_Err)
	MoveToCol (n);
    return (0);
}

hidden WiredFunction
WExtendToColumn ()
{
    register int n = (int) getnum (": extend-to-column ");

    if (!Emacs_Err)
	ExtendToCol (n);
    return (0);
}

IntFunc (WThisIndent, CurIndent (dot));

IntFunc (WCurrentColumn, CalcWinCol ());


/***************************************************************************\
* 									    *
* 			 Module Initialization				    *
* 									    *
\***************************************************************************/

visible
SymsOfCol ()
{
    DefOperator ("current-indent",	WThisIndent);
    DefOperator ("current-column",	WCurrentColumn);

    DefOperator ("move-to-column",	WMoveToColumn);
    DefOperator ("slide-to-column",	WSlideToColumn);
    DefOperator ("extend-to-column",	WExtendToColumn);
    DefOperator ("move-to-comment-column", WSlideToCommentColumn);
}
