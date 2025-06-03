/* D.term/TrmX11.c	X11 window system driver
 *
 *              Copyright (c) 1987,1989 UniPress Software
 *
 *	X11 driver created from partial X10 driver by:
 *
 *	Mike Yang
 *	Western Research Laboratory
 *	Digital Equipment Corporation
 *	July 25, 1988 with further work done January, 1989
 *
 *
 *  March 1989
 *	Reworked by Mike Gallaher (mg) at UniPress Software
 *
 * NOTES
 *  XTdetachHappened is never set by anything if SIGPIPEHANDLER is turned
 *  off.  It should be set whenever the server is seen to have gone away,
 *  perhaps in an XError handler.
 */

#include <stdio.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

/* +++ CONFIG +++ */

#define USEMENU		TRUE	    /* TRUE to use popup-menus */
#define USESELECTION	TRUE	    /* TRUE to use text selection */
#define USESCROLL	TRUE	    /* TRUE to use scrollbars */
#define XTOOLKIT	TRUE	    /* TRUE to use Xt, FALSE avoids entirely */
				    /* The toolkit is used for opening the
				     * display and for getting application
				     * resources
				     */
#define INCREDIBLE_FLUSHING TRUE    /* enable excessive XSync()ing */

/* --- CONFIG --- */

#include "SysTypes.h"
#include "SysSignal.h"
#include "SysTime.h"

#include "stringdefs.h"

#if SYS_V
#   define SYSV	    TRUE
#endif

#if !MACH_SUN			/* don't know better test yet -mg */
#   define XtRDimension	XtRInt
#endif

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>
#include <X11/StringDefs.h>
#include <X11/Xatom.h>
#include <X11/Intrinsic.h>
#include <X11/cursorfont.h>
#include <X11/keysym.h>

#include "Trm.h"		/* terminal driver interface definitions */
#include "event.h"		/* for EC_* */
#include "emalloc.h"		/* for DoMalloc, DoFree */

#include "exob.h"		/* for DefOperator */

extern char *getenv ();

/* #define DEBUGSTDERR	TRUE 	    /* uncomment to enable debug logging */
#include "debuglog.h"

#define USESYNC		FALSE
				    /* TRUE to cause Xlib functions to wait
				     * until their work is done before
				     * returning, so that errors are reported
				     * when they actually occur.  Use this for
				     * debugging only; it slows things down
				     * considerably.
				     */



/***************************************************************************\
*                                                                           *
* 		Geometry, dimension, and other parameters                   *
*                                                                           *
\***************************************************************************/


#define XtNgeometry		"geometry"
#define XtCGeometry		"Geometry"


#define MAXXFRAMES	16	/* Max X windows (frames) per display (Trm) */

/* horiz and vert offset of successive frames
 */
#define X_OFFSET	10
#define Y_OFFSET	10

#if USESCROLL

#define SCROLL_UP	-1
#define SCROLL_DOWN	-2

/* scrollbar dimensions
 */
#define SCROLLW		9
#define SCROLLH		12
#define SCROLLDISP	(SCROLLW+2)
#define SCROLLBUTTONH	14
#define SCROLLBUTTONM	1
#define SCROLLBUTTONA	6
#define SCROLLBARH	(XFheight-SCROLLH-2-2*SCROLLBUTTONH)

#endif /* USESCROLL */

/* pixel margin around frame
 */
#if USESCROLL
#   define LMARGIN (2+SCROLLDISP)
#else
#   define LMARGIN	2
#endif

#define RMARGIN		2
#define TMARGIN		2
#define BMARGIN		2

/***************************************************************************\
*                                                                           *
* 		    Pixel to Character cell conversions                     *
*                                                                           *
\***************************************************************************/

/* The macros defined here are used by the rest of this driver to convert
 * between the pixel coordinate system used by the X window drawing primitives
 * and the text character cell coordinate system used by Emacs.
 * 
 *  pixel coordinates	    (0,0)	upper left hand corner
 *  character coordinates   (1,1)	upper left hand corner
 */
/* First letter of macro name is S for size, P for position.
 *
 *	SCtoP	size in char cells to size in pixels
 *	SPtoC	size in pixels to size in char cells
 *	PCtoP	position in char cells to position in pixels
 *	PPtoC	position in pixels to position in char cells
 *
 * Client window is the region inside the frame (X window) in which text is
 * drawn.  It is set off from the frame boundaries by margins TMARGIN,
 * LMARGIN, BMARGIN, and RMARGIN.
 * 
 *	FPtoCC	WPtoC   frame size in pixels to client size in char cells
 *	CCtoFP	WCtoP   client size in char cells to frame size in pixels
 *	FPtoCP	WPtoP	frame size in pixels to client size in pixels
 *	CPtoFP	WPtoP	client size in pixels to frame size in pixels
 */
/* Possible bug here -- if the font is not a fixed width font, then
 * the x coordinate is merely an "estimate".
 */

#define TIMES(a,b)  (((short)(a))*((short)(b)))
#define DIV(a,b)    ((int)(((short)(a))/((short)(b))))


/* Size in char cells to size in pixels
 */
#define SCtoPX(cw)  TIMES (cw, curFont->fn_charWidth)
#define SCtoPY(ch)  TIMES (ch, curFont->fn_charHeight)

/* Size in pixels to size in char cells
 */
#define SPtoCX(pw)  DIV (pw, curFont->fn_charWidth)
#define SPtoCY(ph)  DIV (ph, curFont->fn_charHeight)

/* Position in pixels to position in char cells
 */
#define PPtoCX(px)   (SPtoCX (px - LMARGIN) + 1)
#define PPtoCY(py)   (SPtoCY (py - TMARGIN) + 1)

/* Position in char cells to position in pixels
 */
#define PCtoPX(cx)   (SCtoPX ((cx)-1) + LMARGIN)
#define PCtoPY(cy)   (SCtoPY ((cy)-1) + TMARGIN)


/***********************  frame to client drawing area  *********************/

/* Frame (X window) size in pixels to client window size in char cells
 * (size of text drawing area inside the borders of the frame)
 */
#define FPtoCCX(pw)   SPtoCX (pw - LMARGIN - RMARGIN)
#define FPtoCCY(ph)   SPtoCY (ph - TMARGIN - BMARGIN)

/* Client window size in char cells to frame (X window) size in pixels
 */
#define CCtoFPX(cw)   (SCtoPX (cw) + LMARGIN + RMARGIN)
#define CCtoFPY(ch)   (SCtoPY (ch) + TMARGIN + BMARGIN)

/* Frame size in pixels to client window size in pixels
 */
#define FPtoCPX(pw)  ((pw) - LMARGIN - RMARGIN)
#define FPtoCPY(ph)  ((ph) - TMARGIN - BMARGIN)

/* Client window size in pixels to frame size in pixels
 */
#define CPtoFPX(pw)  ((pw) + LMARGIN + RMARGIN)
#define CPtoFPY(ph)  ((ph) + TMARGIN + BMARGIN)

/***************************************************************************\
*                                                                           *
* 			      Event structures                              *
*                                                                           *
\***************************************************************************/



#define _XKeyEvents		( KeyPressMask )
#define _XKeyEventsTypes	( KeyPress | KeyRelease )

#define _XButEvents		( ButtonPressMask | ButtonReleaseMask )
#define _XButEventsTypes	( ButtonPress | ButtonRelease)
#define _XExpEvents		( ExposureMask )
#define _XExpEventsTypes	( Expose )
#define _XMouEvents		( PointerMotionMask | EnterWindowMask | \
				  LeaveWindowMask )
#define _XMMoEvents		( ButtonMotionMask )
#define _XFocEvents		( FocusChangeMask )
#define _XConfigEvents		( StructureNotifyMask | PropertyChangeMask)
#define _XAllEvents		( _XKeyEvents | _XButEvents | \
				  _XExpEvents | _XMouEvents | _XMMoEvents | \
				  _XFocEvents | _XConfigEvents)
#define _XCmdEvents		( _XKeyEvents | _XButEvents )


/***************************************************************************\
*									    *
*			    Frame data structures			    *
*									    *
\***************************************************************************/

typedef struct XEFrame {

    FrameIndex	xf_globalFrameID;	/* identifies this frame among all
					 * Frames belonging to all Trms; used
					 * in reporting input events.
					 */
    TrmFrameIndex
		xf_trmFrameIndex;	/* identifies this frame within
					 * the display or `Trm'.  Used
					 * for an index into the frame
					 * array of the trm
					 */
    boolean	xf_cursorState, xf_cursorHollow;

    boolean	xf_cursorHidden;	/* TRUE if the text cursor is hidden
					 * NOT YET USED
					 */

    Window	xf_window;		/* the X window handle that
					 * is specific to this frame
					 */
    XWindowAttributes	xf_windowInfo;	/* a little state information
					 * some events don't tell us
					 * if things have changed any.
					 * so we save it to check ...
					 */

    /* Colors to choose from
     */
    Pixmap	xf_CursorC, xf_MouseC,
		xf_MouseBgC, xf_BorderC,
		xf_CanvasBg;

    Pixel	xf_TextC, xf_BackC,
		xf_HLiteC, xf_BLiteC,
		xf_foreGround, xf_backGround,
    		xf_cursorMask;

    /* Information about the cursor for this frame
     */
    int		xf_mouseCursor;
    boolean	xf_mouseCursorHidden;

#if USESCROLL
    boolean	xf_scroll;
    boolean	xf_scrollDamaged;	/* set by CheckScrollExposeEvent,
					 * XEWipeScreen when the scrollbar
					 * is uncovered.  XEUpdateEnd
					 * repaints the scrollbar if this is
					 * set, and resets it.
					 */
    int		xf_thumbposition;
    int		xf_currentpercentage;
#endif
} XEFrame;

XEFrame *XEcurFrame;
#define CURXF	XEcurFrame->

#define XFglobalFrameID		CURXF	xf_globalFrameID
#define XFtrmFrameID		CURXF	xf_trmFrameIndex
#define XFcursorState		CURXF   xf_cursorState
#define XFcursorHollow		CURXF   xf_cursorHollow
#define XFcursorHidden		CURXF   xf_cursorHidden
#define XFwindow		CURXF	xf_window
#define XFwindowInfo		(CURXF	xf_windowInfo)
#define XFwidth			(XFwindowInfo.width)
#define XFheight		(XFwindowInfo.height)
#define XFTextC			CURXF	xf_TextC
#define XFBackC			CURXF	xf_BackC
#define XFHLiteC		CURXF	xf_HLiteC
#define XFBLiteC		CURXF	xf_BLiteC
#define XFBorderC		CURXF	xf_BorderC
#define XFCursorC		CURXF	xf_CursorC
#define XFMouseC		CURXF	xf_MouseC
#define XFMouseBgC		CURXF	xf_MouseBgC
#define XFForeGround		CURXF	xf_foreGround
#define XFBackGround		CURXF	xf_backGround
#define XFCursorMask		CURXF	xf_cursorMask
#define XFCanvasBack		CURXF	xf_CanvasBg
#define XFmouseCursor		CURXF	xf_mouseCursor
#define XFmouseCursorHidden	CURXF	xf_mouseCursorHidden

#if USESCROLL
#define XFscroll		CURXF	xf_scroll
#define XFscrollDamaged		CURXF	xf_scrollDamaged
#define XFthumbPosition		CURXF	xf_thumbposition
#define XFcurrentPercentage	CURXF	xf_currentpercentage
#endif

/***************************************************************************\
*									    *
*	    Terminal (display server connection) data structures	    *
*									    *
\***************************************************************************/

typedef struct XETrm {

    boolean	xt_detachHappened;	/* TRUE if server has detached but we
					 * haven't yet decommisioned the Trm
					 * that was connected to it.
					 */
    Display    *xt_display;		/* The display that this Trm
					 * is attached to.
					 */
    GC		xt_gc;			/* for drawing text */
    GC		xt_gc2;			/* for text selection highlighting */
    GC		xt_gc3;			/* for drawing scrollbars */

    int		xt_screen;
    int		xt_planeMask;		/* Current mask for display planes */

    XEvent	xt_xEvent;		/* XEvent */

    XEFrame    *xt_frames[MAXXFRAMES];	/* Here we keep only the addresses of
					 * the frames we create on this
					 * terminal (server).  We do no range
					 * checking on the frame indices,
					 * assuming instead that the functions
					 * that call us will never give us an
					 * out-of-range index.
					 */
    /* The following are really keyboard instance variables.  If multiple
     * keyboards (i.e., command input devices) are ever multiplexed over the
     * same engine connection, these should be placed in a separate structure.
     * For now we assume that each engine connection has only one command
     * input stream.
     */

/*  int		xt_pressed[8];	    /* records mouse buttons pressed */

    int		xt_shifts;
    int		xt_button, xt_focusing;

    int		xt_clickbutton, xt_dragbutton,
    		xt_dragx0, xt_dragy0, xt_dragx1, xt_dragy1;

    /* default frame params */
    int		xt_defaultFrameX, xt_defaultFrameY;
    int		xt_defaultFrameWidth, xt_defaultFrameHeight;
    int		xt_defaultIconX, xt_defaultIconY;
    boolean	xt_useClientSizes;
    boolean	xt_defaultFrameMapped;
    boolean	xt_defaultFrameIconic;
    char	xt_defaultFrameLabel[MAXLABELLEN+1];
    char	xt_defaultIconLabel[MAXLABELLEN+1];

    Cursor	xt_cursors[4], xt_blankcursor;

    Pixel	xt_fgpixel, xt_bgpixel, xt_bordercolor;
    unsigned int xt_borderwidth;
    char	*xt_defaultfont;

#if USESCROLL
    char	xt_xscrollbuffer[10];
    boolean	xt_scrolling, xt_scrolluping, xt_scrolldowning;
    boolean	xt_scrollPending;
#endif

    Widget	xt_widget;
    Window	xt_grabfocuswindow;
} XETrm;

XETrm	*XEcurTrm;
#define CURXT	XEcurTrm->

#define XTdetachHappened	CURXT	xt_detachHappened
#define XTdisplay		CURXT   xt_display
#define XTwidget		CURXT   xt_widget
#define XTgc			CURXT   xt_gc
#define XTgc2			CURXT   xt_gc2
#define XTgc3			CURXT   xt_gc3
#define XTscreen		CURXT   xt_screen
#define XTPlaneMask		CURXT	xt_planeMask

#define XTxEvent		CURXT   xt_xEvent
#define XTxAnyEvent		CURXT	xt_xEvent.xany
#define XTxKeyEvent		CURXT	xt_xEvent.xkey
#define XTxButtonEvent		CURXT	xt_xEvent.xbutton
#define XTxCrossingEvent	CURXT	xt_xEvent.xcrossing
#define XTxExposeEvent		CURXT	xt_xEvent.xexpose
#define XTxMotionEvent		CURXT	xt_xEvent.xmotion
#define XTxConfigureEvent	CURXT	xt_xEvent.xconfigure
#define XTxSelectionEvent	CURXT	xt_xEvent.xselection
#define XTxPropertyEvent	CURXT	xt_xEvent.xproperty
#define XTxMapEvent		CURXT	xt_xEvent.xmap
#define XTxMappingEvent		CURXT	xt_xEvent.xmapping

#define XTframes		(CURXT	xt_frames)

/* #define XTpressed		CURXT   xt_pressed */
#define XTshifts		CURXT   xt_shifts
#define XTbutton		CURXT   xt_button
#define XTfocusing		CURXT	xt_focusing

#define XTuseClientSizes	CURXT	xt_useClientSizes
#define ClientSizeW	1
#define ClientSizeH	2

#define XTdefaultFrameX		CURXT	xt_defaultFrameX
#define XTdefaultFrameY		CURXT	xt_defaultFrameY
#define XTdefaultFrameWidth	CURXT	xt_defaultFrameWidth
#define XTdefaultFrameHeight	CURXT	xt_defaultFrameHeight
#define XTdefaultFrameLabel	CURXT	xt_defaultFrameLabel
#define XTdefaultFrameFont	CURXT	xt_defaultFrameFont
#define XTdefaultFrameMapped	CURXT	xt_defaultFrameMapped
#define XTdefaultFrameIconic	CURXT	xt_defaultFrameIconic
#define XTdefaultIconX		CURXT	xt_defaultIconX
#define XTdefaultIconY		CURXT	xt_defaultIconY
#define XTdefaultIconLabel	CURXT	xt_defaultIconLabel
#define XTclickButton		CURXT	xt_clickbutton
#define XTdragButton		CURXT	xt_dragbutton
#define XTdragX0		CURXT	xt_dragx0
#define XTdragY0		CURXT	xt_dragy0
#define XTdragX1		CURXT	xt_dragx1
#define XTdragY1		CURXT	xt_dragy1
#define XTcursors		CURXT	xt_cursors
#define XTblankCursor		CURXT	xt_blankcursor
#define XTfgPixel		CURXT	xt_fgpixel
#define XTbgPixel		CURXT	xt_bgpixel
#define XTborderColor		CURXT	xt_bordercolor
#define XTborderWidth		CURXT	xt_borderwidth
#define XTdefaultFont		CURXT	xt_defaultfont
#define XTgrabFocusWindow	CURXT	xt_grabfocuswindow

