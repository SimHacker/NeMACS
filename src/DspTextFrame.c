/* DspTextFrame.c	display buffer contents as text in a frame
 *
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module shows the contents of Emacs buffers in windows on the
 * display.  This implementation displays the buffers in tiled windows on a
 * uniform character grid, such as a common ascii terminal or a bitmap
 * display with fixed-width fonts.  It uses the virtual screen management
 * package in display.c to build the virtual screen image and to draw that
 * image on the display when it is finished.
 *
 * A window is an area on the display in which some part of a buffer's
 * contents may be visible.  Windows are created and associated with
 * buffers in the module window.c.  This module (dispemacs.c) has complete
 * control over the actual appearance of the windows.  The only knowledge
 * of the window's appearance that other modules should have is the part of
 * the buffer that is visible within it -- at what point in the buffer the
 * display starts, and the size of the window.
 *
 * Each window has a string called a "modeline" that is usually displayed
 * with the window.  The modeline is set by other parts of Emacs and usually
 * describes characteristics window's associated buffer.  
 *
 * The basic task of this module is to map the lines of the currently
 * existing windows onto the lines of the screen, and in turn to map the
 * contents of their buffers into lines in the windows.  It does long-line
 * wrapping, and control- and meta-character representation.  The modeline
 * of each window is displayed along its bottom edge.
 *
 * Note that many other parts of Emacs have assumptions of the window
 * display model built into them.  In particular, many things assume that
 * the windows are laid out as horizontal stripes across the screen and
 * that shrinking one window grows the window above it, etc.
 *
 * This module is also responsible for mapping mouse pointer positions to
 * character positions on the screen and to characters within the buffer.
 *
 * The functions defined in this module are as follows:
 *
 *	UpdateTextFrame	    incremental screen update function.  Tries to
 *		    update only what has changed
 *	FullUpd	    full screen update, called when nothing is known or a lot
 *		    has changed.
 *	DumpMode    dump the mode line for a given window on a given line.
 *	DumpStr	    dump a string to a given line
 *	DumpBfl	    dump a line from the current buffer. 
 *	DumpWin	    dump the text from the given window on the given line.
 *	WDisplayStatistics   used to debug UpdateTextFrame
 *
 * HISTORY
 * {2}	 8-Oct-84  David Medinets (dm) at unipress
 *	Bug fix:  CN#1010 - If more than three lines where changed than a
 *	full-blown redisplay is done.  Sometimes Emacs does not erase the
 *	minibuf before writing to it.
 */


#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGLOG  TRUE    	    /* uncomment to enable debugging */
#include "debuglog.h"

#include "emalloc.h"

#include "buffer.h"
#include "exob.h"		/* for DefOperator */

#include "Trm.h"		/* for TT* */
#include "DspVScreen.h"
#include "DspTextFrame.h"
#include "window.h"

#include "mouse.h"


/***************************************************************************\
* 									    *
* 		 Virtual-screen operations with left offset		    *
* 									    *
\***************************************************************************/

/* These are wrappers for virtual-screen functions (DspVScreen.c) that are
 * identical to the functions they invoke except that the wrappers take into
 * account the setting of TFleftOffset.
 */

/* TFmove positions the cursor on the virtual screen at the given position,
 * taking TFleftOffset into account.
 */
#define TFmove(tf, row, col) if (NLINT) { \
    register int oc = col - tf->tf_leftOffset; \
 \
    VSSetSkipColumns (tf->tf_vscreen, 1 - oc); \
    VSmove (row, (oc > 0) ? oc : 1); \
}

/* TFclearline moves to the beginning of the current display line and clears
 * it, taking the left offset into account.
 */
#define TFclearline(tf, vs, row)    if (NLINT) { \
    VSSetSkipColumns (vs, tf->tf_leftOffset); \
    VSmove (row, 1); \
    VSclrtoeol (vs); \
}

#define TFSetRestCursor(row,col)   VSSetRestCursor (row, col - TFleftOffset)


/***********************************************************************\
* 								        *
* 			Mouse support code			        *
* 								        *
\***********************************************************************/


#if MOUSE
/* The following are used by MoveDotToXY to communicate with UpdateTextFrame.
 * MoveDotToXY sets DotWin to NULL to indicate that the mouse window/dot
 * should be recalculated by DoDsp.  MoveDotToXY sets TargetX and TargetY to
 * values that are usually the position of the mouse at the last mouse button
 * event.  (Note that they may not be the actual position of the mouse.)  The
 * next time DoDsp is called to refresh the screen, DumpBfl and DumpMode
 * notice that DotWin is NULL and set DotPos and DotWin to the buffer position
 * and window corresponding to the TargetX and TargetY screen position.
 */
hidden bufpos          DotPos;	    /* char pos tied to (TargetX,TargetY) */
hidden struct window  *DotWin;	    /* window tied to (TargetX,TargetY) */
hidden int             TargetX;	    /* X frame coord whose dot/win sought */
hidden int             TargetY;	    /* Y frame coord whose dot/win sought */

hidden int	       DotX;	    /* X frame coord where dot last seen */
hidden int	       DotY;	    /* Y frame coord where dot last seen */

/***********  Mouse checking macros used in DumpBfl and DumpMode.  **********/

/* IFSETDOTTOMOUSE is called by MOUSECHECK.  It is used in one scheme for
 * setting dot to the location pointed to by the mouse.  Under that scheme,
 * the code (in mouse.c) that wants to set dot sets SetDotToMouse TRUE and
 * calls DoDsp, which causes MOUSECHECK to be called as the screen is scanned.
 * MOUSECHECK sets DotPos.  IFSETDOTTOMOUSE sets the value of dot from DotPos,
 * and, if this window turns out to be the current window, it also sets some
 * Emacs window manager variables appropriately.  NOTE:  This code is
 * currently unused, has never been tested, and is probably wrong.
 */
#define SETDOTTOMOUSE	FALSE	/* don't use this scheme for now... */

#if SETDOTTOMOUSE
    visible boolean SetDotToMouse;
#   define IFSETDOTTOMOUSE(col, row, w)   \
	if (SetDotToMouse) { \
	    SetWin (w); \
	    SetDot (DotPos); \
	    SetDotToMouse = FALSE; \
	    if (!TFgSaveMiniString || !TFinMiniBuf) { \
		TFSetRestCursor (row, col); \
		TFdotCol   = col; \
		TFcolValid = TRUE; \
	    } \
	    misseddot = FALSE; \
	}
#else
#   define IFSETDOTTOMOUSE(col, row, w)
#endif

/* If DotWin is NULL when UpdateTextFrame is called, DotWin and DotPos will be
 * updated to the window and dot corresponding to the screen character
 * position given by TargetX and TargetY.  The work is done by MOUSECHECK, which
 * is called by DumpMode and DumpBfl as they scan the screen.  col and row
 * give the screen position being scanned.  win and windot give the window and
 * the value of dot which correspond to that screen location.  If the given
 * screen position "matches" that given by TargetX and TargetY, then DotWin and
 * DotPos will be set to the given values.  In order for the positions to
 * match, they must first lie on the same row.  Then, if force is TRUE, DotWin
 * and DotPos are set regardless of the value of TargetX.  This is used in
 * DumpMode for modelines and in DumpBfl for the ends of lines.  If force is
 * FALSE, then TargetX must also lie to the left of the given column.
 */
#   define MOUSECHECK(col, row, win, windot, force)  { \
	if (DotWin == NULLWIN && (force||(TargetX<col-TFleftOffset)) \
		&& TargetY == row) { \
	    DotWin = win; \
	    DotPos = windot; \
	} \
	IFSETDOTTOMOUSE(col, row, win); \
    }
#else
#   define	    MOUSECHECK(col, row, win, windot, force)
#endif

/***************************************************************************\
* 									    *
* 				 Variables				    *
* 									    *
\***************************************************************************/


