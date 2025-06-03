/* D.term/TrmX10.c	X window system driver.
 *
 *              Copyright (c) 1988 UniPress Software
 *
 */

/*
 * USEMENU -- gets the Xdriver to use the XMenu library to show
 *	      menus
 * USESYNC -- causes all screen I/O to be synchronous (slow), good
 *	      for debugging.
 * DEBUGSTDERR -- **verbose** debugging output (every event and routine
 *	      prints a message)
 *
 * This driver notes any appropiate Geometry "Placement" defined
 *  in .Xdefault.   Form is =Lines"x"Columns+X+Y  -- proper
 *  translation is done for the current (default) font.
 * Slight bug -- does not use the font from the .Xdefault file.
 */

#include <stdio.h>
#include <sys/types.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/ioctl.h>


#include <X/Xlib.h>

#include "config.h"
#include "defs.h"
#include "messages.h"
#include "SysTime.h"

/* #define DEBUGSTDERR	TRUE	    /* uncomment to enable debug logging */
#include "debuglog.h"

#include "Trm.h"		/* terminal driver interface definitions */
#include "event.h"		/* for EC_* */
#include "emalloc.h"		/* for DoMalloc, DoFree */

#include "exob.h"		/* for DefOperator */

#ifdef lint
#   define static	/* avoid "defined but not used" */
#endif

/*************************************************************************\
*                                                                         *
* 		 Macros for translation of information                    *
*                                                                         *
\*************************************************************************/

/* Where to look for X Icons by default */
#define DEFAULTICONDIR "/usr/new/X/icons"
/* Max X windows(frames) per display(Trm) */
#define MAXXFRAMES 16

/************************************************\
*                                                *
*   Character to Pixel and back transformations  *
*                                                *
\************************************************/

/* Char Size to Pixel Size */
#define TIMES(a,b) (((int)(a))*((int)(b)))
#define CStoPX(cx) TIMES(cx, FNcharWidth)
#define CStoPY(cy) TIMES(cy, FNcharHeight)
/* Char Coordinate to Pixel Coordinate */
#define CCtoPX(cx) TIMES((cx - 1), FNcharWidth)
#define CCtoPY(cy) TIMES((cy - 1), FNcharHeight)
/* Augh! */
#define CStoPW(cx) CStoPX(cx)
#define CStoPH(cy) CStoPY(cy)

/* Possible bug here -- if the font is not a fixed width font, then
 * the x coordinate is merely an "estimate".
 */
/* Pixel Size to Char Size */
#define DIV(a,b)    ((int)(((int)(a))/((int)(b))))
#define MOD(a,b)    ((int)(((int)(a))%((int)(b))))
#define PStoCX(px)  (DIV((px),FNcharWidth))
#define PStoCY(py)  (DIV((py),FNcharHeight))
/* Pixel Coordinate to Char Coordinate */
#define PCtoCX(px)  (DIV((px),FNcharWidth) + 1)
#define PCtoCY(py)  (DIV((py),FNcharHeight) + 1)
/* Augh! */
#define PStoCW(px)   PStoCX(px)
#define PStoCH(py)   PStoCY(py)

/**********************************************************************\
*                                                                      *
* Engine Event types.  This defines the union for correctly accessing  *
* the types of events from X.                                          *
*                                                                      *
\**********************************************************************/
/* EngineEvent type */
typedef union {
    XEvent		    generic;
    XKeyEvent		    key;
    XButtonEvent	    button;
    XMouseOrCrossingEvent   mouse;
    XExposeEvent	    expose;
} EXEvent;
#define EngineEvent  EXEvent

/***************************************************************************\
*                                                                           *
* Cursors -- setup things for the cursors.  This defines the three default  *
* cursors (carrow,diamond and arrow) and sets defaults for the number of    *
* pre-defined and max number of cursors.                                    *
*                                                                           *
\***************************************************************************/

/* Max number of cursors allowed */
#define MAXCURSORS 4
/* Number of cursors pre-defined. May or may not
 * be the same as MAXCURSORS - if we can dynamically
 * load cursors
 */
#define NUMBEROFCURSORS 3

#define CArrow_width 16
#define CArrow_height 16
#define CArrow_x_hot 2
#define CArrow_y_hot 2
hidden short CArrow_bits[] = {
   0x0000, 0x0000, 0x0004, 0x001c,
   0x00fc, 0x003c, 0x003c, 0x0064,
   0x00c4, 0x0380, 0x0f00, 0x1c00,
   0x0000, 0x0000, 0x0000, 0x0000};
#define CArrow_mask_width 16
#define CArrow_mask_height 16
hidden short CArrow_mask_bits[] = {
   0x0000, 0x000e, 0x003e, 0x00fe,
   0x01fe, 0x00fe, 0x007e, 0x00fe,
   0x03fe, 0x0fee, 0x1fc0, 0x3f80,
   0x1e00, 0x0000, 0x0000, 0x0000};


#define Diamond_width	16
#define Diamond_height	16
#define Diamond_x_hot	8
#define Diamond_y_hot	8
hidden short Diamond_bits[] = {
    0x0000, 0x0000, 0x0100, 0x0380, 0x07C0, 0x0FE0, 0x1FF0, 0x3FF8,
    0x1FF0, 0x0FE0, 0x07C0, 0x0380, 0x0100, 0x0000, 0x0000, 0x0000,
};
#define Diamond_mask_width  16
#define Diamond_mask_height 16
hidden short Diamond_mask_bits[] = {
    0x0000, 0x0100, 0x0380, 0x07C0, 0x0FE0, 0x1FF0, 0X3FF8, 0X7FFc,
    0X3FF8, 0x1FF0, 0x0FE0, 0x07C0, 0x0380, 0x0100, 0x0000, 0x0000,
};

#define Arrow_height	16
#define Arrow_width	16
#define Arrow_x_hot	1
#define Arrow_y_hot	1
hidden short Arrow_bits[] = {
   0x0000, 0x0002, 0x0006, 0x000e, 0x001e, 0x003e, 0x007e, 0x001e,
   0x001a, 0x0030, 0x0030, 0x0060, 0x0060, 0x00c0, 0x00c0, 0x0000
};
#define Arrow_mask_width    16
#define Arrow_mask_height   16
hidden short Arrow_mask_bits[] = {
   0x0007, 0x000f, 0x001f, 0x003f, 0x007f, 0x00ff, 0x01ff, 0x007f,
   0x003f, 0x007f, 0x0078, 0x00f0, 0x00f0, 0x01e0, 0x01e0, 0x01e0
};

/********************************************************************\
*                                                                    *
* These define ways of accessing (and the types) of events going to  *
* emacs. It also defines what events we consider important.          *
*                                                                    *
\********************************************************************/

/* for propriety's sake and because X doesn't */
typedef int Pixel;

/* For sanity's sake -- all the other str* functions are #defined
 * in studly.
 */
#define Strlen(x) strlen(x)

/* NULL event type ... */
#define RSRVD	0

#define EngToEmacsXYLoc(Eevp, evp) \
	SetEventXLoc (evp, PCtoCX((Eevp).x));\
	SetEventYLoc (evp, PCtoCY((Eevp).y));

#define EngToEmacsWH(Eevp, evp) \
	SetEventWidth (evp, PStoCW((Eevp).width));\
	SetEventHeight(evp, PStoCH((Eevp).height));

#define EngToEmacsWHR(Eevp, evp) \
	SetEventWidth (evp, (PStoCX((Eevp).width) +\
			((MOD((Eevp).width,FNcharWidth))>0)?1:0));\
	SetEventHeight(evp, (PStoCY((Eevp).width) +\
			((MOD((Eevp).width,FNcharHeight))>0)?1:0));


/* IsEngEvtCommandType returns TRUE for all events that may affect the
 * appearance of the display.  When such events are seen to be pending, the
 * display update in the update-read-dispatch is stalled until the event
 * has been serviced.
 */
#define _XKeyEvents		( KeyPressed )
#define _XWinEvents		( EnterWindow | LeaveWindow | UnmapWindow)
#define _XButEvents		( ButtonPressed | ButtonReleased )
#define _XExpEvents		( ExposeWindow | ExposeRegion | ExposeCopy )
#define _XMouEvents		( MouseMoved )
#define _XMMoEvents		( RightDownMotion | MiddleDownMotion | LeftDownMotion)
#define _XFocEvents		( FocusChange )
#define _XAllEvents		( _XKeyEvents | _XWinEvents | _XButEvents | \
				  _XExpEvents | _XMMoEvents | _XMouEvents | \
				  _XFocEvents )
#define _XCmdEvents		( _XKeyEvents | _XButEvents | _XExpEvents)
#define EngEvtFrame(c)		((c).type & (_XWinEvents | _XExpEvents))
#define EngEvtButton(c)		((c).type & _XButEvents)
#define IsEngEvtCommandType(c)	(c) & _XCmdEvents
#define EngEvtType(c)		(c).type
#define EngEvtName(c)		""

/*****************************************************************\
*                                                                 *
* Methods for Accessing of X window structures given a            *
* pointer to a frame (these correspond to the ones in TrmX10.c    *
*                                                                 *
\*****************************************************************/

#define XWindowFrame(fr)	(fr->xf_globalFrameID)
#define XWindowInfoOfFrame(fr)	(fr->xf_windowInfo)
#define XWindowOf(fr)		(fr->xf_window)



/***************************************************************************\
*									    *
* 		    Frame and terminal data structures			    *
*									    *
\***************************************************************************/

typedef struct XFrame {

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
    boolean	xf_damageUnRepaired;	/* the frame has been damaged, but the
					 * client has not repaired it yet.
					 */
    boolean	xf_cursorState;

    Window	xf_window;		/* the X window handle that
					 * is specific to this frame
					 */
    Window	xf_icon;		/* the X window handle for
					 * the icon. It is a regular
					 * window
					 */
    short *     xf_iconBitmapData;	/* bitmap for the icon, if any */
    int		xf_iconBitmapW;		
    int		xf_iconBitmapH;

    WindowInfo	*xf_windowInfo;		/* a little state information
					 * some events don't tell us
					 * if things have changed any.
					 * so we save it to check ...
					 */
    boolean	xf_windowMapped;	/* So we know when Map events
				         * happen.
					 */
    int		xf_borderWidth;		/* We can't figger it on the
					 * fly.
					 */
    /* Colors to choose from */
    Pixmap	xf_BorderC,
		xf_CanvasBg;

    Pixel	xf_TextC, xf_BackC, xf_CursorC,
		xf_HLiteC, xf_BLiteC,
		xf_foreGround, xf_backGround,
		xf_MouseC, xf_MouseBgC;

    /* The mouse-cursors this frame has, and which is being used */
    Cursor	xf_mouseCursor[MAXCURSORS];
} XFrame;

