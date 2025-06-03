/* D.term/TrmIRIS.c	terminal control module for Silicon Graphics Iris
 *
 * This driver allows Emacs to run in a graphics port on the Silicon
 * Graphics IRIS workstation.  It will work inside or outside of the mex
 * window manager.
 *
 * Notes as of 12-May-88 (mg):
 *
 * Mouse events are not read properly; this may have to do with the debugger.
 *
 * The ALT keys are ignored on the extended keyboard.  They are supposed to
 * act as meta keys.
 * 
 * Multiple font support needs to be filled out.
 *
 * Mouse cursor position still cannot be set by SGMouseCursorToXY.
 *
 * The driver setup function (TrmIRIS) needs to be taught a better way to
 * decide if it should go ahead and use the bitmap, or whether to return
 * failure and let the terminfo driver take over.  The bitmap should only be
 * used if the user is actually sitting in front of it, and is not just
 * rlogin'ed remotely.  This should still allow Emacs to be started from a gsh
 * window, however.
 */

#include "config.h"
#include "defs.h"		/* before stdio so NULL is defined */

#define DEBUGLOG TRUE	/* uncomment to enable debug logging */
#include "debuglog.h"

#define DEVQUEUE	TRUE	/* use /dev/queue for input pending */

#if MACH_MIPS
#   define FONTDIR		"/usr/lib/gl/fonts/"
#else
#   define FONTDIR		"/usr/lib/gl2/fonts/"
#endif

#define Dfl_font_name	"iris9.fnt"

#define MENU	    TRUE


#if MACH_SGI
#include <stdio.h>
#include "SysSignal.h"
#include "emalloc.h"

/* gl.h defines select as the graphics library compatibility function
 * (type void) which conflicts with its real definition (type int).
 * This crock is to keep gl.h from declaring select to be void and offending
 * the compiler when we try to use its return value is SGselect.
 */
#define select SelectTurd
#   include <gl.h>
#undef select
#include <device.h>

#if MENU
#   include "messages.h"
#   include "buffer.h"

    hidden SysIntVar   MenuSelectionNumber;
#endif

#include "Trm.h"
#include "event.h"		/* for InputEvent, EC_* */
#include "exob.h"


/***********************************************************************\
* 								        *
* 		Frame parent to client coordinate mappings	        *
* 								        *
\***********************************************************************/

/**********  character grid related variables and macros  **************/

#define ChrCurX	    TTcurX	/* use globals in Trm.c */
#define ChrCurY	    TTcurY

/* pixels width, height to character width and height
 */
#define PtoCX(sx) (((sx) - 2 * SGlrMargin) / FNcharWidth)
#define PtoCY(sy) (((sy) - 2 * SGtbMargin) / FNcharHeight)

/* character grid width, height to pixels
 */
#define CtoPX(cx) ((cx) * FNcharWidth)
#define CtoPY(cy) ((cy) * FNcharHeight)

/* character grid x,y [(1,1) origin] -> pixel [(0,0) origin] screen coords
 */

/* The graphics coords are lower-left origin rather than upper-left so we
 * subtract our pixel Y values from the screen height.  In doing so, we are
 * effectively changing our reference from the tops of the character cells in
 * each line to their bottom lines.  This implicitly adds the height of one
 * line to the pixel address, which automatically translates the y-ordinate of
 * the (0,0)-based pixel to the (1,1)-based character system.  We still have
 * to explicitly translate the X coordinate.
 */

#define CtoSX(cx) (SGlrMargin + CtoPX((cx)-1))
#define CtoSY(cy) (SGframeHeight - (SGtbMargin + CtoPY((cy))))

/* pixel screen coords to character grid
 */
#define StoCX(sx)  ((((sx) - SGlrMargin) / FNcharWidth) + 1)
#define StoCY(sy)  ((((SGframeHeight - (sy)) - SGtbMargin) / FNcharHeight) + 1)



/***************************************************************************\
*									    *
* 		    Frame and terminal data structures			    *
*									    *
\***************************************************************************/

typedef struct SGFrame {

    FrameIndex  sf_globalFrameID;	/* the global frame ID of the display
					 * frame associated with this Trm.
					 * This number is unique among all
					 * frames of all Trms.
					 */
    long	sf_frameID;		/* the ID of this frame as returned
					 * by winopen, and given to winset
					 */
    boolean	sf_cursorState;		/* text cursor visible or not */

    /* pixel grid related variables
     */
    int		sf_lrMargin;
    int		sf_tbMargin;

    int		sf_lastWidth;
    int		sf_lastHeight;

    int		sf_frameX;
    int		sf_frameY;
    int		sf_frameWidth;
    int		sf_frameHeight;

    int		sf_iconX;
    int		sf_iconY;
    int		sf_iconWidth;
    int		sf_iconHeight;

} SGFrame;

hidden SGFrame *SGcurFrame;

#define CURSGF	SGcurFrame->

#define SGglobalFrameID		(CURSGF	sf_globalFrameID)
#define SGframeID		(CURSGF	sf_frameID)
#define SGcursorState		(CURSGF sf_cursorState)
#define SGlrMargin		(CURSGF sf_lrMargin)
#define SGtbMargin		(CURSGF sf_tbMargin)
#define SGframeX		(CURSGF sf_frameX)
#define SGframeY		(CURSGF sf_frameY)
#define SGframeWidth		(CURSGF sf_frameWidth)
#define SGframeHeight		(CURSGF sf_frameHeight)
#define SGlastWidth		(CURSGF sf_lastWidth)
#define SGlastHeight		(CURSGF sf_lastHeight)

#define SGiconX			(CURSGF sf_iconX)
#define SGiconY			(CURSGF sf_iconY)
#define SGiconWidth		(CURSGF sf_iconWidth)
#define SGiconHeight		(CURSGF sf_iconHeight)



typedef struct SGTrm {
    SGFrame    *st_frames[MAXFRAMES];	/* Here we keep only the addresses of
					 * the frames we create on this
					 * terminal (server).  We do no range
					 * checking on the frame indices,
					 * assuming instead that the functions
					 * that call us will never give us an
					 * out-of-range index.
					 */
    boolean	st_detachHappened;
    boolean	st_commandEventPending;
    FrameIndex	st_focusFrame;

    /* Default frame parameters.  These pass for the frame prototype
     * for now.
     */
     long	st_defaultX;
     long	st_defaultY;
     long	st_defaultWidth;
     long	st_defaultHeight;
} SGTrm;


hidden SGTrm *SGcurTrm;

#define CURSGT	SGcurTrm->

#define SGdetachHappened	(CURSGT st_detachHappened)	
#define SGcommandEventPending	(CURSGT st_commandEventPending)
#define SGfocusFrame		(CURSGT st_focusFrame)
#define SGframes		(CURSGT st_frames)

