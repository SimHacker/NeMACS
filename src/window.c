/* window.c	text (character cell) window management
 *
 *		Copyright(c) 1985,1988	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Routines defined in window.c
 * ----------------------------
 *
 *  ChgWHeight	    change the height of a window by a given amount.
 *  CountWin
 *  DelWin	    delete the indicated window.
 *  LRUwin	    find least recently used window; split if only one window
 *  SetWin	    makes window given by window pointer be the current window
 *  SetWinLine	    makes current the window that lies on the given line
 *  SplitLargestWin split the largest window, and return a pointer to it.
 *  SplitWin	    splits the current window into two and returns a pointer
 *		    to the new window.
 *  TieWin	    tie a window to a buffer.
 *  WinIndex	    returns the index of the given window in the current frame
 *  SwitchWindow    makes the n'th window on the screen be the current window
 *  TopUnFrozenWin
 *  TopUnGuardedWin
 *  WindowOn	    make sure the current window is on the given buffer.
 *  SymsOfWin
 *  InitWin	    initialize the window system.
 *
 *  PostWindowSize
 *  ChangeWindowSize
 *  CreateWindow
 *  AssocBuffAndWindow
 *  LinkTwoWindows
 *  DelWinAssocWithBuf
 *
 *
 * Later:  Allow modeline-only buffers to serve as placeholders.  Drag one
 * down to where you want the top of the window to be, jerk the mouse to the
 * side to anchor it, and drag the modeline down.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGSTDERR	TRUE	    /* uncomment to enable debug logging */
#include "debuglog.h"

#include "emalloc.h"
#include "buffer.h"
#include "exob.h"			/* for DefOperator */

#include "keyboard.h"			/* HaveArg */
#include "DspTextFrame.h"
#include "window.h"


SysIntVar       SplitHeightThreshold;	/* If a window is larger than this it
					 * will be considered splittable when
					 * a window is to be popped up (rather
					 * than picking the LRU window)
					 */
SysIntVar       PopUpWindows;		/* True iff new windows should be
					 * automatically selected by commands
					 * that play with other buffers (eg.
					 * ^X^V and ^X^B)
					 */

static long     UseTime;		/* A counter used to set the time of
					 * last use of a window:  for
					 * selecting the LRU window - updated
					 * by SetWin and TieWin
					 */

SysIntVar	GrowWindowMovesText;

SysIntVar	ConsiderOtherFrames;	/* If consider-other-frames is true,
					 * then a buffer will be considered to
					 * be visible if any window in any
					 * frame is viewing it.  If
					 * consider-other-frames is false,
					 * then the buffer will be considered
					 * to be visible only if any window in
					 * the current frame is viewing it.
					 * The functions affected include
					 * pop-to-buffer, visit-file, and
					 * buffer-is-visible.
					 */


boolean ForceThawWindows;

struct window *curWin;			/* Current window object, set by
					 * SetWin and used by virtually
					 * everything else.  SwitchFrame
					 * calls SetWin to set curWin to the
					 * frame's current window.
					 */

/************************************************************************/

/* CountWin returns the number of windows currently visible on the screen,
 * including the miniwindow.
 */
visible int
CountWin ()
{
    register int    nw = 0;
    register struct window *w;

    for (w = TFwindows; w; w = w->w_next)
	nw++;
    return (nw);
}

/* WinIndex returns the index of the given window in the current frame, where
 * the top window is 1.  Returns zero if the window is not in the frame's
 * window list.
 */
visible int
WinIndex (tw)
register struct window *tw;
{
    int			    nw = 0;
    register struct window *w;

    for (w = TFwindows; w; w = w->w_next) {
	nw++;
	if (w == tw)
	    break;
    }
    return (nw);
}

/* SwitchWindow makes the n'th window on the screen be the current window,
 * numbering the top window as one.  If n >= number-of-windows, goes to last
 * one.
 */