#define CURXF	XcurFrame->

#define XglobalFrameID		CURXF	xf_globalFrameID
#define XtrmFrameID		CURXF	xf_trmFrameIndex
#define XdamageUnRepaired	CURXF   xf_damageUnRepaired
#define XcursorState		CURXF   xf_cursorState
#define Xwindow			CURXF	xf_window
#define XwindowInfo		CURXF	xf_windowInfo
#define XwindowIcon		CURXF	xf_icon
#define XwindowIconBitmapData	CURXF	xf_iconBitmapData
#define XwindowIconBitmapW	CURXF	xf_iconBitmapW
#define XwindowIconBitmapH	CURXF	xf_iconBitmapH
#define XwindowMapped		CURXF	xf_windowMapped
#define XborderWidth		CURXF	xf_borderWidth
#define XtextC			CURXF	xf_TextC
#define XbackC			CURXF	xf_BackC
#define XhLiteC			CURXF	xf_HLiteC
#define XbLiteC			CURXF	xf_BLiteC
#define XborderC		CURXF	xf_BorderC
#define XcursorC		CURXF	xf_CursorC
#define XmouseC			CURXF	xf_MouseC
#define XmouseBgC		CURXF	xf_MouseBgC
#define XforeGround		CURXF	xf_foreGround
#define XbackGround		CURXF	xf_backGround
#define XcanvasBack		CURXF	xf_CanvasBg
#define XcurrentFont		(curFont)
#define XfontInfo		((FontInfo *)(XcurrentFont->fn_driverData))
#define XmouseCursor		CURXF	xf_mouseCursor

XFrame *XcurFrame;

typedef struct XTrm {

    boolean	xt_detachHappened;	/* TRUE if server has detached but we
					 * haven't yet decommisioned the Trm
					 * that was connected to it.
					 */
    int		xt_displayIndex;	/* Index into the table of Trms
					 * for information purposes.
					 */
    /* Engine input
     */
    Display    *xt_display;		/* The display that this Trm
					 * is attached to.
					 */
    int		xf_planeMask;		/* Current mask for display planes */

    long	xt_engineEventType;	/* non-null implies buffer full */
    EngineEvent	xt_engineEvent;		/* XEvent */
    boolean	xt_commandEventPending;
    int		xt_focusFrame;		/* frame that has input focus */
    int		xt_curFontIndex;	/* index of font whose attributes are
					 * being received from server
					 */

    XFrame     *xt_frames[MAXXFRAMES];	/* Here we keep only the addresses of
					 * the frames we create on this
					 * terminal (server).  We do no range
					 * checking on the frame indices,
					 * assuming instead that the functions
					 * that call us will never give us an
					 * out-of-range index.
					 */
    XAssocTable *xt_Assoc;		/* An assoc table is relative to
					 * the current display in both
					 * X and Emacs (Emacs's Trm).  The
					 * AssocTable is used to keep a
					 * relationship between a window,
					 * and it's XFrame. There is also
					 * a relationship between the icon
					 * of the window and it's XFrame.
					 * This enables us to translate events
					 * from either the icon or the frame
					 * to the correct frame. We build
					 * two assocs for every frame.
					 * FrameID <-> window
					 * FrameID <-> icon
					 */
    /* The following are really keyboard instance variables.  If multiple
     * keyboards (i.e., command input devices) are ever multiplexed over the
     * same engine connection, these should be placed in a separate structure.
     * For now we assume that each engine connection has only one command
     * input stream.
     */
    int		xt_pressed[8];		/* records mouse buttons pressed */
    int		xt_shifts;
    int		xt_button;
    /*
     * default colors -- color meanings may change from display to disp.
     */
    Pixel  xt_defaultMouseC;	/* Mouse Color		*/
    Pixel  xt_defaultCursorC;	/* Cursor Color		*/
    Pixmap xt_defaultBorderC;	/* Border Color		*/
    Pixmap xt_defaultCanvasBg;	/* Canvas Background	*/
    Pixel  xt_defaultTextC;	/* Text Color		*/
    Pixel  xt_defaultBLiteC;	/* Highlite background	*/
    Pixel  xt_defaultForeGC;	/* ForeGround Color	*/
    Pixel  xt_defaultHLiteC;	/* Highlite Color	*/
    Pixel  xt_defaultMouseBgC;	/* Mouse Background	*/
    Pixel  xt_defaultBackGC;	/* BackGround Color	*/
    Pixel  xt_defaultBackC;	/* Backg of characters	*/
    Pixmap xt_defaultWindBC;	/* Backg of windows     */
    int    xt_defaultBorWid;	/* Border width of window and icon */
    int    xt_defaultX;		/* Default X of new windows */
    int    xt_defaultY;		/* Default Y of new windows */
    int    xt_defaultW;		/* Default W of new windows */
    int    xt_defaultH;		/* Default H of new windows */
} XTrm;

XTrm	*XcurTrm;
#define CURXT	XcurTrm->

#define XdetachHappened		CURXT	xt_detachHappened
#define Xdisplay		CURXT   xt_display
#define XdisplayIndex		CURXT	xt_displayIndex
#define XPlaneMask		CURXT	xt_planeMask
#define XengineEventType	CURXT   xt_engineEventType
#define XengineEvent		CURXT   xt_engineEvent.generic
#define XengineKeyEvent		CURXT	xt_engineEvent.key
#define XengineButtonEvent	CURXT	xt_engineEvent.button
#define XengineMouseEvent	CURXT	xt_engineEvent.mouse
#define XengineExposeEvent	CURXT	xt_engineEvent.expose
#define XcommandEventPending	CURXT   xt_commandEventPending
#define XfocusFrame		CURXT	xt_focusFrame
#define XframeAssocTable	CURXT	xt_Assoc
#define XcurFontIndex		CURXT	xt_curFontIndex
#define Xframes			(CURXT	xt_frames)

#define DefaultMouseC		CURXT	xt_defaultMouseC
#define DefaultCursorC		CURXT	xt_defaultCursorC
#define DefaultBorderC		CURXT	xt_defaultBorderC
#define DefaultCanvasBg		CURXT	xt_defaultCanvasBg
#define DefaultTextC		CURXT	xt_defaultTextC
#define DefaultBLiteC		CURXT	xt_defaultBLiteC
#define DefaultForeGC		CURXT	xt_defaultForeGC
#define DefaultHLiteC		CURXT	xt_defaultHLiteC
#define DefaultMouseBgC		CURXT   xt_defaultMouseBgC
#define DefaultBackGC		CURXT	xt_defaultBackGC
#define DefaultBackC		CURXT	xt_defaultBackC
#define DefaultWindBC		CURXT	xt_defaultWindBC
#define DefaultBorWid		CURXT   xt_defaultBorWid
#define DefaultX		CURXT   xt_defaultX
#define DefaultY		CURXT   xt_defaultY
#define DefaultW		CURXT   xt_defaultW
#define DefaultH		CURXT   xt_defaultH

#define Xpressed		CURXT   xt_pressed
#define Xshifts			CURXT   xt_shifts
#define Xbutton			CURXT   xt_button

#define MarkBufferEmpty()	    XengineEventType = RSRVD
#define EngEvtInBuffer		    (XengineEventType != RSRVD)
#define EngEvtInit()		    MarkBufferEmpty()

/*******************************************************************\
*                                                                   *
* 			  Debugging Control.                        *
*                 (in conjunction with DEBUGSTDERR)                 *
*                                                                   *
\*******************************************************************/
/*
 * Easy way to control Synchronization.
 * The synchronization is usefull for debugging purposes.
 * It allows all screen operations to appear "immediate".
 * The "0" flag to XSync means "don't throw away any events"
 */
#define USESYNC 0
#if USESYNC
#define XSYNC()	    if (doXSync)    XSync(0)
#define TEXTSYNC()  if (doTextSync) XSync(0)
hidden SysIntVar doXSync;
hidden SysIntVar doTextSync;
#else
#define XSYNC()
#define TEXTSYNC()
#endif
#ifdef DEBUGSTDERR
#define TRAPXERRORS TRUE
#endif
/* 
 * These are used for debugging purposes only.
 * They are easy ways to trap X errors from a debugger.
 * Just set a "stop in", and if an X error occurs, then
 *   emacs will be stopped for you to probe at. Otherwise,
 *   X just prints out a fairly useless error and exits.
 * These two routines are installed in the main driver routine.
 */
#define TRAPXERRORS TRUE
#if TRAPXERRORS
hidden
XhandleError (theDisplay, theErr)
Display *theDisplay;
XErrorEvent *theErr;
{ char * errorMessage = XErrDescrip (theErr->error_code);
  Fprintf (stderr,"%s\n",errorMessage);
}

hidden
XhandleIOError (theDisplay)
Display *theDisplay;
{ 
    
}
#endif


/************************************************************************\
*                                                                        *
* 			     Menu Control                                *
*                                                                        *
\************************************************************************/
/* Uses XMenu.h */
#define USEMENU TRUE
#if USEMENU

hidden SysIntVar xMenuSelection;    /* Last Item Selected */

#include <XMenu.h>

hidden char *
GetStringArg (argn)
int argn;
{
    register char   *result;

    if (StringArg (argn) == FAIL)
	return (char *)NULL;
    DoMalloc (result, (char *), ResultLength + 1, 
	      return ((char *)NULL),
	      "GetStringArg");
    Bcopy (ResultString, result, ResultLength);
    result[ResultLength] = '\0';
    return (result);
}

