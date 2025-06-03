/* wincmd.c	high-level window manipulation wired functions
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * WDeleteOtherWindows	delete all of the other windows on the pasteboard.
 * WSplitCurrentWindow	split the current window into two.
 * WDeleteWindow	deletes the current window.
 * WTopWin		makes top window on the screen be current window
 * WGotoWindow		makes nth on screen window be the current window
 * WNumWindows		Returns number of windows on screen
 * WNextWindow		move to the next window in the list.
 * WPreviousWindow	move to the previous window in the list.
 * WShrinkWindow	shrink the file by n lines.
 * WEnlargeWindow	enlarge the window by n lines.
 * WFreezeWindow	freezes or unfreezes the current window
 * WGuardWindow		guards or unguards the current window
 * WSetWinFlags		sets the flags of the current window
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"
#include "exob.h"		/* for DefOperator */
#include "keyboard.h"		/* PrefixArg */

#include "DspTextFrame.h"	/* curWin */
#include "window.h"


/***********************************************************************\
* 								        *
* 			       Window Management		        *
* 								        *
\***********************************************************************/

/* WDeleteOtherWindows deletes all the other windows in the frame except the
 * miniwindow.  If the current window is the miniwindow, does nothing.
 */
visible WiredFunction
WDeleteOtherWindows ()
{
    register struct window *w, *nextw = TFwindows;

    if (WinIsFrozen (curWin) || IsMiniWindow (curWin))
	return (0);
    while (w = nextw) {
	nextw = w->w_next;
	if (w != curWin && !WinIsFrozen (w) && !IsMiniWindow (w))
	    DelWin (w, TRUE);
    }
    return (0);
}


/* WSplitCurrentWindow splits the current window approximately in half, making
 * the new window be the current one.
 */
visible WiredFunction
WSplitCurrentWindow ()
{
    extern struct window *SplitWin ();
    struct window	 *w = curWin;

    w = SplitWin (w);
    if (w)
	SetWin (w);
    return (0);
}


hidden WiredFunction
WDeleteWindow ()
{
    DelWin (curWin, PrefixArg == 1);
    SetBfp (curWin->w_buf);
    return (0);
}


/* WTopWin makes the topmost unguarded window on the screen be the current
 * window.
 */
hidden WiredFunction
WTopWin ()
{
    SetWin (TopUnGuardedWin (TFwindows));
    return (0);
}


/* goto-window makes the n'th window on the screen be the current window,
 * numbering the top window as one.  If n >= number-of-windows, goes to last
 * one.  If given args beyond the window number, progns them and returns to
 * the window and frame that was current upon entry.  In that case, the
 * previous frame is restored in case the arguments switched to a different
 * one; otherwise, the remembered window value wouldn't make any sense in the
 * new frame.
 *
 * LATER: make negative indices specify windows from the bottom.
 */
hidden WiredFunction
WGotoWindow ()
{
    int		    n = getnum (": goto-window ");
    int		    oldwin = WinIndex (curWin);
    FrameIndex	    oldfi = curFrameIndex;

    if (Emacs_Err)
	return (0);

    SwitchWindow (n);

    if (HasArg (2)) {
	int rv = WProgN ();
	SwitchFrame (oldfi);
	SwitchWindow (oldwin);
	return (rv);
    }
    return (0);
}


/* WNumWindows returns to MLisp the number of windows currently visible on
 * the screen.
 */
hidden WiredFunction
WNumWindows ()
{
    SetResultInteger (CountWin ());
    return (0);
}


/* WCurrentWindow returns to MLisp the number of the current window (top
 * window is 1).
 */
hidden WiredFunction
WCurrentWindow ()
{
    SetResultInteger (WinIndex (curWin));
    return (0);
}

/* WMiniWindow returns to MLisp the index of the miniwindow in the current
 * frame (top window is 1).  If there is no miniwindow in this frame, returns
 * zero.
 */
hidden WiredFunction
WMiniWindow ()
{
    SetResultInteger (WinIndex (TFminiWindow));
    return (0);
}

/* WNextWindow
 *
 */