visible
SwitchWindow (n)
int n;
{
#if 0
    register struct window *w = TFwindows;

    while (--n > 0 && w->w_next)
	w = w->w_next;

    SetWin (w);    
#else
    register struct window    *w;

    /* make w point at the window whose number is the same as the one we
     * were previously in.  This is usually be the same window, but it may
     * be different if the window configuration changed while the
     * miniwindow was active.
     */
    for (w = TFwindows; w; w = w->w_next)
	if (--n <= 0)
	    break;

    /* If we managed to get to the intended window, and it is not the
     * miniwindow, make it be the current window.  If not (either there
     * weren't enough windows on the screen or the window is now the
     * miniwindow), force a window on the current buffer.  The latter will
     * handle the case of recursive minibuffer typeins, where the current
     * window is the miniwindow and the current buffer is the minibuffer.
     */
    if (n == 0 && !IsMiniWindow (w)) {
	SetWin (w);
    } else {
	WindowOn (bf_cur, FALSE);
    }
#endif
}

/* TopUnGuardedWin returns the topmost unguarded window scanning from window
 * ws.
 */
visible struct window *
TopUnGuardedWin (ws)
struct window *ws;
{
    register struct window *w = ws;

    while (w && (WinIsGuarded (w) || IsMiniWindow (w)))
	w = w->w_next;
    return (w);
}

/* TopUnFrozenWin returns the topmost unfrozen window scanning from window ws.
 */
hidden struct window *
TopUnFrozenWin (ws)
struct window *ws;
{
    register struct window *w = ws;

    while (w && (WinIsFrozen (w) || IsMiniWindow (w)))
	w = w->w_next;
    return (w);
}

hidden
LinkTwoWindows (w1, w2)
struct window         *w1, *w2;
{
    if (w2->w_next)
	w2->w_next->w_prev = w2;
    w1->w_height -= w2->w_height;
    w1->w_next = w2;
}

/**********************************************************************/

/* CreateWindow allocates space for a new window and configures the initial
 * structure, placing the new window after (behind or below) the given one in
 * the window list.  It is up to AssocBuffAndWindow to associate a buffer with
 * window and set the buffer-specific defaults for its flags, etc.
 */
hidden struct window *
CreateWindow (height, width, prev)
int             height, width;
struct window  *prev;
{
    struct window         *new;

    DoMalloc (new, (struct window *), sizeof (struct window),
		    return (0), "CreateWindow");
    new->w_height   = height;
    new->w_minHeight = 1;
    new->w_width    = width;
    new->w_force    = FALSE;
    new->w_prev	    = prev;
    new->w_next	    = prev ? prev->w_next : NULLWIN;
    new->w_dot	    = NewMark ();
    new->w_start    = NewMark ();
    new->w_lastuse  = 0L;
    /* w_flags and w_leftoffset will be set when a buffer is associated with
     * the window by AssocBuffAndWindow
     */
    return (new);
}

/* DestWin destroys the given window, returning all its associated storage.
 * It does not remove the window from the window list.
 */
DestWin (w)
struct window *w;
{
    /* destroy the markers attached to this window.
     */
    DestMark (w->w_dot);
    DestMark (w->w_start);

    /* free the data structure
     */
    DoFree ((char *) w, "DestWin");
}

/* SetWin makes the given window be the current window.
 */
visible
SetWin (w)
struct window *w;
{
    /*
     * 1. move the cached buffer values into the buffer structure.
     * 2. switch to the new current window.
     * 3. set current buffer to null to avoid moving the cache again.
     * 4. switch to the buffer hooked to the new window, this will 
     *    move values from the buffer structure to the cache.
     */
    if (w != NULLWIN) {
	w->w_lastuse = UseTime++;
	SetBfp (w->w_buf);
	curWin = TFcurWin = w;
	bf_cur = NULLBUFFER;
	SetBfp (w->w_buf);
    }
}

/* SetWinLine changes to the window containing the given line.  Used by
 * mouse.c.
 */
visible
SetWinLine (y)
int y;
{
    register struct window *w;
    register int	    line = 1;

    for (w = TFwindows; w; w = w->w_next) {
	line += w->w_height;
	if (y < line)
	    break;
    }
    if (w && w != curWin && !WinOffLimits (w)) {
	SetWin (w);
	DoDsp (TRUE);
    }
}