hidden WiredFunction
WshowXMenu ()
{
    extern char progname[]; /* from version.c */
    XMenu *currentXMenu;    /* menu itself */
    Window foo;		    /* dummy window */
    char  *xdef_env = &progname[0]; /* for getting defaults */
    register int i;	    /* looping var for # of parameters */
    int    mouseX, mouseY;  /* where the mouse is, menu will be */
    char  *data = NULL;	    /* associated data with menu item, unused */
    int	   retV;	    /* return values */
    int    SelPane = 0, Selection = 0; /* current pane & selection */
    char  *newPane;	    /* menu item text */
    int	  menuW, menuH;     /* height/width of menu to make sure that
			     * menu lies in window
			     */
    int   dummyX, dummyY, dummyUlx, dummyUly;
    
    xMenuSelection = -1;  /* default -- error or no selection */
    
    if ((currentXMenu = XMenuCreate (Xwindow, xdef_env)) == NULL) {
	errorstr ("cannot create menu");
	return FALSE;  /* return error on error */
    }
    newPane = GetStringArg (1);
    retV = XMenuAddPane (currentXMenu, newPane, 1);
    if (retV == XM_FAILURE) {
	xMenuSelection = -1;
	return 1;
    }

    /* Build menu */
    for (i = 2; !Emacs_Err && ArgsAreLeft (); i++) {

	newPane = GetStringArg (i);
	retV = XMenuAddSelection (currentXMenu, 0, (char *)(i-2), newPane, 1);
	if (retV == XM_FAILURE) {
	    xMenuSelection = -1;
	    return 1;
	}
    }

    /* Position Menu */
    XQueryMouse (Xwindow, &mouseX, &mouseY, &foo);
    /* coerce into window boundaries */
    XMenuRecompute (currentXMenu); /* make sure info from next is correct */
    XMenuLocate (currentXMenu, 
		 0,
		 0,
		 mouseX,
		 mouseY,
		 &dummyUlx,
		 &dummyUly,
		 &menuW,
		 &menuH);
    /* adjust to be full within window, or truncation will occur */
    if (dummyUlx + menuW > XwindowInfo->width)  /* if too wide, shift left */
	mouseX = XwindowInfo->width - (menuW/2) - 5;
    if (dummyUly + menuH > XwindowInfo->height) /* too tall, shift up */
	mouseY = XwindowInfo->height - menuH - 5;
    if (dummyUlx <= (menuW/2))			/* too far left */
	mouseX = (menuW / 2) + 5;
    if (dummyUly <= (menuH/(i-2)))		/* too far up */
	mouseY = (menuH / (i-2)) + 5;

    /* Show Menu in safe spot */
    XSync (1); /* flush any cruft */
    retV = XMenuActivate(currentXMenu, 
			 &SelPane, 
			 &Selection, 
			 mouseX, 
			 mouseY, 
			 ButtonPressed,
			 &data);
    if (retV == XM_SUCCESS) {
	xMenuSelection = Selection;
    } else {
	xMenuSelection = -1; /* error or no selection */
    }
    XMenuDestroy (currentXMenu); /* free resources */
    return 0;
}

#endif

/***************************************************************************\
* 									    *
* 			       Trm Control				    *
* 									    *
\***************************************************************************/

/* Here we keep only the addresses of the XTrms we create.  We do no range
 * checking on the Trm indices, assuming instead that the functions that
 * call us will never give us an out-of-range index.
 */
hidden XTrm *XTrms[MAXTERMS];

/* XCreateTrm creates a XTrm object in this process, and connects to the
 * display server and creates the server half of the XTrm object.  Returns
 * the index of the XTrm, which may be passed to XSwitchTrm, XSuspendTrm,
 * et al.  Returns FAIL if it could not be created.
 */
hidden
XCreateTrm (ti)
TrmIndex ti;
{
    Display * XServerConnect ();
    
    if (XTrms[ti])
	return (ti);

    DEBUG2 ("XCreateTrm[%d]\n",ti);

    DoMalloc (XcurTrm, (XTrm *), sizeof(XTrm), return (FAIL),
	      "XCreateTrm");
    XTrms[ti] = XcurTrm;

    Xdisplay		    = NULL;
    XdisplayIndex	    = ti;
    XdetachHappened	    = FALSE;
    XcommandEventPending    = FALSE;
    XfocusFrame		    = 0;
    Xshifts		    = 0;
    Xbutton		    = 0;
    
    Bzero (Xframes, sizeof (Xframes));
    Bzero (Xpressed, sizeof (Xpressed));
    
    XframeAssocTable	    = XCreateAssocTable (8);
    if (!XframeAssocTable)
	return (FAIL);
    EngEvtInit ();

    if ((Xdisplay = XServerConnect ()) < 0) {
	XDestroyAssocTable (XframeAssocTable);
	return (FAIL);
    }
	
    InitDefaults();     /* Init the defaults for this Trm */
    return (ti);	/* return FAIL if it didn't work */
}

/*
 * switch to Trm indexed by ti
 */
hidden
XSwitchTrm (ti)
TrmIndex ti;
{
    int i;
    XcurTrm = XTrms[ti];
    DEBUG3 ("XSwitchTrm to %d = display 0x%lx\n",ti,Xdisplay);
    XSetDisplay (Xdisplay);
    i = dpyno();
}

/* NOTE:  The DestroyTrm method is called after XSwitchTrm has switched to
 * the proper XTrm.
 */
hidden
XDestroyTrm (ti)
TrmIndex ti;
{
    register XTrm *xt = XTrms[ti];

    DEBUG2 ("XDestroyTrm(%d)\n",ti);

    XDestroyAssocTable ((XAssocTable *)(xt->xt_Assoc));
    XCloseDisplay ((Display *)(xt->xt_display));

    DoFree (xt, "XDestroyTrm");
    XTrms[ti] = NULL;
}

hidden
XSuspendTrm (ti)
TrmIndex ti;
{
    DEBUG2 ("XSuspendTrm(%d)\n",ti);
#ifdef lint
    ti = ti;
#endif
}

hidden
XResumeTrm (ti)
TrmIndex ti;
{
    DEBUG2 ("XResumeTrm(%d)\n",ti);
#ifdef lint
    ti = ti;
#endif
    /* Set the Current Trm to be the given */
    XcurTrm = XTrms[ti];
    /* select the display associated with it */
    XSetDisplay(Xdisplay);
}



/***************************************************************************\
* 									    *
* 			       Frame Control				    *
* 									    *
\***************************************************************************/


/* XCreateFrame creates a new frame on the current terminal (server).  The
 * argument is the global frame ID that uniquely identifies the frame among
 * all frames in the session, including those on other terminals.  This number
 * is placed in the frame field of the events generated by this frame.
 * Returns a term frame ID which identifies this frame only among the others
 * on this terminal; that number will be used to refer to this frame in calls
 * to XResumeFrame, XSwitchFrame, XSuspendFrame, and XDestroyFrame.  The
 * global frame ID is assigned by Emacs; the term frame ID is assigned here by
 * us.
 */
hidden TrmFrameIndex
XCreateFrame (globalID)
FrameIndex globalID;
{
    int	    fi;
    Window   newXFrame;
    int	    height, width; /* height and width computed */
    char    newWindowName[64];
    char    *option;
    int	     status;
    extern char progname[]; /* from version.c */


    /* Find an unused slot in the frame table and take it over, or raise an
     * error and return if there are no slots left.
     */
    for (fi = 0; fi < MAXXFRAMES; fi++)
	if (!Xframes[fi])
	    break;
    if (fi >= MAXXFRAMES)
	return (FAIL);

    DEBUG4 ("XCreateFrame[G:%d T:%d] on %d\n", globalID,fi,XdisplayIndex);

    /* *Need* XfontInfo to already be there ... */
    if (DefaultW == 0 || DefaultH == 0) {
	if (((option = XGetDefault (progname, "Placement")) != NULL)
	      && (XfontInfo)) {
	    status = XParseGeometry (option, 
				     &DefaultX,
				     &DefaultY,
				     &DefaultW,
				     &DefaultH
				    );
	    DefaultH *= XfontInfo->height;
	    DefaultW *= XfontInfo->width;
	} else {
	    DefaultX = 250;
	    DefaultY = 250;
	    DefaultW = 640;
	    DefaultH = 340;
	}
    }

    newXFrame = XCreateWindow(RootWindow,   /* Parent */
			     DefaultX,	    /* x */
			     DefaultY,	    /* y */
			     DefaultW,	    /* width */
			     DefaultH,	    /* height */
			     DefaultBorWid, /* border width */
			     DefaultBorderC,/* default border */
			     DefaultWindBC  /* default background */
			    );

    if (fi < 0)
	return (FAIL);

    DoMalloc (XcurFrame, (XFrame *), sizeof(XFrame), return (FAIL),
	      "XCreateFrame");
    Bzero    (XcurFrame, sizeof(XFrame));

    /* Init the colors */

    XmouseC	= DefaultMouseC;    /* Mouse Color  */
    XcursorC	= DefaultCursorC;   /* Cursor Color ...Don't ask */
    XborderC	= DefaultBorderC;   /* Border Color */
    XcanvasBack = DefaultCanvasBg;  /* Canvas background    */
    XtextC	= DefaultTextC;	    /* Text Color   */
    XbLiteC	= DefaultBLiteC;    /* Highlite background  */
    XforeGround = DefaultForeGC;    /* ForeGround color	*/

    XhLiteC	= DefaultHLiteC;    /* HiteLite Color	*/
    XmouseBgC	= DefaultMouseBgC;  /* Mouse Background	*/
    XbackGround = DefaultBackGC;    /* BackGround color	*/
    XbackC	= DefaultBackC;	    /* Back of characters   */

    XborderWidth = DefaultBorWid;   /* border of window and icon */

    XwindowIconBitmapData = (short *)0;  /* init bitmap to none */

    XcursorState = 0;

    Xframes[fi] = XcurFrame;
    Xframes[fi]->xf_window = newXFrame;

    XSelectInput (newXFrame, _XAllEvents);
		    
    XglobalFrameID	= globalID;
    XtrmFrameID		= fi;
    XdamageUnRepaired	= FALSE;

    DoMalloc (XwindowInfo, (WindowInfo *), sizeof(WindowInfo),
	      return(FAIL), "XWindowCachedInformation");
    XQueryWindow(Xwindow, XwindowInfo);

    /* Set up the window Icon */
    XwindowIcon = XCreateWindow (RootWindow,
				 XwindowInfo->x,
				 XwindowInfo->y,
				 XStringWidth("Emacs",XfontInfo, 0, 0) 
				    + (XborderWidth * 2),
				 XfontInfo->height + (XborderWidth * 2),
				 XborderWidth,
				 XborderC,
				 WhitePixmap);
    XText (XwindowIcon,
	   2,2,
	   "Emacs",
	   XborderWidth,
	   XfontInfo->id,
	   XtextC,
	   XbackC);
    XSetIconWindow(Xwindow, XwindowIcon);
    XSelectInput (XwindowIcon, _XExpEvents); /* to be able to refresh it
					      * when it is uncovered */

    Sprintf(newWindowName,"emacsFrame:%d",globalID);
    XStoreName (Xwindow, newWindowName);    /* for get-frame-label */
    do_SetIconLabel(XcurFrame, newWindowName);/* for get-icon-label */

    /* must do these next two statements in order to get the first
     * redisplay event to cause a resizing instead. See XGetEvent.
     * This will also cause a resizing of the ClientFrame size.
     */
    XwindowInfo->x = XwindowInfo->y = 0;
    XwindowInfo->height = XwindowInfo->width = 0;

    /* now, show it */
    XMapWindow(Xwindow);
    XwindowMapped = TRUE;

    /* Now build the assocs */
    XMakeAssoc (XframeAssocTable, Xwindow, XcurFrame);
    XMakeAssoc (XframeAssocTable, XwindowIcon, XcurFrame);

    return (fi);
}