#if USESCROLL
#define XTscrollBuffer		CURXT	xt_xscrollbuffer
#define XTscrolling		CURXT	xt_scrolling
#define XTscrolluping		CURXT	xt_scrolluping
#define XTscrolldowning		CURXT	xt_scrolldowning
#define XTscrollPending		CURXT	xt_scrollPending
#endif


/****************************************************************************\
*									     *
* 			Display Server control				     *
*									     *
\****************************************************************************/

#if XTOOLKIT
/* We cheat here by using the Toolkit to do the initialization work.
 * We just ignore the top-level widget that gets created.
 */
Display *
XEOpenDisplay ()
{
    extern int		Gargc;
    extern char	      **Gargv;

    static XrmOptionDescRec opTable[] = {
	{"-geometry",  XtNgeometry,  XrmoptionSepArg, (caddr_t) NULL},
    };

    XTwidget = XtInitialize ("emacs", "emacs", opTable,
			     XtNumber (opTable),
			     &Gargc, Gargv);
    if (XTwidget == NULL)
	return (NULL);
    return (XtDisplay (XTwidget));
}
#endif

#define SIGPIPEHANDLER	FALSE

#if SIGPIPEHANDLER
hidden
sigpipehandler ()
{
    DEBUG ("/* SIGPIPEHANDLER*/\n");
    if (XEcurTrm)
	XTdetachHappened = TRUE;
}
#endif


/* XEServerAvailable quickly decides if we have a chance of connecting to a
 * display server.  Returns TRUE if so, FALSE if not.  This is called by the
 * driver set up function TrmX11 to see if it should become the driver for
 * this session, and by XEServerConnect.
 *
 * If this returns TRUE, then eventually XECreateTrm will call XEServerConnect
 * to make the connection.  At that time, the connection attempt may still
 * fail because the server may have gone away since the session first started
 * up, or because the network has gone down, etc.
 * 
 * This is called whenever an Emacs terminal (X server connection) is to be
 * created.  If the terminal type name (TTtermTypeName, initially set from
 * TERM) is anything other than "X" or "x", Emacs will connect to the
 * server named by the environment variable DISPLAY.  This is normally the
 * case for the first terminal created when Emacs starts up.
 * 
 * If the terminal type name ($TERM) is "X", then Emacs will connect to
 * the server named by TTdeviceName, and will set the environment variable
 * DISPLAY to that value.  This is what happens when create-terminal is called
 *  to create windows on another X
 * display.  create-terminal sets TTtermDeviceName to the name of the X
 * server it wants to connect to, and then calls XECreateTrm.
 * 
 * In either case, the name of the server actually used for the connection
 * is copied into TTtermDeviceName, and TTtermTypeName is set to
 * "X".  This is done so that terminal-type-name will return "X", and so that
 * the next create-terminal will try to create another X server connection (to
 * whatever server is given by TTtermDeviceName or is named by DISPLAY at that
 * point).
 */
hidden boolean
XEServerAvailable ()
{
    register char  *dsp;

    if (XEcurTrm != NULL && XTdisplay != (Display *) NULL)
	return (TRUE);

    /* Try to take some hints that an X server is around somewhere.
     */
    dsp = getenv ("DISPLAY");

    /* If the terminal type implies that the X server is to be used, do our
     * best to use the value in TTtermDeviceName for DISPLAY.  (That will
     * still fail if it isn't a valid server name.)  Otherwise, use the
     * present value of DISPLAY, and record in it TTtermDeviceName.
     */
    if (strcmp (TTtermTypeName, "x") == SAME ||
	strcmp (TTtermTypeName, "X") == SAME ) {

	static char buf[MAXDSPLINELEN];

	Sprintf (buf, "DISPLAY=%s", TTtermDeviceName);
	(void) putenv (buf);
	dsp = TTtermDeviceName;
    } else if (dsp) {
	Strncpy (TTtermDeviceName, dsp, MAXDSPLINELEN);
    }

    if (dsp && *dsp) {
	/* DISPLAY names the X server we are to use.  Set the terminal type
	 * name to "X", so that terminal-type-name will return "X", and so
	 * that the next time we're called (by create-terminal) we will try to
	 * create another X server connection.
	 */
	Strcpy (TTtermTypeName, "X");
	return (TRUE);
    }

    /* We couldn't tell the easy way, so try opening and closing a
     * connection to the server.  In this case, TTtermTypeName will not be
     * changed, and TTtermDeviceName will be left set to "unknown".
     */
    {
	Display	   *Xdummy;

	if ((Xdummy = XOpenDisplay ("")) != NULL) {
	    XCloseDisplay (Xdummy);
	    return (TRUE);
	}
    }
    return (FALSE);
}

/* XEServerConnect opens a connection to the display server for the current
 * XETrm, if the XETrm is not already connected to a server.
 * Returns SUCCEED if it worked, FAIL if not.
 * This sets XTdisplay, XTwidget, XTscreen.
 * It uses the command line arguments via Gargc and Gargv.
 */
hidden success
XEServerConnect ()
{
    /* If this XETrm already has a server connection, leave it alone.
     */
    if (XTdisplay)
	return (SUCCEED);

    /* If we have no hope of connecting to a display server, return FAIL.
     * This will also set TTtermDeviceName and TTtermTypeName.
     */
    if (!XEServerAvailable ())
        return (FAIL);

    XTdisplay = XEOpenDisplay ();

    if (XTdisplay == NULL)
	return (FAIL);

    XTscreen = XDefaultScreen (XTdisplay);

/*    DEBUG2 ("XEServerConnect: connected to display 0x%lx\n", XTdisplay);*/

    TTkbdIsTty = FALSE;	    /* tell Emacs that input is not a tty */
    TTinStream = XConnectionNumber (XTdisplay);
			    /* input from the current X Display */

#if SIGPIPEHANDLER
    (void) signal (SIGPIPE, sigpipehandler);
#endif
    
#ifdef SIOCSPGRP
    {
	int pgrp = getpid ();

	(void) setpgrp (0, pgrp);
	(void) ioctl (TTinStream, SIOCSPGRP, &pgrp);
    }
#endif
    return (SUCCEED);
}


/***************************************************************************\
* 									    *
* 		Trm (display server connection) Control			    *
* 									    *
\***************************************************************************/

/* Here we keep only the addresses of the XETrms we create.  We do no range
 * checking on the Trm indices, assuming instead that the functions that
 * call us will never give us an out-of-range index.
 */
hidden XETrm *XETrms[MAXTERMS];

/* The following global variables are set from the application's resources.
 */
Pixel	fgpixel, bgpixel, bordercolor;
char   *geostr;
char   *fontname;
int	borderwidth;

char	defaultfont[256];   /* this is set to the name of the default font
			     * before reading the application resources.
			     */

#if XTOOLKIT
hidden int	one = 1;

hidden XtResource resources[] = {
    {XtNforeground, XtCForeground, XtRPixel, sizeof (Pixel),
		    (Cardinal)&fgpixel, XtRString, (caddr_t) "black"},
    {XtNbackground, XtCBackground, XtRPixel, sizeof (Pixel),
		    (Cardinal)&bgpixel, XtRString, (caddr_t) "white"},
    {XtNfont,	    XtCFont, XtRString, sizeof (char *),
		    (Cardinal)&fontname, XtRString, (caddr_t) defaultfont},
    {XtNborderWidth, XtCBorderWidth, XtRDimension, sizeof (Dimension),
		    (Cardinal)&borderwidth, XtRInt, (caddr_t) &one},
    {XtNborder,	    XtCBorderColor, XtRPixel, sizeof (Pixel),
		    (Cardinal)&bordercolor, XtRString, (caddr_t) "black"},
    {XtNgeometry,   XtCGeometry, XtRString, sizeof (char *),
		    (Cardinal)&geostr, XtRString, (caddr_t) NULL},
};

/* CopyResources copies the resource values for the given widget into the
 * global variables above so that XECreateTrm can get at them.
 */
CopyResources ()
{
    XtResource		rcopy[10];
    int			each;
    static boolean	done;

    if (done)
	return;				/* we've done it already */
    done = TRUE;

    for (each = 0; each < XtNumber (resources); each++)
	rcopy[each] = resources[each];

    XtGetApplicationResources (XTwidget, (caddr_t) NULL, rcopy, 
			       XtNumber (resources), NULL, (Cardinal) 0);
}
#endif	/* XTOOLKIT */

int
XEErrorHandler (disp, event)
Display *disp;
XErrorEvent *event;
{
    char errbuf[512];

    XGetErrorText (disp, event->error_code, errbuf, sizeof (errbuf));
    Fprintf (stderr, "XError on %s: %s\n", DisplayString (disp), errbuf);
    Fflush (stderr);
}

int
XEIOErrorHandler (disp)
Display *disp;
{
    (void) Checkpoint (0);  /* grievous sin or handy kludge? */
#if ASYNCPROCESSES
    ChanKillAll (CH_ALLTYPES);
#endif
    QuitSession ();

    Fprintf (stderr,
"Fatal error on X server %s -- Emacs must terminate. All of\n",
	     DisplayString (disp));
    Fprintf (stderr,
"the files that you were editing and have changed have been checkpointed.\n");

    Fflush (stderr);
    exit (1);
    /*NOTREACHED*/
}

/* XECreateTrm creates a XETrm object in this process, and connects to the
 * display server and creates the server half of the XETrm object.  Returns
 * the index of the XETrm, which may be passed to XESwitchTrm, XESuspendTrm,
 * et al.  Returns FAIL if it could not be created.
 */
hidden
XECreateTrm (ti)
TrmIndex ti;
{
    char		ch;
    XGCValues		gcv;
    extern char	       *ForcedFontName;

    if (XETrms[ti])
	return (ti);

/*    DEBUG2 ("XECreateTrm (%d);\n",ti);*/

    DoMalloc (XEcurTrm, (XETrm *), sizeof (XETrm), return (FAIL),
	      "XECreateTrm");
    XETrms[ti] = XEcurTrm;

    XTdisplay			= NULL;
    XTscreen			= NULL;

    if (XEServerConnect () < 0)
	return (FAIL);

    XTdetachHappened		= FALSE;
    XTshifts			= 0;
    XTbutton			= 0;

    XTdragButton		= 0;
    XTclickButton		= 0;
    XTfocusing			= FALSE;
    XTgrabFocusWindow		= (Window) NULL;


    Bzero (XTframes, sizeof (XTframes));

    /* Bzero (XTpressed, sizeof (XTpressed)); */

    XTdefaultFrameX			= 300;
    XTdefaultFrameY			= 150;
    XTdefaultFrameWidth			= 80;
    XTdefaultFrameHeight		= 45;
    XTuseClientSizes			= ClientSizeW | ClientSizeH;

    XTdefaultIconX			= 300;
    XTdefaultIconY			= 150;

    XTdefaultFrameIconic		= FALSE;
    XTdefaultFrameMapped		= FALSE;

    Sprintf (XTdefaultFrameLabel, "UniPress Emacs V2.20");
    Sprintf (XTdefaultIconLabel, "UniPress Emacs V2.20");

    Strcpy (defaultfont, ForcedFontName ? ForcedFontName : "fixed");

    /* Copy the resources.  Must be done after setting defaultfont.
     */
    CopyResources ();

    /* Set the parameters of this XETrm from the values we just read into the
     * global variables.
     */
    XTfgPixel			= fgpixel;
    XTbgPixel			= bgpixel;
    XTborderWidth		= borderwidth > 0 && borderwidth < 30 
					? borderwidth : 5;
    XTborderColor		= bordercolor;
    XTdefaultFont		= fontname;
    XTPlaneMask			= XTfgPixel ^ XTbgPixel;

    if (geostr) {
	int mask, x, y;
	unsigned int width, height;

	mask = XParseGeometry (geostr, &x, &y, &width, &height);

	XTuseClientSizes = ((mask & WidthValue) ? ClientSizeW : 0)
			 | ((mask & HeightValue) ? ClientSizeH : 0);

	if (mask & WidthValue)
	    XTdefaultFrameWidth = width;
	if (mask & HeightValue)
	    XTdefaultFrameHeight = height;

	if (mask & XValue)
	    XTdefaultFrameX = x;
	if (mask & YValue)
	    XTdefaultFrameY = y;
    }

#if USESYNC
    Fprintf (stderr, "XSynchronize\n");
    XSynchronize (XTdisplay, 1);
#endif

    /* Set up the graphics context used for drawing text
     */
    gcv.function	= GXcopy;
    gcv.fill_style	= FillSolid;
    XTgc = XCreateGC (XTdisplay, XRootWindow(XTdisplay,XTscreen),
			GCFunction | GCFillStyle, &gcv);

    /* Set up the graphics context used for highlighting.
     */
    gcv.function	= GXxor;
    gcv.fill_style	= FillSolid;
    XTgc2 = XCreateGC (XTdisplay, XRootWindow(XTdisplay,XTscreen),
			GCFunction | GCFillStyle,
			&gcv);

    XSetErrorHandler (XEErrorHandler);
    XSetIOErrorHandler (XEIOErrorHandler);

#if USESCROLL
    InitScrollBars ();
#endif

    InitMouseCursors ();
    InitKeyboard ();

    return (ti);		/* return index of this term */
}

/* XESwitchTrm makes the Trm indexed by ti be the current Trm
 */
hidden
XESwitchTrm (ti)
TrmIndex ti;
{
    XEcurTrm = XETrms[ti];
/*    DEBUG3 ("XESwitchTrm (%d); display 0x%lx\n", ti, XTdisplay);*/
}

/* NOTE:  The DestroyTrm method is called after XESwitchTrm has switched to
 * the proper XETrm.
 */
hidden
XEDestroyTrm (ti)
TrmIndex ti;
{
    register XETrm *xt = XETrms[ti];

/*    DEBUG2 ("XEDestroyTrm (%d);\n",ti);*/

    XCloseDisplay (xt->xt_display);

    DoFree (xt, "XEDestroyTrm");
    XETrms[ti] = NULL;
}

hidden
XESuspendTrm (ti)
TrmIndex ti;
{
/*    DEBUG2 ("XESuspendTrm (%d);\n",ti);*/
#ifdef lint
    ti = ti;
#endif
}

hidden
XEResumeTrm (ti)
TrmIndex ti;
{
/*    DEBUG2 ("XEResumeTrm (%d);\n",ti);*/
    /* Set the Current Trm to be the given */
    XEcurTrm = XETrms[ti];
}


/***************************************************************************\
* 									    *
* 			       Frame Control				    *
* 									    *
\***************************************************************************/


/* XECreateFrame creates a new frame on the current terminal (server).  The
 * argument is the global frame ID that uniquely identifies the frame among
 * all frames in the session, including those on other terminals.  This number
 * is placed in the frame field of the events generated by this frame.
 * Returns a term frame ID which identifies this frame only among the others
 * on this terminal; that number will be used to refer to this frame in calls
 * to XEResumeFrame, XESwitchFrame, XESuspendFrame, and XEDestroyFrame.  The
 * global frame ID is assigned by Emacs; the term frame ID is assigned here by
 * us.
 */