/* SplitWin splits the current window into two and returns a pointer to the
 * new window.  The new window will be placed after the original one in the
 * frame's window list.  On error it returns its argument.
 */
visible struct window *
SplitWin (w)
register struct window *w;
{
    register BUFFER *old = bf_cur;
    register struct window *new;

    if (WinIsFrozen (w))
	w = TopUnFrozenWin (w);
    if (!w || w->w_height <= 1) {
	error (Err_window1);
	return (w);
    }
    if (!(new = CreateWindow (w->w_height / 2, w->w_width, w)))
	return (w);
    AssocBuffAndWindow (new, w->w_buf,
			ToMark (w->w_dot), ToMark (w->w_start));

    if (new->w_next)
	new->w_next->w_prev = new;

    w->w_height -= new->w_height;
    w->w_next = new;

    SetBfp (old);
    TFSetCant1WinOpt (TRUE);
    return (new);
}



/* SplitLargestWin splits the largest window, and returns a pointer to it.
 * If only frozen windows are found, splits the top one, if possible.
 */
visible struct window *
SplitLargestWin ()
{
    register struct window *w, *bestw = NULLWIN;
    register int    besth = -2;
    extern struct window  *SplitWin ();

    for (w = TFwindows; w; w = w->w_next) {
	if (w->w_height > besth && !WinIsFrozen (w) && !IsMiniWindow (w)) {
	    besth = w->w_height;
	    bestw = w;
	}
    }
    if (!bestw)
	bestw = TFwindows;	    /* if all else fails, do top window */
    return (SplitWin (bestw));
}



/* LRUwin finds the least recently used window in the current frame.  If there
 * is only one window, or if the height of the largest exceeds
 * split-height-threshhold, splits that window and returns the new one.  This
 * is used only by WindowOn.
 */
hidden struct window *
LRUwin ()
{
    register struct window *w, *bestw = NULLWIN;
    register long   youngest = 07777777777;
    register int    LargestHeight = 0;

    for (w = TFwindows; w; w = w->w_next) {
	if (WinIsFrozen (w) || IsMiniWindow (w))
	    continue;
	if (BNumAbsChars (w->w_buf) == 0)
	    return (w);
	if (w->w_lastuse < youngest && w != curWin) {
	    bestw = w;
	    youngest = w->w_lastuse;
	}
	if (w->w_height > LargestHeight)
	    LargestHeight = w->w_height;
    }
    if (bestw == NULLWIN || LargestHeight >= SplitHeightThreshold)
	bestw = SplitLargestWin ();
    return (bestw);
}




/* GrowPrev gives the space now occupied by the given window to that window's
 * previous window (the one above it) and removes the given window from the
 * current frame's list of windows. Returns a pointer to the previous
 * window.  If the window has no previous window, or if the previous window
 * is frozen or is the minibuffer, does nothing and returns NULLWIN.  This is
 * called only by DelWin.
 */
hidden struct window *
GrowPrev (w)
register struct window *w;
{
    if (!w || !w->w_prev || IsMiniWindow (w->w_prev) || WinIsFrozen (w->w_prev))
	return (NULLWIN);	    /* never give space to minibuf */
    w->w_prev->w_height += w->w_height;
    w->w_prev->w_next = w->w_next;
    if (w->w_next)
	w->w_next->w_prev = w->w_prev;
    return (w->w_prev);
}

/* GrowNext gives the space now occupied by the given window to that window's
 * next window (the one below it) and removes the given window from the
 * current frame's list of windows.  Returns a pointer to the next window.  If
 * the window has no next window, or if the next window is frozen or is the
 * minibuffer, does nothing and returns NULLWIN.  This is called only by
 * DelWin.
 */