hidden
XSwitchFrame (fi)
FrameIndex fi;
{
    DEBUG4 ("x_switchframe (G:%d F:%d) on %d\n",
	Xframes[fi]->xf_globalFrameID,fi,
	XdisplayIndex
	);
    XcurFrame = Xframes[fi];
}

hidden
XDestroyFrame (fi)
FrameIndex fi;
{
    register int i;
    
    DEBUG4 ("x_destroyframe (G:%d F:%d) on %d\n", 
	    Xframes[fi]->xf_globalFrameID,fi,XdisplayIndex);

    if (Xframes[fi] == NULL) {
	return;			/* deleting a deleted window */
    }
    /* Nuke the assocs */
    XDeleteAssoc (XframeAssocTable, Xframes[fi]->xf_window);
    XDeleteAssoc (XframeAssocTable, Xframes[fi]->xf_icon);

    /* then clean up the structures */
    XDestroyWindow (Xframes[fi]->xf_window); /* give the window back to X */
    XDestroyWindow (Xframes[fi]->xf_icon);   /* and your little icon too! */
    for (i=0;i<MAXCURSORS;i++) { /* give memory back to X */
	if (XcurTrm->xt_frames[fi]->xf_mouseCursor[i] != 0) {
	    XFreeCursor(XcurTrm->xt_frames[fi]->xf_mouseCursor[i]);
	    XcurTrm->xt_frames[fi]->xf_mouseCursor[i] = 0;
			    /* just to be sure */
	}
    }

    DoFree (XcurTrm->xt_frames[fi]->xf_windowInfo, "XWindowCachedInformation");
    DoFree (XcurTrm->xt_frames[fi], "XDestroyFrame");
    XcurTrm->xt_frames[fi] = NULL;
}

hidden
XSuspendFrame (fi)
FrameIndex fi;
{
    DEBUG4 ("x_suspendframe (G:%d F:%d) on %d\n", 
	Xframes[fi]->xf_globalFrameID,fi,XdisplayIndex);
}

hidden
XResumeFrame (fi)
FrameIndex fi;
{
    DEBUG4 ("x_resumeframe (G:%d F:%d) on %d\n",
	Xframes[fi]->xf_globalFrameID,fi,XdisplayIndex);

    XcurFrame = Xframes[fi];
}

/* XUpdateFrame is called upon every frame update.  If it returns FAIL, the
 * default frame update mechanism will be invoked.  If it returns SUCCEED,
 * nothing further will be done to update the frame.
 */
hidden
XUpdateFrame ()
{
    DEBUG3 ("x_updateframe (G:%d F:%d);\n", 
	XcurFrame->xf_globalFrameID, XcurFrame->xf_trmFrameIndex);

    return (FAIL);	    /* so DoDsp will update frame */
}

/***************************************************************************\
*									    *
* 			    Frame layout management			    *
*									    *
\***************************************************************************/

#if FRAMEMGR			/* defined in Trm.h */

/**********************************************************************/

hidden
XSetFrameLocation (x, y)
{
    DEBUG5 ("x_setframelocation (G:%d F:%d);\n", 
		XcurFrame->xf_globalFrameID,
		XcurFrame->xf_trmFrameIndex,
		x, y);
    XMoveWindow(Xwindow, x, y);
}

/**********************************************************************/

hidden
XSetFrameSize (w, h)
int w, h;
{
    DEBUG5 ("x_setframesize Fr=%d (%d, %d);\n", 
		XcurFrame->xf_globalFrameID,
		XcurFrame->xf_trmFrameIndex,
		w, h);
    XChangeWindow(Xwindow, w, h);
}


/**********************************************************************/

hidden
XSetFrameClientSize (w, h)
int w, h;
{
    DEBUG5 ("x_setclientsize Fr=%d (%d, %d);\n",
		XcurFrame->xf_globalFrameID,
		XcurFrame->xf_trmFrameIndex,
		w, h);
    XChangeWindow(Xwindow, CStoPX(w), CStoPY(h));
}

/**********************************************************************/

hidden
XOpenFrame ()
{
    do_XOpenFrame (XcurFrame);
}

hidden
do_XOpenFrame (aFrame)
XFrame *aFrame;
{
    DEBUG3 ("x_openframe (G:%d F:%d);\n",
		aFrame->xf_globalFrameID,
		aFrame->xf_trmFrameIndex
		);
    XMapWindow(aFrame->xf_window);
    aFrame->xf_windowMapped = TRUE;
    XUnmapWindow(aFrame->xf_icon);
}

hidden
XCloseFrame ()
{
    do_CloseFrame (XcurFrame);
}

hidden
do_CloseFrame (theFrame)
XFrame *theFrame;
{
    DEBUG3 ("do_CloseFrame (G:%d F:%d);\n",
		theFrame->xf_globalFrameID,
		theFrame->xf_trmFrameIndex
		);
    XUnmapWindow(theFrame->xf_window);
    theFrame->xf_windowMapped = FALSE;
    XMapWindow (theFrame->xf_icon);
    showIcon (theFrame);
}

hidden
showIcon (aFrame)
XFrame * aFrame;
{
    char *nameP;
    DEBUG3 ("showIcon G:%d F:%d\n",
	aFrame->xf_globalFrameID,
	aFrame->xf_trmFrameIndex
	);
    XFetchName (aFrame->xf_icon, &nameP);
    if (aFrame->xf_iconBitmapData) 
	 do_ShowIconImage (aFrame);
    else do_SetIconLabel (aFrame, nameP);
    free (nameP);
}

hidden
XShowFrame ()
{
    DEBUG3 ("x_showframe (G:%d F:%d);\n",
	XcurFrame->xf_globalFrameID,
	XcurFrame->xf_trmFrameIndex
	);
    XMapWindow(Xwindow);
    XwindowMapped = TRUE;
}

hidden
XHideFrame ()
{
    DEBUG3 ("x_unmapframe (G:%d F:%d);\n",
	XcurFrame->xf_globalFrameID,
	XcurFrame->xf_trmFrameIndex
	);
    XUnmapWindow(Xwindow);
    XwindowMapped = FALSE;
}


hidden
XFrameToBottom ()
{
    DEBUG2 ("x_frametobottom (G:%d);\n",XcurFrame->xf_globalFrameID);
    XLowerWindow(Xwindow);
}

hidden
XFrameToTop ()
{
    DEBUG2 ("x_frametotop (G:%d);\n",XcurFrame->xf_globalFrameID);
    XRaiseWindow(Xwindow);
}


/****************  frame and icon shape, label, image  **************************/

hidden
XSetFrameDefaultShape (s)
FrameShape *s;
{
    int x, y, w, h;

    if (s && sscanf (s, "%d %d %d %d", &x, &y, &w, &h) == 4) {
	DEBUG6 ("x_setdefaultframeshape Fr=%d (%d, %d, %d, %d);\n"
		,XcurFrame->xf_globalFrameID, x, y, w, h);

	DefaultX = x;
	DefaultY = y;
	DefaultW = w;
	DefaultH = h;
    }
}

hidden
XSetFrameShape (s)
FrameShape *s;
{
    int x, y, w, h;

    if (s && sscanf (s, "%d %d %d %d", &x, &y, &w, &h) == 4) {
	DEBUG6 ("x_setframeshape Fr=%d (%d, %d, %d, %d);\n",
		XcurFrame->xf_globalFrameID, x, y, w, h);
	XConfigureWindow(Xwindow, x, y, w, h);
    }
}

hidden
XGetFrameShape (s, maxlen)
char *s;
int maxlen;
{
    int x, y, w, h;

#ifdef lint
    maxlen = maxlen;
#endif
    XQueryWindow(Xwindow, XwindowInfo);
    x = XwindowInfo->x;
    y = XwindowInfo->y;
    w = XwindowInfo->width;
    h = XwindowInfo->height;

    DEBUG6 ("x_framebbox Fr=%d (&i, &i, &i, &i); /*=> (%d, %d, %d, %d)*/\n",
	    XcurFrame->xf_globalFrameID, x, y, w, h);
    Sprintf (s, "%d %d %d %d", x, y, w, h);
}

hidden
XSetFrameLabel (s)
char *s;
{
    DEBUG3 ("x_setframelabel Fr=%d (\"%s\");\n",XcurFrame->xf_globalFrameID, s);
    /*
     * This does nothing except to stick the name into
     * the window structure somewhere
     */
    XStoreName (Xwindow, s);
}

hidden
XGetFrameLabel (s, maxlen)
char *s;
int maxlen;
{
    char * TheLabel;
#ifdef lint
    maxlen = maxlen;	    /* LATER: pay attention to this, or core will */
#endif
    DEBUG3 ("x_getframelabel Fr=%d (\"%s\");\n",XcurFrame->xf_globalFrameID, s);
    /* See XSetFrameLabel for insight into "names"
     */
    
    if (XFetchName (Xwindow, &TheLabel) && TheLabel != (char *)NULL) {
	Strncpy (s, TheLabel, maxlen);
	/* Don't change this! XFetchName alloc's the string */
	free(TheLabel);
    } else {
	*s = '\0';
    }
    
}

hidden
XSetIconLabel (s)
char *s;
{
    do_SetIconLabel (XcurFrame, s);
}

hidden
do_SetIconLabel (theFrame, string)
XFrame *theFrame;
char *string;
{
    int StrLen, RetVal;
    int Height, Width;
    WindowInfo  IconInfo;
    
    DEBUG3 ("do_SetIconLabel Fr=%d (\"%s\");\n",theFrame->xf_globalFrameID,
		string);
    XQueryWindow (theFrame->xf_icon, &IconInfo);
    StrLen = Strlen(string);
    Width = XStringWidth (string, XfontInfo, 0, 0);
    Width += (XborderWidth * 2);
    Height = XfontInfo->height;
    XStoreName (theFrame->xf_icon, string);    /* Save it *somewhere* */
    /* Reshape to fit for new string */
    if ((IconInfo.height != Height) || (IconInfo.width != Width))
	    XConfigureWindow (theFrame->xf_icon,
				IconInfo.x,
				IconInfo.y,
				Width,
				Height);

    RetVal = XText ( theFrame->xf_icon,
	(int)(XborderWidth / 2),
	(int)(XborderWidth / 2),
	string,
	StrLen,
	XfontInfo->id,
	XtextC,
	XbackC);

    /* If they've just set the icon label, then nuke
     * the IconImage - if any
     */
    if (theFrame->xf_iconBitmapData) {
	free (theFrame->xf_iconBitmapData);
	theFrame->xf_iconBitmapData = 0;
	theFrame->xf_iconBitmapW    = 0;
	theFrame->xf_iconBitmapW    = 0;
    }

    XSYNC();
}