hidden TrmFrameIndex
XECreateFrame (globalID)
FrameIndex globalID;
{
    int			fi, dx, dy;
    Window		newXFrame;
    unsigned int	pw, ph;
    int			px, py;

    /* Find an unused slot in the frame table and take it over, or raise an
     * error and return if there are no slots left.
     */
    for (fi = 0; fi < MAXXFRAMES; fi++)
	if (!XTframes[fi])
	    break;
    if (fi >= MAXXFRAMES)
	return (FAIL);

    px = XTdefaultFrameX;
    py = XTdefaultFrameY;
    pw = XTdefaultFrameWidth;
    ph = XTdefaultFrameHeight;

    if (XTuseClientSizes & ClientSizeW)
	pw = CCtoFPX (pw);

    if (XTuseClientSizes & ClientSizeH)
	ph = CCtoFPY (ph);

    if (px < 0)
	px += DisplayWidth (XTdisplay, XTscreen) - pw;
    if (py < 0)
	py += DisplayHeight (XTdisplay, XTscreen) - ph;

    newXFrame = 
      XCreateSimpleWindow (XTdisplay,
			   XRootWindow(XTdisplay,XTscreen),   /* Parent */
			   px,				/* x */
			   py,				/* y */
			   pw,				/* width */
			   ph,				/* height */
			   XTborderWidth,		/* border width */
			   XTborderColor,		/* default border */
			   XTbgPixel			/* default backgrnd */
			  );

    DEBUG4 ("XECreateFrame (%d)  %dx%d\n", globalID, pw, ph);

    DoMalloc (XEcurFrame, (XEFrame *), sizeof (XEFrame), return (FAIL),
	      "XECreateFrame");

    XTframes[fi] = XEcurFrame;
    XTframes[fi]->xf_window = newXFrame;

    {
	XSizeHints sizehints;

	sizehints.flags = PPosition|PSize|PResizeInc;
	sizehints.x = px;
	sizehints.y = py;
	sizehints.width = pw;
	sizehints.height = ph;
	sizehints.width_inc = SCtoPX(1);
	sizehints.height_inc = SCtoPY(1);
	XSetNormalHints (XTdisplay, newXFrame, &sizehints);
    }

    {
	XWMHints wmhints;

	wmhints.flags = InputHint|IconPositionHint|StateHint;
	wmhints.input = TRUE;
	wmhints.icon_x = XTdefaultIconX;
	wmhints.icon_y = XTdefaultIconY;
	wmhints.initial_state = XTdefaultFrameIconic ? IconicState
						     : NormalState;
	XSetWMHints (XTdisplay, newXFrame, &wmhints);
    }

    XSelectInput (XTdisplay, XFwindow, _XAllEvents);

    {
	Cursor watch;
	
	watch = XCreateFontCursor (XTdisplay, XC_watch);
	XDefineCursor (XTdisplay, newXFrame, watch);
	XFreeCursor (XTdisplay, watch);
    }

#if FRAMEMGR && 0
    XStoreName (XTdisplay, XFwindow, DFframeLabel);  /* for get-frame-label */
    XSetIconName (XTdisplay, XFwindow, DFiconLabel); /* for get-icon-label */
#endif

    XGetWindowAttributes (XTdisplay, XFwindow, &XFwindowInfo);

    /* Init the colors
     */
    XFMouseC		= BlackPixel (XTdisplay, XTscreen); 
						/* Mouse Color		*/
    XFCursorC		= XTfgPixel;		/* Cursor Color		*/
    XFBorderC		= XTborderColor;	/* Border Color		*/
    XFCanvasBack	= XTfgPixel;		/* Canvas background    */
    XFTextC		= XTfgPixel;		/* Text Color		*/
    XFBLiteC		= XTfgPixel;		/* Highlite background  */
    XFForeGround	= XTfgPixel;		/* ForeGround color	*/

    XFHLiteC		= XTbgPixel;		/* HiteLite Color	*/
    XFMouseBgC		= XTbgPixel;		/* Mouse Background	*/
    XFBackGround	= XTbgPixel;		/* BackGround color	*/
    XFBackC		= XTbgPixel;		/* Back of characters   */

    XFCursorMask	= XFCursorC ^ XFBackC;

    XSetPlaneMask (XTdisplay, XTgc2, XTPlaneMask);
    XSetForeground (XTdisplay, XTgc2, XFCursorMask);

    XFcursorState	= FALSE;
    XFcursorHollow	= FALSE;
    XFcursorHidden	= FALSE;

    XFmouseCursor	= 0;

#if USESCROLL
    NewScrollBar ();
#endif

    XFglobalFrameID	= globalID;
    XFtrmFrameID	= fi;

#if 0
    /* We set DFisMapped FALSE here to tell Emacs that the window is
     * initially unmapped.  Later Emacs will call TTResume, which will map
     * the window (XMapRaised).  This will cause the server to send a
     * MapNotify event, which we will service in XEGetEvent.
     */
    DFisMapped = FALSE;
#endif

#if 1
    XStoreName (XTdisplay, XFwindow, XTdefaultFrameLabel);
    XSetIconName (XTdisplay, XFwindow, XTdefaultIconLabel);
    if (DFisMapped=XTdefaultFrameMapped)
	XMapWindow (XTdisplay, XFwindow);
#endif

    return (fi);
}

hidden
XESwitchFrame (fi)
FrameIndex fi;
{
/*    DEBUG2 ("XESwitchFrame (%d);\n", fi);*/
    XEcurFrame = XTframes[fi];
}

hidden
XEDestroyFrame (fi)
FrameIndex fi;
{
    XEvent ev;

/*    DEBUG2 ("XEDestroyFrame (%d);\n", fi);*/

    XDestroyWindow (XTdisplay, XTframes[fi]->xf_window);
#ifdef INCREDIBLE_FLUSHING
    XEFlushOutput ();
#endif

    while (XCheckWindowEvent (XTdisplay, XTframes[fi]->xf_window, _XAllEvents,
			     &ev)) {
      /* eat it */
    }
    XTframes[fi]->xf_window = NULL;

    DoFree (XTframes[fi], "XEDestroyFrame");
    XTframes[fi] = NULL;
}

hidden
XESuspendFrame (fi)
FrameIndex fi;
{
    DEBUG2 ("XESuspendFrame (%d);\n", fi);

    XUnmapWindow (XTdisplay, XFwindow);
#ifdef INCREDIBLE_FLUSHING
    XEFlushOutput ();
#endif
}

hidden
XEResumeFrame (fi)
FrameIndex fi;
{
    DEBUG2 ("XEResumeFrame (%d);\n", fi);

    XEcurFrame = XTframes[fi];

    XMapRaised (XTdisplay, XFwindow);

#ifdef INCREDIBLE_FLUSHING
    XEFlushOutput ();
#endif
}

/***************************************************************************\
*									    *
* 			    Frame layout management			    *
*									    *
\***************************************************************************/

#if FRAMEMGR			/* defined in Trm.h */

/**********************************************************************/

hidden
XESetFrameLocation (x, y)
{
/*    DEBUG3 ("XESetFrameLocation (%d, %d);\n", x, y);*/
    XMoveWindow (XTdisplay, XFwindow, x, y);
}

/**********************************************************************/

hidden
XESetFrameSize (w, h)
unsigned int w, h;
{
/*    DEBUG3 ("XESetFrameSize (%d, %d);\n", w, h);*/
    /* set WM hints to make happen? */
    XResizeWindow (XTdisplay, XFwindow, (unsigned int) w, (unsigned int) h);
}


/**********************************************************************/

hidden
XESetFrameClientSize (w, h)
int w, h;
{
/*    DEBUG3 ("XSetClientSize (%d, %d);\n", w, h);*/
    /* set WM hints to make happen? */
    XResizeWindow (XTdisplay, XFwindow,
		    (unsigned int) CCtoFPX (w),
		    (unsigned int) CCtoFPY (h));
}

/**********************************************************************/

hidden
XEOpenFrame ()
{
    XWMHints hints;

    DEBUG ("XEOpenFrame ();\n");
    
#if 1
    XMapRaised (XTdisplay, XFwindow);
#else
    hints.initial_state = NormalState;
    hints.flags = StateHint;
    XSetWMHints (XTdisplay, XFwindow, &hints);
#endif
}

/* XECloseFrame iconifies the current frame.
 *
 * According to the X11 Xlib Programming Manual, the window manager is
 * supposed to iconify/deiconify the window in response to the setting of the
 * StateHint.  But none of twm, awm, uwm, or wm do so!
 */
hidden
XECloseFrame ()
{
    XWMHints hints;

    DEBUG ("XECloseFrame ();\n");
    
#if 1
    XUnmapWindow (XTdisplay, XFwindow);
#else
    hints.initial_state = InactiveState;    /*IconicState*/
    hints.flags = StateHint;
    XSetWMHints (XTdisplay, XFwindow, &hints);
#endif
}

hidden
XEShowFrame ()
{
    DEBUG ("XEShowFrame ();\n");
    XMapRaised (XTdisplay, XFwindow);
}

hidden
XEHideFrame ()
{
    DEBUG ("XEHideFrame ();\n");
    XUnmapWindow (XTdisplay, XFwindow);
}


hidden
XEFrameToBottom ()
{
/*    DEBUG ("XEFrameToBottom ();\n");*/
    XLowerWindow (XTdisplay, XFwindow);
}

hidden
XEFrameToTop ()
{
/*    DEBUG ("XEFrameToTop ();\n");*/
    XRaiseWindow (XTdisplay, XFwindow);
}

hidden
XEFrameGrabInputFocus ()
{
    XWindowAttributes xwa;

    DEBUG ("XEFrameGrabInputFocus ();\n");
    XGetWindowAttributes (XTdisplay, XFwindow, &xwa);
    if (xwa.map_state == IsUnmapped) {
	XMapRaised (XTdisplay, XFwindow);
	XTgrabFocusWindow = XFwindow;
    } else {
	XRaiseWindow (XTdisplay, XFwindow);
	XSetInputFocus (XTdisplay, XFwindow, RevertToParent, CurrentTime);
    }
}

/****************  frame and icon shape, label, image  **********************/

hidden
XESetFrameDefaultShape (s)
char *s;
{
    int		x, y;
    unsigned	w, h;

    if (s && sscanf (s, "%d %d %d %d", &x, &y, &w, &h) == 4) {
	DEBUG5 ("XSetFrameDefaultShape (%d, %d, %d, %d);\n", x, y, w, h);
	XTdefaultFrameX		= x;
	XTdefaultFrameY		= y;
	XTdefaultFrameWidth	= w;
	XTdefaultFrameHeight	= h;
	XTuseClientSizes	= ClientSizeW | ClientSizeH;
    }
}

hidden
XESetFrameShape (s)
char *s;
{
    int		    x, y;
    unsigned int    w, h;

    if (s && sscanf (s, "%d %d %d %d", &x, &y, &w, &h) == 4) {
/*	DEBUG5 ("XESetFrameShape (%d, %d, %d, %d);\n", x, y, w, h);*/
#if 1
	w = CCtoFPX (w);
	h = CCtoFPY (h);
#endif
	XMoveResizeWindow (XTdisplay, XFwindow, x, y, w, h);
    }
}

hidden
XEGetFrameShape (s, maxlen)
char *s;
int maxlen;
{
    int		x, y;
    unsigned	w, h;

#ifdef lint
    maxlen = maxlen;
#endif
    XGetWindowAttributes (XTdisplay, XFwindow, &XFwindowInfo);
    x = XFwindowInfo.x;
    y = XFwindowInfo.y;
    w = XFwindowInfo.width;
    h = XFwindowInfo.height;

#if 1
    w = FPtoCCX (w);
    h = FPtoCCY (h);
#endif

/*    DEBUG5 ("XEGetFrameShape (&i, &i, &i, &i); => (%d, %d, %d, %d)\n",
	    x, y, w, h);*/
    Sprintf (s, "%d %d %d %d", x, y, w, h);
}

hidden
XESetFrameLabel (s)
char *s;
{
/*    DEBUG2 ("XESetFrameLabel (\"%s\");\n", s);*/
    XStoreName (XTdisplay, XFwindow, s);
}

hidden
XEGetFrameLabel (s, maxlen)
char *s;
int maxlen;
{
#ifdef lint
    maxlen = maxlen;	    /* LATER: pay attention to this, or core will */
#endif
    /* WORK HERE !!!! */
    XFetchName (XTdisplay, XFwindow, &s);
/*    DEBUG2 ("XEGetFrameLabel (\"%s\");\n", s);*/
}

hidden
XESetIconLabel (s)
char *s;
{
/*    DEBUG2 ("XESetIconLabel (\"%s\");\n", s);*/
    XSetIconName (XTdisplay, XFwindow, s);
}

hidden
XEGetIconLabel (s, maxlen)
char *s;
int maxlen;
{
#ifdef lint
    maxlen = maxlen;	    /* LATER: pay attention to this, or core will */
#endif
    /* WORK HERE!!! */
    XGetIconName (XTdisplay, XFwindow, &s);
/*    DEBUG2 ("XEGetIconLabel (\"%s\");\n", s);*/
}

hidden
XESetIconImage (s)
char *s;
{
/*    DEBUG2 ("XESetIconImage (\"%s\");\n", s);*/
    XSetIconName (XTdisplay, XFwindow, s);
    /* WORK HERE!!!! */
}

hidden
XEGetIconImage (s, maxlen)
char *s;
int maxlen;
{
#ifdef lint
    maxlen = maxlen;	    /* LATER: pay attention to this, or core will */
#endif
    /* WORK HERE!!! */
    XGetIconName (XTdisplay, XFwindow, &s);
/*    DEBUG2 ("XEGetIconImage (\"%s\");\n", s);*/
}

#endif	/* FRAMEMGR */

/*******************************************************************\
*                                                                   *
* 			      X Event handling                      *
*                                                                   *
\*******************************************************************/


/* DragPending and CmdPending are given as predicates to CheckIfEvent.  They
 * return TRUE if any event of their class is pending.
 *
 *  DragPending	    by XEGetEvent
 *  CmdPending	    by XECommandEventPending
 */

hidden boolean
DragPending (display, event, mask)
Display	   *display;
XEvent	   *event;
int	    mask;
{
#ifdef lint
    display = display;
#endif
    return ((event->type == MotionNotify) &&
	    (((XMotionEvent *)event)->state & mask));
}

/* CmdPending returns true if the given event is an Emacs command event.
 * Command events are non-motion commands, such as keystrokes and mouse button
 * presses, that may change the appearance of the display.  When Emacs notices
 * that such events are pending, it pauses the any display update that may be
 * in progress and reads and processes the events.
 */
hidden boolean
CmdPending (display, event, ignore)
Display	   *display;
XEvent	   *event;
caddr_t	    ignore;
{
#ifdef lint
    ignore = ignore;
    display = display;
#endif
    return (   (event->type == KeyPress)
	    || (event->type == Expose)
	    || (event->type == ConfigureNotify)
	    || (event->type == ButtonPress)
    );
}


/***************************************************************************\
*                                                                           *
* 		XEBufferedEventsPending and XECommandEventPending           *
*                                                                           *
\***************************************************************************/


/* InternalEventPending returns TRUE if something has happened that will
 * cause XEGetEvent to return an Emacs event even though no X event is
 * pending.
 */
#if USESCROLL
#   define InternalEventPending() (XTdetachHappened || XTscrollPending)
#else
#   define InternalEventPending() (XTdetachHappened)
#endif
	


/* XEBufferedEventsPending returns nonzero if there are any events (including
 * mouse motions) that have been read from the server into the Xlib's input
 * buffer.  The next such event will be read by the next call to XEGetEvent.
 * When either XEBufferedEventsPending or SysAwaitEvent (which uses select(2)
 * on bsd Unix) claims that there are such events pending, the event
 * dispatcher (event.c) will call XEGetEvent to read them.
 * This is this X driver's chance to report any events that will not be
 * detected by select(2).
 */
hidden boolean
XEBufferedEventsPending ()
{
    boolean rv;

    rv = InternalEventPending ();

    if (!rv)
	rv = (XEventsQueued (XTdisplay, QueuedAfterFlush) != 0);

/*    DEBUG2 ("XEBufferedEventsPending:  %d\n", rv);*/
    return (rv);
}

/* XECommandEventPending returns nonzero if there are command events waiting
 * to be read by XEGetEvent.  Command events are non-motion commands that may
 * modify the display.  If we discover that such an event is pending, we
 * should return TRUE, which will inhibit the updating of the display, until
 * the pending input has been read by XEGetEvent and dispatched.
 */
hidden boolean
XECommandEventPending ()
{
    XEvent ev;
    boolean rv = FALSE;

    if (InternalEventPending ())
	rv = TRUE;
    else if (XCheckIfEvent (XTdisplay, &ev, CmdPending, (char *) NULL)) {
	XPutBackEvent (XTdisplay, &ev);
	rv = TRUE;
    }

/*    DEBUG2 ("XECommandEventPending:  %d\n", rv);*/
    return (rv);
}


/* EncodeKeyPress accepts an X key event, copies its ASCII-encoded
 * representation into the given buffer, and returns the length of the encoded
 * string.
 */
hidden int
EncodeKeyPress (event, buffer, bufsize)
XKeyEvent *event;
register char *buffer;
unsigned bufsize;
{
    int cc;

    cc = XLookupString (event, buffer, bufsize,
		        (KeySym *) NULL, (XComposeStatus *) NULL);

    if (cc == 1) {
	if (event->state & Mod1Mask)
	    *buffer |= 0x80;
    }
    return (cc);
}

/* FrameOfWindow returns the index of the Emacs frame that the 
 * X Window in the given event refers to.
 */
hidden FrameIndex
FrameOfWindow (w)
Window w;
{
    register FrameIndex fi;

    for (fi = 0; fi < MAXXFRAMES; fi++) {
	if (XTframes[fi] && w == XTframes[fi]->xf_window)
	    return (fi);
    }
    return (FAIL);
}

hidden
XEFocusIn ()
{
    DEBUG2 ("XEFocusIn: %d\n", TTfocusFrameIndex);
    XTfocusing = TRUE;
    SetTextCursor (XFcursorState);
}

hidden
XEFocusOut ()
{
    DEBUG2 ("XEFocusOut: %d\n", TTfocusFrameIndex);

    SetTextCursor (XFcursorState);
}

/* XEGetEvent reads engine events from the XServer-to-client stream.  If given
 * a non-NULL InputEvent pointer, it translates that engine input event into
 * the given Emacs InputEvent.
 *
 */