hidden struct window *
GrowNext (w)
register struct window *w;
{
    if (!w->w_next || IsMiniWindow (w->w_next) || WinIsFrozen (w->w_next))
	return (NULL);			    /* never give space to minibuf */
    w->w_next->w_height += w->w_height;
    w->w_next->w_prev = w->w_prev;

    if (w->w_prev)
	w->w_prev->w_next = w->w_next;
    else
	TFwindows = w->w_next;	    /* if this was first in list */
    /* If we are to preserve the position of the text, we have to scroll it
     * down.
     */
    if (!GrowWindowMovesText)
	WindowMove (w, (bufpos) w->w_height, TRUE, FALSE, FALSE); /* down */
    return (w->w_next);
}

/* DelWin deletes the indicated window.  The direction argument dictates where
 * the freed space is to go:  TRUE gives the space to the window above, FALSE
 * gives the space to the window below.  DelWin will refuse to delete the
 * window rather than giving the space to a frozen window or to the
 * miniwindow.
 */
visible
DelWin (w, direction)
register struct window *w;
boolean         direction;
{
    register struct window *new;

    if (!w || WinIsFrozen (w) || IsMiniWindow (w))
	return;

    new = direction ? GrowPrev (w) : GrowNext (w);	/* first choice */
    if (!new)
	new = direction ? GrowNext (w) : GrowPrev (w);	/* second choice */
    if (!new)
	return;						/* jest can't do it */

    /* if we're deleting the current window change to a different one.
     */
    if (w == curWin)
	SetWin (new);

    DestWin (w);

    TFSetCant1WinOpt (TRUE);
    return;
}

/***************************  Window resizing  **************************/


#define MaxWinHeight(w)	9999
#define WinSizeOk(w,h)	((h) >= MinWinHeight(w) && (h) <= MaxWinHeight(w))

/* WinBottomLine returns the number of the line within the frame (top is one)
 * which is the last line of the given window.
 */
visible int
WinBottomLine (target)
struct window *target;
{
    register struct window *w;
    int line = 0;

    for (w = TFwindows; w; w = w->w_next) {
	line += w->w_height;
	if (w == target)
	    break;
    }
    return (line);
}

/* ChgWHeight tries to change the height of the given window by delta.
 * Returns the number of lines that were actually added (this will be negative
 * if the window was shrunk).  Returns zero if the window cannot be changed,
 * implying that the window was frozen or the change would make the window too
 * large or too small.
 * 
 * LATER: Make this clip the given change to the closest permissible one and
 * return that.
 */
visible int
ChgWHeight (win, delta)
register struct window *win;
int             delta;
{
    int h = win->w_height + delta;

    if (WinSizeOk (win,h) && !WinIsFrozen (win)) {
	win->w_height = h;
	TFSetCant1WinOpt (TRUE);
	return (delta);
    }
    return (0);	/* window could not be changed, ie it changed by zero lines */
}


/* GrowAnother grows some window above the given window if above is TRUE, or
 * below the given window if above is FALSE.  The first unfrozen window that
 * is not the miniwindow found is grown (or shrunk).  If no window is so
 * eligible, returns FAIL.  Returns SUCCEED if a changable window was found.
 * This is used when a window is resized to change the other windows in the
 * frame to make up for the difference.
 */
visible int
GrowAnother (w, delta, above)
register struct window *w;
int             delta;
boolean		above;
{
    while (w = (above ? w->w_prev : w->w_next)) {
	if (!IsMiniWindow (w) && ChgWHeight (w, delta) != 0) {
	    if (!above && !GrowWindowMovesText) {
		/* Scrolls down if delta is positve, up if negative */
		WindowMove (w, (bufpos) delta, TRUE, FALSE, FALSE);
	    }
	    return (SUCCEED);
	}
    }
    return (FAIL);
}

/* ChangeWindowSize changes the size of the current window by delta.  First,
 * it resizes a preceding window or following window to make up for the change
 * in its own size; an error is raised if no window can take up the slack.
 * If that worked, the window then changes its own size.
 */
visible success
ChangeWindowSize (delta)
register int    delta;
{
    delta = ChgWHeight (curWin, delta);	/* zero if we can't change this win */

    if (delta) {
	if (GrowAnother (curWin, -delta, FALSE) == SUCCEED)	/* below */
	    return (SUCCEED);
	if (GrowAnother (curWin, -delta, TRUE) == SUCCEED) {	/* above */
	    if (!GrowWindowMovesText) {
		if (delta > 0)
		    (void) WScrollOneLineDown ();
		else
		    (void) WScrollOneLineUp ();
	    }
	    return (SUCCEED);
	}
	curWin->w_height -= delta;	/* undo the change to this window */
	error (Err_winman1);	/* can't change window size */
    }
    return (FAIL);
}