hidden
XGetIconLabel (s, maxlen)
char *s;
int maxlen;
{
    char * TheLabel;
#ifdef lint
    maxlen = maxlen;	    /* LATER: pay attention to this, or core will */
#endif
    DEBUG3 ("x_geticonlabel Fr=%d (\"%s\");\n",XcurFrame->xf_globalFrameID, s);
    
    if (XFetchName (XwindowIcon, &TheLabel) && TheLabel != (char *)NULL) {
	Strncpy (s, TheLabel, maxlen);
	/* don't change this, as XFetchName alloc's the space */
	free(TheLabel);
    } else {
	*s = '\0';
    }
    
}


hidden
do_ShowIconImage (theFrame)
XFrame *theFrame;
{
    WindowInfo IconInfo;
    DEBUG2 ("do_ShowIconImage for %d\n", theFrame->xf_globalFrameID);
    
#define aBitmapData theFrame->xf_iconBitmapData
#define aIcon	    theFrame->xf_icon
#define aIconW	    theFrame->xf_iconBitmapW
#define aIconH	    theFrame->xf_iconBitmapH
#define aIconB	    theFrame->xf_borderWidth

    return; /* wire shut for now */
    if (!aBitmapData) return;  /* Error, no bitmap */

    XQueryWindow (aIcon, &IconInfo);
    if ((IconInfo.width != (aIconW + 2 * aIconB))
	|| (IconInfo.height != (aIconH + 2 * aIconB)))
	XConfigureWindow (aIcon,
			IconInfo.x,
			IconInfo.y,
			(aIconW + 2 * aIconB),
			(aIconH + 2 * aIconB)
			);
    XBitmapBitsPut (aIcon,
		    (int)(aIconB),
		    (int)(aIconB),
		    aIconW,
		    aIconH,
		    aBitmapData,
		    theFrame->xf_foreGround,
		    theFrame->xf_backGround,
		    0,          /* nothing ! */
		    GXcopy,
		    AllPlanes);
    /* XFlush ();	/* Comment me out */
    XSYNC ();
#undef aBitmapData
#undef aIconWindow
#undef aIconWindowW
#undef aIconWindowH
#undef aIconB
}

/*
 * XSetIconImage -- expects a string - the filename
 * containing the `compiled' icon.
 */
static char defaultXIconDirectory[128];	/* init'd in InitDefaults */
hidden
XSetIconImage (s)
char *s;
{
    int	    Width, Height, noBytes;
    int	    temp;
    char   *Digits;
    short  *iBuffer;
    char    FileName[1024];
    char    aChar;
    int     retV;

    DEBUG3 ("x_seticonimage Fr=%d (\"%s\");\n",XcurFrame->xf_globalFrameID, s);

    Strcpy (FileName, defaultXIconDirectory);
    Strcat (FileName, "/");  /* additional trailing "/"'s do no harm */
    Strcat (FileName, s);

    retV = XReadBitmapFile (FileName,
		            &Width,
			    &Height,
			    &iBuffer,
			    &temp,    /* ignored */
			    &temp     /* ignored */
			   );
			    
    /* Have the filename now */
    /* Now, juggle 'em to set the icon image */

    if (XwindowIconBitmapData != 0) {
	free (XwindowIconBitmapData);
    }
    XwindowIconBitmapData = iBuffer;
    if (!XwindowIconBitmapData) {
	return;
    }
    XwindowIconBitmapW = Width;
    XwindowIconBitmapH = Height;
    /* now image the Bitmap onto the icon canvas */
    /* this won't show right now, but it sets up the default
     * shape. */
    do_ShowIconImage (XcurFrame);
}

hidden
XGetIconImage (s, maxlen)
char *s;
int maxlen;
{
#ifdef lint
    maxlen = maxlen;	    /* LATER: pay attention to this, or core will */
#endif
    DEBUG3 ("x_geticonimage Fr=%d (\"%s\");\n", XcurFrame->xf_globalFrameID,s);
}

#endif	/* FRAMEMGR */

/****************************************************************************\
*									     *
* 			Display Server control				     *
*									     *
\****************************************************************************/

#define SIGPIPEHANDLER	FALSE
#if SIGPIPEHANDLER
hidden
sigpipehandler ()
{
    DEBUG ("SIGPIPEHANDLER\n");
    if (XcurTrm)
	XdetachHappened = TRUE;
}
#endif


/* CheckXServer returns TRUE if we have a chance of connecting to a display
 * server.  When we actually try to connect later, the attempt may still fail.
 */
hidden boolean
CheckXServer ()
{
    extern char *getenv ();
    Display *Xdummy;
    register char *dsp;
    int      retV;

    dsp = getenv("TERM");   /* Check terminal type */

    if (XcurTrm != NULL && Xdisplay != (Display *)NULL) {
	return (TRUE);
    }

    /* Now try to find an X10 server. */
    retV = !strcmp("xterm",dsp);
    retV = retV || !strcmp("xterms", dsp);
    if (retV) return (retV);

    /* HardCore. Check the server itself */
    if ((Xdummy = XOpenDisplay("")) != NULL) {
	XCloseDisplay (Xdummy);
	return (TRUE);
    }
    return (FALSE);
}


/* XServerConnect opens a connection to the display server.  Returns SUCCEED if
 * it worked, FAIL if not.
 */
hidden Display *
XServerConnect ()
{
    Display *XDisp;

    if (Xdisplay)
	return (SUCCEED);

    /* If we have no hope of connecting to a display server, return FAIL.
     */
    if (!CheckXServer ())
        return ((Display *)NULL);

    XDisp = XOpenDisplay("");

    if (XDisp == (Display *)NULL)
	return ((Display *)NULL);

    Xdisplay = XDisp;

    DEBUG2 ("XServerConnect: connected to display 0x%lx\n",Xdisplay);

#if SIGPIPEHANDLER
    (void) signal (SIGPIPE, sigpipehandler);
#endif
    
    TTkbdIsTty = FALSE;  /* tell them input is not a tty */
    TTinStream = dpyno(); /* input from the current X Display */

#ifdef SIOCSPGRP
    {
	int pgrp = getpid ();

	(void) setpgrp (0, pgrp);
	(void) ioctl (TTinStream, SIOCSPGRP, &pgrp);
    }
#endif
    /* Display open has succeeded, set up default colors */
    return (XDisp);
}


/*****************************************************************************\
* 									      *
*		  XCommandEventPending and XUserEventPending		      *
* 									      *
\*****************************************************************************/


/* XBufferedEventsPending returns nonzero if there are any events (including
 * mouse motions) that have been read from the engine into the driver's input
 * buffer.  These events will be read by the next call to XGetEvent.  When
 * either XBufferedEventsPending or AwaitEvent (which uses select(2) on bsd
 * Unix) claims that there are such events pending, the event dispatcher
 * (event.c) will call XGetEvent to read them.
 */
hidden int
XBufferedEventsPending ()
{
    int rv = EngEvtInBuffer || XdetachHappened;

    if (!rv)
	rv = XPending ();

    DEBUG2 ("XBufferedEventsPending: BufEventPend = %d\n", rv);
    TTinputPending = rv>0?1:0;
    return (rv);
}

/* XCommandEventPending returns nonzero if there are command (non-motion)
 * events waiting to be read by XGetEvent.  This will inhibit the updating of
 * the display, until the pending input has been read by XGetEvent and
 * dispatched.
 */
hidden int
XCommandEventPending ()
{
    XEvent   hiddenEvent;
    XEvent * XIEvent = &hiddenEvent;
    boolean  retV;

    /* Possibly Fill up the buffer */
    Xfillbuffer (FALSE);		/* don't block if no input available */

    /* Check to see if one was buffered in */
    if (!XBufferedEventsPending()) {
	return (0);
    }

    /* There is one in the buffer, return whether is command or not */
    DEBUG2 ("XCommandEventPending => %d\n",  
	IsEngEvtCommandType(XengineEventType));
    retV = IsEngEvtCommandType(XengineEventType);
    if ((XengineEventType == ExposeRegion 
	 || XengineEventType == ExposeCopy
	 || XengineEventType == ExposeWindow)
	 && (XengineExposeEvent.width == 0 
	     || XengineExposeEvent.height == 0))
	retV = FALSE;
    return retV;
}

/* Xfillbuffer reads an event from the engine stream into an internal buffer.
 * It sets XcommandEventPending to TRUE if the event is a command
 * (non-motion) event.  If the block argument is true, it will wait for input
 * to become available.  If block is FALSE, it will return immediately.
 *
 * Note that Xfillbuffer and XGetEvent are the only functions in this module
 * that have knowledge of the conversion from EngineEvents to Emacs
 * InputEvents, including the detection of pending nonmotion input.
 */
hidden
Xfillbuffer (block)
boolean block;
{
    /* If there's one already in the buffer, or the terminal
     * has detached, then we don't want to read again.
     */
/*  DEBUG ("FillBuffer:\n"); */
    if (EngEvtInBuffer || XdetachHappened)
	return;

    /* If we don't want to block, and there is no events
     * pending in the X10 queues, then return a failure.
     * EngineInputAvailable uses select on the "dpy" from
     * the display - it is equivelant to XPending.
     */
    if (!block && !XPending () && !XBufferedEventsPending()) {
	XcommandEventPending = FALSE;
	TTinputPending = FALSE;
	return;
    } 

    /* If we can block, or if there is an event in the X10 queue,
     * then mark the buffer empty (we've already checked to make
     * sure that it isn't valid) and get the next one.
     */
    MarkBufferEmpty ();

    if (XNextEvent (&XengineEvent) < 0) {
	XdetachHappened = TRUE;
	return;		/* error */
    }

    /* Set the type in the buffer */
    XengineEventType = EngEvtType (XengineEvent);

    /* and flag it if it is a command event */
    XcommandEventPending = IsEngEvtCommandType (XengineEventType);

    /* and tell the tty driver that input is waiting */
    TTinputPending = XcommandEventPending?1:0;
}

/* EncodeKeyPress accepts a keycode (read from the input stream as the
 * "detail" in an XKeyEvent), copies its ASCII-encoded representation into the
 * given buffer, and returns the length of the encoded string.
 *
 * This version of EncodeKeyPress calls on the X library function
 * XLookupMapping to do the key mapping for it.
 */
hidden int
EncodeKeyPress (buffer, event)
register char *buffer;
XKeyPressedEvent *event;
{
    extern char *XLookupMapping ();
    register char *p;
    int n;

    p = XLookupMapping (event, &n);
    if (p) {
	register int i;

	for (i = 0; i < n; i++)
		*buffer++ = *p++ & 0x7F;    /* turn off high bit */
    }
    return (n);
}