hidden boolean CheckingMouse;	/* TRUE when UpdateTextFrame is called from
				 * MoveDotToXY.  This causes UpdateTextFrame
				 * to do the mouse position calculation, but
				 * doesn't update the screen at all.
				 */

/***********************************************************************\
* 								        *
*			Miniwindow management				*
* 								        *
\***********************************************************************/

/* The miniwindow is a "magic" window in each frame that is used to display
 * messages.  The miniwindow is a window just like any other window -- it
 * appears in the frame's list of windows, and presents a view of a buffer
 * (always the frame's minibuffer).  However, there is a string, called the
 * ministring, which will be made to appear as if it were prepended to the
 * contents of the minibuffer.  Messages to be displayed in the miniwindow are
 * placed in the ministring so they will appear on the next display update.
 * Similarly, during typein, the prompt is placed in the ministring.
 *
 * Note that older code may use the term "minibuffer" to refer not only to the
 * minibuffer, but also to the miniwindow and ministring.
 */


SetMiniString (msg)
char *msg;
{
    TFminiString = msg;
}

/* PushMiniString saves the state of the ministring so that it may be restored
 * later by PopMiniString, and sets the ministring to the given string so that
 * it will appear in the miniwindow upon the next display update.  The "saver"
 * argument is a pointer to a char pointer that will be used to hold the
 * previous saved ministring.  This should be a char pointer on the stack of
 * the caller, so that push/pop pairs may be dynamically nested.
 */
PushMiniString (new, saver)
char *new, **saver;
{
    *saver = TFsavedMiniString;
    TFsavedMiniString = TFminiString = new;
}

/* PopMiniString restores the ministring that was active when PushMiniString
 * installed another one.  If no ministring was active then, empty the
 * ministring now so that it will be cleared on the next display update.  This
 * should be given the exact same pointers that PushMiniString was given.
 */
PopMiniString (current, saver)
char *current, **saver;
{
    TFsavedMiniString = *saver;
    if (TFsavedMiniString)
	TFminiString = TFsavedMiniString;
    else if (TFminiString == current)
	TFminiString = "";
}

/* TypeinActive is TRUE if input is being collected from the user in the
 * minibuffer/miniwindow.
 */
visible boolean
TypeinActive ()
{
    return (TFsavedMiniString != NULLCHARP);
}

/* RevertMiniString is used internally by the display update code below.
 */
#define RevertMiniString() \
	    tf->tf_miniString = tf->tf_savedMiniString; \
	    if (*tf->tf_savedMiniString == '\0') \
		tf->tf_savedMiniString = NULL


/*******************************************************************\
* 								    *
* 		FullUpd	    Full screen update			    *
* 								    *
\*******************************************************************/


/* FullUpd does a full screen update.  It is called when absolutely nothing is
 * known about the screen's current appearance, or when many things have been
 * fiddled with.  It is responsible for constructing the virtual screen image
 * (see display.c).  FullUpd returns TRUE if some window had to be adjusted so
 * as to make dot visible, or FALSE if no windows had to be adjusted.
 */
hidden boolean
FullUpd ()
{
    register struct window *w;
    register TextFrame *tf	= curTextFrame;
    register BUFFER *keep_bf	= bf_cur;
    register BUFFER *hit_bf	= curWin->w_buf;
    register int     sline	= 1;
    register int     hits	= 0;
    register boolean slow	= FALSE;

    /*
     * Process each window in turn, keeping track of whether
     * later redisplay optimizations will be possible.
     */
    for (w = tf->tf_windows; w; w = w->w_next) {
	SetBfp (w->w_buf);

	/* Set up things specific to this buffer/window.
	 */
	tf->tf_tabSize = GetDspTabSize ();

	if (WinLeftOffset (w) < 0)
	    WinLeftOffset (w) = 0;
	tf->tf_leftOffset = WinLeftOffset (w);
	tf->tf_maxCol = VSColumns + WinLeftOffset (w);

	if (bf_cur == hit_bf)
	    hits++;
	slow |= w->w_force;
	{
	    register bufpos ldot;
	    register int    dumpstate = 0;

	    if (w != curWin) {
		/*
		 * Temporarily pretend this window is the current
		 * window, so that we can handle all windows consistently.
		 */
		ldot = dot, SetDot (ToMark (w->w_dot));
	    }
	    if (WinTopModeline (w) && WinHasModeline (w))
		sline++;    /* skip one to be filled by modeline later */

	    /* Figure out which chunk of its associated buffer should be
	     * displayed in the window and copy that chunk into the virtual
	     * screen.  If dot appears in the original chunk, there's no
	     * problem.  If not, try to make it visible, trying to shift
	     * the window as little as possible, with dumpstate recording
	     * increasing degrees of desperation.  The first time around,
	     * we let DumpWin adjust the window start marker to the first
	     * line boundary at or preceding its previous start marker
	     * (this is what DumpWin's third parameter controls).  If
	     * DumpWin says that dot is not visible, we scroll the window
	     * around (by setting w->w_start) and try again and again until
	     * dot becomes visible or we decide we just can't do it.
	     *
	     * If w_force is TRUE, as it will be if the window was just
	     * scrolled by scroll-one-line-up, etc., then we make dot
	     * visible by leaving the window where it is and moving dot so
	     * that it lies within the window.  Otherwise, we make dot
	     * visible by leaving dot where it is and scrolling the window
	     * so that dot lies within it.
	     *
	     * This might be sped up some; DumpWin can be called 2 or 3
	     * times here.
	     */
	    while (dumpstate >= 0 && DumpWin (w, sline, dumpstate == 0)) {
		/* Dot is still not visible. */
		int prefline;	/* gives the line within the window in which
				 * the line containing dot is preferred to lie
				 */

		/* set prefline to some number between zero and the number of
		 * usable lines - 1.  If MD_PREFLINE is negative, it specifies
		 * lines from the end of the window.  If positive, it
		 * specifies lines from the beginning of the window.  If zero,
		 * dot will be placed in the center of the window.
		 */
		{
		    register int h;   /* number of lines available for buffer
				       * text (not counting modeline)
				       */
		    h = BufWinHeight(w);
		    prefline = (int) MD_PREFWINLINE;
		    if (prefline == 0) {
			prefline = (h + 1)/2;
		    } else {
			if (prefline < 0)
			    prefline += h+1;
			if (prefline < 0)
			    prefline = 0;
			if (prefline > h)
			    prefline = h;
		    }
		}
		slow = TRUE;
		if (w->w_force) {
		    /* Leave the window looking at the same part of the buffer
		     * that it had been, and forcibly adjust dot to its
		     * preferred position.  This is done after a next-page,
		     * scroll-one-line-up, etc.
		     */
		    register bufpos ndot, start;

		    start = ToMark (w->w_start);
		    ndot = (dumpstate == 0)
				? ScanLine (start, prefline-1)
				: start;
		    SetDot (ndot);
		    if (w != curWin)
			SetMark (w->w_dot, w->w_buf, dot);
		    if (dumpstate++)
			w->w_force = FALSE;
		} else {
		    register bufpos oldstart, newstart;

		    switch (dumpstate) {
		    case 0:
			/* DumpWin couldn't make dot visible, but we can
			 * scroll the text within the window.  Scroll the
			 * window by scroll-step lines.
			 */
			dumpstate++;
#if	FULL_EMACS
			if (MD_SCROLLSTEP > 0) {
			    register int nlines = (int) MD_SCROLLSTEP;

			    oldstart = ToMark (w->w_start);
			    if (oldstart > dot)
				nlines = -nlines - 1;
			    newstart = ScanLine (oldstart, nlines);
			    if (dot >= newstart)
				break;	/* go try this window start */
			}
#endif
		    case 1:
			/* Either we fell through from above because
			 * scroll-step was zero or because scrolling that much
			 * would put the window start past dot, or DumpWin
			 * said dot is still not visible.
			 */
			/* Try starting the window at height/2 lines before
			 * dot, so that dot has a good chance of being at the
			 * preferred position.
			 */
			newstart = ScanLine (dot, -prefline);
			dumpstate++;
			break;		/* go try this window start */
		    case 2:
			/* Try scrolling up by one line, several times around,
			 * until we run out of lines or we go past dot.
			 */
			oldstart = ToMark (w->w_start);
			newstart = ScanLine (oldstart, 1);
			if (oldstart < newstart && newstart <= dot)
			    break;	/* go try this window start */
		    default:
			/* We're really clutching at straws now -- none of the
			 * other things we tried could make dot visible.  Try
			 * moving the window start up 50 characters for the
			 * next few times around.
			 */
			dumpstate++;
			newstart = ToMark (w->w_start) + 50;
			if (dumpstate > 10)	/* if we haven't by now */
			    dumpstate = -1;	/* we're not going to */
		    case -1:
			break;		/* go try this window start */
		    }
		    /* If our proposed new start position is past dot, give
		     * up, otherwise let DumpWin use it next time around.
		     */
		    if (newstart <= dot)
			SetMark (w->w_start, w->w_buf, (bufpos) newstart);
		    else
			dumpstate = -1;
		}
	    }
	    if (w != curWin)
		SetDot (ldot);
	    w->w_force = FALSE;
	}
	/* Draw the modeline.  If it is to be on top, draw it on the line
	 * before the start of this window's contents (sline was incremented
	 * before the window was drawn).  If it is to be on the bottom, draw
	 * it on the line just before the start of the next window's contents.
	 * We have to draw the modeline now, after the window has been dumped,
	 * even if it is to be on top, because its own contents refer to state
	 * variables that are set when the window is dumped.
	 */
	if (WinHasModeline (w)) {
	    int mline;

	    if (WinTopModeline (w))
		mline = --sline; /* we nudged this earlier to skip top line */
	    else 
		mline = sline + w->w_height - 1;
	    if (tf->tf_redoModes)
		DumpMode (w, mline);
	}
	sline += w->w_height;
    }
    TFSetCantEverOpt (hits > 1 && !tf->tf_quickRD);

    /* It's possible that the original bf_cur wasn't the same as the buffer
     * associated with curWin.  If this is the case, we must restore the
     * original bf_cur.  On the other hand, if we're using the
     * "SetDotToMouse" scheme for mouse positioning, if we entered this
     * function at the behest of move-dot-to-x-y, curWin will have changed,
     * and we want to switch to its associated buffer.  The question of the
     * day is whether it's possible for both circumstance to arise at once.
     * This code is a crock and should be fixed as soon as we determine
     * how.
     */
#if SETDOTTOMOUSE
    SetBfp ((hit_bf != keep_bf) ? keep_bf : curWin->w_buf); /* SetDotToMouse */
#else
    SetBfp (keep_bf);
#endif
    return (slow);
}