/* MoveBottomDown moves the bottom of the current window down by the given
 * amount.  If grow-window-moves-text is zero, it tries to keep the text in
 * place relative to the frame as it resizes the windows.  Returns SUCCEED if
 * the bottom was moved to the line, FAIL if it couldn't be moved; it will be
 * left alone in that case.
 */
visible success
MoveBottomDown (delta)
register int    delta;
{
    int ndelta ;

    /* First try moving the bottom of the window down simply by growing it.
     */
    ndelta = ChgWHeight (curWin, delta); /* zero if can't change this win */

    if (ndelta) {
	/* We've managed to change the height of the current window.  Try
	 * changing a window below to take up the difference.  If it doesn't
	 * work, then undo the change.  (We don't want to move the window's
	 * top).
	 */
	if (GrowAnother (curWin, -delta, FALSE) == SUCCEED) /* shrink below */
	    return (SUCCEED);
	curWin->w_height -= ndelta;	/* undo the change to this window */
    }

    /* We couldn't change this window's size (it's frozen or reached a limit).
     * Try growing and shrinking windows above and below it.
     */
    if (delta > 0) {		/* if moving down */
	if (GrowAnother (curWin, -delta, FALSE) != SUCCEED) /* shrink below */
	    return (FAIL);
	if (GrowAnother (curWin, delta, TRUE) != SUCCEED)   /* grow above */
	    return (FAIL);
/*	if (!GrowWindowMovesText)
	    (void) WScrollOneLineUp ();*/
    } else if (delta < 0) {		/* if moving up */
	if (GrowAnother (curWin, delta, TRUE) != SUCCEED) /* shrink above */
	    return (FAIL);
	if (GrowAnother (curWin, -delta, FALSE) != SUCCEED) /* grow below */
	    return (FAIL);
/*	if (!GrowWindowMovesText)
	    (void) WScrollOneLineDown ();*/
    }
    return (SUCCEED);
}


/* PostWindowSize resizes Emacs panes so that their total height is newheight.
 * We try to distribute the change equally among all the existing panes,
 * giving any extra space to the current pane.  If it is necessary to delete
 * panes, we delete from the bottom but skip the current pane.  Note that we
 * try to avoid changing the minibuf pane unless absolutely necessary.
 */