visible
XEGetEvent (ch, evp)
Channel	   *ch;
InputEvent *evp;
{
    XEFrame     *xframe;
    FrameIndex	frameindex;
    FrameIndex	oldFrameIndex;

    oldFrameIndex = curFrameIndex;

#if USESCROLL
    if (XTscrollPending && !XEventsQueued (XTdisplay, QueuedAfterReading)) {
	XTscrollPending = FALSE;

	Strncpy (ch->ch_inputBuffer, XTscrollBuffer, CHANINBUFSIZE);
	ch->ch_inputCount = strlen (XTscrollBuffer);

	SetEventCode (evp, EC_ChanInDone);
	/*SetEventFrame (evp, XEcurFrame->xf_globalFrameID);*/
	return (0);
    }
#endif

    if (XTdetachHappened ) {
	XTdetachHappened = FALSE;
	SetEventCode (evp, EC_EOF);
	return (0);
    }

    SetEventCode (evp, EC_Ignore);
    SetEventFrame (evp, -1);

    /* this XNextEvent will not flush the X output buffer, because Emacs never
     * gets here unless it knows that there is an event pending.
     */
    XNextEvent (XTdisplay, &XTxEvent);

    frameindex = FrameOfWindow (XTxAnyEvent.window);
    if (frameindex == FAIL) {
	DEBUG2 ("Event for dead window, event type %d\n", XTxEvent.type);
	return (0);
    }
    xframe = XTframes[frameindex];
    SetEventFrame (evp, xframe->xf_globalFrameID);

    switch (XTxEvent.type) {
	case ConfigureNotify: {

	    /* CROCK: For each real resize, we SOMETIMES get two
	     * ConfigureNotify events.  I believe this is due to the window
	     * manager.  (Try running without one to find out for sure!)
	     * The first one seems to report the
	     * window's position relative to its parent.
	     * For twm, this always has x coord of zero.
	     */

	    SetEventCode (evp,		EC_FrameGeometry);

	    SetEventXLoc (evp,		XTxConfigureEvent.x);
	    SetEventYLoc (evp,		XTxConfigureEvent.y);
	    SetEventWidth (evp,		XTxConfigureEvent.width);
	    SetEventHeight (evp,	XTxConfigureEvent.height);
	    SetEventClientWidth (evp,	FPtoCCX (XTxConfigureEvent.width));
	    SetEventClientHeight (evp,  FPtoCCY (XTxConfigureEvent.height));

	    DEBUG7 ("Frame Geometry %dx%d (%dx%d) @ %d,%d ",
		     FPtoCCX (XTxConfigureEvent.width),
		     FPtoCCY (XTxConfigureEvent.height),
		     evp->Width, evp->Height, evp->XLoc, evp->YLoc
		   );

#if 1	/* avoid round-trip */
	    XFwidth = XTxConfigureEvent.width;
	    XFheight = XTxConfigureEvent.height;
#else
 	    XGetWindowAttributes (XTdisplay,
				    xframe->xf_window,
				    &(xframe->xf_windowInfo));
#endif
	    break;
	}

	case GraphicsExpose:
	case Expose:

#if USESCROLL
	    CheckScrollExposeEvent ();
#endif

	    SetEventXLoc (evp,		PPtoCX (XTxExposeEvent.x));
	    SetEventYLoc (evp,		PPtoCY (XTxExposeEvent.y));
	    SetEventWidth (evp,		SPtoCX (XTxExposeEvent.width));
	    SetEventHeight (evp,	SPtoCY (XTxExposeEvent.height));

	    SetEventCode (evp,		EC_RepairDamage);

	    DEBUG5 ("Expose %d %d %d %d",
		     evp->XLoc, evp->YLoc, evp->Width, evp->Height);
	    break;

	case DestroyNotify:
	    DEBUG ("DestroyNotify");
	    SetEventCode (evp, EC_DestroyFrame);
	    break;

	case PropertyNotify: {
		switch (XTxPropertyEvent.atom) {
		    /* The X11r3 documentation says that window managers will
		     * change the hints property when the window is
		     * iconified/de-iconified, but none of awm, twm, uwm, or
		     * wm do so!  We only get these events when Emacs itself
		     * changes the property, through XECloseFrame/XEOpenFrame.
		     */
		    case XA_WM_HINTS: {
			XWMHints *hints;
			int state;

			hints = XGetWMHints (XTdisplay, XFwindow);
			state = hints->initial_state;
			if (state == IconicState || state == InactiveState) {
			    DEBUG ("CloseFrame");
			    /*SetEventCode (evp,  EC_CloseFrame);*/
			} else {
			    DEBUG ("OpenFrame");
			    SetEventCode (evp,  EC_OpenFrame);
			}
			XFree ((caddr_t) hints);
		    }
		    break;
		    case XA_WM_NORMAL_HINTS: {
			XSizeHints  hints;

			XGetSizeHints (XTdisplay, XFwindow, &hints,
					XA_WM_NORMAL_HINTS);
			DEBUG4 ("NormalHints flags=%ld, %dx%d",
				hints.flags, hints.width, hints.height);
		    }
		    break;
#if 0
		    /* The Inter-Client Conventions talks about this, but our
		     * X11r3 doesn't have it!
		     */
		    case XA_WM_STATE: {
			Atom target;
			int format;
			unsigned long bytesafter;
			unsigned char *data;
			unsigned long count;

			if (XGetWindowProperty (XTdisplay, XFwindow,
						XA_WM_STATE,
						0L, 1000000L,
						False, AnyPropertyType,
						&target, &format, 
						&count,
						&bytesafter,
						&data) == Success) {
			    if (((int) data) == IconicState) {
				DEBUG ("CloseFrame");
				SetEventCode (evp,  EC_CloseFrame);
			    } else {
				DEBUG ("OpenFrame");
				SetEventCode (evp,  EC_OpenFrame);
			    }
			    XFree ((caddr_t) state);
			}
		    }
		    break;
#endif
		    default: 
		    DEBUG2 ("PropertyNotify %ld", (long)XTxPropertyEvent.atom);
		    break;
		}
	    }
	    break;

	case MapNotify: 
	    /* We get MapNotify when the window has just been really mapped
	     * (made visible), and when it is opened from an icon.
	     */
	    DEBUG ("MapFrame");
	    SetEventCode (evp, EC_FrameMapped);

	    if (XTgrabFocusWindow && XTgrabFocusWindow == XTxMapEvent.window) {
		DEBUG ("; grab input focus");
		XSetInputFocus (XTdisplay, XTgrabFocusWindow,
			       RevertToParent, CurrentTime);
		XTgrabFocusWindow = (Window) NULL;
	    }
	    break;

	case UnmapNotify:
	    DEBUG ("UnmapFrame");
	    SetEventCode (evp, EC_FrameUnmapped);
	    break;

	case MappingNotify:
	    /* somebody changed a keycode-to-keysym mapping */
	    if (XTxMappingEvent.request == MappingKeyboard)
	    	XRefreshKeyboardMapping (&XTxMappingEvent);
	    break;

	case EnterNotify: 
	    DEBUG ("EnterNotify");
	    SetEventCode (evp, EC_EnterFrame);
	    if ((XTxCrossingEvent.detail != NotifyInferior)
		    && XTxCrossingEvent.focus) {
		DEBUG (" focus");
		SetEventCode (evp, EC_FocusIn);
	    }
	    break;

	case LeaveNotify: 
	    DEBUG ("LeaveNotify");
	    ShowMouseCursor (xframe);
	    SetEventCode (evp, EC_ExitFrame);
	    if ((XTxCrossingEvent.detail != NotifyInferior) 
		    && XTxCrossingEvent.focus) {
		DEBUG (" focus");
		SetEventCode (evp, EC_FocusOut);
	    }
	    break;

	case FocusIn:
	    DEBUG ("FocusIn");
	    SetEventCode (evp, EC_FocusIn);
	    break;

	case FocusOut:
	    DEBUG ("FocusOut");
	    SetEventCode (evp, EC_FocusOut);
	    break;

	case KeyPress: {
		int cc = EncodeKeyPress (&XTxKeyEvent,
					 ch->ch_inputBuffer,
					 (unsigned) CHANINBUFSIZE);

		if (cc != 0) {
		    if (cc == 1)
			HideMouseCursor (xframe);
		    ch->ch_inputCount = cc;
		    SetEventCode (evp, EC_ChanInDone);
		    DEBUG3 ("KeyPressed cc=%d \"%s\"",cc,ch->ch_inputBuffer);
		}
	    }
	    break;

	case ButtonPress:
	case ButtonRelease:
	    ShowMouseCursor (xframe);
	    DEBUG4 ("ButtonPressed/Released %d @ %d %d",
			XTxButtonEvent.button,
			PPtoCX (XTxButtonEvent.x),
			PPtoCY (XTxButtonEvent.y));
	    XTbutton = XTxButtonEvent.button;
#if USESCROLL
	    if (CheckScrollButtonEvent ())
		break;
#endif
	    if ((XTxButtonEvent.type == ButtonPress) &&
		  /* !XTfocusing && */
		  !XTdragButton && (XFmouseCursor == 0)) {
		XTclickButton = XTbutton;
		XEStartDrag (XTxButtonEvent.x, XTxButtonEvent.y);
	    } else if ((XTxButtonEvent.type == ButtonRelease) &&
		       /* !XTfocusing && */
		       XTdragButton && (XTdragButton == XTbutton)) {
		XEUnhighlightDrag ();
		XTdragButton = XTclickButton = 0;
		XFcursorState = FALSE;
		SetTextCursor (TRUE);
	    } else if ((XTxButtonEvent.type == ButtonRelease) &&
		       XTfocusing) {
		XTfocusing = FALSE;
	    }

	    SetEventCode (evp, ((XTxButtonEvent.type == ButtonPress)
				    ? EC_MouseDown : EC_MouseUp));
	    SetEventButton (evp, XTbutton);
	    SetEventCtrl   (evp, (XTxButtonEvent.state &ControlMask));
	    SetEventMeta   (evp, (XTxButtonEvent.state &Mod1Mask));
	    SetEventShift  (evp, (XTxButtonEvent.state &ShiftMask));
	    SetEventDouble (evp, FALSE);
	    SetEventXLoc   (evp, PPtoCX (XTxButtonEvent.x));
	    SetEventYLoc   (evp, PPtoCY (XTxButtonEvent.y));
	    break;

	case MotionNotify: {
	    int mask;

	    ShowMouseCursor (xframe);
	    if (XTxMotionEvent.state & Button1Mask) {
		XTbutton = 1;
		mask = Button1Mask;
	    } else if (XTxMotionEvent.state & Button2Mask) {
		XTbutton = 2;
		mask = Button2Mask;
	    } else if (XTxMotionEvent.state & Button3Mask) {
		XTbutton = 3;
		mask = Button3Mask;
	    } else
		XTbutton = 0;

	    if (XTbutton) {
		XEFlushOutput ();
		while (XCheckIfEvent (XTdisplay, (XEvent *) &XTxEvent,
					DragPending, (char *) mask))
		   continue;  /* eat it */
	    }

#if USESCROLL
	    if (CheckScrollMotionEvent ())
		break;
#endif
	    SetEventXLoc    (evp, PPtoCX (XTxMotionEvent.x));
	    SetEventYLoc    (evp, PPtoCY (XTxMotionEvent.y));
	    SetEventCtrl    (evp, (XTxMotionEvent.state & ControlMask));
	    SetEventMeta    (evp, (XTxMotionEvent.state & Mod1Mask));
	    SetEventShift   (evp, (XTxMotionEvent.state & ShiftMask));
	    SetEventDouble  (evp, FALSE);
	    /* don't want to drag when changing focus */
	    if (XTbutton) {
		DEBUG ("MouseDrag");
		if (XTclickButton && !XTdragButton   /* first time */
		      && (XTbutton = XTclickButton)
		      && ((XFmouseCursor == 0) || (XFmouseCursor == 2))) {
		    SetTextCursor (FALSE);
		    XEDrawCursor (XTdragX1, XTdragY1, TRUE);
		    XTdragButton = XTbutton;
		}
		if (XTdragButton == XTbutton) {
		    if (XEHighlightDrag (XTxMotionEvent.x, XTxMotionEvent.y))
			SetEventCode (evp, EC_MouseDrag);
		    else
			SetEventCode (evp, EC_Ignore);
		} else {
		    if (XTdragButton) {
			XEUnhighlightDrag ();
			XTdragButton = XTclickButton = 0;
			XFcursorState = FALSE;
			SetTextCursor (TRUE);
		    }
		    SetEventCode (evp, EC_MouseDrag);
		}

	    } else {
		SetEventCode (evp, EC_MouseMove);
		/*DEBUG ("MouseMove");*/
		return (0);
	    }
	    break;

	case SelectionRequest: {
	    DEBUG ("SelectionRequest");
	    break;
	}

	case SelectionNotify: {
	    Atom prop;

	    DEBUG ("SelectionNotify");
	    prop = XTxSelectionEvent.property;
	    if (prop != NULL) {
		Atom target;
		int format;
		unsigned long bytesafter;
		unsigned char *data;
		unsigned long count;

		if (XGetWindowProperty (XTdisplay, XFwindow,
					prop, 0L, 1000000L,
					False, AnyPropertyType,
					&target, &format, 
					&count,
					&bytesafter,
					&data) == Success) {
		    DEBUG3 (" \"%s\"[%d]", data, count);
		    Bcopy (data, ch->ch_inputBuffer, count);
		    ch->ch_inputCount = count;
		    XFree ((caddr_t) data);
		    SetEventCode (evp, EC_ChanInDone);
		    /*SetEventFrame (evp, XEcurFrame->xf_globalFrameID);*/
		}
	    }
	    break;
	}

	case ClientMessage:
	    DEBUG ("ClientMessage");
	case CirculateNotify:
	case GravityNotify:
	case ReparentNotify:
	case NoExpose:
	    SetEventCode (evp, EC_Ignore);
	    break;

	default:
	    Fprintf (stderr, "illegal event type %02d\n",
			   XTxEvent.type);
	    Fflush (stderr);
	    break; 

	}
    }

    DEBUG4 ("\tXevent %lx, Eevent %d Frame %d\n",
		XTxEvent.type, EventCodeOf (evp), EventFrameOf (evp));

    return (0);
}


/* XEUpdateFrame is called upon every frame update.  If it returns FAIL, the
 * default frame update mechanism will be invoked.  If it returns SUCCEED,
 * nothing further will be done to update the frame.
 */
hidden success
XEUpdateFrame ()
{
    return (FAIL);	    /* so DoDsp will update the frame */
}

/***************************************************************************\
*                                                                           *
* 			    Keyboard key mappings                           *
*                                                                           *
\***************************************************************************/

/* Special key strings.  These are supposed to be the same codes sent by the
 * keyboard in a terminal emulator (xterm), so that the same special key
 * description file may be used.  But X has no standard keysym-to-string
 * mappings for these.  Bummer.
 * Table is terminated by ky_string == NULL.
 */
#define initkey(c,s)	{ c, s, sizeof (s) - 1}

struct XEkey {
    KeySym	    ky_sym;
    char	   *ky_string;
    unsigned int    ky_strlen;
} XEkeys[] = {

    initkey (	XK_Home,	"\033[H"),
    initkey (	XK_Left,	"\033[D"),	/* Move left, left arrow */
    initkey (	XK_Up,		"\033[A"),	/* Move up, up arrow */
    initkey (	XK_Right,	"\033[C"),	/* Move right, right arrow */
    initkey (	XK_Down,	"\033[B"),	/* Move down, down arrow */

    initkey (	XK_F1,	    "\033[224z"),
    initkey (	XK_F2,	    "\033[225z"),
    initkey (	XK_F3,	    "\033[226z"),
    initkey (	XK_F4,	    "\033[227z"),
    initkey (	XK_F5,	    "\033[228z"),
    initkey (	XK_F6,	    "\033[229z"),
    initkey (	XK_F7,	    "\033[230z"),
    initkey (	XK_F8,	    "\033[231z"),
    initkey (	XK_F9,	    "\033[232z"),
    initkey (	XK_F10,	    "\033[233z"),

    initkey (	XK_L1,	    "\033[192z"),		/* XK_F11 */
    initkey (	XK_L2,	    "\033[193z"),		/* XK_F12 */
    initkey (	XK_L3,	    "\033[194z"),		/* XK_F13 */
    initkey (	XK_L4,	    "\033[195z"),		/* XK_F14 */
    initkey (	XK_L5,	    "\033[196z"),		/* XK_F15 */
    initkey (	XK_L6,	    "\033[197z"),		/* XK_F16 */
    initkey (	XK_L7,	    "\033[198z"),		/* XK_F17 */
    initkey (	XK_L8,	    "\033[199z"),		/* XK_F18 */
    initkey (	XK_L9,	    "\033[200z"),		/* XK_F19 */
    initkey (	XK_L10,	    "\033[201z"),		/* XK_F20 */

    initkey (	XK_R1,	    "\033[208z"),		/* XK_F21 */
    initkey (	XK_R2,	    "\033[209z"),		/* XK_F22 */
    initkey (	XK_R3,	    "\033[210z"),		/* XK_F23 */
    initkey (	XK_R4,	    "\033[211z"),		/* XK_F24 */
    initkey (	XK_R5,	    "\033[212z"),		/* XK_F25 */
    initkey (	XK_R6,	    "\033[213z"),		/* XK_F26 */
    initkey (	XK_R7,	    "\033[214z"),		/* XK_F27 */
    initkey (	XK_R8,	    "\033[A"),			/* XK_F28 */
    initkey (	XK_R9,	    "\033[216z"),		/* XK_F29 */
    initkey (	XK_R10,	    "\033[D"),			/* XK_F30 */
    initkey (	XK_R11,	    "\033[218z"),		/* XK_F31 */
    initkey (	XK_R12,	    "\033[C"),			/* XK_F32 */
    initkey (	XK_R13,	    "\033[220z"),		/* XK_F33 */
    initkey (	XK_R14,	    "\033[B"),			/* XK_F34 */
    initkey (	XK_R15,	    "\033[222z"),		/* XK_F35 */

#if 0
    initkey (	XK_Select,	""),	/* Select, mark */
    initkey (	XK_Print,	""),
    initkey (	XK_Execute,	""),	/* Execute, run, do */
    initkey (	XK_Insert,	""),	/* Insert, insert here */
    initkey (	XK_Undo,	""),	/* Undo, oops */
    initkey (	XK_Redo,	""),	/* redo, again */
    initkey (	XK_Menu,	""),
    initkey (	XK_Find,	""),	/* Find, search */
    initkey (	XK_Cancel,	""),	/* Cancel, stop, abort, exit */
    initkey (	XK_Help,	""),	/* Help, ? */
    initkey (	XK_Break,	""),

    initkey (	XK_Prior,	""),	/* Prior, previous */
    initkey (	XK_Next,	""),	/* Next */
    initkey (	XK_End,		""),	/* EOL */
    initkey (	XK_Begin,	""),	/* BOL */
#endif

    0, NULL, 0
};
#undef initkey