#define	SGdefaultX		(CURSGT st_defaultX)
#define	SGdefaultY		(CURSGT st_defaultY)
#define	SGdefaultWidth		(CURSGT st_defaultWidth)
#define	SGdefaultHeight		(CURSGT st_defaultHeight)

/***************************************************************************\
* 									    *
*				Terminal management			    *
* 									    *
\***************************************************************************/

/* Here we keep only the addresses of the SGTrms we create.  We do no range
 * checking on the Trm indices, assuming instead that the functions that
 * call us will never give us an out-of-range index.
 */
hidden SGTrm *SGTrms[MAXTERMS];


hidden
SGCreateTrm (ti)
TrmIndex ti;
{
    TTinWindowMgr	= ismex ();

    if (SGTrms[ti])
	return (ti);

    DoMalloc (SGcurTrm, (SGTrm *), sizeof(SGTrm), return (FAIL),
	      "SGCreateTrm");
    SGTrms[ti] = SGcurTrm;

    SGdetachHappened	= FALSE;
    SGcommandEventPending = FALSE;
    SGfocusFrame	= 0;
    SGdefaultX		= 400;
    SGdefaultY		= 50;
    SGdefaultWidth	= 720;
    SGdefaultHeight	= 900;

    Bzero (SGframes, sizeof (SGframes));

    return (SUCCEED);
}

hidden
SGDestroyTrm (ti)
TrmIndex ti;
{
    register SGTrm *sgt = SGTrms[ti];

    DoFree (sgt, "SGDestroyTrm");
    SGTrms[ti] = NULL;
}

hidden
SGResumeTrm (ti)
TrmIndex ti;
{
#ifdef lint
    ti = ti;
#endif
    ResumeInput ();		/* before ResumeFont */
}

/* SGSuspendTrm is called just before exiting or pausing the session.
 */
hidden
SGSuspendTrm (ti)
TrmIndex ti;
{
#ifdef lint
    ti = ti;
#endif
    SuspendInput ();
}

hidden
SGSwitchTrm (ti)
TrmIndex ti;
{
    SGcurTrm = SGTrms[ti];
}

hidden
SGFlushOutput ()
{
    gflush ();
}


/***************************************************************************\
* 									    *
*				Frame management			    *
* 									    *
\***************************************************************************/

hidden TrmFrameIndex
SGCreateFrame (globalID)
FrameIndex globalID;
{
    int fi;

    /* Find an unused slot in the frame table and take it over, or raise an
     * error and return if there are no slots left.
     */
    for (fi = 0; fi < MAXFRAMES; fi++)
	if (!SGframes[fi])
	    break;
    if (fi == MAXFRAMES)
	return (FAIL);

    DoMalloc (SGcurFrame, (SGFrame *), sizeof(SGFrame), return (FAIL),
	      "SGCreateFrame");

    SGframes[fi] = SGcurFrame;
    SGglobalFrameID	= globalID;

    SGlastWidth = SGlastHeight = 0;

    DFmaxColor		= 11;
    DFhighColor		= BLUE;
    DFhighStripeColor	= CYAN;
    DFnormalColor	= RED;
    DFblankColor	= WHITE;

    SGiconWidth		= 64;
    SGiconHeight	= 64;
    SGiconX		= SGdefaultX;
    SGiconY		= SGdefaultY;

    foreground ();
    prefposition (SGdefaultX, SGdefaultX + SGdefaultWidth,
	          SGdefaultY, SGdefaultY + SGdefaultHeight);
    SGframeID = winopen ("Emacs");
    winattach ();
    wintitle (DFframeLabel);
    winconstraints ();		/* apply the constraints & reset them */
    winconstraints ();		/* apply the now-null constraints */

    color (DFblankColor);
    clear ();
    /* LATER: draw "Coming soon" here */
    
    if (TTinWindowMgr) {
	SGtbMargin = 5;
	SGlrMargin = 5;
    } else {
	/* Leave a wider border around the edges if using full screen.
	 */
	SGtbMargin = 10;
	SGlrMargin = 10;
    }
    return (fi);
}

hidden
SGDestroyFrame (fi)
FrameIndex fi;
{
    SGFrame *sf = SGframes[fi];

    winclose (sf->sf_frameID);
    DoFree (sf, "SGDestroyFrame");
    SGframes[fi] = NULL;
}

hidden
SGResumeFrame (fi)
FrameIndex fi;
{
    ResumeCursors ();

    qenter (REDRAW,0);
}

hidden
SGSuspendFrame (fi)
FrameIndex fi;
{
}

hidden
SGSwitchFrame (fi)
FrameIndex fi;
{
    SGcurFrame = SGframes[fi];
    winset (SGframeID);
}

hidden
SGSetColor (ci)
ColorIndex ci;
{
    color (ci);
}

/* GetFrameShape gets the frame size and location into SGframeX et al.
 * It adjusts the size of the viewport and the scaling of the
 * graphics area to account for changes in the frame size since it was last
 * called.
 */
hidden
GetFrameShape ()
{
    long x, y, w, h;

    getsize (&w, &h);
    getorigin (&x, &y);

    SGframeX = x;
    SGframeY = y;
    SGframeWidth = w;
    SGframeHeight = h;

    if (w != SGlastWidth || h != SGlastHeight) {
	viewport (0, w - 1, 0, h - 1);

	/* Reshaping the viewport scales the graphics objects but not the
	 * text.  The graphics scale determines the positions at which the
	 * raster-font characters will be drawn.  We want this scale to
	 * continue to reflect the sizes of the characters, so we try to
	 * undo the scaling here.
	 */
	if (SGlastWidth)
	    scale(((double) SGlastWidth)/w,((double) SGlastHeight)/h,1.0);

	SGlastWidth = w;
	SGlastHeight = h;
    }
}

/* SGUpdateFrame is called upon every frame update.  If it returns FAIL, the
 * default frame update mechanism will be invoked.  If it returns SUCCEED,
 * nothing further will be done to update the frame.
 */
hidden success
SGUpdateFrame ()
{
    long x, y, w, h;

    if (DFisOpen) {
	GetFrameShape ();
	PostFrameLocation (TRUE, SGframeX, SGframeY);
	PostFrameSize (TRUE, SGframeWidth, SGframeHeight);
	PostFrameClientSize (TRUE, PtoCX (SGframeWidth),
				   PtoCY (SGframeHeight));

	return (FAIL);	    /* so DoDsp will update the frame */
    } else {
	getsize (&w, &h);
	getorigin (&x, &y);

	SGiconX = x;
	SGiconY = y;
	SGiconWidth = w;
	SGiconHeight = h;
	return (SUCCEED);   /* so DoDsp will not update the frame */
    }
}