/***************************************************************************\
* 									    *
* 		UpdateTextFrame -- incremental screen update		    *
* 									    *
\***************************************************************************/


#define DODSP_DEBUG       FALSE

#if    DODSP_DEBUG
#   define DebugIncr(v)	v++

/* The following are used only by UpdateTextFrame and WDisplayStatistics. */
static long     AllUpdates;	/* Total no. of scrn updates, full or quick */
static long     FullUpdates;	/* Total number of full screen updates      */
static long     MoveOpp;
static long     MoveNxt;

#define DSPSTFMT "%ld updates: %ld full, %ld quick;  %ld move opp, %ld nxts";

/* WDisplayStatistics	used only to debug the display update code.
 */
hidden WiredFunction
WDisplayStatistics ()
{
    Sprintf (Msg_buf, DSPSTFMT, AllUpdates,
		    FullUpdates, AllUpdates - FullUpdates, MoveOpp, MoveNxt);
    message (FALSE, Msg_buf);
    AllUpdates = FullUpdates = MoveOpp = MoveNxt = 0;
    return (0);
}

#else	/* DODSP_DEBUG */
#   define DebugIncr(v)
#endif  /* DODSP_DEBUG */

hidden bufpos DumpBfl ();	/* forward declaration */

/* UpdateTextFrame does an incremental screen update, taking possible
 * shortcuts into account.
 */