hidden WiredFunction
WNextWindow ()
{
    register struct window *w = curWin;
    register struct window *ws = w;

    for (;;) {
	w = w->w_next ? w->w_next : TFwindows;
	/* if it's where we started or it's ok to move to it */
	if (w == ws || !WinOffLimits (w))
	    break;	/* return this window */
    }
    SetWin (w);
    return (0);
}


/* WPreviousWindow
 *
 */
hidden WiredFunction
WPreviousWindow ()
{
    register struct window *w = curWin;
    register struct window *ws = w;

    for (;;) {
	w = w->w_prev;
	if (w == NULLWIN) {	/* if this was the first (top) */
	    w = TFwindows;	/* walk down to the last one */
	    while (w->w_next)	/* (which is the minibuf) */
		w = w->w_next;
	}
	/* if it's where we started or it's ok to move to it */
	if (w == ws || !WinOffLimits (w))
	    break;		/* return this window */
    }
    SetWin (w);
    return (0);
}

/* WShrinkWindow
 *
 */
hidden WiredFunction
WShrinkWindow ()
{
    (void) ChangeWindowSize ((int) -PrefixArg);
    return (0);
}


/* WEnlargeWindow
 *
 */
hidden WiredFunction
WEnlargeWindow ()
{
    (void) ChangeWindowSize ((int) PrefixArg);
    return (0);
}

hidden WiredFunction
WWindowBottomToLine ()
{
    int line = getnum (":_line ");

    if (!Emacs_Err) {
	int delta = line - WinBottomLine (curWin);  /* move down this much */
	int dir = 1;

	if (delta < 0) {
	    delta = -delta;
	    dir = -dir;
	}
	while (delta-- > 0 && MoveBottomDown (dir) == SUCCEED)
	    continue;
    }
    return (0);
}

/* WDeleteMiniWindow deletes the current frame's miniwindow.  This should only
 * be done if there is an alternate typein mechanism (hook) installed, because
 * there will thereafter be no way to type into the minibuffer without
 * making the minibuffer visible some other way.
 */
visible WiredFunction
WDeleteMiniWindow ()
{
    /* DelWin will refuse to delete the miniwindow, so we clear TFminiWindow
     * first so no window will be the miniwindow.
     */
    if (TFminiWindow) {
	struct window *w = TFminiWindow;

	TFminiWindow = NULL;
	DelWin (w, TRUE);	/* works because IsMiniWindow will now fail */
    }
    return (0);
}

/* WMakeMiniWindow turns the current window into the frame's miniwindow.  The
 * window will thereafter view the frame's minibuffer, and its window flags
 * will be set from that buffer's defaults.  The frame's minibuffer will be
 * made the current buffer.  The window that had formerly been the miniwindow
 * (if there was one) is left intact.
 */
visible WiredFunction
WMakeMiniWindow ()
{
    TFminiWindow = curWin;
    CheckMiniBuffer (curTextFrame);
    TieWin (curWin, TFminiBuffer);
    return (0);
}

/***********************************************************************\
* 								        *
* 			 frozen and guarded windows		        *
* 								        *
\***********************************************************************/


/* A frozen window resists being deleted, shrunk, or being taken over by a
 * visit-file or pop-to-buffer.
 *
 * A guarded window resists being moved into.
 *
 * LATER:  may want to make these values be reference counts that are
 * incremented by things that want to keep the window frozen or guarded.  When
 * the count becomes zero the window is unfrozen/unguarded.
 */
hidden WiredFunction
WFreezeWindow ()
{
    register int       *wfp = &curWin->w_flags;
    register int	wasfrozen = *wfp & WF_frozen;
    register int	rv = 0;

    if (interactive) {
	*wfp = *wfp ^ WF_frozen;
	message (FALSE, wasfrozen ? "unfrozen" : "frozen");
	return (0);
    }

    if (HasArg(1)) {
	if (NumericArg (1))
	    *wfp |= WF_frozen;
	else
	    *wfp &= !WF_frozen;

	if (HasArg (2)) {
	    rv = WProgN ();
	    *wfp = wasfrozen;	    /* NOTE: wasfrozen isn't boolean! */
	}
    } else {
	*wfp = *wfp ^ WF_frozen;    /* with no args, toggle it */
    }
    SetResultInteger (wasfrozen);
    return (rv);
}