/***************************************************************************\
* 									    *
*			 TextFrame graphic operations			    *
* 									    *
\***************************************************************************/


hidden
SGUpdateBegin ()
{
    cursoff ();
    SetCursor(FALSE);
}

hidden
SGUpdateEnd ()
{
    SetCursor (TRUE);
    curson ();
}


/* erasechars overwrites with spaces the next n chars from current character
 * position without updating current char position.
 */
hidden
erasechars (n, c)
int n, c;
{
    register int x = CtoSX (ChrCurX), y = CtoSY (ChrCurY);

    color (c);
    rectfi(x, y+1, x + CtoPX(n), y + CtoPY(1) - 1);
    color (DFcurColor);
}

hidden
SGwritechars (start, end)
char *start;
char *end; 
{
    int len = end - start + 1;

    if (len <= 0)		    /* this seems to happen a lot... */
	return;
    erasechars (len, DFcurStripeColor);

    /* cmov2i sets the position of the character baseline, not the bottom of
     * the character cell, so we have to add the baseline.
     */
    cmov2i( CtoSX (ChrCurX), CtoSY (ChrCurY) + FNbaseLine);
    ChrCurX += len;

    {
	char c;

	c = start[len];
	start[len] = '\0';
	charstr (start);	
	start[len] = c;
    }
}

hidden
SGblanks (n)
int n;
{
    erasechars (n, DFblankColor);
    ChrCurX += n;
}

/*ARGSUSED*/
hidden
SGwipeline (oldHL, OldWidth)
{
    int n = OldWidth + 1 - ChrCurX;

    if (n > 0)
	erasechars (n, DFblankColor);
}

hidden
SGtopos (row, column)
register int row, column;
{
    ChrCurX = column;
    ChrCurY = row;
}

hidden
SGReset()
{
    SGwipescreen ();
}

hidden
SGwipescreen ()
{
    ChrCurX = 0;
    ChrCurY = 0;
    SGcursorState = FALSE;
    clear ();
}

#ifdef WINFREEZE
SGWriteCStr (s, len)
char *s;
int len;
{
    extern FILE *PostScript;
    extern pprintf();

    if (PostScript)
	(void) fwrite (s, sizeof (*s), len, (FILE *) PostScript);
}
#endif

/***************************************************************************\
* 									    *
* 	   Emacs text cursor (as opposed to mouse cursor) functions	    *
* 									    *
\***************************************************************************/


hidden
SetCursor (up)
int up;
{
    register int x = CtoSX(ChrCurX), y = CtoSY(ChrCurY);
    /* x,y give top left corner of cursor rectangle */

    if (SGcursorState != up) {
	SGcursorState = up;
	flipblock (x, y, x + CtoPX(1), y + CtoPY(1));
    }
}

/* flipblock inverts the given rectangle.  (xlo,ylo) = lower left, (xhi,yhi) =
 * upper right.
 */
hidden
flipblock (xlo, ylo, xhi, yhi)
int xlo, ylo, xhi, yhi;
{
    int width = xhi - xlo;
    int height = yhi - ylo;
    int np, i;
    Colorindex colors[20];

    while (height--) {
	cmov2i (xlo, ylo);
	np = readpixels (width, colors);
	for (i = np; i--; )
	    colors[i] = DFmaxColor - colors[i];
	cmov2i (xlo, ylo);
	writepixels (np, colors);
	ylo++;
    }
}


/***************************************************************************\
* 									    *
* 			      mouse cursors				    *
* 									    *
\***************************************************************************/


#define SETCURSOR	TRUE
				    /* define TRUE to enable multiple wired
				     * cursors
				     */
#define WIREDFONTSIZE	TRUE
				    /* TRUE to use wired font size rather than
				     * getheight and getwidth
				     */

#if SETCURSOR
/* A better cursor -- one man's opinion */
#define carrow_hot_x 0
#define carrow_hot_y 0
hidden unsigned short carrow_cursor[16] = {
    0x8000, 0xe000, 0xfc00, 0xf000, 0xf000, 0x9800, 0x8c00, 0x0700,
    0x03e0, 0x00e0, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000
};

/* A better cursor -- another man's opinion */
#define arrow_hot_x 0
#define arrow_hot_y 0
hidden unsigned short arrow_cursor[16] = {
/* Format_version=1, Width=16, Height=16, Depth=1, Valid_bits_per_item=16 */
      0x8000, 0xC000, 0xE000, 0xF000, 0xF800, 0xFC00, 0xFE00, 0xF000,
      0xD800, 0x9800, 0x0C00, 0x0C00, 0x0600, 0x0600, 0x0300, 0x0300
};

/* diamond cursor - for mode line */
#define diamond_hot_x 8
#define diamond_hot_y 8
hidden unsigned short diamond_cursor[16] = {
	0x0000, 0x0000, 0x0100, 0x0380, 0x07C0, 0x0FE0, 0x1FF0, 0x3FF8,
	0x1FF0, 0x0FE0, 0x07C0, 0x0380, 0x0100, 0x0000, 0x0000, 0x0000,
};

/* hand cursor - for scrolling by dragging views */
#define hand_hot_x 8
#define hand_hot_y 8
hidden unsigned short hand_cursor[16] = {
	0x0380, 0x0A98, 0x1694, 0x56B4, 0xF6A4, 0xB6E8, 0xB6C8, 0xB6D8,
	0x9693, 0x8035, 0xC025, 0x4029, 0x403A, 0x4032, 0x4002, 0x6004
};

/* NOTE:  The first cursor glyph and hotspot given here have no effect, since
 * cursor 0 has a shape wired into the Iris hardware.  The color and bitmask
 * still work, though.
 */
struct mc {
    unsigned short  *cp;		/* cursor bitmap */
    short	    hotx, hoty;		/* hot spot */
    Colorindex	    color, wtm;		/* color and write mask */
};
hidden struct mc SGMouseCursors[] = {
    carrow_cursor,	carrow_hot_x, carrow_hot_y,	RED,	0xfff,
    diamond_cursor,	diamond_hot_x, diamond_hot_y,	GREEN,	0xfff,
    arrow_cursor,	arrow_hot_x, arrow_hot_y,	BLUE,	0xfff,
    carrow_cursor,	carrow_hot_x, carrow_hot_y,	RED,	0xfff,
    hand_cursor,	hand_hot_x, hand_hot_y,		RED,	0xfff,
};

#define NUMCURSORS  (sizeof SGMouseCursors / sizeof SGMouseCursors[0])


/**************  run-time cursor loading and selection   ***************/