hidden
InitKeyboard ()
{
    struct XEkey *kp;

    for (kp = XEkeys; kp->ky_string; kp++) {
	XRebindKeysym (XTdisplay,
			kp->ky_sym,
			(KeySym *) NULL,	/* modifier list */
			0,			/* list length */
			kp->ky_string,		/* string that key sends */
			kp->ky_strlen);		/* length of that string */
    }
}

/****************************************************************************\
*									     *
* 				Mouse cursor				     *
*									     *
\****************************************************************************/

/* InitMouseCursors creates the mouse cursor images for the current XETrm.
 * This gets called once for each X server connection (XETrm), in XECreateTrm.
 * Each XETrm has its own set of mouse cursors, but we set them all up
 * identically here.
 */
hidden
InitMouseCursors ()
{
    Pixmap		p;
    GC			pgc;
    XGCValues		gcv;

    /* MouseTextCursor */
    XTcursors[0] = XCreateFontCursor (XTdisplay, XC_left_ptr);
    /* MouseModelineCursor */
    XTcursors[1] = XCreateFontCursor (XTdisplay, XC_sb_v_double_arrow);
    /* MouseDragDotCursor */
    XTcursors[2] = XCreateFontCursor (XTdisplay, XC_sb_up_arrow);
    /* MouseDragTextCursor */
    XTcursors[3] = XCreateFontCursor (XTdisplay, XC_hand2);

    p = XCreatePixmap (XTdisplay, XRootWindow(XTdisplay,XTscreen), 32, 32, 1);
    gcv.function    = GXcopy;
    gcv.fill_style  = FillSolid;
    gcv.foreground  = 0;
    pgc = XCreateGC (XTdisplay, p, GCForeground | GCFunction | GCFillStyle,
		     &gcv);
    XFillRectangle (XTdisplay, p, pgc, 0, 0,
		    (unsigned int) 32, (unsigned int) 32);
    
    XTblankCursor = XCreatePixmapCursor (XTdisplay, p, p, 
					 &XTfgPixel,
					 &XTbgPixel,
					 0, 0);
    XFreeGC (XTdisplay, pgc);
    XFreePixmap (XTdisplay, p);
}

/* HideMouseCursor makes the mouse cursor invisible.  It is called when a key 
 * event is read.
 */
hidden
HideMouseCursor (xf)
XEFrame *xf;
{
    /*DEBUG2 ("HideMouseCursor (%d);\n", xf->xf_globalFrameID);*/
    if (!xf->xf_mouseCursorHidden) {
	XDefineCursor (XTdisplay, xf->xf_window, XTblankCursor);
	xf->xf_mouseCursorHidden = TRUE;
    }
}

/* ShowMouseCursor makes the mouse cursor visible.  It is called on a button
 * release, mouse motion event, or frame exit.
 */
hidden
ShowMouseCursor (xf)
XEFrame *xf;
{
    /*DEBUG2 ("ShowMouseCursor (%d);\n", xf->xf_globalFrameID);*/
    if (xf->xf_mouseCursorHidden) {
	XDefineCursor (XTdisplay, xf->xf_window, 
			XTcursors[xf->xf_mouseCursor]);
	xf->xf_mouseCursorHidden = FALSE;
	XEFlushOutput ();
    }
}

/* XEMouseCursorToXY moves the mouse cursor to the given character position.
 */
hidden
XEMouseCursorToXY (x, y)
int	x, y;
{
    DEBUG3 ("XEMouseCursorToXY (%d, %d);\n", PCtoPX (x), PCtoPY (y));
    /* Note that the current frame may not be the one that the mouse cursor is
     * leaving, so this might not make the mouse cursor visible!
     */
    ShowMouseCursor (XEcurFrame);
    XWarpPointer (XTdisplay, None, XFwindow,
		  0, 0, 0, 0,
		  PCtoPX (x), PCtoPY (y));
}

/* XESetMouseCursor sets the mouse cursor to the given index.
 */
hidden
XESetMouseCursor (ci)
int ci;
{
    /*DEBUG2 ("XESetMouseCursor (%d);\n", ci);*/
    /* WORK */
    XFmouseCursor = ci;
    XDefineCursor (XTdisplay, XFwindow, XTcursors[ci]);
    XEFlushOutput ();
}


/***********************************************************************\
*                                                                       *
* 				Text cursor                             *
*                                                                       *
\***********************************************************************/


/* SetTextCursor inverts the pixels in a box the size of the character
 * blank at the location given by TTcurX and TTcurY.
 */
hidden
SetTextCursor (up)
boolean up;
{
    int hasFocus = TTfocusFrameIndex != XFtrmFrameID;

/*    DEBUG4 ("SetTextCursor (%d); / %d %d /\n", up, TTcurX, TTcurY);*/

    if (XTdragButton)
	return;

    if (XFcursorState != up)  {
	XFcursorState = up;
	if ((XFcursorHollow != hasFocus) && up)
	    XFcursorHollow = !XFcursorHollow;
	XEDrawCursor (PCtoPX (TTcurX), PCtoPY (TTcurY), !XFcursorHollow);
    } else if ((XFcursorHollow != hasFocus) && up) {
	XEDrawCursor (PCtoPX (TTcurX), PCtoPY (TTcurY), !XFcursorHollow);
	XFcursorHollow = !XFcursorHollow;
	XEDrawCursor (PCtoPX (TTcurX), PCtoPY (TTcurY), !XFcursorHollow);
    }
}


/****************************************************************************\
*									     *
* 				Fonts					     *
*									     *
\****************************************************************************/


/* XEOpenFont opens the font specified in the name fields of the given
 * EmacsFont structure.  It fills in the font metric
 * fields (fn_charWidth, etc.) with values computed from the
 * system-supplied font information. 
 * It fills in the fn_driverData field of the EmacsFont
 * with a system font descriptor (i.e., an XFontStruct), so that other parts
 * of this driver may pass it to X functions. 
 *
 * If the given font cannot be opened (usually due to an erroneous font name),
 * or if the font family name is "DefaultFont", opens the terminal's default
 * font.
 */
hidden
XEOpenFont (fn)
EmacsFont *fn;
{
    XFontStruct *xfont = NULL;

    DEBUG2 ("XEOpenFont (\"%s\");\n", fn->fn_fullName);

    if (strcmp (fn->fn_familyName, "DefaultFont") != SAME)
	xfont = XLoadQueryFont (XTdisplay, fn->fn_fullName);

    if (xfont == NULL)
	xfont = XLoadQueryFont (XTdisplay, XTdefaultFont);

    if (xfont == NULL) {
	Fprintf (stderr, "Couldn't open default font");
	exit (1);
    }

    fn->fn_driverData = (char *) xfont;

    /* copy the font metrics from the XFontStruct into our EmacsFont
     */
    fn->fn_charWidth 	= xfont->max_bounds.width;
    fn->fn_charHeight	= xfont->ascent + xfont->descent;
    fn->fn_baseLine	= xfont->ascent;
    
    DEBUG4 ("font width %d, height %d, base %d\n",
	     fn->fn_charWidth, fn->fn_charHeight, fn->fn_baseLine);

#if 1
    fn->fn_isFixedPitch = 1;    /* assume fixed width for now */
#else
    fn->fn_isFixedPitch = xfont->fixedwidth;
#endif
    return (SUCCEED);
}


/* XECloseFont closes the given font.
 */
hidden
XECloseFont (fn)
EmacsFont *fn;
{
    /*DEBUG2 ("XECloseFont (%d);\n",  fn->fn_fontIndex);*/
    XFreeFont (XTdisplay, (XFontStruct *) fn->fn_driverData);
}

/* XESetFrameFont switches to the given font.  When this is called, curFont
 * has already been set to the EmacsFont, so we can use FPtoCCX et al.
 */
hidden
XESetFrameFont (fn)
EmacsFont *fn;
{
    int		w, h;
    XSizeHints	hints;

    DEBUG2 ("XESetFrameFont (%d);\n", fn->fn_fontIndex);

    /* if not already open ... then do so */
    if (!fn->fn_driverData)
	XEOpenFont (fn);	/* open it */

    w = XFwidth;
    h = XFheight;

    hints.flags		= PResizeInc | PSize | PMinSize;
    hints.width		= w;
    hints.height	= h;
    hints.min_width	= SPtoCX (1);
    hints.min_height	= SPtoCY (1);
    hints.width_inc	= SPtoCX (1);
    hints.height_inc	= SPtoCY (1);

    XSetNormalHints (XTdisplay, XFwindow, &hints);

    PostFrameClientSize (TRUE, FPtoCCX (w), FPtoCCY (h));
#ifdef INCREDIBLE_FLUSHING
    XEFlushOutput ();
#endif
}


/***************************************************************************\
*                                                                           *
* 			Highlighting character cells                        *
*                                                                           *
\***************************************************************************/

#define wWidth	(XFwidth -LMARGIN-RMARGIN)
#define wHeight (XFheight-TMARGIN-BMARGIN)
#define bBound	(XFheight-BMARGIN)
#define rBound	(XFwidth -RMARGIN)
#define tBound	TMARGIN
#define lBound	LMARGIN

hidden
XEHighlightArea (x0, y0, x1, y1)
int x0, y0, x1, y1;
{
    /* assume font is fixed width for now
     */
    unsigned int width = curFont->fn_charWidth;
    unsigned int height = curFont->fn_charHeight;

    if ((x0 == x1) && (y0 == y1)) 
	return;

    if ((y0 == y1) && (y0 >= tBound) && (y0 <= bBound)) {
	if (x0 < x1) {
	    if (x1+width <= rBound)
		if (y0 <= bBound-height)
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x0+width, y0,
				   (unsigned int) (x1-x0),
				   (unsigned int) height);
		else
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x0+width, y0,
				   (unsigned int) (x1-x0),
				   (unsigned int) (bBound-y0));
	    else if (x0+width < rBound)
		if (y0 <= bBound-height)
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x0+width, y0,
			    (unsigned int) (rBound-x0-width),
			    (unsigned int) height);
		else
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x0+width, y0,
			    (unsigned int) (rBound-x0-width),
			    (unsigned int) (bBound-y0));
	} else {
	    if (x0 <= rBound)
		if (y1 <= bBound-height)
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x1, y1,
				   (unsigned int) (x0-x1),
				   (unsigned int) height);
		else
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x1, y1,
				   (unsigned int) (x0-x1),
				   (unsigned int) (bBound-y1));
	    else if (x1 < rBound)
		if (y1 <= bBound-height)
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x1, y1,
				   (unsigned int) (rBound-x1),
				   (unsigned int) height);
		else
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x1, y1,
				   (unsigned int) (rBound-x1),
				   (unsigned int) (bBound-y0));
	}
    } else if ((y0 < y1) && (y0 <= bBound)) {
	if (y0 >= tBound) {
	    if (x0+width <= XFwidth)
		if (y0 <= bBound-height)
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x0+width, y0,
				(unsigned int) (rBound - x0 - width),
				(unsigned int) height);
		else
		    XFillRectangle (XTdisplay, XFwindow, XTgc2, x0+width, y0,
				(unsigned int) (rBound - x0 -width),
				(unsigned int) (bBound - y0));
	    if (y1 <= bBound)
		  XFillRectangle (XTdisplay, XFwindow, XTgc2,
				 lBound, y0+height,
				 (unsigned int) wWidth,
				 (unsigned int) (y1-y0-height));
	    else
		  XFillRectangle (XTdisplay, XFwindow, XTgc2,
			lBound, y0+height,
			(unsigned int) wWidth,
			(unsigned int) (bBound-y0-height));
	} else {
	    if (y1 <= bBound)
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, tBound,
		      (unsigned int) wWidth,
		      (unsigned int) (y1-tBound));   /* tBound or BMARGIN? */
	    else
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, tBound,
		      (unsigned int) wWidth,
		      (unsigned int) wHeight);
	}
	if (y1+height <= bBound)
	    if (x1+width <= rBound)
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y1,
		  (unsigned int) (x1+width-lBound),  /* RMARGIN or lBound? */
		  (unsigned int) height);
	    else
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y1,
			       (unsigned int) wWidth,
			       (unsigned int) height);
	else if (y1 < bBound)
	    if (x1+width <= rBound)
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y1,
			       (unsigned int) (x1+width-lBound),
			       (unsigned int) (bBound-y1));
	    else
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y1,
			       (unsigned int) wWidth,
			       (unsigned int) (bBound-y1));
      } else if ((y1 < y0) && (y1 <= bBound)) {
	if (y0+height <= bBound)
	    if (x0 <= rBound)
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y0,
			       (unsigned int) (x0-lBound),
			       (unsigned int) height);
	    else
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y0,
			       (unsigned int) wWidth,
			       (unsigned int) height);
	else if (y0 < bBound)
	    if (x0 <= rBound)
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y0,
			       (unsigned int) (x0-lBound),
			       (unsigned int) (bBound-y0));
	    else
	      XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y0,
			     (unsigned int) wWidth,
			     (unsigned int) (bBound - y0));
	if (y1 >= tBound) {
	  if (x1 <= rBound)
	    if (y1 <= bBound-height)
		XFillRectangle (XTdisplay, XFwindow, XTgc2, x1, y1,
			       (unsigned int) (rBound - x1),
			       (unsigned int) height);
	    else
		XFillRectangle (XTdisplay, XFwindow, XTgc2, x1, y1,
			       (unsigned int) (rBound - x1),
			       (unsigned int) (bBound - y1));
	    if (y0 <= bBound)
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y1+height,
			       (unsigned int) wWidth,
			       (unsigned int) (y0 - y1 - height));
	    else
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, y1+height,
		      (unsigned int) wWidth,
		      (unsigned int) (bBound-y1-height));
	} else {
	    if (y0 <= bBound)
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, tBound,
			       (unsigned int) wWidth,
			       (unsigned int) (y0-tBound));
	    else
		XFillRectangle (XTdisplay, XFwindow, XTgc2, lBound, tBound,
		      (unsigned int) wWidth,
		      (unsigned int) wHeight);
	}
    }
}

hidden
XEDrawCursor (x, y, filled)
int x, y;
boolean filled;
{
    /* assume font is fixed width for now */
    unsigned int width = curFont->fn_charWidth;
    unsigned int height = curFont->fn_charHeight;

    if ((x < 0) || (y < 0)) 
	return;

    if (x+width < rBound) {
	if (y+height < bBound) {
	    /* leave width and height alone */
	} else if (y < bBound) {
	    height = bBound - y;
	} else
	    width = 0;
    } else {
	if (y+height < bBound) {
	    if (x < rBound) {
		width = rBound - x;
	    } else
		width = 0;
	} else if ((y < bBound) && (x < rBound)) {
	    width = rBound - x;
	    height = bBound - y;
	} else
	    width = 0;
    }
    if (width > 0) {
	XFillRectangle (XTdisplay, XFwindow, XTgc2, x, y, width, height);
	if (!filled) {
	    XFillRectangle (XTdisplay, XFwindow, XTgc2,
			   x+1, y+1, 
			   (unsigned int) (width-2),
			   (unsigned int) (height-2));
	}
    }
}