visible
UpdateTextFrame (SaveMiniBuf)
int             SaveMiniBuf;
{
    register boolean	SlowUpdate = TRUE;
    register int	DoneMiniString = FALSE;
    register TextFrame *tf = curTextFrame;
    register VScreen *vs = curVScreen;

    tf->tf_gSaveMiniString = SaveMiniBuf;

    DebugIncr (AllUpdates);

    /* If the ministring got wiped but should be re-displayed, restore it:  if
     * the previous one is not supposed to be preserved (i.e., we were called
     * from a command-read or echo), and the ministring is active but empty,
     * reset it to the saved ministring.
     */
    if (!tf->tf_gSaveMiniString && tf->tf_miniString && !*tf->tf_miniString) {
	if (tf->tf_savedMiniString) {				/* {4} */
	    RevertMiniString ();
	}
    }

    /*
     * Constrain the set of potential redisplay optimizations to apply.
     */
    if (DFscreenGarbaged || Emacs_Err
		|| (vs->vs_lastRedisplayPaused && !tf->tf_inMiniBuf)) {
	TFSetCant1WinOpt (TRUE);
	vs->vs_lastRedisplayPaused = FALSE;
    }
    if (tf->tf_cant1WinOpt)
	TFSetCant1LineOpt (TRUE);
    if (tf->tf_cant1LineOpt)
	TFSetRedoModes (TRUE);

    /*
     * See whether a complete update is necessary.  If the one line
     * redisplay optimization is possible, odds are that we can do a
     * fast update, but there are some additional checks required.
     */
    do {
	if (!tf->tf_cant1LineOpt && tf->tf_oneLValid) {
	    register struct marker *m = TFoneLStart;
	    register struct window *w = curWin;

	    /* If there are no visible text lines in this window, behave as if
	     * we did a successful one-line optimized update.
	     */
	    if (BufWinHeight (w) == 0) {
		SlowUpdate = FALSE;
		break; /* out of the enclosing 'do' to do the update */
	    }
	    if (!m->m_modified && m->m_buf == bf_cur) {
		register bufpos n	      = ToMark (m);
		register int    LTFoneLLine = tf->tf_oneLLine;

		if (tf->tf_quickModeRedisplay && !tf->tf_cantMoveOpt) {
		    /*
		     * The line move optimization is still a possibility.
		     * Try to find the line currently containing dot by
		     * examining previously recorded line-start positions.
		     */
		    DebugIncr (MoveOpp);
		    /* LTFoneLLine must stay <= tf->tf_lines */
		    tf->tf_isMode[tf->tf_lines+1] = 1;
		    while (dot < tf->tf_lineStart[LTFoneLLine]
				&& !tf->tf_isMode[LTFoneLLine-1])
			LTFoneLLine--;
		    while (dot >= tf->tf_lineStart[LTFoneLLine+1]
				&& !tf->tf_isMode[LTFoneLLine+1]) {
			LTFoneLLine++;
			DebugIncr (MoveNxt);
		    }
		    n = tf->tf_lineStart[LTFoneLLine];
#if LINENUMBERS
#ifdef SUN_LINKSVC
		    if (mode_cache.md_LineNumbers || mode_cache.md_ShowLinks)
			if (LTFoneLLine != tf->tf_oneLLine || m->m_stime)
			    w->w_DotLineNumber = CalcLineNumber (n);
#else
		    if (mode_cache.md_LineNumbers)
			if (LTFoneLLine != tf->tf_oneLLine || m->m_stime)
			    w->w_DotLineNumber = CalcLineNumber (n);
#endif /* SUN_LINKSVC */
#endif
		    SetMark (tf->tf_oneLStart, bf_cur, n);
		}
#if LINENUMBERS
#ifdef SUN_LINKSVC
		else
		    if ((mode_cache.md_LineNumbers || mode_cache.md_ShowLinks)
			&& m->m_stime)
			w->w_DotLineNumber = CalcLineNumber (n);
#else
		else
		    if (mode_cache.md_LineNumbers && m->m_stime)
			w->w_DotLineNumber = CalcLineNumber (n);
#endif /* SUN_LINKSVC */
#endif

		/* Set window/buffer-specific variables to the settings for
		 * the current window/buffer.  (At this point we aren't
		 * considering any other windows; we may let FullUpd do that,
		 * below, if we decide we can't do the one-line update after
		 * all.)
		 */
		tf->tf_tabSize = GetDspTabSize ();

		if (WinLeftOffset (w) < 0)
		    WinLeftOffset (w) = 0;
		tf->tf_leftOffset = WinLeftOffset (w);
		tf->tf_maxCol = VSColumns + tf->tf_leftOffset;

		tf->tf_oneLLine = LTFoneLLine;
		TFclearline (tf, tf->tf_vscreen, LTFoneLLine);

		/* If we are about to draw the first line of the minibuffer
		 * into the miniwindow, draw the ministring first.  The
		 * DumpBfl below will then draw the first line of the
		 * minibuffer immediately after it.
		 */
		if (tf->tf_miniString && IsMiniWindow (w)) {
		    if (n == 1)	    /* only draw ministring on first line */
			DumpStr (tf->tf_miniString,
				    MAXDSPLINELEN, LTFoneLLine, FALSE);
		    DoneMiniString = TRUE;
		}
#if LINENUMBERS
		w->w_LineNumber = w->w_DotLineNumber - 1;
#endif
		/*
		 * Bring the virtual display image of (our best guess of) the
		 * current line up to date, updating TFlineStart and TFisMode
		 * for the line as well.  If we've guessed wrong about which
		 * line contains dot we detect it here.
		 */
		if (DumpBfl (n, LTFoneLLine, w) < 0 && !tf->tf_lineWrapped) {
		    SlowUpdate = FALSE;
		    break;	/* we made it ! */
		}
		if (!MD_WRAPLONG)
		    SlowUpdate = FALSE;
	    }
	}

	tf->tf_oneLValid = FALSE;

	DebugIncr (FullUpdates);

	/* FullUpd returns TRUE if some window had to be adjusted to look at a
	 * different part of the buffer, or dot had to be moved, so as to make
	 * dot visible
	 */
	if (FullUpd ())
	    SlowUpdate = TRUE;

	DoneMiniString = TRUE;
	TFSetCantMoveOpt (FALSE);
    } while (FALSE); /* lets us use break instead of goto. */

/* update: for your reference only -- from the breaks above. */

    /* If the ministring is active, we have already drawn it if the miniwindow
     * is the current window (i.e., the user is typing into the minibuffer),
     * or if a full update has been done (DumpWin draws it in that case).  If
     * it still hasn't been drawn, do so if it is non-empty or if we aren't
     * supposed to preserve it (i.e., if this is a pre-command update).  Note
     * that the ministring may be empty, which will clear the miniwindow.
     * We don't try to update it if there are no buffer lines visible in the
     * miniwindow (either it's zero lines or it's one modeline).
     */
    if (tf->tf_miniWindow  &&  BufWinHeight (tf->tf_miniWindow) > 0
	    && tf->tf_miniString
	    && (!tf->tf_gSaveMiniString || *tf->tf_miniString)) {
	if (!DoneMiniString) {
	    TFclearline (tf, tf->tf_vscreen, tf->tf_miniWinLine);
	    DumpStr (tf->tf_miniString,
			MAXDSPLINELEN, tf->tf_miniWinLine, FALSE);
	}
	if (tf->tf_savedMiniString) {
	    RevertMiniString ();
	} else if (!tf->tf_gSaveMiniString)
	    tf->tf_miniString = *tf->tf_miniString ? "" : NULL;
    }

    TFSetCant1LineOpt (FALSE);
    TFSetCant1WinOpt (TFcantEverOpt);
    TFSetRedoModes (FALSE);

    if (tf->tf_oneLValid)
	tf->tf_oneLStart->m_stime = 0;

    if (CheckingMouse)
	return;

    /* Having set up the virtual screen, transfer it to the physical display.
     */
    VSrefresh (SlowUpdate);
}

/* update-mini-window causes the current ministring to appear in the
 * miniwindow of the current frame.  It does not affect the rest of the frame.
 */
visible WiredFunction
WUpdateMiniWindow ()
{
    register TextFrame *tf = curTextFrame;
    boolean oldimb;

    /* Set inMiniBuf so that the cursor will sit at the end of the message */
    oldimb		    = tf->tf_inMiniBuf;
    tf->tf_inMiniBuf	    = TRUE;
    tf->tf_gSaveMiniString  = TRUE;

    if (tf->tf_miniWindow  &&  BufWinHeight (tf->tf_miniWindow) > 0
	    && tf->tf_miniString
	    && (!tf->tf_gSaveMiniString || *tf->tf_miniString)) {
	TFclearline (tf, tf->tf_vscreen, tf->tf_miniWinLine);
	DumpStr (tf->tf_miniString,
		    MAXDSPLINELEN, tf->tf_miniWinLine, FALSE);
	if (tf->tf_savedMiniString) {
	    RevertMiniString ();
	} else if (!tf->tf_gSaveMiniString)
	    tf->tf_miniString = *tf->tf_miniString ? "" : NULL;
    }

    /* Having set up the virtual screen, transfer it to the physical display.
     */
    VSrefresh (FALSE);
    tf->tf_inMiniBuf = oldimb;
}

/********************  character rendition  ****************************/

/* RenderCharacter and NextColumn are the only things that know how wide
 * characters are.  They both need to know what column the character is to be
 * considered to lie, to handle characters such as tabs whose width or
 * representation otherwise depends on the column in which they are rendered.
 */

/* RenderCharacter draws the character at the current position on the virtual
 * screen.  Assumes that current column is given by col; it uses this
 * information for characters (such as tab) whose representation or width
 * depend on the current column.  Returns the next unused column, or FAIL if
 * the rendition of the character did not fit between col and maxcol.  If
 * maxcol is zero, always draws the character without returning FAIL.  NOTE:
 * maxcol must be greater than col (except when it is zero).
 */
#if KANJI
    static int Kstate;
#   define IFKANJI(c, col) \
    else if (Kstate) { \
	VSaddch (vs, Kstate); \
	VSaddch (vs, c); \
	col += 2; \
	Kstate = 0; \
	break; \
    } else if (IsKanji (c)) { \
	Kstate = c; \
	if (maxcol && (col + 2) > maxcol) \
	    Kstate = 0; \
	/* don't break; fall through and fail */ \
    } else if (IsKana (c)) { \
	col++; \
	if (!maxcol || col <= maxcol) { \
	    VSaddch (vs, c); \
	    break; \
	} \
    }
#else
#   define IFKANJI(c, col)
#endif /* KANJI */

/* RenderCharacter draws the given character in the given column in the
 * textframe.  It advances col to the column in which the next character
 * should lie, based on the width of this character.  If maxcol is nonzero,
 * and this character would extend past maxcol, it is not drawn and col is set
 * to FAIL.  /
 */