/* SGSetMouseCursor is called by mouse.c$CheckMouseCursor.  This must be
 * called after ResumeCursors has set up the table of cursors and defined the
 * cursor images to Mex via defcursor.
 */
hidden
SGSetMouseCursor (i)
unsigned i;		/* index # of cursor to use hereafter */
{
    if (i >= NUMCURSORS)
	i = 0;

    setcursor (i, SGMouseCursors[i].color, SGMouseCursors[i].wtm);
    return (i);
}

hidden
SGMouseCursorToXY (x, y)
int x, y;
{
    long llx, lly;

    DEBUG4 ("mouse to frame %d, %d %d =>\t", curFrameIndex, x, y);
    getorigin ((long *) &llx,  (long *) &lly);
    SGframeX = llx;
    SGframeY = lly;

    x = CtoSX (x) + (CtoPX (1) / 2);
    y = CtoSY (y) - (CtoPY (1) / 2);

    x += llx;
    y += lly;

    /* Move it to the given position restricted to the frame
     * boundaries.
     */
    setvaluator (MOUSEX, x, llx, llx + SGframeWidth);
    setvaluator (MOUSEY, y, lly, lly + SGframeHeight);
    DEBUG3 (" %d\t%d ", x, y);
    DEBUG5 ("\tlimit %d\t%d , \t%d\t%d\n", llx, llx + SGframeWidth,
				    lly, lly + SGframeHeight);

    /* Leave it where it is, but reset its limits to cover the
     * entire screen.
     */
    setvaluator (MOUSEX, x, 0, XMAXSCREEN);
    setvaluator (MOUSEY, y, 0, YMAXSCREEN);
}

hidden
ResumeCursors ()
{
    int i;

    /* for each of our wired cursors, set the cursor glyph (bitmap) and origin
     * (hotspot)
     */
    for (i = 1; i < NUMCURSORS; i++) {
	defcursor (i, SGMouseCursors[i].cp);
	curorigin (i, SGMouseCursors[i].hotx, SGMouseCursors[i].hoty);
    }
}

#else	    /* SETCURSOR */

hidden
ResumeCursors ()
{
    setcursor (0, 1, 0xfff);
}

#endif	    /* SETCURSOR */

/***************************************************************************\
* 									    *
* 				 Font handling				    *
* 									    *
\***************************************************************************/

/* SGOpenFont is called by font.c$ResumeFont, which is in turn called
 * by SGResumeTrm.  Must be called after winopen so that the Mex
 * window will have been created (via winopen).
 */
hidden success
SGOpenFont (fn)
EmacsFont *fn;
{
    register    i;
    char fontpath[PATHLEN];

    if (fn->fn_fullName[0]) {
	char name[PATHLEN];

	sprintf (name, "%s%s", FONTDIR, fn->fn_fullName);
    }

#if WIREDFONTSIZE
    fn->fn_charWidth	= 9;
    fn->fn_charHeight	= 15;
    fn->fn_baseLine	= 3;
#else
    fn->fn_charWidth	= strwidth (")");
    fn->fn_charHeight	= getheight () + 1;
    fn->fn_baseLine	= getdescender () + 2;
#endif

    fn->fn_driverData	= (char *) NULL;

    /* indicate which characters this font can display
     */
/*    for (i = 0x20; i <= 0xff; i++)
	fn->fn_charWidths[i] = (swf->pf_char[i].pc_adv.x != 0);*/
    return (SUCCEED);
}

hidden
SGCloseFont (fn)
EmacsFont *fn;
{

}

/* NOTE:  This must be called after ResumeInput so that the mouse
 * input device will have been queued, so the noise function will work, 
 */
hidden
SGSetFrameFont (fn)
EmacsFont *fn;
{
    /* the stepunit works for the initial font because getport hasn't been
     * called when this is first executed, but what about when OpenFont is
     * executed in the middle of the session?  There doesn't seem to be a
     * way to set it after the window (port) has been created...
     */
/*    stepunit ((long) fn->fn_charWidth, (long) fn->fn_charHeight);*/

    /* arrange to get mouse motion events, but only when the mouse moves past
     * a character boundary
     */
    noise (MOUSEX, (short) fn->fn_charWidth);
    noise (MOUSEY, (short) fn->fn_charHeight);
}

/***************************************************************************\
* 									    *
*			    Input device setup				    *
* 									    *
\***************************************************************************/


/* Special key codes.  These are supposed to be the same codes sent by the
 * keyboard in a textport so that the same special key description file may be
 * used (see wsiris.ml).  Table is terminated by ky_code == 0.
 */

#define initkey(c,s)	{ c, s, sizeof (s) - 1}
struct keycode {
    Device	    ky_code;
    char	   *ky_string;
    unsigned int    ky_strlen;
} sp_keys[] = {
    initkey (	PADENTER,   	"\033?M"),	/* BUT81 (82) */
    initkey (	PADCOMMA,   	"\033?l"),	/* BUT76 (77) */
    initkey (	PADMINUS,   	"\033?m"),	/* BUT75 (76) */
    initkey (	PADPERIOD,  	"\033?n"),	/* BUT65 (66) */
    initkey (	PAD0,	    	"\033?p"),	/* BUT58 (59) */
    initkey (	PAD1,	    	"\033?q"),	/* BUT57 (58) */
    initkey (	PAD2,	    	"\033?r"),	/* BUT63 (64) */
    initkey (	PAD3,	    	"\033?s"),	/* BUT64 (65) */
    initkey (	PAD4,	    	"\033?t"),	/* BUT62 (63) */
    initkey (	PAD5,	    	"\033?u"),	/* BUT68 (69) */
    initkey (	PAD6,	    	"\033?v"),	/* BUT69 (70) */
    initkey (	PAD7,	    	"\033?w"),	/* BUT66 (67) */
    initkey (	PAD8,	    	"\033?x"),	/* BUT67 (68) */
    initkey (	PAD9,	    	"\033?y"),	/* BUT74 (75) */
    initkey (	UPARROWKEY,	"\033A"),	/* BUT80 (81) */
    initkey (	DOWNARROWKEY,	"\033B"),	/* BUT73 (74) */
    initkey (	RIGHTARROWKEY,	"\033C"),	/* BUT79 (80) */
    initkey (	LEFTARROWKEY,	"\033D"),	/* BUT72 (73) */
    initkey (	PADPF1,	    	"\033P"),	/* BUT71 (72) */
    initkey (	PADPF2,	    	"\033Q"),	/* BUT70 (71) */
    initkey (	PADPF3,	    	"\033R"),	/* BUT78 (79) */
    initkey (	PADPF4,	    	"\033S"),	/* BUT77 (78) */
#ifdef F1KEY
    initkey (	F1KEY,	    	"\033[001q"),	/* BUT145 (146) */
    initkey (	F2KEY,	    	"\033[002q"),	/* BUT146 (147) */
    initkey (	F3KEY,	    	"\033[003q"),	/* BUT147 (148) */
    initkey (	F4KEY,	    	"\033[004q"),	/* BUT148 (149) */
    initkey (	F5KEY,	    	"\033[005q"),	/* BUT149 (150) */
    initkey (	F6KEY,	    	"\033[006q"),	/* BUT150 (151) */
    initkey (	F7KEY,	    	"\033[007q"),	/* BUT151 (152) */
    initkey (	F8KEY,	    	"\033[008q"),	/* BUT152 (153) */
    initkey (	F9KEY,	    	"\033[009q"),	/* BUT153 (154) */
    initkey (	F10KEY,	    	"\033[010q"),	/* BUT154 (155) */
    initkey (	F11KEY,	    	"\033[011q"),	/* BUT155 (156) */
    initkey (	F12KEY,	    	"\033[012q"),	/* BUT156 (157) */
    initkey (	PRINTSCREENKEY,	"\033[209q"),	/*  */
    initkey (	SCROLLLOCKKEY,	"\033[213q"),	/*  */
    initkey (	PAUSEKEY,	"\033[217q"),	/*  */
    initkey (	INSERTKEY,	"\033[139q"),	/*  */
    initkey (	HOMEKEY,	"\033[H"),	/*  */
    initkey (	PAGEUPKEY,	"\033[150q"),	/*  */
    initkey (	ENDKEY,		"\033[146q"),	/*  */
    initkey (	PAGEDOWNKEY,	"\033[154q"),	/*  */

#endif
    0, NULL, 0
};
#undef initkey