/* Position in pixels to adjusted position in pixels (?)
 */
#define PtoPX(cx)   ((cx)- (((cx)-LMARGIN) % curFont->fn_charWidth))
#define PtoPY(cy)   ((cy)- (((cy)-TMARGIN) % curFont->fn_charHeight))

/* XEStartDrag is invoked by the mouse-button-down event handler.
 * It sets things up for XEHighlightDrag, which will be called when the
 * mouse is moved.
 */
hidden
XEStartDrag (x, y)
int x, y;
{
    XTdragX1 = XTdragX0 = PtoPX (x);
    XTdragY1 = XTdragY0 = PtoPY (y);
}

#define BEFORE(x0,y0,x1,y1)	((y0 < y1) || ((y0 == y1) && (x0 < x1)))
#define AFTER(x0,y0,x1,y1)	((y0 > y1) || ((y0 == y1) && (x0 > x1)))

/* XEHighlightDrag is called from the MotionNotify event handler.
 * It returns TRUE if the event should be reported to Emacs as a mouse drag
 * event (EC_MouseDrag), or FALSE if the event should be ignored (EC_Ignore).
 */
hidden boolean
XEHighlightDrag (xx, yy)
int xx, yy;
{
    int x, y;

    if (xx < LMARGIN)
	xx = LMARGIN;
    if ((yy < TMARGIN) && (yy >= 0))
	yy = TMARGIN;
    x = PtoPX (xx);
    y = PtoPY (yy);

    if (yy < TMARGIN)
      y = -1;

    if ((x == XTdragX1) && (y == XTdragY1))
	return (FALSE);

    if (y == XTdragY1) {
	XEHighlightArea (XTdragX1, XTdragY1, x, y);
	if (((x < XTdragX1) && BEFORE (XTdragX0, XTdragY0, XTdragX1, XTdragY1)) ||
	    ((x > XTdragX1) && AFTER (XTdragX0, XTdragY0, XTdragX1, XTdragY1))) {
	    XEDrawCursor (XTdragX1, XTdragY1, TRUE);
	    if (((x < XTdragX1) && BEFORE (x, y, XTdragX0, XTdragY0)) ||
	      ((x > XTdragX1) && AFTER (x, y, XTdragX0, XTdragY0))) {
		XEDrawCursor (XTdragX0, XTdragY0, TRUE);
	    }
	}
	if (((x < XTdragX1) && !AFTER (XTdragX0, XTdragY0, x, y)) ||
	    ((x > XTdragX1) && !BEFORE (XTdragX0, XTdragY0, x, y))) {
		XEDrawCursor (x, y, TRUE);
	}
    } else if (y < XTdragY1) {
	XEHighlightArea (XTdragX1, XTdragY1, x, y);
	if (BEFORE (XTdragX0, XTdragY0, XTdragX1, XTdragY1)) {
	    XEDrawCursor (XTdragX1, XTdragY1, TRUE);
	    if (BEFORE (x, y, XTdragX0, XTdragY0))
		XEDrawCursor (XTdragX0, XTdragY0, TRUE);
	}
	if (!AFTER (XTdragX0, XTdragY0, x, y))
	    XEDrawCursor (x, y, TRUE);
    } else {
	XEHighlightArea (XTdragX1, XTdragY1, x, y);
	if (AFTER (XTdragX0, XTdragY0, XTdragX1, XTdragY1)) {
	    XEDrawCursor (XTdragX1, XTdragY1, TRUE);
	    if (AFTER (x, y, XTdragX0, XTdragY0))
		XEDrawCursor (XTdragX0, XTdragY0, TRUE);
	}
	if (!BEFORE (XTdragX0, XTdragY0, x, y))
	    XEDrawCursor (x, y, TRUE);
    }
    XTdragX1 = x;
    XTdragY1 = y;
    return (TRUE);
}

/* XEUnhighlightDrag undoes the most recent highlighting.
 */
hidden
XEUnhighlightDrag ()
{
    XEHighlightArea (XTdragX1, XTdragY1, XTdragX0, XTdragY0);
    XEDrawCursor (XTdragX1, XTdragY1, TRUE);
}

#define MG 0

#if MG	    /* experiment with character-cell highlighting */

DrawRect (x0, y0, x1, y1)
int x0, y0, x1, y1;
{
    unsigned int w;

    if (x1 < 0)
	w = rBound - PCtoPX (x0); 
    else
	w = SCtoPX (x1-x0);
    
    XFillRectangle (XTdisplay, XFwindow, XTgc2,
		   PCtoPX (x0), PCtoPY (y0),
		   w, (unsigned int) SCtoPY (y1-y0+1));
}

CHighlightArea (x0, y0, x1, y1)
int x0, y0, x1, y1;
{
    if (y0 == y1) {
	/* region is a piece of one line */
	DrawRect (x0, y0, x1, y1);
    } else {
	/* region spans two or more lines */
	DrawRect (x0, y0, -1, y0);	/* draw first line */
	if (y1 > y0 + 1) {
	    /* region spans more than two lines */
	    DrawRect (1, y0 + 1, -1, y1);/* draw block of entire lines */
	}
	DrawRect (1, y1, x1, y1);	/* draw last line */
    }
}

hidden WiredFunction
WXHighlightArea ()
{
    int x0, y0, x1, y1;

    x0 = getnum (": x0 "); 
    y0 = getnum (": y0 "); 
    x1 = getnum (": x1 "); 
    y1 = getnum (": y1 ");
    CHighlightArea (x0, y0, x1, y1);
    return (0);
}
#endif /* MG experiment */

/****************************************************************************\
*									     *
* 				Display output				     *
*									     *
\****************************************************************************/

hidden
XEUpdateBegin ()
{
/*    DEBUG ("XEUpdateBegin\n");*/
    SetTextCursor (0);
}

hidden
XEUpdateEnd ()
{
/*    DEBUG ("XEUpdateEnd\n");*/
    SetTextCursor (1);
#ifdef INCREDIBLE_FLUSHING
    XEFlushOutput ();
#endif
#if USESCROLL
    RefreshScrollBar ();
#endif
}

hidden
XEFlushOutput ()
{
/*    DEBUG ("XEFlushOutput ();\n");*/
    XFlush (XTdisplay);
    /* XSync (XTdisplay, FALSE); */
}


hidden
XEInslines (n)
register int n;
{
    register int topregion, bottomregion;
    register int length, newtop;

    /* DEBUG2 ("XEInslines (%d);\n", n); */

    if (TTcurY > TTcurScrRegBottom)
        return;
    topregion = TTcurY;
    bottomregion = TTcurScrRegBottom - n;
    newtop = TTcurY + n;
    length = (bottomregion - topregion) + 1;
    if ((length > 0) && (newtop <= TTcurScrRegBottom)) {
	XCopyArea (XTdisplay, XFwindow, XFwindow, XTgc, 
		   PCtoPX (1),		    /* OPTIMIZES to LMARGIN */
		   PCtoPY (topregion),
		   FPtoCPX (XFwidth),
		   SCtoPY (length),
		   (unsigned int) PCtoPX (1),    /* OPTIMIZES to LMARGIN */
		   (unsigned int) PCtoPY (newtop));
    }
    newtop = MIN (newtop, TTcurScrRegBottom);
    length = newtop - topregion;
    XEHLmode (0);  /* temporary kludge. Anyone using it will set it first */
    if (length > 0) {
	XSetForeground (XTdisplay, XTgc, XFBackGround);
	XFillRectangle (XTdisplay, XFwindow, XTgc,
			PCtoPX (1),		    /* OPTIMIZES to LMARGIN */
			PCtoPY (topregion),
			(unsigned int) FPtoCPX (XFwidth),
			(unsigned int) SCtoPY (n));
    }
}

hidden
XEDellines (n)
register int n;
{
    /* DEBUG2 ("XEDellines (%d);\n", n); */

    if (TTcurY > TTcurScrRegBottom)
        return;
    if ((TTcurY + n) > TTcurScrRegBottom) {
        if (TTcurScrRegBottom > TTcurY) {
	  XSetForeground (XTdisplay, XTgc, XFBackC);
	  XFillRectangle (XTdisplay, XFwindow, XTgc,
			 PCtoPX (1),		    /* OPTIMIZES to LMARGIN */
			 PCtoPY (TTcurY),
			 (unsigned int) FPtoCPX (XFwidth),
			 (unsigned int) SCtoPY (TTcurScrRegBottom - TTcurY));
        }
    } else {
      XCopyArea (XTdisplay, XFwindow, XFwindow, XTgc, 
		PCtoPX (1),			    /* OPTIMIZES to LMARGIN */
		PCtoPY (TTcurY + n),
		FPtoCPX (XFwidth),
		SCtoPY (TTcurScrRegBottom - n + 1 - TTcurY),
		(unsigned int) PCtoPX (1),	    /* OPTIMIZES to LMARGIN */
		(unsigned int) PCtoPY (TTcurY));
	XSetForeground (XTdisplay, XTgc, XFBackC);
	XFillRectangle (XTdisplay, XFwindow, XTgc,
		     PCtoPX (1),		    /* OPTIMIZES to LMARGIN */
		     PCtoPY (TTcurScrRegBottom - n + 1),
		     (unsigned int) FPtoCPX (XFwidth),
		     (unsigned int) SCtoPY (n));
    }
}

hidden success
XESetScrollRegion (n)
int n;
{
    if ((n <= 0) || (n > DFframeClientHeight))
	TTcurScrRegBottom = DFframeClientHeight;
    else 
	TTcurScrRegBottom = n;
    /*DEBUG2 ("XESetScrollRegion (%d);\n", TTcurScrRegBottom);*/
    return (SUCCEED);
}


hidden
XEHLmode (on)
boolean on;
{
    /* DEBUG2 ("XEHLmode (%s);\n", on?"TRUE":"FALSE"); /* too many of these... */

    if (on) {
	XFTextC = XFHLiteC;
	XFBackC = XFBLiteC;
    } else {
	XFTextC = XFForeGround;
	XFBackC = XFBackGround;
    }
}

#define XFFontInfo		((XFontStruct *)(curFont->fn_driverData))

hidden
XEWritechars (start, end, OldLen)
register char       *start, *end;
int     OldLen;		    /* The old length of the current line */
{
#ifdef lint
    OldLen = OldLen;
#endif

    if (end < start)
	return;

    /*DEBUG6 ("XEWritechars (%c); at %d=>%d %d=>%d\n",
		*start,
		TTcurX, PCtoPX (TTcurX),
		TTcurY, PCtoPY (TTcurY)
		);*/
    XSetForeground (XTdisplay, XTgc, XFTextC);
    XSetBackground (XTdisplay, XTgc, XFBackC);
    XSetFont (XTdisplay, XTgc, XFFontInfo->fid);
    XDrawImageString (XTdisplay, XFwindow, XTgc,
		     PCtoPX (TTcurX),
		     PCtoPY (TTcurY) + XFFontInfo->ascent,
		     start,
		     end - start + 1);
    TTcurX += end - start + 1;
}

hidden
XEBlanks (n)
int n;
{
/*    DEBUG4 ("XEBlanks (%d, %d, %d);\n",
	    SCtoPX (curX), SCtoPY (curY), SCtoPX (n));*/

    if (n <= 0)
	return;
    XSetForeground (XTdisplay, XTgc, XFBackC);
    XFillRectangle (XTdisplay, XFwindow, XTgc,
		   PCtoPX (TTcurX),
		   PCtoPY (TTcurY),
		   (unsigned int) SCtoPX (n),
		   (unsigned int) curFont->fn_charHeight);
    TTcurX += n;
}

hidden
XETopos (row, column)
register    row, column;
{
/*    DEBUG3 ("XETopos (%d, %d);\n", column, row); */
    curX = column;
    curY = row;
}

hidden
XEReset ()
{
    XEWipeScreen ();		    /* clear the screen */
}

hidden
XEWipeScreen ()
{
    XEHLmode (FALSE);
    XClearWindow (XTdisplay, XFwindow);

    XFcursorState = FALSE;
    XFcursorHollow = FALSE;
    XFcursorHidden = FALSE;

    XTdragButton = XTclickButton = 0;

#if USESCROLL
    XFscrollDamaged = TRUE;
#endif
}

/* ARGSUSED */
hidden
XEWipeLine (oldHL, OldWidth)
{
#if 0
    DEBUG3 ("XEWipeLine (%d, %d); ", oldHL, OldWidth);
    DEBUG7 ("/*XFwindow=%ld SX=%d SY=%d PX=%d Height=%d Back=%ld*/\n",
		XFwindow,
		PCtoPX (TTcurX),
		PCtoPY (TTcurY),
		SCtoPX (OldWidth - TTcurX + 2),
		curFont->fn_charHeight,
		XFBackGround);
#endif

    XSetForeground (XTdisplay, XTgc, XFBackGround);
    XFillRectangle (XTdisplay, XFwindow, XTgc,
		   PCtoPX (TTcurX),
		   PCtoPY (TTcurY),
		   (unsigned int) SCtoPX (OldWidth - TTcurX + 2),
		   (unsigned int) curFont->fn_charHeight);
}


/***************************************************************************\
*                                                                           *
* 			     Driver Alert methods                           *
*                                                                           *
\***************************************************************************/

hidden
XEFlash ()
{
    /*DEBUG ("XEFlash ();\n");*/
    XSetFunction (XTdisplay, XTgc, GXinvert);
    XCopyArea (XTdisplay, XFwindow, XFwindow, XTgc,
		0, 0,
		(unsigned int) XFwidth,
		(unsigned int) XFheight,
		0, 0);
    XEFlushOutput ();
    XCopyArea (XTdisplay, XFwindow, XFwindow, XTgc,
		0, 0,
		(unsigned int) XFwidth,
		(unsigned int) XFheight,
		0, 0);
    XSetFunction (XTdisplay, XTgc, GXcopy);
}

hidden
XEBeep ()
{
    /*DEBUG ("XEBeep ();\n");*/
    XBell (XTdisplay, 0);
#ifdef INCREDIBLE_FLUSHING
    XEFlushOutput ();
#endif
}

hidden
XETone (on)
boolean on;
{
    /*DEBUG2 ("XETone (%d);\n", on);*/
    XBell (XTdisplay, on);   /* boolean used for int argument to XFeep? */
    XEFlushOutput ();
}

/***********************************************************************\
*                                                                       *
* 				 Selections                             *
*                                                                       *
\***********************************************************************/

#if USESELECTION

hidden WiredFunction
WXPasteSelection ()
{
    XConvertSelection (XTdisplay, XA_PRIMARY, XA_STRING, XA_STRING, XFwindow,
			CurrentTime);
    /*DEBUG ("WXPasteSelection\n");*/
    return (0);
}

#endif	/* USESELECTION */

/************************************************************************\
*                                                                        *
* 			     Menu Control                                *
*                                                                        *
\************************************************************************/

#if USEMENU

hidden SysIntVar xMenuSelection;    /* Last Item Selected */

#include "x11menu.h"

/*
 * Popup-Menu support without using extra windows
 *
 * These routines implement a simple popup-menu scheme which uses pixmaps
 * to display the menu within the current window.  It is fast and simple,
 * though has the disadvantage that the menu need be entirely enclosed by
 * the window.
 *
 * InitMenu creates a popup-menu for later use.
 * DoMenu is called when a ButtonPress event is received, and it returns
 *   the number of the selected item.
 * FinishMenu destroys a popup-menu and reclaims its storage.
 *
 * Mike Yang, 1/3/89
 * DEC Western Research Lab
 *
 */

#define INV_TITLE	    TRUE
			    /* TRUE for inverted menu titles */
#define NO_LIMIT_RANGE	TRUE 
			    /* TRUE for menu persistence even beyond window */

InitMenu (dpy, window, name, fontname, hpad, vpad, fore, back, borderwidth,
	 item_list, menu)