/* FindFrameIndex - given a window handle (from X windows) find
 * the corresponding global frame ID for emacs.  This should really
 * be done as an AssocTable, but I don't have the patience - plus,
 * with only 16 frames max, it's probably not worthwhile.
 */
hidden TrmFrameIndex
FindFrameIndex(owin)
Window owin;
{
    XFrame *theFrame;

    theFrame = (XFrame *)XLookUpAssoc (XframeAssocTable, owin);
    return (theFrame == (XFrame *)NULL)?(-1):(theFrame->xf_trmFrameIndex);
}

/* XGetEvent reads engine events from the engine-to-client stream.  If given
 * a non-NULL InputEvent pointer, it translates that engine input event into
 * the given Emacs InputEvent.
 *
 * Resize Events are not sent, nor are Mapping events.
 * ] Mapping events will show up as a "ExposeRegion".
 * ] Resizes are sent by a WindowEntered event (we have to check).
 */
visible
XGetEvent (ch, evp)
Channel *ch;
InputEvent *evp;
{
 /* The next few variables are used in various cases of the switch,
  * this does not pose a problem, as we only fall through on any
  * event entering. Thus, each case assumes the variables uninit'd
  * and will not stomp on the results of any previous computation.
  */
    WindowInfo	  NewInfo;
    register int  height, width;
    Window	  EventWindow;
    XFrame	 *EventFrame;
    WindowInfo   *EventWindowInfo;
    FrameIndex	  EventFrameIndex;
    FrameIndex	  oldFrameIndex;
    static int	  oldMouseX, oldMouseY;

    oldFrameIndex = curFrameIndex;

#ifdef lint
    ch = ch;
#endif

    Xfillbuffer (TRUE);		/* block if no input available */

    if (XdetachHappened ) {
	XdetachHappened = FALSE;
	SetEventCode (evp, EC_EOF);
	return (0);
    }

    SetEventCode (evp, EC_Ignore);

    if (!EngEvtInBuffer)
	return (0);	/* no event was available */

#   define BarfCode(name)  if (NLINT) { \
      Fprintf (stderr, "illegal stream code %02x, type name\n", \
		       XengineEventType);\
      Fflush (stderr); } else

    /* Games here. It is only safe to get the frame structure by
     * looking up the frame within the scope of the Trm.  FindFrameIndex
     * returns the TrmFrameIndex so that we can look up the frame.
     * Emacs uses the gloablFrameID (index) for operations.  We
     * then use the trmFrameIndex to get the window, the switch
     * it to the gloablFrameID.
     */
    EventWindow = XengineEvent.window;
    EventFrameIndex = FindFrameIndex(EventWindow);
    if (EventFrameIndex == -1) {
	DEBUG2 ("Aborting event mechanism. Got frame index %d\n"
	    ,EventFrameIndex);
	return;
    }
    EventFrame = XcurTrm->xt_frames[EventFrameIndex];
    EventWindowInfo = EventFrame->xf_windowInfo;
    EventFrameIndex = EventFrame->xf_globalFrameID;
		 /* = EventFrame->xf_trmFrameIndex; */

    switch (XengineEventType) {
        default:	BarfCode (unknown);		break; 
        case RSRVD:	BarfCode (RSRVD);		break; 

	case FocusChange:
	    XfocusFrame = EventFrameIndex;
	    DEBUG2 ("/*FocusChange to: %d*/\n", XfocusFrame);
	    break;

	case RightDownMotion:
	case MiddleDownMotion:
	case LeftDownMotion:
	    DEBUG2 ("/*Right/Middle/LeftDownMotion: %d*/\n", EventFrameIndex);
	    break;

	/* Destruction Detected */
	case ExposeRegion:
	case ExposeCopy:
	case ExposeWindow:
	    if (EventWindow == EventFrame->xf_icon) { /* icon uncovered */
		showIcon (EventFrame);
		SetEventCode (evp, EC_Ignore);
	    } else {
		XQueryWindow (EventWindow, &NewInfo);
		EngToEmacsXYLoc (XengineExposeEvent, evp);
		EngToEmacsWH    (XengineExposeEvent, evp);
		if (EventWindowInfo->x != NewInfo.x ||
		    EventWindowInfo->y != NewInfo.y ) {
		    DEBUG (" frame XY changed ");
		    SwitchFrame (EventFrameIndex);
		    PostFrameLocation (TRUE, NewInfo.x, NewInfo.y);
		    SwitchFrame (oldFrameIndex);
		    EventWindowInfo->x = NewInfo.x;
		    EventWindowInfo->y = NewInfo.y;
		}
		if (EventWindowInfo->height != NewInfo.height ||
		    EventWindowInfo->width  != NewInfo.width) {
		    DEBUG (" frame HW changed ");
		    SwitchFrame (EventFrameIndex);
		    PostFrameClientSize (TRUE, 
					 PStoCW(NewInfo.width),
					 PStoCH(NewInfo.height));
		    PostFrameSize (TRUE, NewInfo.width, NewInfo.height);
		    SwitchFrame (oldFrameIndex);
		    EventWindowInfo->height = NewInfo.height;
		    EventWindowInfo->width  = NewInfo.width;
		}
		/* De-iconifying */
		if (EventFrame->xf_windowMapped == FALSE) {
		    do_XOpenFrame(EventFrame);
		    SwitchFrame (EventFrameIndex);
		    PostFrameOpen(FALSE, TRUE);
		    SwitchFrame (oldFrameIndex);
		    DEBUG ("De-iconifying ");
		}
		DEBUG4 ("EventFrame=%d CurrentFrame=%d/%d ",
				EventFrameIndex,
				EventFrame->xf_globalFrameID,
				EventFrame->xf_trmFrameIndex
				);
		/* Events of 0 width or 0 height are of little use
		 * except to cause redisplays */
		if (EventWidthOf(evp) == 0 || EventHeightOf(evp) == 0) {
		       SetEventCode (evp, EC_Ignore);
		} else SetEventCode (evp, EC_FullRedisplay);
		
	    }
	    DEBUG6 ("Expose Fr=%d: (RepairDamage) X=%d Y=%d W=%d H=%d\n",
			EventFrameIndex,
			EventXLocOf(evp),
			EventYLocOf(evp),
			EventWidthOf(evp),
			EventHeightOf(evp));
	    break;

	/* EnterWindow / MoveWindow / ResizeWindow */
	case EnterWindow: 
	    XQueryWindow(EventWindow, &NewInfo);
	    EngToEmacsXYLoc (XengineExposeEvent, evp);
	    EngToEmacsWH    (XengineExposeEvent, evp);
	    /* MoveWindow */
	    if ( EventWindowInfo->x != NewInfo.x ||
		 EventWindowInfo->y != NewInfo.y) {
		    SwitchFrame (EventFrameIndex);
		    PostFrameLocation (TRUE, NewInfo.x, NewInfo.y);
		    SwitchFrame (oldFrameIndex);
		    EventWindowInfo->x = NewInfo.x;
		    EventWindowInfo->y = NewInfo.y;
		    DEBUG ("MoveWindow ");
	    }
	    /* or ResizeWindow */
	    if (EventWindowInfo->height != NewInfo.height ||
		EventWindowInfo->width != NewInfo.width) {
		    SwitchFrame (EventFrameIndex);
		    PostFrameSize (TRUE, NewInfo.width, NewInfo.height);
		    PostFrameClientSize (TRUE,
					PStoCW (NewInfo.width),
					PStoCH (NewInfo.height));
		    SwitchFrame (oldFrameIndex);
		    EventWindowInfo->height = NewInfo.height;
		    EventWindowInfo->width  = NewInfo.width;
		    DEBUG ("ResizeWindow ");
	    }
	    SetEventCode (evp, EC_EnterFrame);
	    DEBUG ("EnterWindow ");
	    DEBUG6 (" Fr=%d X=%d Y=%d H=%d W=%d\n",
			EventFrameIndex,
			PCtoCX(NewInfo.x),
			PCtoCY(NewInfo.y),
			PStoCY(NewInfo.height),
			PStoCX(NewInfo.width)
			);
	    break;

	case LeaveWindow:
	    SetEventCode (evp, EC_ExitFrame);
	    DEBUG2 ("/*LeaveWindow Fr=%d*/\n",EventFrameIndex);
	    break;

	case UnmapWindow:
	    EventFrame->xf_windowMapped = FALSE;
	    do_CloseFrame (EventFrame);
	    SetEventCode (evp, EC_CloseFrame);
	    DEBUG2 ("/*CloseWindow Fr=%d*/\n", EventFrameIndex);
	    break;

	case KeyPressed: {
	    int cc = EncodeKeyPress (ch->ch_inputBuffer, &XengineKeyEvent);
	    DEBUG4 ("/*KeyPressed Fr=%d*/ #cc=%d str=\"%s\"",
		EventFrameIndex,
		cc,ch->ch_inputBuffer);
	    if (cc == 0) {
		SetEventCode (evp, EC_Ignore);
	    } else {
		if (cc == 1) {
		    ch->ch_inputCount = 0;
		    SetEventMeta    (evp, XengineKeyEvent.detail & MetaMask);
		    DEBUG2 (" Meta=%d", XengineKeyEvent.detail & MetaMask);
		    SetEventCtrl (evp, XengineKeyEvent.detail & ControlMask);
		    DEBUG2 (" Control=%d",XengineKeyEvent.detail & ControlMask);
		    SetEventShift   (evp, XengineKeyEvent.detail & ShiftMask);
		    DEBUG2 (" Shift=%d",XengineKeyEvent.detail & ShiftMask);
		    if (XengineKeyEvent.detail & MetaMask) {
			*(ch->ch_inputBuffer) |= 0200;
		    }
		    SetEventChar (evp, *(ch->ch_inputBuffer));
		} else {
		    ch->ch_inputCount = cc;
		    SetEventCode (evp, EC_ChanInDone);
		}
	    }
	    DEBUG ("\n");
	    }
	    break;

	case ButtonPressed:
	case ButtonReleased:
	    DEBUG5 ("/*ButtonPressed/Released=%d Fr=%d*/ @ %d %d\n",
			(3 - (XengineButtonEvent.detail & 0xF)),
			EventFrameIndex,
			PCtoCX(XengineButtonEvent.x),
			PCtoCY(XengineButtonEvent.y));
	    Xbutton = 3 - (XengineButtonEvent.detail & 0xF);
	    Xpressed[Xbutton]
		= (XengineButtonEvent.type == ButtonPressed);

	    SetEventCode   (evp, ((Xpressed[Xbutton])?EC_MouseDown:EC_MouseUp));
	    SetEventButton (evp, Xbutton);
	    SetEventCtrl   (evp, (XengineButtonEvent.detail & ControlMask));
	    SetEventMeta   (evp, (XengineButtonEvent.detail & MetaMask));
	    SetEventShift  (evp, (XengineButtonEvent.detail & ShiftMask));
	    SetEventDouble (evp, FALSE);
	    EngToEmacsXYLoc (XengineButtonEvent, evp);
	    break;

	case MouseMoved:
	    Xpressed[0] = Xpressed[1] = Xpressed[2] = 0; /* re-init buttons */
	    Xbutton = 3 - (XengineButtonEvent.detail & 0xF);
	    Xpressed[Xbutton]
		= (XengineButtonEvent.type | ButtonPressed)?(1):(0);

	    EngToEmacsXYLoc (XengineButtonEvent, evp);
	    SetEventCtrl    (evp, (XengineButtonEvent.detail & ControlMask));
	    SetEventMeta    (evp, (XengineButtonEvent.detail & MetaMask));
	    SetEventShift   (evp, (XengineButtonEvent.detail & ShiftMask));
	    SetEventDouble  (evp, FALSE);
	    if (Xpressed [Xbutton]) {
		DEBUG2 ("/*MouseDrag Fr=%d*/\n", EventFrameIndex);
		SetEventCode (evp, EC_MouseDrag);
	    } else {
		DEBUG2 ("/*MouseMove* Fr=%d*/\n", EventFrameIndex);
		SetEventCode (evp, EC_MouseMove);
	    }
	    if (EventXLocOf(evp) == oldMouseX && EventYLocOf(evp) == oldMouseY) {
		SetEventCode (evp, EC_Ignore); /* step on redundant mouse events */
	    }
	    oldMouseX = EventXLocOf (evp);
	    oldMouseY = EventYLocOf (evp);
	    break;
    }

    MarkBufferEmpty ();	/* flag buffer as empty for further use */

    /* If the event is from a now-dead frame (this can happen just after a
     * frame has been deleted), return an Ignore event (the frame field is
     * ignored in such events).  If we were to return the actual event without
     * setting the frame to focusFrame, the event would get sent to whatever
     * frame is now current.  That may be desirable, but for now we'll just
     * ignore ghost events.
     */
    if (!Xframes[XfocusFrame])
	SetEventCode (evp, EC_Ignore);	/* ignore this event */
    else
    	SetEventFrame (evp, EventFrameIndex);

    DEBUG4 ("returning Xevent Type=[%lx], Eevent=%d Frame=%d\n",
		(XengineEventType),
		(EventCodeOf(evp)),
		(EventFrameOf(evp))
		);

    return (0);
}