#define RenderCharacter(tf, vs, c, col, maxcol)  for (;;) { \
    if (c == '\t' && tf->tf_tabSize > 0) { \
	/* \
	 * Handle tabs by resetting the cursor to the appropriate column. \
	 */ \
	col = ((col - 1) / tf->tf_tabSize + 1) * tf->tf_tabSize + 1; \
	if (!maxcol || col < maxcol) { \
	    TFmove (tf, 0, col);	    /* 0 -> stay on current line */ \
	    break; \
	} \
    } \
    IFKANJI(c, col) \
    else if (! IsGraphic (c)) { \
	/* \
	 * Convert control and meta characters to graphic representations. \
	 */ \
	if (tf->tf_ctlArrow && (c & 0200) == 0) { \
	    col += 2; \
	    if (!maxcol || col <= maxcol) { \
		VSaddch (vs, '^'); \
		VSaddch (vs, c < 040 ? (c & 037) + 0100 : '?'); \
		break; \
	    } \
	} else { \
	    col += 4; \
	    if (!maxcol || col <= maxcol) { \
		VSaddch (vs, '\\'); \
		VSaddch (vs, ((c >> 6) & 3) + '0'); \
		VSaddch (vs, ((c >> 3) & 7) + '0'); \
		VSaddch (vs, (c & 7) + '0'); \
		break; \
	    } \
	} \
    } else { \
	/* \
	 * Normal characters display as themselves. \
	 */ \
	col++; \
	if (!maxcol || col <= maxcol) { \
	    VSaddch (vs, c); \
	    break; \
	} \
    } \
    col = FAIL; \
    break; \
}

#if RENDERBYTE
/* RenderByte is used in "binary" buffer presentation modes.
 */
hidden int
RenderByte (c, col, maxcol)
{
    static char hd[] = "0123456789ABCDEF";

    col += 3;
    if (maxcol && col > maxcol)
	return (FAIL);
    VSaddch (vs, ' ');
    VSaddch (vs, hd[ ((c >> 4)  & 15) ] );
    VSaddch (vs, hd[ (c	    & 15) ] );
    return (col);
}
#endif


/****************************************************************************\
* 									     *
* 		Mapping buffer characters to screen positions		     *
* 									     *
\****************************************************************************/


/* CalcWinCol is invoked by the CurCol macro when TFcolValid is FALSE to
 * calculate the display column at which the character dot lies.  This does
 * NOT account for wrapped long lines, so it actually returns the column in
 * which dot *would* lie if the frame were infinitely wide so no line wrapped.
 */
visible int
CalcWinCol ()
{
    register TextFrame *tf = curTextFrame;
    register bufpos p = ScanLine (dot, -1);
    register int    col = 1;

    tf->tf_tabSize = GetDspTabSize ();

    while (p < dot) {
	register int   c = CharAt (p);

        NextColumn (tf, c, col);	    /* macro, changes col */

#if KANJI
	if (Is2ByteChar(c))
	    p++;
#endif
	p++;
    }
    tf->tf_dotCol	= col;
    tf->tf_colValid	= TRUE;
    return (col);
}


/* CalcWinLine returns the number of the line in which dot lies in the
 * current window, or zero if dot is not visible in the current window.
 * This *does* account for wrapped lines
 */
hidden int
CalcWinLine ()
{
    register bufpos n = ToMark (curWin->w_start); /* current window top */
    register TextFrame *tf = curTextFrame;
    register int    Horiz = 0;		/* horizontal position */
    register int    winline;		/* line being scanned within window */
    register int    Chr;		/* last char read from buffer */
    int             Height;		/* # display lines in window */
    int             Width;		/* effective # cols in window */

    /* If we are above the top of the window then we aren't visible.
     */
    if (dot < n)
	return (0);		/* It isn't if its before w_start */

    /* Get the row and column dimensions of the window.  The effective line
     * width will be the width of the screen if wrapping long lines, since
     * we are counting the wrapped parts as display lines, and will be
     * infinite if not, since each textual line takes up exactly one
     * display line.  If MD_WRAPLONG is negative, then each display line is
     * exactly -MD_WRAPLONG columns wide.
     */
    Width = (int) (MD_WRAPLONG > 0  ? tf->tf_columns
				    : (MD_WRAPLONG < 0)	? -MD_WRAPLONG
							: 9999);
    Height = BufWinHeight (curWin);

    /* Loop until we have examined all of the lines on the screen or until
     * we are past dot.
     */
    for (winline = 1;    winline <= Height;	winline++) {
	register int Size;

	for (;;) {			/* for each char in display line */
	    if (n >= dot)		/* dot found on screen */
		return (winline);
	    if (n > NumCharacters)	/* dot not visible if reached EOB */
		return (0);

	    Chr = CharAt (n);		/* Fetch next character in buffer */
	    n++;			/* Record the fetch */

	    /* Account for the display width of the character found.
	     */
            Size = Horiz;
	    NextColumn (tf, Chr, Horiz);    /* macro, changes col */
            Size = Horiz - Size;

	    if (EndsTextLine (Chr))
		break;
	    if (Horiz >= Width)
		break;
	}
	/*
	 * We just found effective end-of-line on the screen.  This isn't
	 * quite right, as we are using the size of the character as if it
	 * appeared at the end of the last line, which might not be its size
	 * as it appears at the beginning of this line.  Strictly, we should
	 * do NextColumn again here, but this is faster and most often
	 * correct.
	 */
	Horiz = Size;		/* char just scanned appears at bol */
    }
    return (0);
}


/* MoveDotToXY moves both dot and the text cursor to the character within the
 * buffer corresponding to some absolute screen character position (X,Y)
 * ([1,1] = upper left).
 *
 * Note that UpdateTextFrame does all the real work of calculating what buffer
 * position corresponds to the given XY position.  MoveDotToXY sets TargetX and
 * TargetY to some arbitrary values, and calls DoDsp (which calls
 * UpdateTextFrame) to pretend to refresh the screen.  UpdateTextFrame calls
 * DumpBfl, which sets DotPos and DotWin to the buffer position and window
 * corresponding to the TargetX and TargetY screen position.
 *
 */
visible
MoveDotToXY (x, y)
int x, y;
{
    TargetX	    = x;
    TargetY	    = y;
    DotWin	    = NULLWIN;
    TFSetCant1LineOpt (TRUE);

    CheckingMouse = TRUE;
    DoDsp (TRUE);
    CheckingMouse = FALSE;

    if (DotWin == NULLWIN)
	error (Err_DotNotInBuffer);
    else {
	SetWin (DotWin);
	SetDot (DotPos);
    }
}



/***********************************************************************\
* 								        *
* 		Rendering rows of text on the virtual screen		*
* 								        *
\***********************************************************************/

/* DumpStr draws a given string on the given line of the virtual screen.
 *
 * DumpBfl draws a line from the current buffer on the given line of the
 * virtual screen.
 *
 * DumpWin draws all the lines from the current buffer that map onto the given
 * window.  This is called only from FullUpd.
 */

/* DumpStr dumps the indicated string (with maximum length n) to line l.  It
 * is used to display the ministring contents in the miniwindow;
 * UpdateTextFrame calls it to do this during the one-line optimized update,
 * and DumpWin calls it to display the ministring during the full screen
 * update.  DumpStr is also called by DumpMode (called by FullUpd) to display
 * the modeline during the full screen update.
 */
hidden
DumpStr (s, n, l, highlight)
register char  *s;
int             n, l, highlight;
{
    register TextFrame *tf = curTextFrame;
    register int    col;
    register int    setcurs = (s == tf->tf_miniString) && tf->tf_inMiniBuf;

    col = tf->tf_leftOffset + 1;
    TFmove (tf, l, col);

    if (highlight)
	VSstandout (tf->tf_vscreen);

    while (--n >= 0) {
	register int	c = CharMask (*s++);

	if (c == '\0')
	    break;
#if KANJI
	RenderCharacter (tf, tf->tf_vscreen, c, col, MaxCol);
	if (col < 0) {
	    col = MaxCol;
	    break;
	}
#else /* KANJI */
	RenderCharacter (tf, tf->tf_vscreen, c, col, 0);
#endif
    }
    if (col >= tf->tf_maxCol) {
	TFmove (tf, l, tf->tf_maxCol);
	VSaddch (tf->tf_vscreen, '$');
    }
    if (setcurs)
	TFSetRestCursor (l, col);
}


/* DumpBfl dumps one line from the current buffer starting at character n
 * onto line l; setting the "resting" cursor position if appropriate.  The
 * characters are dumped into the virtual display.  Returns the position of
 * the first character of the next line, or its negative if this line
 * contains dot.
 *
 * If MOUSE is on, as we dump the line onto the virtual screen we watch for
 * our moving across the mouse location.  If encountered, we record its
 * location.  Under the "SetDotToMouse" scheme, we possibly move dot to it
 * as well.  Assumes that TFtabSize and TFleftOffset have been set for the
 * current buffer and window.
 */