visible
PostWindowSize (newwidth, newheight)
int newwidth, newheight;
{
    register struct window *w;
    register int	LinesPerWindow;
    register int	NumberOfWindows;
    register int	delta;
    register int	n;

    /* For now we assume that all windows are the same width.
     */
    if (newwidth) {
	for (w = TFwindows; w; w = w->w_next)
	    w->w_width = newwidth;
    }

    /* Calculate the difference between the new size into which we are to fit
     * the windows and the present total size of all the windows.
     */
    delta = newheight - TFsumOfPaneHeights;

    if (newheight == 0 || delta == 0)	/* if no change */
	return;

    /* Set n to the number of windows, and w to the last window.
     */
    n = 1;
    for (w = TFwindows; w->w_next; w = w->w_next)
	n++;

    TFSetCant1WinOpt (TRUE);
    TFsumOfPaneHeights = newheight;

    /* If there's only one window, our job's very easy.
     */
    if (n == 1) {
	w->w_height = newheight;
	w->w_width = newwidth;
	return;
    }

    /* Minimum window height is one line.  If we can't fit everything, kill
     * off some windows.  If there's only one line, we give it to the current
     * window and delete all the others.  Never delete the current window.
     */
    {
	register int    CanFit = newheight;
	boolean	 oldForceThaw = ForceThawWindows;

	if (CanFit < 1) {	/* can't even fit 1 window!? */
	    errorstr ("Screen size too small!");
	    return;		/* we're in BIG trouble now... */
	}

	ForceThawWindows = TRUE;    /* allow DelWin to work */
	while (n > CanFit) {
	    if (w->w_prev && w->w_prev == curWin)
		w = w->w_prev;
	    DelWin (w->w_prev, TRUE);
	    n--;
	}
	ForceThawWindows = oldForceThaw;
	if (w->w_next)		/* in case we skipped curWin in the loop */
	    w = w->w_next;
	NumberOfWindows = n - 1;
    }

    if (!NumberOfWindows) {
	/* Only one window will fit.  We've deleted all the windows except the
	 * current window.  DelWin would never do such a thing to the
	 * miniwindow.  Eliminate the miniwindow.  When typein is requested
	 * in this frame, a miniwindow will be temporarily created.
	 */
	(void) WDeleteMiniWindow ();
	return;
    }

    /* Now all panes will fit.  Distribute delta over all the windows, except
     * for the miniwindow -- try to leave it unchanged.  Give the leftover
     * lines to the current window.
     * w is now the last (bottommost) window in the frame.
     */
    if (delta > 0) {
	LinesPerWindow = delta / NumberOfWindows;
	delta -= LinesPerWindow * NumberOfWindows;

	for (w = TFwindows; w; w = w->w_next) {
	    if (IsMiniWindow (w))
		continue;
	    w->w_height += LinesPerWindow;
	    if (w == curWin || curWin == NULLWIN) {
		w->w_height += delta;
		delta = 0;
	    }
	}
    } else {
	register int    MissedLines = 0;
	register int    MinHeight;
	struct window  *LastCandidate;
	register int    Candidates = 0;
	register struct window *lastwin = w;

	delta = -delta;

	LinesPerWindow = delta / NumberOfWindows;
	delta -= LinesPerWindow * NumberOfWindows;

	for (;;) {
	    if (!IsMiniWindow (w)) {
		MinHeight = MinWinHeight (w);
		if (w->w_height > MinHeight) {
		    w->w_height -= LinesPerWindow;
		    if (delta && w != curWin)
			w->w_height--, delta--;
		    if (w->w_height < MinHeight) {
			MissedLines += MinHeight - w->w_height;
			w->w_height = MinHeight;
		    } else if (w->w_height > MinHeight)
			Candidates++, LastCandidate = w;
		} else
		    MissedLines += LinesPerWindow;
	    }

	    if ((w = w->w_prev) == NULLWIN) {
		if ((delta += MissedLines) == 0)
		    break;
		if (Candidates == 1) {
		    LastCandidate->w_height -= delta;
		    break;
		}
		if (Candidates == 0) {
		    errorstr ("Emacs bug -- no shrink candidate");
		    break;
		}
		MissedLines = Candidates = LinesPerWindow = 0;
		w = lastwin;
	    }
	}
    }
}

/********************  Associating windows and buffers  ********************/

/* AssocBuffAndWindow sets up a view of the given buffer in the given window.
 * Called by SplitWin, TieWin, and InitWin (to tie "main" and "  Minibuf").
 */
hidden
AssocBuffAndWindow (w, b, wdot, start)
struct window  *w;
BUFFER         *b;
bufpos          wdot, start;
{
    w->w_buf = b;
    SetMark (w->w_dot, b, wdot);
    SetMark (w->w_start, b, start);

    /* set the window-specific variables from the defaults for this buffer */
    w->w_flags	    = BufMode (b, md_WindowFlags);
    w->w_leftoffset = BufMode (b, md_LeftOffset);
}

/* TieWin decides if the buffer is worthy of being presented in the window,
 * and if so sets up a view of the buffer in the window.
 */
visible
TieWin (w, b)
register struct window *w;
register BUFFER *b;
{
    if (b == NULLBUFFER || w == NULLWIN)
	return;
    if (w->w_buf == b || b->b_kind == DeletedBuffer)
	return;

    AssocBuffAndWindow (w, b,
			(bufpos) (b == bf_cur ? dot : b->b_EphemeralDot),
			(bufpos) 1);
    w->w_force	    = FALSE;
    w->w_lastuse    = UseTime++;
}