hidden
ResumeInput ()
{
    register struct keycode *kcp = sp_keys;
#if DEVQUEUE
    int QDfd		= open ("/dev/queue", 0);

    if (QDfd < 0)
	return (FAIL);

    TTinStream		= QDfd;
#endif


    while (kcp->ky_code) {
	qdevice (kcp->ky_code);
	kcp++;
    }
    qdevice (REDRAW);
    qdevice (INPUTCHANGE);
    qdevice (KEYBD);
    qdevice (LEFTMOUSE);
    qdevice (MIDDLEMOUSE);
    qdevice (RIGHTMOUSE);
    qdevice (MOUSEX);
    qdevice (MOUSEY);
#ifdef WINFREEZE
    qdevice (WINFREEZE);
    qdevice (WINTHAW);
    qdevice (WINQUIT);
#endif
}


hidden
SuspendInput ()
{
    register struct keycode *kcp = sp_keys;

    while (kcp->ky_code) {
	unqdevice (kcp->ky_code);
	kcp++;
    }
    unqdevice (REDRAW);
    unqdevice (INPUTCHANGE);
    unqdevice (KEYBD);
    unqdevice (LEFTMOUSE);
    unqdevice (MIDDLEMOUSE);
    unqdevice (RIGHTMOUSE);
    unqdevice (MOUSEX);
    unqdevice (MOUSEY);
#ifdef WINFREEZE
    unqdevice (WINFREEZE);
    unqdevice (WINTHAW);
    unqdevice (WINQUIT);
#endif
}


/***************************************************************************\
* 									    *
* 			      Input Event Handling			    *
* 									    *
\***************************************************************************/


#ifdef LEFTALTKEY

    /* extended keyboard */
#   define MetaKeyPressed \
	(getbutton(NOSCRLKEY)|getbutton(LEFTALTKEY)|getbutton(RIGHTALTKEY))
#   define CtrlKeyPressed  (getbutton (CTRLKEY)|getbutton (RIGHTCTRLKEY))

#else

    /* standard keyboard */
#   define MetaKeyPressed  (getbutton(NOSCRLKEY))
#   define CtrlKeyPressed  getbutton (CTRLKEY)

#endif

#define	   ShiftKeyPressed (getbutton(RIGHTSHIFTKEY)|getbutton(LEFTSHIFTKEY))
#define	   MouseButtonPressed \
	    (getbutton(LEFTMOUSE)|getbutton(MIDDLEMOUSE)|getbutton(RIGHTMOUSE))

/* gidToFrameID returns the Emacs frame index of the frame whose mex gid
 * is given.  Returns FAIL if the given gid does not identify any of the
 * active frames.
 */
hidden
gidToFrameID (gid)
long gid;
{
    FrameIndex fi;

    for (fi = 0; fi < MAXFRAMES; fi++) {
	if (SGframes[fi] && SGframes[fi]->sf_frameID == gid)
	    return (SGframes[fi]->sf_globalFrameID);
    }
    return (FAIL);
}

hidden int
SGGetEvent (ch, evp)
Channel *ch;
InputEvent *evp;
{

    for (;;) {
	long dev;
	short val;

	SetEventCode (evp, EC_Ignore);
	SetEventFrame (evp, SGfocusFrame);

	dev = qread (&val);
	if (dev == KEYBD) {
	    if (MetaKeyPressed)
		val |= 0x80;
	    SetEventChar (evp, val);
	    break;
	}
	if (dev == REDRAW) {
	    int fi = gidToFrameID ((long) val);

	    if (fi >= 0)
		SetEventFrame (evp, fi);
	    SetEventCode (evp, EC_FullRedisplay);
	    break;
	}
	if (dev == INPUTCHANGE) {
	    int fi = gidToFrameID ((long) val);

	    if (fi >= 0)
		SetEventFrame (evp, SGfocusFrame = fi);
	    break;
	}
	if (dev == TIMER0) 	/* SGTimedRead sets timer */
	    break;

#ifdef WINFREEZE
	if (dev == WINFREEZE) {
	    SetEventCode (evp, EC_CloseFrame);
	    break;
	}
	if (dev == WINTHAW) {
	    SetEventCode (evp, EC_OpenFrame);
	    break;
	}
	if (dev == WINQUIT) {
	    SetEventCode (evp, EC_DestroyFrame);
	    break;
	}
#endif
	/* It is either a mouse button or special key, either a down or up
	 * event
	 */
	switch (dev) {
	    case MOUSEX:
	    case MOUSEY:
	    case LEFTMOUSE:
	    case MIDDLEMOUSE:
	    case RIGHTMOUSE: {
		long bx, by;

		getorigin ((long *) &bx,  (long *) &by);
		bx = getvaluator (MOUSEX) - bx;
		by = getvaluator (MOUSEY) - by;
		SetEventXLoc (evp, StoCX (bx));
		SetEventYLoc (evp, StoCY (by));
	    }
	}		
	switch (dev) {
	    case MOUSEX:
	    case MOUSEY:
		if (MouseButtonPressed)
		    SetEventCode (evp, EC_MouseDrag);
		else
		    SetEventCode (evp, EC_MouseMove);
		break;

	    case LEFTMOUSE:
		SetEventButton (evp, 1);
		goto returnmouse;
	    case MIDDLEMOUSE:
		SetEventButton (evp, 2);
		goto returnmouse;
	    case RIGHTMOUSE:
		SetEventButton (evp, 3);
returnmouse:
		SetEventCode (evp, getbutton (dev)  ? EC_MouseDown 
						    : EC_MouseUp);
		SetEventCtrl (evp, CtrlKeyPressed);
		SetEventMeta (evp, MetaKeyPressed);
		SetEventShift (evp, ShiftKeyPressed);
/*		SetEventDoubleClick (evp, FALSE);*/
		break;
	}

	/* It must be a special key (up or down)
	 */
	if (ISBUTTON (dev) && getbutton (dev)) {    /* if it's a down event */
	    register struct keycode *kcp = sp_keys;

	    while (kcp->ky_code) {
		if (dev == kcp->ky_code) {
		    Bcopy (kcp->ky_string, ch->ch_inputBuffer,kcp->ky_strlen);
		    ch->ch_inputCount = kcp->ky_strlen;
		    SetEventCode (evp, EC_ChanInDone);
		    return;
		}
		kcp++;
	    }
	}
    }
}
#undef	   MetaKeyPressed
#undef	   ShiftKeyPressed
#undef	   CtrlKeyPressed