hidden bufpos
DumpBfl (n, l, w)
register bufpos n;
int l;
register struct window *w;
{
    register DispChar   c;
    int             misseddot = TRUE;
    register bufpos lim = NumCharacters;
    register TextFrame *tf = curTextFrame;
    register VScreen *vs = tf->tf_vscreen;
    register int    col = VSCurrentColumn (vs);


#if LINENUMBERS || TILDES
    /* If numbufp is non-NULL, its contents will appear at the beginning of
     * the line.  If display-line-numbers is on, the line number is placed
     * in numbufp.  If display-tildes is on, the empty-line character will
     * appear after the last line.
     */
    register char  *numbufp = NULL;
    static char buf[10];
#endif

#ifdef SUN_LINKSVC
    extern int LinkExistsInLine();
#endif

#if LINENUMBERS
    /* If numbering lines, see if this one needs to be numbered */
    if (mode_cache.md_LineNumbers) {
	if (n == 1 || (c = CharAt (n-1), EndsTextLine (c))) {
	    w->w_LineNumber++;
	    if (n <= lim) {
#ifdef SUN_LINKSVC
	      
	      if (mode_cache.md_ShowLinks &&
		  (LinkExistsInLine(w->w_LineNumber, n)))
		Sprintf (buf, "@-%5d\t", w->w_LineNumber);
	      else
		Sprintf (buf, "  %5d\t", w -> w_LineNumber);
#else
		Sprintf (buf, "%5d\t", w -> w_LineNumber);
#endif /* SUN_LINKSVC */
		numbufp = buf;
	    } else {
		numbufp = "\t";		/* special hack for last newline */
	    }
	} else {
	    if (n == FirstCharacter) {	/* special hack for first visible */
		w->w_LineNumber++;
		numbufp = "\t";
	    }
	}
    }
#endif
#ifdef SUN_LINKSVC
    if ((! mode_cache.md_LineNumbers) && mode_cache.md_ShowLinks) {
      w->w_LineNumber++;
      if (LinkExistsInLine(CalcLineNumber(n)))
    	  Sprintf (buf, "@-");
      else
	  Sprintf (buf, "  ");
      numbufp = buf;
     }
#endif
#if TILDES
    if (!numbufp && mode_cache.md_Tildes) {
	if (n > lim/*+1*/ && n != FirstCharacter) {
	    numbufp = buf;
	    *numbufp = mode_cache.md_Tildes;
	    buf[1] = '\0';
	}
    }
#endif

    if (WinIsInverse (w))
	VSstandout (vs);

    tf->tf_isMode[l] = FALSE;
    tf->tf_lineStart[l] = n;

    /* Examine successive characters from the buffer until reaching eob,
     * eol or the right edge of virtual screen when wrapping lines.  Long
     * unwrapped lines are completely scanned, even though their trailing
     * portions don't show in the virtual screen image.
     */
    for (;;) {
#if LINENUMBERS || TILDES
	if (numbufp) {
	    c = CharMask (*numbufp++);
	    if (c == '\0')
		numbufp = NULL;
	    else
		goto HaveChar;
	}
#endif
	if (n == dot) {
	    if (w == curWin && (!tf->tf_gSaveMiniString || !tf->tf_inMiniBuf)) {
		DotX = col;
		DotY = l;
		TFSetRestCursor (l, col);
		tf->tf_dotCol = col;
#if LINENUMBERS
		tf->tf_colValid = !mode_cache.md_LineNumbers;
		w->w_DotLineNumber = w->w_LineNumber;
#else
		tf->tf_colValid = TRUE;
#endif
	    }
	    misseddot = FALSE;
	}

	/* See whether we've landed on the mouse's location.
	 * If so, stash its buffer position away.
	 */
	MOUSECHECK (col, l, w, (n > FirstCharacter)  ? n - 1 
						     : FirstCharacter, FALSE);
	/* If we're past the end of the buffer, pretend character is a
	 * newline to mark the end of the line.
	 */
	if (n > lim) {
	    n++;
	    c = EOLchar;
	    break;
	}

	c = CharMask (CharAt (n));

	n++;
#   if LINENUMBERS || TILDES
HaveChar:
#   endif
	/* Draw the character, unless it won't fit on this display line.
	 * The setting of wrap-long-lines determines what constitutes
	 * "fitting on the line."  If wrap-long-lines is 0, then all
	 * characters will fit on the line; newline is not rendered but
	 * ends the current display line.  If wrap-long-lines is 1, then
	 * the line ends as soon as a character, were it to be drawn there,
	 * would have extended past the right edge of the window (TFmaxCol);
	 * the next display line will begin with that character; newline
	 * also ends the line but is not rendered itself.  Finally, if
	 * wrap-long-lines is negative, its absolute value is taken to be
	 * the maximum permissible display column at which characters the
	 * line is ended; the next display line will begin with the
	 * character which first would have extended past the edge;
	 * Newlines are rendered as ^J (octal \012).
	 */
	if (EndsTextLine (c) && MD_WRAPLONG >= 0)
	    break;		/* stop on end of line if MD_WRAPLONG >= 0*/
	{
	    register int maxcol = 0;

	    if (MD_WRAPLONG > 0) {
		maxcol = tf->tf_maxCol;
	    } else if (MD_WRAPLONG < 0) {
		maxcol = (int) -MD_WRAPLONG;
	    }
	    RenderCharacter (tf, vs, c, col, maxcol);
	}
	if (col < 0) {	    /* optimize -mg 12-Jun-89 */
	    n--;
	    break;
	}
    }

    /* Check for mouse position at or past end of line or buffer.
     * BEWARE that col may be equal to FAIL due to RenderCharacter...
     */
    MOUSECHECK (col, l, w, (n <= lim + 1) ? n - 1 : lim + 1, TRUE);
    tf->tf_lineWrapped = FALSE;
    if (col > tf->tf_maxCol || !EndsTextLine (c)) {
	TFmove (tf, l, tf->tf_maxCol);
	VSaddch (vs, MD_WRAPLONG > 0 ? '\\' : '$');
	if (MD_WRAPLONG)
	    tf->tf_lineWrapped = TRUE;
    }
    tf->tf_lineStart[l + 1] = n;
    return (misseddot ? n : -n);
}


/* DumpWin dumps the text from the indicated window on the indicated line; the
 * current buffer must be the one tied to this window.  This is called by
 * FullUpd for each window when a full redisplay of the current frame is
 * required.  Returns TRUE if dot lies outside the window, FALSE if dot is
 * visible in the current window.
 *
 * As a side effect, TFfirstVisible and TFlastVisible are set; these are used
 * for modeline flags.
 */
