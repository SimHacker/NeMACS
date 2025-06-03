/* winview.c		buffer-view-related window-management functions
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * WScrollOneLineDown	move up the file by one line.
 * WScrollOneLineUp	move down the file by one line.
 * WNextPage		move down the file by a page.
 * WPreviousPage	move up the file by a page.
 * WLineToTopOfWindow	scroll view to move current line to top of window
 * WPageNextWindow	move down the file in the next window in the list.
 *
 * WindowMove
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"
#include "exob.h"		/* DefOperator */
#include "keyboard.h"		/* PrefixArg, ArgState */

#include "DspTextFrame.h"
#include "window.h"


SysIntVar       ScrollOverLap;		/* percentage of window that remains
					 * visible after scrolling (by
					 * next-page et al)
					 */

/************************  scrolling buffer view  ****************************/


/* WindowMove changes the starting line for displaying text to the line
 * prefix-argument lines past dot if down is TRUE, or before dot if down is
 * FALSE.
 *
 * This is the worker function called by:
 *	scroll-one-line-up
 *	scroll-one-line-down
 *	next-page
 *	previous-page
 *	line-to-top-of-window
 */
visible
WindowMove (w, n, down, lots, dottop)
register struct window *w;
register bufpos n;
boolean         down, lots, dottop;
{
    register bufpos pos;

    if (w->w_buf != bf_cur)
	return;
    if (n < 0) {
	down = !down;
	n = -n;
    }
    if (lots) {
#if 1
	register int overlap = BufWinHeight (w) * ScrollOverLap / 100;
	n *= BufWinHeight (w) - overlap;
#else
	n *= BufWinHeight (w) * (100 - ScrollOverLap) / 100);
#endif
    }

    if (down)
	n = -n - 1;

    if (dottop) {
	n = -1;
	pos = dot;
    } else
	pos = ToMark (w->w_start);

    NextUnGuardedLine (pos, pos, n);
    SetMark (w->w_start, w->w_buf, pos);
    w->w_force = TRUE;		     /*	move dot rather than moving the
					window to make dot visible */ 

    TFSetCant1LineOpt (TRUE);
}


/* WScrollOneLineUp
 *
 */
visible WiredFunction
WScrollOneLineUp ()
{
    WindowMove (curWin, PrefixArg, FALSE, FALSE, FALSE);
    return (0);
}

visible WiredFunction
WScrollOneLineDown ()
{
    WindowMove (curWin, PrefixArg, TRUE, FALSE, FALSE);
    return (0);
}

visible WiredFunction
WNextPage ()
{
    WindowMove (curWin, PrefixArg, FALSE, TRUE, FALSE);
    return (0);
}

visible WiredFunction
WPreviousPage ()
{
    WindowMove (curWin, PrefixArg, TRUE, TRUE, FALSE);
    return (0);
}

hidden WiredFunction
WLineToTopOfWindow ()
{
    WindowMove (curWin, PrefixArg, FALSE, FALSE, TRUE);
    return (0);
}


/* WPageNextWindow
 *
 */
hidden WiredFunction
WPageNextWindow ()
{
    register boolean down = ArgState == HaveArg;
    struct window   *w = curWin->w_next;

    PrefixArg = 1;
    if (w == NULLWIN || WinOffLimits (w))
	w = TFwindows;

    if (w == curWin)
	error (Err_winman3);
    else {
	SetBfp (w->w_buf);
	WindowMove (w, PrefixArg, down, TRUE, FALSE);
	SetBfp (curWin->w_buf);
    }
    return (0);
}

visible WiredFunction
WEndOfWindow ()
{
    register int line = BufWinHeight (curWin) - 1;

    SetDot (ScanLine (ToMark (curWin->w_start), line));
    (void) WEndOfLine ();
    return (0);
}

visible WiredFunction
WBeginningOfWindow ()
{
    SetDot (ToMark (curWin->w_start));
    return (0);
}

/* buffer-is-visible returns nonzero if the given buffer (or current buffer if
 * no arg is given) is visible in some window on the screen.  The intention is
 * that if buffer-is-visible says the buffer is visible in some window, then
 * pop-to-buffer will go to that window without having to create a new one.
 */
hidden WiredFunction
WBufferIsVisible ()
{
    register struct buffer *b;
    extern struct window *WindowLookingAt ();
    FrameIndex oldfi = curFrameIndex;

    struct buffer *oldb = bf_cur;
    if (HasArg (1) || interactive) {
	char           *bname = getstr (TRUE, ": buffer-is-visible ");

	if (!bname) 
	    return (0);		/* aborted (by ctrl-G), Emacs_Err already set by getstr */
	if (*bname) 
	    b = FindBf (bname);	/* NULL if buffer does not exist */
	else 
	    b = bf_cur;		/* defaulted to current buffer */	
	FreeResult ();		/* broderic june 1, 1989 */
    } else
	b = bf_cur;
	
    /* look in other frames, and consider closed frames
     */
    SetResultInteger (WindowLookingAt (b, TRUE, FALSE) != NULLWIN);
    SwitchFrame (oldfi);
    SetBfp (oldb);
    return (0);
}

SymsOfWinView ()
{
    ScrollOverLap	    = 20;

    DefIntVar ("scroll-overlap",		&ScrollOverLap);

    DefOperator ("scroll-one-line-down", WScrollOneLineDown);
    DefOperator ("scroll-one-line-up",	WScrollOneLineUp);
    DefOperator ("previous-page",	WPreviousPage);
    DefOperator ("next-page",		WNextPage);
    DefOperator ("line-to-top-of-window", WLineToTopOfWindow);
    DefOperator ("page-next-window",	WPageNextWindow);
    DefOperator ("beginning-of-window", WBeginningOfWindow);
    DefOperator ("end-of-window",	WEndOfWindow);	/* DJH */

    DefOperator ("buffer-is-visible",	WBufferIsVisible);
}