#if 0
hidden int
SGtimedread (ev)
InputEvent *evp;
char *buf;
int buflen;
int to;		/* timeout in tenth seconds */
{
    int cc;

    qdevice (TIMER0);
    noise (TIMER0, (short) 10*to/3);
    cc = SGGetEvent (evp);
    unqdevice (TIMER0);
    return (cc);
}
#endif

/* IsCommandEvent is TRUE if the given event should be treated as a command
 * key, which will stall the display update when pending and which will
 * cause a display update after it has been dispatched.
 */


#define IsCommandEvent(ep)  (\
	ISBUTTON ((ep)->d) && (ep)->v == 1		/* button down */\
    ||	(ep->d) == WINTHAW		/* frame opened */\
)

#define IsNonCommandEvent(ep) (\
	ISBUTTON (ep->d) && ep->v == 0)	/* button up */\
    ||	ISTIMER (ep->d)			/* timer */\
    ||	(ep->d) == REDRAW		/* redraw */\
    ||	(ep->d) == INPUTCHANGE		/* input focus changed */\
    ||	(ep->d) == WINFREEZE		/* frame closed (iconified) */\
    ||	(ep->d) == WINCLOSE		/* frame deleted */\
    ||	(ep->d) == WINQUIT		/* user said "zap frame" */\
)

/* #define IsCommandEvent(ep)  !IsNonCommandEvent(ep) */

/* SGCommandEventPending returns TRUE if non-motion input events are pending.
 * This will inhibit further display updates until the input has been read by
 * SGGetEvent and dispatched.  As a side effect, this collapses multiple mouse
 * motions in the input queue.
 */
hidden int
SGCommandEventPending ()
{
    static struct qh {
	Device	d;
	short	v;
    } qhold[30];
    register struct qh *qp;
    register boolean IsNonMotion = FALSE;
    register boolean LastWasMotion = FALSE;
    register int i;

    for (qp = qhold, i = 0; qtest (); qp++, i++) {
	qp->d = qread (&(qp->v));

	if (qp->d == MOUSEX || qp->d == MOUSEY) {   /* mouse motion */
	    if (LastWasMotion) {
		qp--;		    /* back down to the last one */
		i--;
		qp[0] = qp[1];	    /* copy this event into it */
	    }
	    LastWasMotion = TRUE;
	    continue;
	}
	LastWasMotion = FALSE;
	if (IsCommandEvent (qp))
	    IsNonMotion = TRUE;			/* must be non-motion */
    }
    /* Put the events back into the queue.  i is the number of events. */
    for (qp = qhold; i--; qp++) {
	qenter (qp->d, qp->v);
    }
    return (IsNonMotion);
}

/* SGBufEventPending is invoked by the event dispatcher (event.c).  It returns
 * nonzero if there are *any* events (including mouse-motion, key, and button
 * events) waiting to be read by SGGetEvent.  When SGBufEventPending claims
 * that input is available on TTinStream, SGGetEvent will be called to read
 * the event.
 */
hidden
SGBufEventPending ()
{
    return (qtest());
}


/* SGwait waits for the given number of deciseconds, or the first input event
 * (whichever comes first)
 */
hidden int
SGwait (to)
int to;		/* timeout in tenth seconds */
{
    Device  d;
    short   v;

    qdevice (TIMER0);
    noise (TIMER0, (short) 10*to/3);

    d = qread (&v);
    /* Put back the non-timer event.  NOTE:  This may put it back AFTER other
     * events that piled up behind it!
     */
    if (d != TIMER0)
    	qenter (d, v);
    unqdevice (TIMER0);
}

/***************************************************************************\
*									    *
* 			    Frame layout management			    *
*									    *
\***************************************************************************/

#if FRAMEMGR			/* defined in Trm.h */

/**********************************************************************/

hidden
SGSetFrameLocation (x, y)
int x, y;
{
    winmove (SGframeX = x, SGframeY = y);
}

hidden
SGSetFrameSize (w, h)
int w, h;
{
    getorigin (&SGframeX, &SGframeY);
    winposition (SGframeX, SGframeX + w, SGframeY, SGframeY + h);
    GetFrameShape ();	/* account for size changes */
}

hidden
SGSetFrameClientSize (w, h)
int w, h;
{
    SGSetFrameSize (CtoPX (w), CtoPY (h));
}

/**********************************************************************/

hidden
SGOpenFrame ()
{
#ifdef FREEZEWIN
    /* LATER: just send the /flipiconic to PostScript! */
#endif

#if 0
    getorigin (&SGframeX, &SGframeY);
    winposition (SGframeX, SGframeX + SGframeWidth,
		 SGframeY, SGframeY + SGframeHeight);
    wintitle (DFframeLabel);
#endif
}

hidden
SGCloseFrame ()
{
#ifdef FREEZEWIN
    /* LATER: just send the /flipiconic to PostScript! */
#endif

#if 0
    getorigin (&SGframeX, &SGframeY);
    winposition (SGiconX, SGiconX + SGiconWidth,
		 SGiconY, SGiconY + SGiconHeight);
    wintitle (DFiconLabel);
#endif
}