hidden boolean
DumpWin (Window, Line, CanMove)
register struct window *Window;
register int    Line;
boolean		CanMove;
{
    register int    linesleft = BufWinHeight (Window);
    register bufpos n = ToMark (Window->w_start);
    boolean         misseddot = TRUE;
    int             DoClear = FALSE;
    register TextFrame *tf = curTextFrame;
    register VScreen *vs = curVScreen;

    /* Set things up that are specific to this buffer/window */
    tf->tf_tabSize = GetDspTabSize ();
    tf->tf_leftOffset = WinLeftOffset (Window);

    tf->tf_firstVisible = n <= FirstCharacter;

    if (CanMove) {
	register boolean NotLineStart;
	/*
	 * Adjust the beginning of the text to be dumped to the first
	 * line boundary at or preceding the requested spot.
	 */
	NotLineStart = FALSE;
	if (!tf->tf_firstVisible) {
	    register char c = CharAt (n - 1);
	    NotLineStart = !EndsTextLine (c);
	}
	if (NotLineStart || n < FirstCharacter) {
	    n = n < FirstCharacter ? FirstCharacter : ScanLine (n, -1);
	    SetMark (Window->w_start, Window->w_buf, n);
	}
    }
#if LINENUMBERS
    if (mode_cache.md_LineNumbers) {
	if (Window->w_start->m_stime) {
	    Window->w_start->m_stime = 0;
	    Window->w_TopLineNumber = CalcLineNumber (n) - 1;
	}
	Window->w_LineNumber = Window->w_TopLineNumber;
    }
#endif

    /* If the window has no space for text, we assume that it is one line high
     * and that only its modeline will appear.  Arrange that the cursor will
     * appear at the beginning of the modeline in between updates if this is
     * the current window and the cursor is not supposed to appear after the
     * ministring.
     */
    if (linesleft == 0) {
	if (Window == curWin
		&& (!tf->tf_gSaveMiniString || !tf->tf_inMiniBuf))
	    TFSetRestCursor (Line, 1);
	return (0);		/* pretend dot was visible */
    }

    /* We handle the first line of the window specially.  If this is the
     * miniwindow, note the line on which it starts.  If we are to preserve
     * the contents of the miniwindow, and the ministring is inactive or
     * empty, return from DumpWin.  Otherwise, if we are not supposed to
     * preserve the existing ministring, and the ministring is active and
     * non-empty, draw it:  clear its line, then draw the first line (if it is
     * visible).  If it is empty, clear the remaining lines on the screen,
     * otherwise fall through and let the loop below draw the rest of the
     * minibuffer lines.
     */
    if (IsMiniWindow (Window)) {
	tf->tf_miniWinLine = Line;
	if (tf->tf_gSaveMiniString 
		&& !(tf->tf_miniString && *tf->tf_miniString))
	    return (0);
	TFclearline (tf, vs, Line);
	if (tf->tf_miniString) {
	    if (n == 1)	    /* only draw ministring on first line */
		DumpStr (tf->tf_miniString, MAXDSPLINELEN, Line, FALSE);
	    /* Don't clear the miniwindow if the ministring is empty. */
	    if (*tf->tf_miniString == '\0') {
		while (--linesleft > 0)
		    TFclearline (tf, vs, ++Line);
		return (0);
	    }
	}
    } else
	TFclearline (tf, vs, Line); /* clear the first line of the window */

    while (--linesleft >= 0) {
	register bufpos next;
	
	if (DoClear) {	    /* if we're not drawing the rest of the first line
			     * of the miniwindow
			     */
	    TFclearline (tf, vs, Line);
	}
	DoClear = TRUE;

	next = DumpBfl (n, Line++, Window);
#if INVISLINES
	if (LineIsInvisible (n)) {
	    Line--;
	    linesleft++;
	    TFclearline (tf, vs, Line);
	}
#endif
	if (next < 0) {
	    /*
	     * Dot lies within this line.
	     */
	    if (Window == curWin && !LineIsInvisible (n)) {
		/*
		 * Stash away information for later use when
		 * performing the one line redisplay optimization.
		 */
		SetMark (tf->tf_oneLStart, bf_cur,
			 (bufpos) (tf->tf_lineWrapped ? (bufpos) 1 : n));
		tf->tf_oneLValid = !tf->tf_lineWrapped;
		tf->tf_oneLLine = Line - 1;
	    }
	    next = -next;
	    misseddot = FALSE;
	}
	n = next;
    }
    tf->tf_lastVisible = n >= NumCharacters;
    return (misseddot);
}

#if INVISLINES

/* LineIsInvisible returns TRUE if the line beginning at pos in the current
 * buffer is not to be displayed.  The line is invisible if:
 *
 *	its indentation is greater that CollapseColumn
 *	the buffer is collapsed (CollapseColumn < VSLines) and the line is
 *	    blank
 *	InvisChar is positive and the line begins with it
 *	InvisChar is negative and the line doesn't begin with it
 */
visible boolean
LineIsInvisible (pos)
bufpos pos;
{
    register int CollapseColumn;
    register int InvisChar;
    register int c;
    extern int CurIndent ();		    /* in columns.c */

    if (pos > NumCharacters)
	return (FALSE);

    CollapseColumn  = mode_cache.md_CollapseColumn;
    InvisChar	    = mode_cache.md_InvisChar;
    c = CharAt(pos) & 0xff;

    if (CurIndent (pos) >= CollapseColumn)
	return (TRUE);
    if (CollapseColumn < TFcolumns && EndsTextLine (c))
	return (TRUE);
    if (InvisChar > 0 && (c == InvisChar))
	return (TRUE);
    if (InvisChar < 0 && (c != -InvisChar))
	return (TRUE);
    return (FALSE);
}

#endif	/* INVISLINES */


/***********************************************************************\
* 								        *
*			Modeline presentation				*
* 								        *
\***********************************************************************/

/* DumpMode dumps the mode line for window w on line l.  Assumes the
 * current buffer is the one associated with window w.
 */
hidden
DumpMode (w, l)
register struct window *w;
int             l;
{
    char            lbuf[MAXDSPLINELEN + 1];

    MOUSECHECK (1, l, w, ToMark (w->w_dot), TRUE);
    TFisMode[l] = TRUE;

    ModeLine (lbuf, sizeof(lbuf) - 1, w);

    /* write the the (possibly highlighted) mode line to the virtual screen */
    DumpStr (lbuf, MAXDSPLINELEN, l, WinInverseModeline (w));
}


visible boolean
LineIsModeline (linenum)
int linenum;
{
    if (linenum < 1 || linenum > TFlines)
	return (FALSE);
    return (TFisMode[linenum]);
}

#if 0
visible
RedoModeLines ()
{
    register BUFFER *keep_bf = bf_cur;
    register struct window *w = TFwindows;
    register int    sline = 1;

    if (!IsTrmStarted (curTrm))
	return;
    while (w) {
	SetBfp (w->w_buf);
	DumpMode (w, (sline += w->w_height) - 1);
	w = w->w_next;
    }
    VSrefresh (FALSE);
    SetBfp (keep_bf);
    TFSetRedoModes (FALSE);
}
#endif


/*****************************************************************************\
* 									      *
* 			      Wired Functions				      *
* 									      *
\*****************************************************************************/

/* WMoveDotToXY moves both the text cursor and dot to the buffer and character
 * corresponding to some absolute screen character position (X,Y) ([1,1] =
 * upper left).
 */
hidden WiredFunction
WMoveDotToXY ()
{
    int x, y;

    x = getnum ("X coordinate: ");
    if (!Emacs_Err)
	y = getnum ("Y coordinate: ");

    if (!Emacs_Err)
	MoveDotToXY (x, y);
    return (0);
}

/* update-dot-x-y recomputes the values returned by get-dot-x and get-dot-y to
 * guarantee that they will be valid in case dot has changed since the last
 * frame update.
 */
hidden WiredFunction
WUpdateDotXY ()
{
    DotX = DotY = -1;

    CheckingMouse = TRUE;
    DoDsp (TRUE);
    CheckingMouse = FALSE;
    return (0);
}

IntFunc (WGetDotX,  DotX);
IntFunc (WGetDotY,  DotY);

/* dot-is-visible returns the line within the current window in which dot
 * lies, or zero if it is not visible in the current window.
 */
hidden WiredFunction
WDotIsVisible ()
{
    SetResultInteger (CalcWinLine ());
    return (0);
}

/* window-line-widths returns a string describing the line widths in the
 * current window.  This gives the widths of the physical screen lines, NOT
 * the widths of the textual lines in the buffer.
 *
 * The format is:
 *
 *	<top> [<width> ...]
 *
 * Where <top> is the row of the window's top line (1 based), and the <width>
 * list gives the number of character in each line plus one, with 0 for lines
 * past the end of the buffer.  This is intended for use by terminal support
 * modules, for example, to support NeWS selection efficiently,
 */