Display	       *dpy;
Window		window;
char	       *name, *fontname;
int		hpad, vpad;
unsigned long	fore, back;
int		borderwidth;
char	      **item_list;
MenuInfo       *menu;
{
    int len, each;
    XFontStruct *fs;
    XWindowAttributes wa;
    XGCValues gcv;

    borderwidth = 2*(borderwidth/2);

    menu->dpy = dpy;
    menu->window = window;
    menu->name = name;
    menu->item_list = item_list;
    menu->borderwidth = borderwidth;
    menu->hpad = hpad;
    menu->vpad = vpad;

    gcv.foreground = fore;
    gcv.background = back;
    gcv.line_width = borderwidth;
    gcv.graphics_exposures = FALSE;

    fs = XLoadQueryFont (dpy, fontname);
    if (!fs) {
	Fprintf (stderr, "Error: Can't open menu font: %s\n", fontname);
	exit (1);
    }
    gcv.font = fs->fid;
    menu->gc = XCreateGC (dpy, window,
			 GCForeground | GCBackground | GCLineWidth | GCFont |
			 GCGraphicsExposures,
			 &gcv);
    gcv.foreground = back;
    gcv.background = fore;
    menu->gc_inv = XCreateGC (dpy, window,
			     GCForeground | GCBackground | GCLineWidth |
			     GCFont | GCGraphicsExposures,
			     &gcv);

    menu->ascent = fs->max_bounds.ascent;
    menu->item_h = fs->max_bounds.ascent+fs->max_bounds.descent;
    menu->item_w = XTextWidth (fs, name, strlen (name));

    for (menu->item_count=0; menu->item_list[menu->item_count];
						    menu->item_count++) {
	len = XTextWidth (fs, menu->item_list[menu->item_count],
			 strlen (menu->item_list[menu->item_count]));
	if (len > menu->item_w)
	    menu->item_w = len;
    }
    menu->item_h += vpad*2;
    menu->item_w += hpad*2+1;	/* Why add 1? */

    menu->width = menu->item_w+2*menu->borderwidth;
    menu->height = (menu->item_count+1)*(menu->item_h+menu->borderwidth) 
		    + 2*menu->borderwidth;

    XGetWindowAttributes (dpy, window, &wa);
    menu->image = XCreatePixmap (dpy, window, menu->width, menu->height,
				wa.depth);
    menu->save = XCreatePixmap (dpy, window, menu->width, menu->height,
				wa.depth);

    XFillRectangle (dpy, menu->image, menu->gc_inv, 0, 0,
/*		   (unsigned int) (menu->item_w+menu->borderwidth), */
		   (unsigned int) menu->width,
		   (unsigned int) menu->height);
#if INV_TITLE
    XFillRectangle (dpy, menu->image, menu->gc,
		   menu->borderwidth, menu->borderwidth,
		   (unsigned int) menu->item_w,
		   (unsigned int) menu->item_h);
    XDrawString (dpy, menu->image, menu->gc_inv,
		hpad+menu->borderwidth, vpad+menu->borderwidth+menu->ascent,
		name, strlen (name));
#else
    XDrawString (dpy, menu->image, menu->gc,
		hpad+menu->borderwidth, vpad+menu->borderwidth+menu->ascent,
		name, strlen (name));
#endif
    XDrawRectangle (dpy, menu->image, menu->gc,
		    (unsigned int) (menu->borderwidth/2),
		    (unsigned int) (menu->borderwidth/2),
		    (unsigned int) (menu->item_w+menu->borderwidth),
		    (unsigned int) (menu->item_h+menu->borderwidth));
    for (each=0; each < menu->item_count; each++) {
	XDrawString (dpy, menu->image, menu->gc,
		    hpad+menu->borderwidth,
		    menu->item_h+((3*menu->borderwidth)/2)
		     +vpad+menu->borderwidth+menu->ascent
		     +each*(menu->item_h+menu->borderwidth),
		    menu->item_list[each], strlen (menu->item_list[each]));
	XDrawRectangle (dpy, menu->image, menu->gc,
		       (unsigned int) (menu->borderwidth/2),
		       menu->item_h+2*menu->borderwidth
			+each*(menu->item_h+menu->borderwidth),
		       (unsigned int) (menu->item_w+menu->borderwidth),
		       (unsigned int) (menu->item_h+menu->borderwidth));
    }
}

FinishMenu (menu)
MenuInfo   *menu;
{
    XFreePixmap (menu->dpy, menu->image);
    XFreePixmap (menu->dpy, menu->save);
    XFreeGC (menu->dpy, menu->gc);
}

#define invert(num) \
  XFillRectangle (menu->dpy, menu->window, menu->gc, x0+menu->borderwidth, \
		  y0+menu->item_h+((5*menu->borderwidth)/2)+ \
		   (num)*(menu->item_h+menu->borderwidth), \
		  (unsigned int) menu->item_w, \
		  (unsigned int) menu->item_h); \
  XDrawString (menu->dpy, menu->window, menu->gc_inv, \
	       x0+menu->hpad+menu->borderwidth, \
	       y0+menu->item_h+((3*menu->borderwidth)/2)+ \
	       (num)*(menu->item_h+menu->borderwidth)+ \
	       menu->vpad+menu->borderwidth+menu->ascent, \
	       menu->item_list[(num)], strlen (menu->item_list[(num)]));

#define uninvert(num) \
  XFillRectangle(menu->dpy, menu->window, menu->gc_inv,x0+menu->borderwidth, \
		 y0+menu->item_h+((5*menu->borderwidth)/2)+ \
		   (num)*(menu->item_h+menu->borderwidth), \
		 (unsigned int) menu->item_w, (unsigned int) menu->item_h); \
  XDrawString(menu->dpy, menu->window, menu->gc, \
	      x0+menu->hpad+menu->borderwidth, \
	      y0+menu->item_h+((3*menu->borderwidth)/2)+ \
	      (num)*(menu->item_h+menu->borderwidth)+ \
	      menu->vpad+menu->borderwidth+menu->ascent, \
	      menu->item_list[(num)], strlen(menu->item_list[(num)]));

int
DoMenu (menu, x, y)
MenuInfo   *menu;
int	    x, y;
{
    XWindowAttributes wa;
    int x0, y0, item, newitem, button_up;
    XEvent ev;

    if (XGetWindowAttributes (menu->dpy, menu->window, &wa) == 0)
	return (FAILURE);
    if (wa.width < menu->width || wa.height < menu->height)
	return (FAILURE);

    x0 = x-menu->width/2;
    y0 = y-menu->item_h;
    if (wa.width < x0+menu->width)
	x0 -= x0+menu->width-wa.width;
    if (wa.height < y0+menu->height)
	y0 -= y0+menu->height-wa.height;
    if (x0 < 0)
	x0 = 0;
    if (y0 < 0)
	y0 = 0;

    if (XGrabPointer (menu->dpy, menu->window, FALSE,
	(unsigned int) (ButtonPressMask|ButtonReleaseMask|PointerMotionMask),
		     GrabModeAsync, GrabModeAsync, None, None, CurrentTime) !=
	GrabSuccess) {
	return (FAILURE);
    }

    button_up = XCheckWindowEvent (menu->dpy, menu->window, ButtonReleaseMask,
				  &ev);

    XCopyArea (menu->dpy, menu->window, menu->save, menu->gc,
		x0, y0,
		(unsigned int) menu->width, 
		(unsigned int) menu->height,
		0, 0);
    XCopyArea (menu->dpy, menu->image, menu->window, menu->gc, 0, 0,
		menu->width, menu->height, x0, y0);

    item = 0;
    ev.type = MotionNotify;
    ev.xmotion.x = x;
    ev.xmotion.y = y;

    while (TRUE) {
      switch (ev.type) {

      case MotionNotify:
	x = ev.xmotion.x;
	y = ev.xmotion.y;
	if (x < x0 || x >= x0+menu->width || y < y0 || y >= y0+menu->height) {
	  if (
#if NO_LIMIT_RANGE
	    button_up && 
#endif
	    (x < 0 || x >= wa.width || y < 0 || y >= wa.height)) {
		XUngrabPointer (menu->dpy, CurrentTime);
		XSetFunction (menu->dpy, menu->gc, GXcopy);
		XCopyArea (menu->dpy, menu->save, menu->window, menu->gc,
			0, 0,
			(unsigned int) menu->width, 
			(unsigned int) menu->height,
			x0, y0);
		return (0);
	    } else {
		newitem = 0;
	    }
	} else {
	  newitem = (y-y0-menu->item_h-3*menu->borderwidth);
	  if (newitem > 0)
	    newitem = newitem/(menu->item_h+menu->borderwidth) + 1;
	}
	if (newitem < 1) {
	  newitem = 0;
	  if (item) {
	    uninvert (item-1);
	  }
	} else {
	  if (item != newitem && item) {
	    uninvert (item-1);
	  }
	  if (item != newitem && newitem) {
	    invert (newitem-1);
	  }
	}
	item = newitem;
	break;

      case ButtonRelease:
	XUngrabPointer (menu->dpy, CurrentTime);
	XSetFunction (menu->dpy, menu->gc, GXcopy);
	XCopyArea (menu->dpy, menu->save, menu->window, menu->gc,
		  0, 0, 
		  (unsigned int) menu->width, 
		  (unsigned int) menu->height,
		  x0, y0);
	return (item);

      case ButtonPress:
	break;

      }

      XWindowEvent (menu->dpy, menu->window,
		    ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
		    &ev);
    }
}

#define MENUFONT "fixed"
#define MENUHPAD 2
#define MENUVPAD 1

/* GetStringArg returns the MLisp argument whose number is given
 * as a malloc'ed string.  The caller is responsible for free'ing the string
 * later.
 */
hidden char *
GetStringArg (argn)
int argn;
{
    register char   *result;

    if (StringArg (argn) == FAIL)
	return (NULL);
    DoMalloc (result, (char *), ResultLength + 1, 
	      return (NULL),
	      "GetStringArg");
    Bcopy (ResultString, result, ResultLength);
    result[ResultLength] = '\0';
    return (result);
}

hidden WiredFunction
WXShowMenu ()
{
    MenuInfo	currentXMenu;	/* menu itself */
    char       *title;
    char       *items[100];
    int		retV;		/* return values */
    unsigned int ignore;
    Window	ignorew;
    register int i;		/* looping var for # of parameters */
    int		mouseX, mouseY;  /* where the mouse is, menu will be */
    
    xMenuSelection = -1;	/* default -- error or no selection */

    /* Build menu
     */
    title = GetStringArg (1);
    if (title == NULLCHARP)
	return (0);
    
    for (i = 2; !Emacs_Err && ArgsAreLeft (); i++) {
	if ((items[i-2] = GetStringArg (i)) == NULLCHARP)
	    return (0);
    }
    items[i-2] = (char *) NULL;

    XQueryPointer (XTdisplay, XFwindow, &ignorew, &ignorew, &ignore,
		   &ignore, &mouseX, &mouseY, &ignore);

    InitMenu (XTdisplay, XFwindow, title, MENUFONT, MENUHPAD, MENUVPAD,
	     XFForeGround, XFBackGround, XTborderWidth, items, &currentXMenu);

    if ((retV = DoMenu (&currentXMenu, mouseX, mouseY)) > 0)
	xMenuSelection = retV-1;
    else
	xMenuSelection = -1;

    FinishMenu (&currentXMenu);

    return (0);
}

#endif	/* USEMENU */

/***********************************************************************\
*                                                                       *
* 				 Scrollbars                             *
*                                                                       *
\***********************************************************************/

#if USESCROLL
	    
/*******************  Scrollbar interface functions  **********************/

/* These are called by the rest of the functions in this driver.
 * They are the "external" interface to this section.
 */

/* InitScrollBars sets up the graphics context used by scroll bars on this
 * terminal.  It assumes that the following terminal fields have already
 * been set up:		XTdisplay XTgc XTfgPixel XTbgPixel
 */
InitScrollBars ()
{
    XGCValues		gcv;
    XWindowAttributes	xwa;

    XTscrollPending = XTscrolling = XTscrolluping = XTscrolldowning = FALSE;

    XGetWindowAttributes (XTdisplay, XDefaultRootWindow (XTdisplay), &xwa);
    gcv.function	= GXcopy;
    gcv.fill_style	= FillTiled;
    gcv.tile = XCreatePixmap (XTdisplay, XDefaultRootWindow (XTdisplay),
			     2, 2, (unsigned int) xwa.depth);

    XSetForeground (XTdisplay, XTgc, XTfgPixel);
    XDrawPoint (XTdisplay, gcv.tile, XTgc, 0, 0);
    XDrawPoint (XTdisplay, gcv.tile, XTgc, 1, 1);
    XSetForeground (XTdisplay, XTgc, XTbgPixel);
    XDrawPoint (XTdisplay, gcv.tile, XTgc, 0, 1);
    XDrawPoint (XTdisplay, gcv.tile, XTgc, 1, 0);

    /* Set up the graphics context used for drawing scrollbars.
     */
    XTgc3 = XCreateGC (XTdisplay, XDefaultRootWindow (XTdisplay),
			GCFunction | GCFillStyle | GCTile,
			&gcv);
    /* XFreePixmap (XTdisplay, gcv.tile); */
}

/* NewScrollBar sets up a scroll bar for a new frame.
 */
NewScrollBar ()
{
    XFthumbPosition	= -SCROLLH;
    XFcurrentPercentage	= -1;
    XFscroll		= TRUE;
}

/* RefreshScrollBar positions the thumb according to the location of dot in
 * the current buffer, and redraws the thumb if the scrollbar is not damaged.
 * If the scrollbar is damaged, it redraws it entirely.
 */
RefreshScrollBar ()
{
    if (XFscroll) {
	if (!IsMiniWindow (curWin)) {
	    bufpos p = NumVisChars;

	    if (p)
		p = 100 * (dot - 1) / p;
	    if (p != XFcurrentPercentage)
		PositionThumb (p, !XFscrollDamaged);
	    XFcurrentPercentage = p;
	}
	if (XFscrollDamaged) {
	    DrawScrollbar ();
	    DrawThumb (TRUE);
	    XFscrollDamaged = FALSE;
	    XEFlushOutput ();
	}
    }
}


/* CheckScrollButtonEvent is invoked on each ButtonPress or ButtonRelease
 * event.  It decides if the event should cause the scrollbar to do something.
 * If so, it does the proper thing to the scrollbar and returns TRUE.  If the
 * event had nothing to do with the scrollbar, returns FALSE.
 */
boolean
CheckScrollButtonEvent ()
{
#   define IN_SCROLL(x)	((x) > 0 && (x) < SCROLLDISP)

    if (XTxButtonEvent.type == ButtonRelease && XTscrolluping) {
	XTscrolluping = FALSE;
	DrawUpButton (FALSE);
    }
    if (XTxButtonEvent.type == ButtonRelease && XTscrolldowning) {
	XTscrolldowning = FALSE;
	DrawDownButton (FALSE);
    }
    if (!XTdragButton && XTxButtonEvent.type == ButtonPress &&
	    IN_SCROLL (XTxMotionEvent.x)) {
	int p;

	/* scrolling */
	p = GetScrollbarPercentage (XTxMotionEvent.y);
	if (p == SCROLL_UP) {
	    DrawUpButton (TRUE);
	    PostScrollUp ();
	    XTscrolluping = TRUE;
	} else if (p == SCROLL_DOWN) {
	    DrawDownButton (TRUE);
	    PostScrollDown ();
	    XTscrolldowning = TRUE;
	} else {
	    PositionThumb (p, TRUE);
	    PostScrollPercent (p);
	    XTscrolling = TRUE;
	}
	return (TRUE);
    } else if (XTxButtonEvent.type == ButtonRelease && XTscrolling) {
	XTscrolling = FALSE;
	return (TRUE);
    } else if (XTscrolling) {
	return (TRUE);		/* ignore */
    } else {
	return (FALSE);		/* it wasn't a scrollbar event */
    }
}

/* CheckScrollMotionEvent is invoked on each MotionEvent.  If the event had
 * something to do with the scrollbar, this does the proper thing to the
 * scrollbar and returns TRUE.  If the event had nothing to do with the
 * scrollbar, returns FALSE.
 */
boolean
CheckScrollMotionEvent ()
{
    if (XTscrolling) {
	int p;

	p = GetScrollbarPercentage (XTxMotionEvent.y);
	if (p != SCROLL_UP && p != SCROLL_DOWN) {
	    PositionThumb (p, TRUE);
	    PostScrollPercent (p);
	}
	return (TRUE);
    }
    return (FALSE);
}

/* CheckScrollExposeEvent is invoked on each expose event on this frame.  If
 * it decides that the scrollbar has been damaged (i.e., that some part of
 * it has been uncovered), it sets the XFscrollDamaged flag so that
 * RefreshScrollbar (called by UpdateEnd) will repaint the scrollbar.
 * This may adjust the rectangle reported in the expose event.
 */
CheckScrollExposeEvent ()
{
    if (XTxExposeEvent.x < LMARGIN) {
	XTxExposeEvent.x = LMARGIN;
	if (/* !DFscreenGarbaged && */ XFscroll)
	    XFscrollDamaged = TRUE;
    }
}

/***********  Functions to post scrollbar events to Emacs  ************/

/* These are called by the internal scrollbar functions.  They stuff a string
 * into the buffer in the XETrm.  The next time Emacs reads an event from
 * this XETrm, that string will be returned as if the user had typed it.
 */

/* PostScrollPercent queues the Emacs events that will cause Emacs to
 * move dot to the given percentage of the buffer.
 */
hidden
PostScrollPercent (p)
int p;
{
/*    DEBUG2 ("PostScrollPercent (%d);\n", p);*/

    Sprintf (XTscrollBuffer, "%d[g", p);
    XTscrollPending = TRUE;
}


/* PostScrollUp queues the Emacs events that will cause Emacs to
 * move dot up one unit.
 */
hidden
PostScrollUp (p)
int p;
{
/*    DEBUG ("PostScrollUp ();\n");*/

    Sprintf (XTscrollBuffer, "[u"	/* ] */);
    XTscrollPending = TRUE;
}


/* PostScrollDown queues the Emacs events that will cause Emacs to
 * move dot down one unit.
 */