hidden
SGShowFrame ()
{
    winposition (SGframeX, SGframeY);
}

hidden
SGHideFrame ()
{
    winposition (40000,40000);
}


hidden
SGFrameToBottom ()
{
    winpush ();
}

hidden
SGFrameToTop ()
{
    winpop ();
}

hidden
SGFrameGrabInputFocus ()
{
    winattach ();
}

hidden
SGSetIconLocation (x, y)
int x, y;
{
    SGiconX = x;
    SGiconY = y;
}

hidden
SGSetIconLabel (s)
char *s;
{
#ifdef WINFREEZE
    icontitle (s);
#endif
}

hidden
SGSetIconImage (s)
char *s;
{
}


/****************  frame and icon shape, label, image  *********************/

hidden
SGSetFrameDefaultShape (s)
FrameShape *s;
{
    int x, y, w, h;

    if (s && sscanf (s, "%d %d %d %d", &x, &y, &w, &h) == 4) {
	SGdefaultX = x;
	SGdefaultY = y;
	SGdefaultWidth = w;
	SGdefaultHeight = h;
    }
}

hidden
SGSetFrameShape (s)
FrameShape *s;
{
    long x, y, w, h;

    if (s && sscanf (s, "%ld %ld %ld %ld", &x, &y, &w, &h) == 4) {
	winposition (x, x + w, y, y + h);
	GetFrameShape ();	/* account for size changes */
    }
}

hidden
SGGetFrameShape (s, maxlen)
char *s;
int maxlen;
{
    long x, y, w, h;

#ifdef lint
    maxlen = maxlen;
#endif
    getsize (&w, &h);
    getorigin (&x, &y);

    Sprintf (s, "%ld %ld %ld %ld", x, y, w, h);
}

hidden
SGSetFrameLabel (s)
char *s;
{
    wintitle (s);
}

#endif	/* FRAMEMGR */

/***********************************************************************\
* 								        *
* 				 Miscellaneous			        *
* 								        *
\***********************************************************************/

static
SGflash ()
{
    /* probably will tweak colormap to do this */
}

static
SGbeep ()
{
    ringbell ();
}


/***************************************************************************\
* 									    *
* 			     Module initialization			    *
* 									    *
\***************************************************************************/

hidden
SGDefSyms ()
{
    static beenhere;

    if (!beenhere) {
	beenhere = TRUE;

#   if MENU
	{
	    int	    WMenu();

	    DefOperator ("iris-menu",	WMenu);
	    DefIntVar ("iris-menu-selection-number", &MenuSelectionNumber);
	}
#   endif
    }

}


/* TrmIRIS is where we decide to use the graphics window as the Emacs display,
 * or whether to pass the buck to the TrmTINFO (or TrmTERM) driver which will
 * use the tty emulator as a dumb terminal.  This should really decide to use
 * the bitmap only if the graphics screen is the one the user is physically
 * sitting in front of, rather than one on a machine that they are merely
 * rlogin'ed to remotely.  The problem is that such a remote user might have
 * TERM set to "wsiris" or "iris-ansi", etc.  because they are running rlogin
 * in a tty emulator (gsh) window on their own machine, so that Emacs might
 * think it is reasonable to use the bitmap display based on the terminal
 * type.  One solution might be to use the bitmap driver only if the session
 * was also started from /dev/console.  However, the user might be sitting in
 * front of the bitmap running Mex, but might have several gsh shell windows,
 * whose controlling ttys are ptys, and are not /dev/console.  Emacs sessions
 * started from such gsh windows will still want to use the bitmap display,
 * but since the tty is not /dev/console, it would use the tty emulator in the
 * gsh window instead.  The problem is further complicated because the Emacs
 * session may have been started as a background process or via rsh, and hence
 * may have no controlling tty.
 *
 * The following parameters determine various conditions for using or not
 * using the bitmap driver.  None of these tests is really adequate.
 *
 *  BITMAP_ON_NONPTY	    If TRUE, the bitmap driver will be used only if
 *			    the controlling tty of the Emacs session
 *			    is not a pty.  This excludes gsh windows,
 *			    rlogin sessions, etc. Note that this test will
 *			    not be meaningful if the session has no
 *			    controlling tty.
 *
 *  BITMAP_ON_CONSOLE	    If TRUE, the bitmap driver will be used only if
 *			    the controlling tty of the Emacs session is named
 *			    "/dev/console".
 *
 * Note that in most cases BITMAP_ON_NONPTY is equivalent to
 * BITMAP_ON_CONSOLE.
 */

#define BITMAP_ON_NONPTY    FALSE
#define BITMAP_ON_CONSOLE   FALSE

#define TermIsConsole()  (strcmp (TTYdeviceName, "/dev/console") == SAME)