hidden WiredFunction
WGuardWindow ()
{
    register boolean   *wgp = &curWin->w_flags;
    register int	wasguarded = *wgp & WF_guarded;
    register int	rv = 0;

    if (interactive) {
	*wgp = *wgp ^ WF_guarded;
	message (FALSE, wasguarded ? "unguarded" : "guarded");
	return (0);
    }

    if (HasArg(1)) {
	if (NumericArg (1))
	    *wgp |= WF_guarded;
	else
	    *wgp &= !WF_guarded;

	if (HasArg (2)) {
	    rv = WProgN ();
	    *wgp = wasguarded;	    /* NOTE: wasguarded isn't boolean! */
	}
    } else {
	*wgp = *wgp ^ WF_guarded;    /* with no args, toggle it */
    }
    SetResultInteger (wasguarded);
    return (rv);
}


/***************************************************************************\
* 									    *
* 		      window-specific variable setting			    *
* 									    *
\***************************************************************************/


/* WSetWinFlags sets the window-control flags of the current window to the
 * given value.  If invoked from extension language with no arguments, returns
 * the current window flags.  If invoked with one argument, sets the flags to
 * that value and returns the previous setting.  If invoked with additional
 * arguments beyond the first, executes them with the window flag set to the
 * first arg, then restores the previous value.
 */
hidden WiredFunction
WSetWinFlags ()
{
    register int	rv;

    rv = SetIntValue (": set-window-flags ", &curWin->w_flags);
    TFSetCant1LineOpt (TRUE);
    return (rv);
}

hidden WiredFunction
WSetLeftOffset ()
{
    register int	rv;

    rv = SetIntValue (": set-left-offset ", &curWin->w_leftoffset);
    TFSetCant1LineOpt (TRUE);
    return (rv);
}

hidden WiredFunction
WSetWindowMinHeight ()
{
    register int	rv;

    rv = SetIntValue (": set-window-min-height ", &curWin->w_minHeight);
    TFSetCant1LineOpt (TRUE);
    return (rv);
}


/***********************************************************************\
* 								        *
* 		     miscellaneous information functions	        *
* 								        *
\***********************************************************************/

IntFunc (WIsTopWindow,	    WinIsTop (curWin));
IntFunc (WWindowHeight,	    BufWinHeight (curWin));
IntFunc (WWindowWidth,	    curWin->w_width);	/* if detached */


SymsOfWinCmd ()
{
    DefOperator ("freeze-window",	WFreezeWindow);
    DefOperator ("guard-window",	WGuardWindow);
    DefOperator ("set-window-flags",	WSetWinFlags);
    DefOperator ("set-left-offset",	WSetLeftOffset);

    DefOperator ("number-of-windows",	WNumWindows);
    DefOperator ("current-window",	WCurrentWindow);
    DefOperator ("is-top-window",	WIsTopWindow);
    DefOperator ("window-height",	WWindowHeight);
    DefOperator ("window-width",	WWindowWidth);
    DefOperator ("set-window-min-height", WSetWindowMinHeight);
    DefOperator ("split-current-window", WSplitCurrentWindow);

    DefOperator ("delete-other-windows", WDeleteOtherWindows);
    DefOperator ("delete-window",	WDeleteWindow);

    DefOperator ("shrink-window",	WShrinkWindow);
    DefOperator ("enlarge-window",	WEnlargeWindow);

    DefOperator ("next-window",		WNextWindow);
    DefOperator ("previous-window",	WPreviousWindow);
    DefOperator ("top-window",		WTopWin);
    DefOperator ("goto-window",		WGotoWindow);

    DefOperator ("make-mini-window",	WMakeMiniWindow);
    DefOperator ("delete-mini-window",	WDeleteMiniWindow);
    DefOperator ("mini-window",		WMiniWindow);

    DefOperator ("window-bottom-to-line", WWindowBottomToLine);
}