hidden WiredFunction
WWindowLineWidths ()
{
    register struct window *w;
    int line = 1, top, bottom;
    register char *lws, *lwp;

    for (w = TFwindows; w; w = w->w_next) {
	if (w == TFcurWin)
	    break;
	line += w->w_height;
    }
    DoMalloc (lws, (char *), 4 * w->w_height + 8,
	      return (FAIL), "WWindowLineWidths");

    top = line;
    if  (WinHasModeline(w) && WinTopModeline(w))
      top++;
    bottom = top + w->w_height - 1;
    if (WinHasModeline(w))
      bottom--;

    lwp = lws;
    Sprintf (lwp, "%d [ ", top);
    while (*++lwp)
	continue;

    VSGetLineWidths (lwp, top, bottom);
    Strcat (lwp, "]");

    SetResultString (lws, FREE);
    return (0);
}

WiredFunction
WCanOneLineOpt ()
{
    TFcant1LineOpt = FALSE;
    return (0);
}


/***********************************************************************\
* 								        *
* 			  Frame object management		        *
* 								        *
\***********************************************************************/

/* There is always a current text frame for use by functions that depend on
 * some aspect of the view image of the buffer, such as column-oriented text
 * editor functions.  When there is an active terminal connected to the
 * session, the current text frame is one of the frames connected to some
 * terminal.  When there is no active terminal, however, there are no real
 * active frames either, so we must provide a "fake" frame somehow.  We do
 * this by keeping enough remnants of a text frame around, so that it can
 * become the current frame when no real active frames are available.  This
 * "skeleton" or "zombie" frame is exactly like an active text frame except
 * that it does not have a VScreen or other display-related things set up in
 * it.  The zombie frame appears to be 24 lines by 80 characters, and to have
 * a font that can display all the printable ASCII characters.
 * 
 * Thus, the first frame created in a session is kept around forever,
 * even when there is no active terminal, so that there will always be a
 * current frame.  When DestroyTextFrame is called on frame 0, it destroys the
 * frame's VScreen and parent Trm, but leaves it in the list of Frames where
 * it may be chosen as current frame should there be no other suitable one.
 */

/* All of these functions expect to be invoked while the Frame's parent Trm is
 * the current Trm, except SwitchFrame, which switches to the parent Trm
 * first.
 */


/* NewTextFrame creates a frame on the terminal whose index is given.  It
 * returns the global frame index of the newly created frame, or FAIL if the
 * frame could not be created.  If parentTrm is FAIL, creates a zombie frame
 * with no display (i.e., no VScreen or other terminal-related things).
 */
visible FrameIndex
NewTextFrame (parentTrm)
{
    register TextFrame *tf;

    if (NewFrame (parentTrm, DF_TEXT, sizeof (TextFrame)) < 0)
	return (FAIL);

    tf = curTextFrame;
    if (parentTrm == FAIL) {
	tf->tf_lines = 24;	    /* fake a size for the zombie textframe */
	tf->tf_columns = 80;
    } else {
	Trm *trm = Trms[parentTrm];

	tf->tf_lines = trm->t_lines;
	tf->tf_columns = trm->t_columns;

	/* Create a virtual screen in which to draw text.
	 */
	tf->tf_vscreen = NewVScreen (curFrameIndex); 
    }
    tf->tf_colValid	= FALSE;
    tf->tf_isMode[0]	= TRUE;
    tf->tf_oneLStart	= NewMark ();
    tf->tf_oneLValid	= FALSE;
    tf->tf_inMiniBuf	= FALSE;
    tf->tf_miniString	= NULL;
    tf->tf_savedMiniString = NULL;
    tf->tf_miniBuffer	= NULL;

    InitWin (tf);		/* Creates panes within this TextFrame for the
				 * current buffer and for the typein window.
				 * This must be called after InitBf has set up
				 * "main".
				 */
    return (curFrameIndex);
}

/* DestroyTextFrame releases storage used by the frame object.  This must be
 * done after SuspendTextFrame.
 */
DestroyTextFrame (fi)
FrameIndex fi;
{
    register TextFrame *tf  = textFrames[fi];

    /* Quickly destroy all the frame's windows.
     */
    DelFrameWindows (tf->tf_windows);
    tf->tf_windows = NULL;

    /* For now we don't delete the minibuffer, because that causes
     * DelWinAssocWithBuf to be called, which calls StepFrame to step
     * through the list of frames; that gets us to the partially-destroyed
     * frame, and core dumps.  To fix this, we should associate the
     * minibuffer with the generic DspFrame class, not just DspTextFrames,
     * and have DestroyFrame delete the minibuffer after the frame has been
     * completely destroyed and removed from the frame list.
     */
#if 0
    if (tf->tf_miniBuffer) {
	struct buffer *b = tf->tf_miniBuffer;

	/* First we set the frame's minibuffer to NULL so DelBuf will delete
	 * it.  DelBuf will call DelBufFrameWindows, but that will do
	 * nothing as we have deleted all the frame's windows.
	 */
	tf->tf_miniBuffer = NULL;
	DelBuf (b);
    }
#endif
    if (tf->tf_vscreen) {
	DestroyVScreen (tf->tf_vscreen);
	tf->tf_vscreen = NULL;
    }
}

SuspendTextFrame (fi)
FrameIndex fi;
{
    register TextFrame *tf  = textFrames[fi];
    register Trm *trm	    = curTrm;

    if (trm && trm->t_termStarted && !trm->t_termAborted) {
	(void) (*trm->t_SetScrollRegion) (0);
	(*trm->t_topos) (tf->tf_lines, 1);	    /* move to last line. */
	(*trm->t_wipeline) (FALSE, tf->tf_columns); /* clear that line. */
    }
    SuspendVScreen (tf->tf_vscreen);
}

ResumeTextFrame (fi)
FrameIndex fi;
{
    register TextFrame *tf = textFrames[fi];

    ResumeVScreen (tf->tf_vscreen);
}

SwitchTextFrame (fi)
FrameIndex fi;
{
    TextFrame *tf = textFrames[fi];

    SwitchVScreen (tf->tf_vscreen);   /* NULL -> no current VScreen */
    /* NOTE:  This assumes that curFrame has already been set to the new frame
     * (SwitchFrame in fact sets it before calling us), because SetWin sets
     * curFrame->tf_curWin.
     */
    SetWin (tf->tf_curWin);
}

/***********************************************************************\
* 								        *
* 			  module initialization			        *
* 								        *
\***********************************************************************/


InitTextFrame ()
{
    /* create the zombie root text frame so that there will be a current frame
     * for view-related functions (e.g.  column-oriented functions) even when
     * there is no active terminal on the session.
     */
    (void) NewTextFrame (FAIL);	    /* parentTrm == FAIL -> do zombie root */
}

visible
SymsOfTextFrame ()
{
    SymsOfFont ();

    TFctlArrow = FALSE;
    DefIntVar ("ctlchar-with-^",		&TFctlArrow);

#   if INVISLINES
    TFskipInvisibleLines = FALSE;
    DefIntVar ("skip-invisible-lines",		&TFskipInvisibleLines);
#   endif

#   if    DODSP_DEBUG
    DefOperator ("display-statistics",	WDisplayStatistics);
#   endif

    TFquickRD		    = FALSE;
    TFquickModeRedisplay    = FALSE;

    DefIntVar ("quick-redisplay",	&TFquickRD);
    DefIntVar ("quick-mode-redisplay",	&TFquickModeRedisplay);

    DefOperator ("can-one-line-opt",	WCanOneLineOpt);
    DefOperator ("dot-is-visible",	WDotIsVisible);
    DefOperator ("move-dot-to-x-y",	WMoveDotToXY);
    DefOperator ("update-dot-x-y",	WUpdateDotXY);
    DefOperator ("get-dot-x",		WGetDotX);
    DefOperator ("get-dot-y",		WGetDotY);
    DefOperator ("window-line-widths",	WWindowLineWidths);
    DefOperator ("update-mini-window",	WUpdateMiniWindow);
}