visible int
TrmIRIS (tname)
char *tname;
{
    /* ChooseDriver sets DspIsBitmap to FALSE if bitmap drivers are not
     * supposed to accept driverhood, so that ChooseDriver will decide to use
     * some non-bitmap driver (e.g.  the termcap driver TrmTERM or the
     * terminfo driver TrmTINFO).  Since we're well-behaved, we'll respect its
     * wishes.  If we decide not to use the bitmap, we should return FAIL
     * right away here, causing ChooseDriver to go ahead and try the terminfo
     * driver instead.
     */
    if (TTdspIsBitmap == FALSE)
	return (FAIL);

    TTdspIsBitmap = TRUE;

#if BITMAP_ON_NONPTY
    if (OverRlogin ())		/* defined in D.unix/SysTty.c */
	return (FAIL);
#endif
#if BITMAP_ON_CONSOLE
    if (!TermIsConsole ())
	return (FAIL);
#endif

    TTdriverName		= "TrmIRIS (graphics/Mex window driver)";

    TTHasMeta			= TRUE;
    TTColumns			= 40;
    TTLines			= 40;

    TTDLov			= MissingFeature;
    TTILov			= MissingFeature;	       /* 25 */
    TTICov			= MissingFeature;
    TTDCov			= MissingFeature;

    TTsingleFrame		= FALSE;
    TTkbdIsTty			= FALSE;   /* tell Emacs that we are not using
					    * the controlling terminal for
					    * input, so it needn't set its tty
					    * modes.
					    */

    /* Driver operations
     */
    SetTT (t_DefSyms,		SGDefSyms);

    SetTT (t_reset,		SGReset);
    SetTT (t_UpdateBegin,	SGUpdateBegin);
    SetTT (t_UpdateEnd,		SGUpdateEnd);
    SetTT (t_UpdateFrame,	SGUpdateFrame);

    SetTT (t_OpenFont,		SGOpenFont);
    SetTT (t_CloseFont,		SGCloseFont);
    SetTT (t_SetFrameFont,	SGSetFrameFont);

#if SETCURSOR
    SetTT (t_SetMouseCursor,	SGSetMouseCursor);
    SetTT (t_MouseCursorToXY,	SGMouseCursorToXY);
#endif

    SetTT (t_GetEvent,		SGGetEvent);
    SetTT (t_CommandEventPending, SGCommandEventPending);
    SetTT (t_BufEventPending,	SGBufEventPending);

    SetTT (t_CreateTrm,		SGCreateTrm);
    SetTT (t_DestroyTrm,	SGDestroyTrm);
    SetTT (t_SwitchTrm,		SGSwitchTrm);
    SetTT (t_ResumeTrm,		SGResumeTrm);
    SetTT (t_SuspendTrm,	SGSuspendTrm);
    SetTT (t_FlushOutput,	SGFlushOutput);
    SetTT (t_putc,		NoOperation);

    SetTT (t_CreateFrame,	SGCreateFrame);
    SetTT (t_DestroyFrame,	SGDestroyFrame);
    SetTT (t_SwitchFrame,	SGSwitchFrame);
    SetTT (t_ResumeFrame,	SGResumeFrame);
    SetTT (t_SuspendFrame,	SGSuspendFrame);
#if COLOR
    SetTT (t_SetColor,		SGSetColor);
#endif

#if FRAMEMGR
    SetTT (t_SetFrameLocation,		SGSetFrameLocation);
    SetTT (t_SetFrameSize,		SGSetFrameSize);
    SetTT (t_SetFrameClientSize,	SGSetFrameClientSize);

    SetTT (t_SetFrameDefaultShape,	SGSetFrameDefaultShape);
    SetTT (t_SetFrameShape,	SGSetFrameShape);
    SetTT (t_GetFrameShape,	SGGetFrameShape);

    SetTT (t_SetFrameLabel,	SGSetFrameLabel);
    SetTT (t_SetIconImage,	SGSetIconImage);
    SetTT (t_SetIconLabel,	SGSetIconLabel);

    SetTT (t_CloseFrame,	SGCloseFrame);
    SetTT (t_OpenFrame,		SGOpenFrame);
    SetTT (t_FrameToBottom,	SGFrameToBottom);
    SetTT (t_FrameToTop,	SGFrameToTop);
    SetTT (t_FrameGrabInputFocus, SGFrameGrabInputFocus);
#endif /* FRAMEMGR */

    /* General frame operations
     */
    SetTT (t_flash,		SGflash);
    SetTT (t_beep,		SGbeep);
    SetTT (t_wait,		SGwait);

    /* TextFrame operations
     */
    SetTT (t_blanks,		SGblanks);
    SetTT (t_wipeline,		SGwipeline);
    SetTT (t_wipescreen,	SGwipescreen);
    SetTT (t_topos,		SGtopos);
    SetTT (t_writechars,	SGwritechars);

#ifdef FREEZEWIN
    SetTT (t_writecstr,		SGWriteCStr);
#endif /* FREEZEWIN */

    return (SUCCEED);		/* indicate to ChooseDriver that we are
				 * willing to be the terminal driver for this
				 * session
				 */
}

#if MENU
/***********************************************************************\
* 								        *
*			    mex menu interface				*
* 								        *
\***********************************************************************/

int menustrlen;
int menustrmax;
char *menustr;

/* Prepare to build a menu string in menustr via CopyStrArg and AddToMenuStr.
 */
hidden
InitMenuStr (buf, max)
char *buf;
int max;
{
    menustr = buf;
    menustrmax = max;
    menustrlen = 0;
}

/* Append the given string to the menu string we're building in menustr.  If
 * the string would overflow menustr, raise an Emacs error and return (with
 * Emacs_Err set).
 */
hidden
AddToMenuStr (str, len)
{
    if (menustrlen + len >= menustrmax) {
	errorstr ("menu too long");
	return;
    }	
    Bcopy (str, &menustr[menustrlen], len);
    menustrlen += len;
    menustr[menustrlen] = '\0';
}

/* Append the MLisp string argument to the menu string we're building in
 * menustr.  If an error occurs evaluating the MLisp argument, or if the
 * string would overflow menustr, raise an Emacs error and return (with
 * Emacs_Err set).
 */
hidden
CopyStrArg (argn)
int	argn;
{
    if (StringArg (argn) == FAIL)
	return;
    AddToMenuStr (ResultString, ResultLength);
}

hidden WiredFunction
WMenu ()
{
    register int	menu, item, i;
    char menubuf[1024];

    if (!ismex ()) {
	errorstr ("menus only work under mex(1)");
	return (0);
    }

    /* Set up the buffer in which we will build the menu string to pass to
     * mex's defpup function.
     */
    InitMenuStr (menubuf, sizeof (menubuf));

    /* Get the menu title
     */
    CopyStrArg (1);
    if (Emacs_Err)
	return (0);
    AddToMenuStr (" %t", 3);

    /* Get menu items and store in item array.
     */
    i = 1;
    while (!Emacs_Err && ArgsAreLeft ()) {
	AddToMenuStr ("|", 1);
	CopyStrArg (ArgNum);
    }
    if (Emacs_Err)
	return (0);

    /* Create the menu and display it, waiting for the user to select an item.
     */
    menu = defpup (menustr);
    item = dopup (menu);

    /* Return the selected item
     */
    MenuSelectionNumber = item >= 0 ? item : 0;
    SetResultString ("", NOFREE);
    freepup (menu);

    return (0);
}
#endif /* MENU */



#else /* MACH_SGI */

/*ARGSUSED*/

visible int
TrmIRIS (tname)
char *tname;
{
    return (FAIL);	/* return nonzero to indicate we don't want to be the
			 * terminal driver for this session
			 */
}
#endif	/* MACH_SGI */
 

/*Emacs

* FrameSettingsBegin
*    (set-icon-label	    "TrmIRIS.c")
*    (set-icon-image	    "paper")
*    (set-frame-label	    "Multi-frame TrmIRIS.c  for V2.20")
*    (set-frame-font	    "DefaultFont.0")
*    (set-frame-client-size  79 53)
*    (set-frame-location     506 51)
*    (set-icon-location	    1795162112 44)
*    (open-frame)
*    (set-window-layout "53 0 1\n52 79 0 0  9415 30142 8890	|TrmIRIS.c\n1 79 8 0  1 0 1	|  Minibuf1\n")

* FrameSettingsEnd

* ColorSchemeBegin
* (progn
*   (foreground-color	    2)
*   (background-color	    11)
*   (highlight-foreground-color  0)
*   (highlight-background-color  10)
*   (redraw-display))

* ColorSchemeEnd
*/
