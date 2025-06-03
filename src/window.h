/* window.h	window manipulation primitives structures
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Windows are organized as a doubly linked list.
 * Each window has its own value of 'dot' and is tied to some buffer.
 *
 * Files that must be included before this file:
 *	"buffer.h"	only for LINENUMBERS
 *
 * This file uses pointers to structures defined in:
 *	"marker.h"	MARKER
 *	"buffer.h"	BUFFER
 */
#ifndef WindowH
#define WindowH

#include "buffer.h"		/* for LINENUMBERS */

/* This is the structure that defines a pane within a TextFrame.
 */
struct window {
    struct window  *w_next;	/* next window */
    struct window  *w_prev;	/* preceding window */

    int             w_height;	/* no.  of lines ; includes space for the mode
				 * line
				 */
    int		    w_minHeight;    /* minimum height */

    int             w_width;	    /* characters wide */

    int		    w_flags;	/* window-manager flags */

    struct buffer  *w_buf;	/* buffer tied to this window */

    long            w_lastuse;	/* sequence counter for LRU window finding */
    struct marker  *w_start;	/* start char pos in the tied buffer of the
				 * display
				 */
    int             w_force;	/* TRUE iff the value of w_start MUST be used
				 * on the next redisplay.  Normally, dot is
				 * made visible by scrolling the window so
				 * that dot lies within it, without moving dot
				 * within the buffer.  Commands that scroll
				 * the window can set w_force TRUE, so that
				 * the window will stay where it is, and dot
				 * will be moved into it if necessary.
				 */
#if LINENUMBERS
    int w_LineNumber;		/* used by text view if line numbers are on in
				 * this window
				 */
    int w_TopLineNumber;	/* line number of w->w_start */
    int w_DotLineNumber;	/* line number of line containing dot */
#endif

    /* The following are window-specific view variables.  Their values are
     * initially set from defaults that are specific to each buffer.  Setting
     * a buffer's default view variables controls how the buffer will look
     * each time it is newly presented in a window.
     */
    struct marker  *w_dot;	/* value of "dot" for this buffer.  Set from
				 * b_EphemeralDot in the buffer when it is
				 * first tied to the window.
				 */
    char            w_ModeString[MAXMDSTRLEN];	/* The commentary string that
						 * appears in the modeline of
						 * each window
						 */
    char            w_ModeFormat[MAXMDFMTLEN];	/* The format of the mode line
						 * for this buffer
						 */

    bufpos          w_HeadClip;     /* The number of characters clipped off
				     * the head of the buffer by
				     * restrict-region +1
				     */
    bufpos          w_TailClip;     /* The number of characters clipped off
				     * the tail of the buffer by
				     * restrict-region
				     */
    int		    w_leftoffset;   /* columns to skip on left edge */

    struct keymap  *w_keys;	    /* Keys bound locally to this window */
};

#define	NULLWIN	    ((struct window *) NULL)

/* Window flag bits, stored in winflags
 */
#define	    WF_frozen		1	/* resist resize and takeover */
#define	    WF_guarded		2	/* resist trespass */
#define	    WF_inverse		4	/* inverse-video entire buffer */
#define	    WF_nomodeline	8	/* don't display modeline */
#define	    WF_topmodeline	16	/* show modeline on top */
#define	    WF_noinvmodeline	32	/* don't inverse-video modeline */

#define	    WinFlags(w)		    ((w)->w_flags)

#define	    WinIsFrozen(w)	    (!ForceThawWindows && \
					(WinFlags (w) & WF_frozen))
#define	    WinIsGuarded(w)	    (WinFlags (w) & WF_guarded)
#define	    WinIsInverse(w)	    (WinFlags (w) & WF_inverse)
#define	    WinHasModeline(w)	    (!(WinFlags (w) & WF_nomodeline))
#define	    WinTopModeline(w)	    (WinFlags (w) & WF_topmodeline)
#define	    WinInverseModeline(w)   !(WinFlags (w) & WF_noinvmodeline)

#define	    WinLeftOffset(w)	    ((w)->w_leftoffset)

/*#define   WinIsTop(w)		    ((w)->w_prev == NULLWIN)*/
/*#define   WinIsBottom(w)	    ((w)->w_next->w_next == NULLWIN)*/

#define	    IsMiniWindow(w)	    ((w) == TFminiWindow)
#define	    WinIsTop(w)	\
    (((w)->w_prev == NULLWIN)  ||  ((w)->w_prev && IsMiniWindow((w)->w_prev)))
#define	    WinIsBottom(w) \
    (((w)->w_next == NULLWIN)  ||  ((w)->w_next && IsMiniWindow((w)->w_next)))

#define	    WinOffLimits(w)	((IsMiniWindow (w) && !TypeinActive ())\
				 || WinIsGuarded (w))
#define	    BufWinHeight(w)	((w)->w_height - (WinHasModeline (w) ? 1 : 0))
#define	    MinWinHeight(w)	((w)->w_minHeight)

/* ToWindowBuffer switches to the buffer associated with the given window if
 * it is not already the current buffer.
 */
#define	ToWindowBuffer(w)   if ((w)->w_buf != bf_cur) SetBfp ((w)->w_buf)


/* WinDot returns the value of dot for the given window.
 */
#define WinDot(w)	((w) == curWin ? dot : ToMark ((w)->w_dot))


/***************************************************************************\
*									    *
* 		 Saving and restoring window configuration		    *
*									    *
\***************************************************************************/

/* windowsave	saves enough info to reconstruct the window
 */
struct windowsave {
    int             ws_height;	/* no. lines; includes space for mode line */
    int             ws_width;	/* no. of characters wide. */
    int		    ws_flags;	/* window-manager flags */
    int		    ws_leftoffset;  /* left-offset */
    struct marker  *ws_dot;	/* value of "dot" for this buffer */
    struct marker  *ws_mark;	/* marker of current buffer */
    struct marker  *ws_start;	/* start char pos in the buffer */
    struct buffer  *ws_buf;	/* buffer tied to this window */
};

#define MAXSAVEDWINDOWS 15

/* screensave saves enough info to restore the state of the screen
 * (the configuration of windows, and which one is the current window).
 */
struct screensave {
    int ss_height;			/* height of screen (sum of window
					 * heights)
					 */
    int ss_current;			/* index into ss_wins of entry for
					 * current window
					 */
    int	ss_miniWindow;			/* index into ss_wins of entry for
					 * miniwindow
					 */
    struct windowsave ss_wins[MAXSAVEDWINDOWS];	/* info on each window */
};


extern boolean	ForceThawWindows;   /* TRUE to allow even frozen windows to be
				     * deleted, split, and chosen for LRU
				     */

extern struct window *TopUnGuardedWin ();
extern struct window *SplitLargestWin ();
extern struct window *curWin;

#endif  /* WindowH */