hidden
PostScrollDown (p)
int p;
{
/*    DEBUG ("PostScrollDown ();\n");*/

    Sprintf (XTscrollBuffer, "[d"	/* ] */);
    XTscrollPending = TRUE;
}

/******  Internal scrollbar functions called by the interface above  ********/

/* DrawScrollbar draws the entire scroll bar, except for the thumb.
 */
hidden
DrawScrollbar ()
{
    XSetForeground (XTdisplay, XTgc, XFForeGround);
    XSetFunction (XTdisplay, XTgc, GXcopy);

    /* scroll bar
     */
    XDrawLine (XTdisplay, XFwindow, XTgc, SCROLLDISP, 0,
	      SCROLLDISP, XFheight-1);

    /* scroll button boxes
     */
    XDrawLine (XTdisplay, XFwindow, XTgc, 0, SCROLLBUTTONH-1,
	      SCROLLDISP, SCROLLBUTTONH-1);
    XDrawLine (XTdisplay, XFwindow, XTgc, 0, XFheight-SCROLLBUTTONH,
	      SCROLLDISP, XFheight-SCROLLBUTTONH);
    DrawUpButton (FALSE);
    DrawDownButton (FALSE);
}

hidden
DrawUpButton (fill)
boolean fill;
{
    XPoint points[6];

    points[0].x = SCROLLBUTTONM;
    points[0].y = SCROLLBUTTONM;
    points[1].x = SCROLLDISP-SCROLLBUTTONM-1;
    points[1].y = SCROLLBUTTONM;
    points[2].x = SCROLLDISP-SCROLLBUTTONM-1;
    points[2].y = SCROLLBUTTONM+SCROLLBUTTONA;
    points[3].x = SCROLLDISP/2;
    points[3].y = SCROLLBUTTONH-SCROLLBUTTONM-2;
    points[4].x = SCROLLBUTTONM;
    points[4].y = SCROLLBUTTONM+SCROLLBUTTONA;
    points[5].x = SCROLLBUTTONM;
    points[5].y = SCROLLBUTTONM;
    if (fill) {
	XFillPolygon (XTdisplay, XFwindow, XTgc3, points, 6, Nonconvex,
		     CoordModeOrigin);
    } else {
	XSetForeground (XTdisplay, XTgc, XFBackGround);
	XFillPolygon (XTdisplay, XFwindow, XTgc, points, 6, Nonconvex,
		     CoordModeOrigin);
    }
    XSetForeground (XTdisplay, XTgc, XFForeGround);
    XDrawLines (XTdisplay, XFwindow, XTgc, points, 6, CoordModeOrigin);
}

hidden
DrawDownButton (fill)
boolean fill;
{
    XPoint points[6];

    points[0].x = SCROLLBUTTONM;
    points[0].y = XFheight-SCROLLBUTTONM-1;
    points[1].x = SCROLLDISP-SCROLLBUTTONM-1;
    points[1].y = XFheight-SCROLLBUTTONM-1;
    points[2].x = SCROLLDISP-SCROLLBUTTONM-1;
    points[2].y = XFheight-SCROLLBUTTONM-1-SCROLLBUTTONA;
    points[3].x = SCROLLDISP/2;
    points[3].y = XFheight-SCROLLBUTTONH+SCROLLBUTTONM+1;
    points[4].x = SCROLLBUTTONM;
    points[4].y = XFheight-SCROLLBUTTONM-1-SCROLLBUTTONA;
    points[5].x = SCROLLBUTTONM;
    points[5].y = XFheight-SCROLLBUTTONM-1;
    if (fill) {
	XFillPolygon (XTdisplay, XFwindow, XTgc3, points, 6, Nonconvex,
		     CoordModeOrigin);
    } else {
	XSetForeground (XTdisplay, XTgc, XFBackGround);
	XFillPolygon (XTdisplay, XFwindow, XTgc, points, 6, Nonconvex,
		     CoordModeOrigin);
    }
    XSetForeground (XTdisplay, XTgc, XFForeGround);
    XDrawLines (XTdisplay, XFwindow, XTgc, points, 6, CoordModeOrigin);
}


hidden
DrawThumb (plot)
boolean plot;
{
/*    DEBUG2 ("DrawThumb (%d);\n", plot);*/

    if (plot) {
	XFillRectangle (XTdisplay, XFwindow, XTgc3,
		       1, XFthumbPosition,
		       (unsigned int) SCROLLW,
		       (unsigned int) SCROLLH);
    } else {
	XSetForeground (XTdisplay, XTgc, XFBackGround);
	XFillRectangle (XTdisplay, XFwindow, XTgc,
		       1, XFthumbPosition,
		       (unsigned int) SCROLLW,
		       (unsigned int) SCROLLH);
    }
}

hidden
PositionThumb (p, draw)
int p;
boolean draw;			/* TRUE to draw in new position, FALSE to set
				 * position without drawing
				 */
{
    int newpos;

/*    DEBUG3 ("PositionThumb (%d, %d);\n", p, draw); */

    newpos = (p*SCROLLBARH)/100+SCROLLBUTTONH+1;

    if (!draw) {
    	XFthumbPosition = newpos;
	return;
    }

    if (abs (XFthumbPosition-newpos) >= SCROLLH) {
	DrawThumb (FALSE);
	XFthumbPosition = newpos;
	DrawThumb (TRUE);
    } else if (XFthumbPosition > newpos) {
	XSetForeground (XTdisplay, XTgc, XFBackGround);
	XFillRectangle (XTdisplay, XFwindow, XTgc,
		       1, newpos+SCROLLH,
		       (unsigned int) SCROLLW,
		       (unsigned int) (XFthumbPosition-newpos));
	XFillRectangle (XTdisplay, XFwindow, XTgc3,
		       1, newpos, 
		       (unsigned int) SCROLLW,
		       (unsigned int) (XFthumbPosition-newpos));
	XFthumbPosition = newpos;
    } else if (XFthumbPosition < newpos) {
	XSetForeground (XTdisplay, XTgc, XFBackGround);
	XFillRectangle (XTdisplay, XFwindow, XTgc,
		       1, XFthumbPosition, 
		       (unsigned int) SCROLLW,
		       (unsigned int) (newpos-XFthumbPosition));
	XFillRectangle (XTdisplay, XFwindow, XTgc3,
		       1, XFthumbPosition+SCROLLH,
		       (unsigned int) SCROLLW,
		       (unsigned int) (newpos-XFthumbPosition));
	XFthumbPosition = newpos;
    }
}

/* GetScrollbarPercentage returns the scrollbar percentage, between 0 and 100,
 * indicated by the given pixel y position.
 */
hidden int
GetScrollbarPercentage (y)
int y;
{
    if (y < SCROLLBUTTONH)
	return (SCROLL_UP);
    else if (y > SCROLLBARH+SCROLLBUTTONH+SCROLLH)
	return (SCROLL_DOWN);
    else if (y-SCROLLBUTTONH < SCROLLH/2)
	return (0);
    else if (y-SCROLLBUTTONH > SCROLLBARH+SCROLLH/2)
	return (100);
    else
	return (100*(y-SCROLLBUTTONH-SCROLLH/2)/SCROLLBARH);
}

#endif	/* USESCROLL */


/***************************************************************************\
* 									    *
* 			      Wired Functions				    *
* 									    *
\***************************************************************************/


hidden WiredFunction
XEDefaultFrameLocation ()
{
    int new_x = NumericArg (1);
    int new_y = NumericArg (2);

    if (!Emacs_Err) {
	XTdefaultFrameX = new_x;
	XTdefaultFrameY = new_y;
    }

    FreeResult();
    ResultType=IsInteger;
    ResultInteger=0;
    return 0;
}

hidden WiredFunction
XEDefaultFrameSize ()
{
    int new_w = NumericArg (1);
    int new_h = NumericArg (2);

    if (!Emacs_Err) {
	if (new_w > 0) {
	    XTdefaultFrameWidth = new_w;
	    XTuseClientSizes &=~ ClientSizeW;
	}
	if (new_h > 0) {
	    XTdefaultFrameHeight = new_h;
	    XTuseClientSizes &=~ ClientSizeH;
	}
    }

    FreeResult();
    ResultType=IsInteger;
    ResultInteger=0;
    return 0;
}

hidden WiredFunction
XEDefaultFrameClientSize ()
{
    int new_w = NumericArg (1);
    int new_h = NumericArg (2);

    if (!Emacs_Err) {
	if (new_w > 0) {
	    XTdefaultFrameWidth = new_w;
	    XTuseClientSizes |= ClientSizeW;
	}
	if (new_h > 0) {
	    XTdefaultFrameHeight = new_h;
	    XTuseClientSizes |= ClientSizeH;
	}
    }

    FreeResult();
    ResultType=IsInteger;
    ResultInteger=0;
    return 0;
}

hidden WiredFunction
XEDefaultFrameLabel ()
{
    if (StringArg (1) == SUCCEED && ResultType == IsString)
	Strncpy (XTdefaultFrameLabel, ResultString, MAXLABELLEN);
    else
	Emacs_Err = TRUE;

    FreeResult();
    ResultType=IsInteger;
    ResultInteger=0;
    return 0;
}

hidden WiredFunction
XEDefaultFrameMapped ()
{
    int m = NumericArg (1);

    if (!Emacs_Err)
	XTdefaultFrameMapped = m;

    FreeResult();
    ResultType=IsInteger;
    ResultInteger=0;
    return 0;
}

hidden WiredFunction
XEDefaultFrameIconic ()
{
    int i = NumericArg (1);

    if (!Emacs_Err)
	XTdefaultFrameIconic = i;

    FreeResult();
    ResultType=IsInteger;
    ResultInteger=0;
    return 0;
}

hidden WiredFunction
XEDefaultIconLocation ()
{
    int new_x = NumericArg (1);
    int new_y = NumericArg (2);

    if (!Emacs_Err) {
	XTdefaultIconX = new_x;
	XTdefaultIconY = new_y;
    }

    FreeResult();
    ResultType=IsInteger;
    ResultInteger=0;
    return 0;
}

hidden WiredFunction
XEDefaultIconLabel ()
{
    if (StringArg (1) == SUCCEED && ResultType == IsString)
	Strncpy (XTdefaultIconLabel, ResultString, MAXLABELLEN);
    else
	Emacs_Err = TRUE;

    FreeResult();
    ResultType=IsInteger;
    ResultInteger=0;
    return 0;
}

hidden WiredFunction
XEDefaultIconImage ()
{
    FreeResult();
    ResultType=IsInteger;
    ResultInteger=0;
    return 0;
}

/* XEDefSyms makes symbols accessible through the extension language.
 */
XEDefSyms ()
{
    static boolean      BeenHere;

    if (BeenHere)
	return;

    BeenHere = TRUE;		/* avoid "may be used before set" */

#if MG
    DefOperator ("x-highlight-area",	    WXHighlightArea);
#endif

#if USESELECTION
    DefOperator ("x-paste-selection",	    WXPasteSelection);
#endif

#if USEMENU
    DefOperator ("x-show-menu",		    WXShowMenu);
    DefIntVar   ("x-menu-selection",	    &xMenuSelection);
#endif

    DefOperator	("x-default-frame-location",	    XEDefaultFrameLocation);
    DefOperator	("x-default-frame-size",	    XEDefaultFrameSize);
    DefOperator	("x-default-frame-client-size",	    XEDefaultFrameClientSize);
    DefOperator	("x-default-frame-label",	    XEDefaultFrameLabel);
    DefOperator	("x-default-frame-mapped",	    XEDefaultFrameMapped);
    DefOperator	("x-default-frame-iconic",	    XEDefaultFrameIconic);
    DefOperator	("x-default-icon-location",	    XEDefaultIconLocation);
    DefOperator	("x-default-icon-label",	    XEDefaultIconLabel);
    DefOperator	("x-default-icon-image",	    XEDefaultIconImage);
}

/***********************************************************************\
* 								        *
* 			   Driver setup function		        *
* 								        *
\***********************************************************************/

visible
TrmX11 ()
{
    /* if Trm.c$ChooseDriver has decided to use a character terminal rather
     * than a bitmap display, it will have set DspIsBitmap to FALSE.  Since
     * we're a well-behaved bitmap driver, we'll respect its wishes.
     */
    if (TTdspIsBitmap == FALSE)
        return (FAIL);

    /* If we have no hope of connecting to a display server, return FAIL.
     */
    if (!XEServerAvailable ())
	return (FAIL);

    TTdspIsBitmap = TRUE;

    TTdriverName		= "TrmX11TERM (X.V11R3 presentation driver)";
    TTsupfile			= "X11.ml";  /* mlisp file to load */
    TTsingleFrame		= FALSE;

    TTHasMeta			= TRUE;

    /* Update Costs */  /* MIKEY: these are probably wrong.  what are they? */
    TTILnpf                     = 0.0;
    TTILnov                     = 0;    /* was 1 */
    TTILpf                      = 5.0;  /* was 1.0 */
    TTILov                      = 10;   /* was 1 */
    TTDLnpf                     = 0.0;
    TTDLnov                     = 0;
    TTDLpf                      = 5.0;  /* was 5.0 */
    TTDLov                      = 10;   /* was 1 */

    TTICmf 			= MissingFeature;
    TTICov 			= MissingFeature;
    TTDCmf 			= MissingFeature;
    TTDCov 			= MissingFeature;

    SetTT (t_DefSyms,			XEDefSyms);

    SetTT (t_CreateTrm,			XECreateTrm);
    SetTT (t_DestroyTrm,		XEDestroyTrm);
    SetTT (t_SwitchTrm,			XESwitchTrm);
    SetTT (t_ResumeTrm,			XEResumeTrm);
    SetTT (t_SuspendTrm,		XESuspendTrm);

    SetTT (t_CreateFrame,		XECreateFrame);
    SetTT (t_DestroyFrame,		XEDestroyFrame);
    SetTT (t_SwitchFrame,		XESwitchFrame);
    SetTT (t_ResumeFrame,		XEResumeFrame);
    SetTT (t_SuspendFrame,		XESuspendFrame);

#if FRAMEMGR

    SetTT (t_SetFrameLocation,		XESetFrameLocation);
    SetTT (t_SetFrameSize,		XESetFrameSize);
    SetTT (t_SetFrameClientSize,	XESetFrameClientSize);

    SetTT (t_CloseFrame,		XECloseFrame);
    SetTT (t_OpenFrame,			XEOpenFrame);
    SetTT (t_ShowFrame,			XEShowFrame);
    SetTT (t_HideFrame,			XEHideFrame);
    SetTT (t_FrameToBottom,		XEFrameToBottom);
    SetTT (t_FrameToTop,		XEFrameToTop);

    SetTT (t_FrameGrabInputFocus,	XEFrameGrabInputFocus);
    SetTT (t_FocusIn,			XEFocusIn);
    SetTT (t_FocusOut,			XEFocusOut);

    SetTT (t_SetFrameDefaultShape,	XESetFrameDefaultShape);
    SetTT (t_GetFrameShape,		XEGetFrameShape);
    SetTT (t_SetFrameShape,		XESetFrameShape);
    SetTT (t_SetFrameLabel,		XESetFrameLabel);
    SetTT (t_GetFrameLabel,		XEGetFrameLabel);
    SetTT (t_SetIconImage,		XESetIconImage);
    SetTT (t_GetIconImage,		XEGetIconImage);
    SetTT (t_SetIconLabel,		XESetIconLabel);
    SetTT (t_GetIconLabel,		XEGetIconLabel);
#endif

    SetTT (t_GetEvent,			XEGetEvent);
    SetTT (t_BufEventPending,		XEBufferedEventsPending);
    SetTT (t_CommandEventPending,	XECommandEventPending);
    SetTT (t_UpdateFrame,		XEUpdateFrame);

    SetTT (t_OpenFont,			XEOpenFont);
    SetTT (t_CloseFont,			XECloseFont);
    SetTT (t_SetFrameFont,		XESetFrameFont);

    SetTT (t_MouseCursorToXY,		XEMouseCursorToXY);
    SetTT (t_SetMouseCursor,		XESetMouseCursor);
    SetTT (t_UpdateBegin,		XEUpdateBegin);
    SetTT (t_UpdateEnd,			XEUpdateEnd);
    SetTT (t_reset,			XEReset);

    SetTT (t_HLmode,			XEHLmode);

    SetTT (t_inslines,			XEInslines);
    SetTT (t_dellines,			XEDellines);

    SetTT (t_blanks,			XEBlanks);
    SetTT (t_wipeline,			XEWipeLine);
    SetTT (t_wipescreen,		XEWipeScreen);
    SetTT (t_topos,			XETopos);
    SetTT (t_writechars,		XEWritechars);
    SetTT (t_flash,			XEFlash);
    SetTT (t_beep,			XEBeep);
    SetTT (t_tone,			XETone);
    SetTT (t_SetScrollRegion,		XESetScrollRegion);
    SetTT (t_FlushOutput,		XEFlushOutput);

    return (SUCCEED);
}