/****************************************************************************\
*									     *
* 				Mouse cursor				     *
*									     *
\****************************************************************************/



/* XmouseCursorToXY moves the mouse cursor to the given character position.
 */
hidden
XMouseCursorToXY (x, y)
int	x, y;
{
    DEBUG3 ("x_setmouseposition (%d, %d);\n", CCtoPX(x), CCtoPY(y));
    XWarpMouse (Xwindow, CCtoPX(x), CCtoPY(y));
}

/* XSetMouseCursor set the MouseCursor to the cursor at the
 * given index.
 */
hidden
XSetMouseCursor (ci)
int ci;
{   Cursor XLoadCursor();

    DEBUG2 ("x_setmousecursor (%d);\n", ci);

    /* A non-existant cursor? */
    if (ci >= MAXCURSORS) {
	return;
    }

    if (XmouseCursor[ci] == 0)
	XmouseCursor[ci] = XLoadCursor (ci) ;

    XDefineCursor(Xwindow, XmouseCursor[ci]);
}

/*
 * Given an index, return the cursor
 */
hidden Cursor
XLoadCursor (index)
int index;
{
    /* If they ask for a cursor that probably isn't defined */
    if (index >= NUMBEROFCURSORS) {
	return (0);
    }
    switch (index) {
	case 0:   /* CArrow Cursor == Regular Cursor */
	    return
		XCreateCursor (CArrow_width, CArrow_height,
			       CArrow_bits, CArrow_mask_bits,
			       CArrow_x_hot,CArrow_y_hot,
			       XmouseC, XmouseBgC,
			       GXcopy);
	case 1:   /* Diamond Cursor == Modeline Cursor */
	    return
		XCreateCursor (Diamond_width, Diamond_height,
			       Diamond_bits, Diamond_mask_bits,
			       Diamond_x_hot,Diamond_y_hot,
			       XmouseC, XmouseBgC,
			       GXcopy);
	case 2:  /* Arrow Cursor == Mouse Down cursor */
	    return
		XCreateCursor (Arrow_width, Arrow_height,
			       Arrow_bits,  Arrow_mask_bits,
			       Arrow_x_hot, Arrow_y_hot,
			       XmouseC, XmouseBgC,
			       GXcopy);
    }
}

/****************************************************************************\
*									     *
* 				Display font				     *
*									     *
\****************************************************************************/

/* XOpenFont opens the font specified by the given EmacsFont structure, or
 * the font that most closely matches that specification.  Fills in the
 * EmacsFont with the specification of the font actually chosen.
 */
hidden success
XXOpenFont (fn)
EmacsFont *fn;
{
    char *defaultFont;
    extern char progname[];
    boolean uDefault;
    DEBUG3 ("x_OpenFont (\"%s\", %d);\n", fn->fn_familyName, fn->fn_pointSize);

    uDefault = 0;
    if (strcmp(fn->fn_familyName, "DefaultFont") == SAME) {
	if ((defaultFont = XGetDefault (progname, "BodyFont")) != NULL) {
	    strcpy (fn->fn_familyName, defaultFont);
	    uDefault = 1;
	}
	else {
	     strcpy(fn->fn_familyName, "vtsingle");
	     uDefault = 0;
	}
    }

    fn->fn_driverData = (char *) XOpenFont (fn->fn_familyName);
#define xFontInfo ((FontInfo *)(fn->fn_driverData))

    if (!fn->fn_driverData && !uDefault)
	return (FAIL);
    /* die a horrible death if no vtsingle */
    if (!fn->fn_driverData && uDefault) 
	fn->fn_driverData = (char *) XOpenFont ("vtsingle");

    /* set up the particulars */
    fn->fn_charWidth	= xFontInfo->width;
    fn->fn_charHeight	= xFontInfo->height;
    fn->fn_baseLine	= xFontInfo->baseline;
    fn->fn_pointSize	= fn->fn_charHeight - fn->fn_baseLine;
    fn->fn_isFixedPitch = xFontInfo->fixedwidth;
#undef xFontinfo
    return (SUCCEED);
}

/* XCloseFont closes the given font.
 */
hidden
XXCloseFont (fn)
EmacsFont *fn;
{
    DEBUG2 ("x_CloseFont (%d);\n",  fn->fn_fontIndex);
    XCloseFont ((FontInfo *)(fn->fn_driverData));
}

/* XSetFrameFont switches to the given font.
 */
hidden
XSetFrameFont (fn)
EmacsFont *fn;
{
    int height, width;  /* new size of window in char cells */
    
    DEBUG4 ("XSetFrameFont Fr=%d(%d) = %s ",
		XcurFrame->xf_globalFrameID,
		fn->fn_fontIndex,fn->fn_fullName);

    /* resize the Client Size of the window accordingly - this
     * should "round down".
     */
    width = PStoCW (XwindowInfo->width);
    height = PStoCH (XwindowInfo->height);
    DEBUG3 ("resizing client cells to %d x %d\n",
		width,height);
    PostFrameClientSize (TRUE, width, height);
}


hidden
XFlash ()
{
    DEBUG ("x_flash ()\n");
    XPixFill (Xwindow,
	      0, 0,
	      XwindowInfo->width,
	      XwindowInfo->height,
	      XbackC,
	      ClipModeClipped,
	      GXinvert,
	      AllPlanes);
    XPixFill (Xwindow,
	      0, 0,
	      XwindowInfo->width,
	      XwindowInfo->height,
	      XtextC,
	      ClipModeClipped,
	      GXinvert,
	      AllPlanes);
}

hidden 
XTone (on)
int on;
{
    if (on) {
	XBeep ();
    }
}

hidden
XBeep ()
{
    DEBUG ("x_beep ()\n");
    XFeep (0);
}

/****************************************************************************\
*									     *
* 				Display output				     *
*									     *
\****************************************************************************/

hidden
XFlushOutput ()
{
    DEBUG ("x_flush ();\n");
    XFlush();
}

/* SetCursor - invert the pixels in a box the size of the character
 * blank.
 */
hidden
SetCursor (up)
{
    int width = (XfontInfo->fixedwidth)?
		    (XfontInfo->width):
		    (XfontInfo->widths[' ']);


    if (XcursorState != up) {   /* if changing state */

	XPixFill (Xwindow,
	      CCtoPX (TTcurX),
	      CCtoPY (TTcurY),
	      width,
	      XfontInfo->height,
	      XcursorC,
	      ClipModeClipped,
	      GXxor,
	      AllPlanes);

	XcursorState = up;
    }
}


hidden
XInslines (n)
register int n;
{
    register int topregion, bottomregion;
    register int length, newtop;

    DEBUG2 ("XInslines %d\n", n);

    if (TTcurY > TTcurScrRegBottom)
        return;
    topregion = TTcurY;
    bottomregion = TTcurScrRegBottom - n;
    newtop = TTcurY + n;
    length = (bottomregion - topregion) + 1;
    XSYNC ();
    /* Take the region and move it down one line */
    if ((length > 0) && (newtop <= TTcurScrRegBottom)) {
        XMoveArea (Xwindow,
		   0,
		   CCtoPY (topregion),
                   0,
		   CCtoPY (newtop),
                   XwindowInfo->width,
                   CStoPY (length));
    }
    /* and write the background color over the old line */
    newtop = MIN (newtop, TTcurScrRegBottom);
    length = newtop - topregion;
    XHLmode (0);  /* temporary kludge. Anyone using it will set it first */
    if (length > 0) {
        XPixSet (Xwindow,
                 0,
		 CCtoPY (topregion),
                 XwindowInfo->width,
		 CStoPY (n),
                 XbackC);
    }
    XSYNC ();
		/* force update -- yes. It's necessary. But only
		 * on loaded machines.
		 */
}