/* WindowLookingAt finds a window that is looking at the given buffer.  It
 * switches to the frame that contains the window, and returns a pointer to
 * the first window encountered that is looking at the given buffer, or NULL
 * if no such window is found.  If otherFrames is TRUE, all frames will be
 * checked, otherwise only the current frame will be checked.  If openOnly
 * is TRUE, closed frames will not be considered.
 */
visible struct window *
WindowLookingAt (bf, otherFrames, openOnly)
struct buffer *bf;
boolean otherFrames, openOnly;
{
    int i = numFrames;
    register struct window *w = NULL;

    if (!ConsiderOtherFrames)
	otherFrames = FALSE;
    
    while (i-- > 0) {
	if (curFrame->df_type == DF_TEXT) {
	    for (w = TFwindows; w; w = w->w_next) {
		if (w->w_buf == bf && !WinIsFrozen (w))
		    break;
	    }

	    if (w || !otherFrames || i == 0) /* only one frame or found window */
		break;
	}
	StepFrame (TRUE, openOnly);	 /* forward, consider closed frames */
    }
    return (w);
}

/* WindowOn makes sure that the current window is on the given buffer, either
 * by picking the window that already contains it, the LRU window, or some
 * brand new window.  If newFrame is TRUE, a new frame might be created if no
 * window is found already on the buffer.  If newFrame is FALSE, some window
 * in the current frame only will be used.
 */
visible
WindowOn (bf, newFrame)
BUFFER         *bf;
boolean newFrame;
{
    register struct window *w;
    FrameIndex oldfi = curFrameIndex;
    extern struct exob *WindowPopupHook;

    /* See if there is an existing window that is already looking at the
     * buffer.
     */
    if ((w = curWin)->w_buf != bf) {
	/* consider other frames if we were told to, and consider closed
	 * frames.
	 */
	w = WindowLookingAt (bf, newFrame, FALSE);
	if (w)
	    SetWin (w);
	else if (newFrame)
	    SwitchFrame (oldfi);

	SetBfp (bf);			/* for the benefit of the hook */

	/* If the hook succeeds by returning an extension-language value
	 * of zero, then use the window it left as the current window.
	 * The hook is given a prefix argument of zero if the proper
	 * window has been found, or a nonzero prefix argument if a window
	 * still needs to be found.  Thus, the hook is called whenever a
	 * window is popped up, with a nonzero prefix argument if the hook
	 * must choose a window.  Then, whether it chose the window or
	 * not, it may bring the frame to the top, etc.  If a window was
	 * found looking at the buffer, it will be the current window when
	 * the hook is called.
	 */
	if (ExecuteHook (&WindowPopupHook,
			 (bufpos) (newFrame | ((w == NULL) << 1)), HaveArg))
	    w = curWin;
    }
    /* If we still haven't found a window, choose one in the current frame.
     */
    if (!w)
	w = PopUpWindows ? LRUwin () : curWin;

    TieWin (w, bf);
    SetWin (w);
}

/* DelBufFrameWindows deletes all of the windows associated with a given
 * buffer in the current frame.  The buffer must have already been removed
 * from the buffer list.  This may be called after all the windows have been
 * deleted (by DelFrameWindows); it will do nothing in that case.
 */
hidden
DelBufFrameWindows (b)
BUFFER         *b;
{
    register struct window *w, *nextw;
    boolean	    oldForceThaw = ForceThawWindows;

    ForceThawWindows = TRUE;    /* allow DelWin to work */
    nextw = TFwindows;
    while (w = nextw) {
	nextw = w->w_next;
	if (w->w_buf == b)
	    DelWin (w, TRUE);
    }

    /* The current window might still be looking at the buffer, for instance,
     * if it was the only window.  Change the current window's buffer to the
     * first buffer that has a file, or to "main".  This assumes that the
     * buffer is no longer in the buffer list.
     */
    /* assert (b->b_kind == DeletedBuffer) */
    if (curWin && curWin->w_buf == b) {
	register struct buffer *p;

	for (p = buffers; p; p = p->b_next)
	    if (p->b_kind == FileBuffer)
		break;
	if (p == NULLBUFFER)
	  for (p = buffers; p; p = p->b_next)
	    if (strcmp (p->b_name, "main") == SAME)
	      break;
	if (p == NULLBUFFER)
	    p = NewBf ("main");
	TieWin (curWin, p);
    }
    /* Switch to the current window's buffer.  */
    if (curWin && curWin->w_buf != bf_cur)
	SetBfp (curWin->w_buf);

    ForceThawWindows = oldForceThaw;
}