hidden
XDellines (n)
register int n;
{
    int	    startCopyY, endCopyY, copySize;
    int	    startEraseY, endEraseY, eraseSize;
    
    DEBUG2 ("XDellines %d\n", n);
    XSYNC ();
    if (TTcurY > TTcurScrRegBottom)
        return;

    startCopyY  = TTcurY + n;
    endCopyY    = TTcurScrRegBottom;
    copySize	= endCopyY - startCopyY + 1;
    startEraseY = TTcurY + copySize; 
    endEraseY   = TTcurScrRegBottom;
    eraseSize   = endEraseY - startEraseY + 1;

    XMoveArea (Xwindow,
	       0,			/* SrcX */
	       CCtoPY (startCopyY),     /* SrcY */
	       0,			/* DstX */
	       CCtoPY (TTcurY),   	/* DstY */
	       XwindowInfo->width,	/* width */
	       CStoPH (copySize)
	      );
    XPixSet (Xwindow,
	     0,			    /* StartX */
	     CCtoPY (startEraseY),
	     XwindowInfo->width,    /* width */
	     CStoPH (eraseSize),
	     XbackC
	    );
 
    XSYNC ();
}

hidden success
XSetScrollRegion (n)
int n;
{
    if ((n <= 0) || (n > VSLines))
	TTcurScrRegBottom = VSLines;
    else 
	TTcurScrRegBottom = n;
    DEBUG3 ("XSetScrollRegion %d at TTcurY=%d\n", TTcurScrRegBottom, TTcurY);
    return (SUCCEED);
}

hidden
XUpdateBegin ()
{
    DEBUG ("XUpdateBegin\n");
    if (XdamageUnRepaired) {
	DEBUG ("x_beginrepair ();\n");
    }
    SetCursor (0);
}

hidden
XUpdateEnd ()
{
    DEBUG ("XUpdateEnd\n");
    SetCursor (1);
    if (XdamageUnRepaired) {
	DEBUG ("x_endrepair ();\n");
        XdamageUnRepaired = FALSE;
    }
}


hidden
XHLmode (on)
{
    DEBUG2 ("XHLmode[%s]\n", on?"on":"off");

    if (on) {
	XtextC = XhLiteC;
	XbackC = XbLiteC;
    } else {
	XtextC = XforeGround;
	XbackC = XbackGround;
    }
}
hidden
XWritechars (start, end, OldLen)
register char       *start, *end;
int     OldLen;		    /* The old length of the current line */
{
    if (end < start)
	return;

    DEBUG6 ("XWritechars %c at %d=>%d %d=>%d\n",
		*start,
		(TTcurX),CCtoPX(TTcurX),
		(TTcurY),CCtoPY(TTcurY)
		);
    XSYNC ();      /* ^%*&@ timing problems */
    XText (Xwindow,
	   CCtoPX (TTcurX),
	   CCtoPY (TTcurY),
	   start,
	   end - start + 1,
  	   XfontInfo->id,
	   XtextC,
	   XbackC
	   );
    TEXTSYNC ();
    TTcurX += end - start + 1;
}

hidden
XBlanks (n)
int n;
{
    DEBUG4 ("x_blanks (%d, %d, %d);\n",
	    CCtoPX (curX), CCtoPY (curY), CStoPX (n));
    if (n <= 0)
	return;
    XSYNC ();
    XPixSet(Xwindow,
	    CCtoPX (TTcurX),
	    CCtoPY(TTcurY),
	    CStoPX(n),
	    XfontInfo->height,
	    XbackC
	    );
    XSYNC ();    
    TTcurX += n;
}

hidden
XTopos (row, column)
register    row, column;
{
    DEBUG3 ("XTopos %d %d\n", column, row);
    curX = column;
    curY = row;
}

hidden
XReset ()
{
    DEBUG ("XReset\n");
    XWipeScreen (); /* clear the screen */
}

hidden
XWipeScreen ()
{
    XHLmode (FALSE);
    XSYNC ();
    XClear(Xwindow);
    XSYNC ();
    XcursorState = 0;
}

/* ARGSUSED */
hidden
XWipeLine (oldHL, OldWidth)
{
    DEBUG3 ("XWipeLine %d %d\n", oldHL, OldWidth);

    XSYNC ();
    XPixSet (Xwindow,
	     CCtoPX (TTcurX),
	     CCtoPY (TTcurY),
	     CStoPW (OldWidth - TTcurX + 1),
	     XfontInfo->height,
	     XbackGround /* XcanvasBack */
	     );
    TEXTSYNC ();
}


/***************************************************************************\
* 									    *
* 			      Wired Functions				    *
* 									    *
\***************************************************************************/

/* XDefSyms makes symbols accessible through the extension language.
 */
XDefSyms ()
{
    static boolean      BeenHere;

    if (BeenHere)
	return;

    BeenHere = TRUE;	    /* avoid "may be used before set" */

    DefStrVar ("icon-directory",	    defaultXIconDirectory);
#if USESYNC
    DefIntVar ("use-xsync",		    &doXSync);
    DefIntVar ("use-textsync",		    &doTextSync);
#endif
#if USEMENU
    DefOperator ("x-show-menu",		    WshowXMenu);
    DefIntVar   ("x-menu-selection",	    &xMenuSelection);
#endif
}

/* InitDefaults - set the hidden symbols to the correct value
 */
hidden 
InitDefaults ()
{    
    DefaultMouseC   = BlackPixel;
    DefaultCursorC  = WhitePixel;
    DefaultBorderC  = BlackPixmap;
    DefaultCanvasBg = BlackPixmap;
    DefaultTextC    = BlackPixel;
    DefaultBLiteC   = BlackPixel;
    DefaultForeGC   = BlackPixel;

    DefaultWindBC   = WhitePixmap;
    DefaultHLiteC   = WhitePixel;
    DefaultMouseBgC = WhitePixel;
    DefaultBackGC   = WhitePixel;
    DefaultBackC    = WhitePixel;

    DefaultX    = 0; /* to trip defaults reading in CreateFrame */
    DefaultY    = 0;
    DefaultW    = 0;
    DefaultH    = 0;

    DefaultBorWid   = 2;

    Strcpy (defaultXIconDirectory, DEFAULTICONDIR);
}

/***********************************************************************\
* 								        *
* 			   Driver setup function		        *
* 								        *
\***********************************************************************/

visible
TrmX10 ()
{
    /* if Trm.c$ChooseDriver has decided to use a character terminal rather
     * than a bitmap display, it will have set DspIsBitmap to FALSE.  Since
     * we're a well-behaved bitmap driver, we'll respect its wishes.
     */
    if (TTdspIsBitmap == FALSE)
        return (FAIL);

    /* If we have no hope of connecting to a display server, return FAIL.
     */
    if (!CheckXServer ())
	return (FAIL);

#if TRAPXERRORS
    /* These shouldn't happen if we aren't debugging anyway ....
     */
    XIOErrorHandler (XhandleIOError);
    XErrorHandler (XhandleError);
#endif

    TTdspIsBitmap = TRUE;

    TTdriverName		= "TrmX10 (X.V10R4 presentation driver)";
    TTsupfile			= "X10.ml";  /* mlisp file to load */
    TTsingleFrame		= FALSE;

    TTHasMeta			= TRUE;

    /* Update Costs */
    TTILnpf			= 0.0;
    TTILnov			= 0;	/* was 1 */
    TTILpf			= 5.0;	/* was 1.0 */
    TTILov 			= 10;	/* was 1 */
    TTDLnpf			= 0.0;
    TTDLnov			= 0;
    TTDLpf			= 5.0;	/* was 5.0 */
    TTDLov			= 10;	/* was 1 */

    TTICmf 			= MissingFeature;
    TTICov 			= MissingFeature;
    TTDCmf 			= MissingFeature;
    TTDCov 			= MissingFeature;

    SetTT (t_DefSyms,			XDefSyms);

    SetTT (t_CreateTrm,			XCreateTrm);
    SetTT (t_DestroyTrm,		XDestroyTrm);
    SetTT (t_SwitchTrm,			XSwitchTrm);
    SetTT (t_ResumeTrm,			XResumeTrm);
    SetTT (t_SuspendTrm,		XSuspendTrm);

    SetTT (t_CreateFrame,		XCreateFrame);
    SetTT (t_DestroyFrame,		XDestroyFrame);
    SetTT (t_SwitchFrame,		XSwitchFrame);
    SetTT (t_ResumeFrame,		XResumeFrame);
    SetTT (t_SuspendFrame,		XSuspendFrame);
    SetTT (t_UpdateFrame,		XUpdateFrame);

#if FRAMEMGR

    SetTT (t_SetFrameLocation,		XSetFrameLocation);
    SetTT (t_SetFrameSize,		XSetFrameSize);
    SetTT (t_SetFrameClientSize,	XSetFrameClientSize);

    SetTT (t_CloseFrame,		XCloseFrame);
    SetTT (t_OpenFrame,			XOpenFrame);
    SetTT (t_ShowFrame,			XShowFrame);
    SetTT (t_HideFrame,			XHideFrame);
    SetTT (t_FrameToBottom,		XFrameToBottom);
    SetTT (t_FrameToTop,		XFrameToTop);

    SetTT (t_SetFrameDefaultShape,	XSetFrameDefaultShape);
    SetTT (t_GetFrameShape,		XGetFrameShape);
    SetTT (t_SetFrameShape,		XSetFrameShape);
    SetTT (t_SetFrameLabel,		XSetFrameLabel);
    SetTT (t_GetFrameLabel,		XGetFrameLabel);
    SetTT (t_SetIconImage,		XSetIconImage);
    SetTT (t_GetIconImage,		XGetIconImage);
    SetTT (t_SetIconLabel,		XSetIconLabel);
    SetTT (t_GetIconLabel,		XGetIconLabel);
#endif

    SetTT (t_GetEvent,			XGetEvent);
    SetTT (t_BufEventPending,		XBufferedEventsPending);
    SetTT (t_CommandEventPending,	XCommandEventPending);

    SetTT (t_OpenFont,			XXOpenFont);
    SetTT (t_CloseFont,			XXCloseFont);
    SetTT (t_SetFrameFont,		XSetFrameFont);

    SetTT (t_MouseCursorToXY,		XMouseCursorToXY);
    SetTT (t_SetMouseCursor,		XSetMouseCursor);
    SetTT (t_UpdateBegin,		XUpdateBegin);
    SetTT (t_UpdateEnd,			XUpdateEnd);
    SetTT (t_reset,			XReset);

    SetTT (t_HLmode,			XHLmode);

    SetTT (t_inslines,			XInslines);
    SetTT (t_dellines,			XDellines);

    SetTT (t_blanks,			XBlanks);
    SetTT (t_wipeline,			XWipeLine);
    SetTT (t_wipescreen,		XWipeScreen);
    SetTT (t_topos,			XTopos);
    SetTT (t_writechars,		XWritechars);
    SetTT (t_flash,			XFlash);
    SetTT (t_beep,			XBeep);
    SetTT (t_tone,			XTone);
    SetTT (t_SetScrollRegion,		XSetScrollRegion);
    SetTT (t_FlushOutput,		XFlushOutput);

    return (SUCCEED);
}