/* DelWinAssocWithBuf deletes all of the windows associated with a given
 * buffer in all frames.  Any frames that are associated with the buffer
 * are also deleted.  
 * The buffer must have already been removed from the buffer list before
 * calling DelWinAssocWithBuf.
 */
visible
DelWinAssocWithBuf (b)
BUFFER         *b;
{
    int i = numFrames;

    while (i--) {
	if (DFbuffer == b && numFrames > 1) {
	    DFinhibitDisplay = TRUE;	    /* avoid UpdateTextFrame */
	    DeleteFrame (curFrameIndex);    /* steps back to prev frame */
	} else switch (DFtype) {
	    case DF_TEXT: 
		DelBufFrameWindows (b);	    /* delete windows in this frame */
		break;
	    case DF_PS: 
		break;
	}
	StepFrame (TRUE, FALSE);	/* forward, consider closed frames */
    }
}


/* DelFrameWindows destroys all the windows in the list whose head is given.
 * It does not delete any buffers.  This leaves the TextFrame unusable; it is
 * to be called only when the frame is being destroyed (DestroyTextFrame).
 * This is never supposed to be called on the current frame.
 */
visible
DelFrameWindows (nextw)
struct window *nextw;
{
    register struct window *w;

    while (w = nextw) {
	nextw = w->w_next;
	if (w == curWin)	/* just in case, even though we are never */
	    curWin = NULL;	/* supposed to be called on curFrame */
	DestWin (w);
    }
}


/***********************************************************************\
* 								        *
* 			  module initialization			        *
* 								        *
\***********************************************************************/

/* InitWin initializes the Emacs window system.  This must be called AFTER
 * setting the size of the frame client canvas (DFframeClientHeight and
 * DFframeClientWidth).
 */
visible
InitWin (tf)
TextFrame *tf;
{
    register struct window *w1, *w2;

    /* Create the root window and attach it to the current buffer.
     */
    tf->tf_windows = w1
	= CreateWindow (DFframeClientHeight, DFframeClientWidth, 
			(struct window *) NULL);
    AssocBuffAndWindow (w1, bf_cur, (bufpos) 1, (bufpos) 1);

    /* Create a window, the miniwindow, to view the minibuffer.  Then call
     * CheckMiniBuffer to create the minibuffer (since tf_miniBuffer is now
     * NULL) and tie it to the miniwindow.
     */
    tf->tf_miniWindow = w2 = CreateWindow (1, DFframeClientWidth, w1);
    CheckMiniBuffer (tf);

    LinkTwoWindows (w1, w2);

    tf->tf_curWin = NULL;
    SetWin (w1);

    /* We tell PostWindowSize how big are all the windows we have just made so
     * that it can compute the difference between that and the new size it is
     * given when it is called.
     */
    tf->tf_sumOfPaneHeights = DFframeClientHeight;
}

visible
SymsOfWin ()
{
    PopUpWindows	    = TRUE;
    SplitHeightThreshold    = 20;
    GrowWindowMovesText	    = TRUE;
    ConsiderOtherFrames	    = TRUE;

    DefIntVar ("consider-other-frames",		&ConsiderOtherFrames);
    DefIntVar ("pop-up-windows",		&PopUpWindows);
    DefIntVar ("split-height-threshold",	&SplitHeightThreshold);
    DefIntVar ("grow-window-moves-text",	&GrowWindowMovesText);

    SymsOfWinView ();
    SymsOfWinSave ();
    SymsOfWinCmd ();
    SymsOfWinSpecial ();
}
