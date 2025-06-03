/* TrmSun.c	   SunWindows/SunTools display driver
 *
 *		Copyright (c) 1985 Chris Torek			
 *              Copyright (c) 1985,1987 UniPress Software
 *
 * Now uses the generic mouse, font, and cursor facilities in Emacs.
 * Reworked to work on SunOS later than 2.0, and to handle pending non-motion
 * events properly, rather than treating motion events as input that should
 * pause the display.
 * Now uses new terminal driver interface conventions.
 * 
 * ACT 1985:
 * Includes code from versions by James Gosling @ Sun, Michael Caplinger @
 * Rice University, John Gilmore and Dan Walsh @ Sun, Mike Gallaher @
 * UniPress, and C.  Taylor.  Special thanks to James Gosling for sending
 * me his code.
 */

#define DFLFONTDIR	"/usr/lib/fonts/fixedwidthfonts/"

#include <stdio.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGSTDERR	TRUE	    /* uncomment to enable debug logging */
#include "debuglog.h"

/* SUNTOOLS	If TRUE, compile in code to interface with the SunTools
 *		window manager (shrinking window to icon, etc.).
 * 
 * SELECTION	If TRUE, compile code to interface with the SunWindows
 *		selection mechanism (get-suntools-selection et al.)
 * 
 * MENU		If TRUE, compile code to interface with the SunWindows
 *		menu mechanism.
 *
 * INSDELLINES	If TRUE, compile code to use pixrect copies to insert and
 *		delete lines.  Turning this on invokes CPU-intensive code
 *		in DspVScreen.c that computes when to use line insert/delete.
 *
 * SUN_LINKSVC  If defined, compile code to integrate emacs with the link
 *              service. SELECTION must also be set. This is defined by
 *              the CFLAGSALL macro name in the top-level Makefile for
 *              emacs.
 */

#ifdef sun	/* the whole file -- this only works on suns */

#   define  SUNTOOLS	    TRUE
#   define  SELECTION	    TRUE
#   define  MENU	    TRUE

#   define  INSDELLINES	    TRUE   /* untested */
#   define  USE_LOC_STILL   FALSE   /* may be only Sun 3.0 */

#   include <sys/ioctl.h>
#   include <sunwindow/window_hs.h>
#   if SELECTION
#	include <suntool/selection.h>
#   endif

#ifdef SUN_LINKSVC

#include "uitl.h"
#include "buffer.h"
#include "DspTextFrame.h"

/*
 * set up the link service glyph
 */

short link_glyph_image[] = {
# include "linksvc_glyph.pr"
};
mpr_static(link_glyph_pr, 12, 12, 1, link_glyph_image);

char       Linksvc_Selection[256];


extern SysIntVar DefaultShowLinks;

#   endif /* SUN_LINKSVC */

    /* we're supposed to include <sundev/kbd.h>, but it defines a "struct
     * keymap" which we don't want, so ...
     */
#   define CAPSMASK	0x0001
#   ifndef SHIFTMASK
#	define SHIFTMASK	0x000e
#   endif
#   define CTRLMASK	0x0030

#   if MENU
#	include <suntool/menu.h>
	hidden SysIntVar   MenuSelectionNumber;
#   endif

#   ifdef lint
	struct pixrectops mem_ops;
#   endif

    /* We use the following hack to tell if we are running under Sun Unix 2.n:
     * On 2.n, sunwindow/window_hs.h uses WINDOW_HS.H to tell whether it has
     * been included, but on 3.n the name of that macro changed to
     * window_hs_DEFINED.
     */
#   define SUNUNIX2    !defined(window_hs_DEFINED)



/* There is a nasty bug in the pixrect library under Sun Unix 2.n which
 * gobbles up memory whenever we restart.  In an attempt to work around it,
 * I'm replacing the normal valloc function with one that works differently
 * when it is being called inside of pw_open.  This is exceedingly ugly, but
 * what else can I do? - ACT
 */
hidden int SuppressSpuriousVAllocs;

#define VALLOCBUG SUNUNIX2  /* bug fixed in Sun Unix 3.0 and later */

#if VALLOCBUG
char *
valloc (i)
{
    register int    round;
    register char  *p;
    char   *malloc ();
    static char *PreviousVAlloc;

    if (SuppressSpuriousVAllocs && PreviousVAlloc)
	return (PreviousVAlloc);
    round = getpagesize () - 1;
    p = (char *) (((int) malloc ((unsigned) (i + round)) + round) & ~round);
    if (SuppressSpuriousVAllocs)
	PreviousVAlloc = p;
    return (p);
}
#endif

/*******************************************************************\
* 								    *
*		  Here be the SunWindows code			    *
* 								    *
\*******************************************************************/

#include "event.h"
#include "Trm.h"

#include "emalloc.h"
#include "SysSignal.h"
#include "SysError.h"		/* errno, etc. */

#include "DspTextFrame.h"	/* for ScreenGarbaged */

#include "buffer.h"
#include "exob.h"

extern char *getenv ();

#define NEVENTS 8
			/* number of events that may be buffered within this
			 * driver
			 */

/***************************************************************************\
*									    *
* 		    Window Management and Frame control			    *
*									    *
\***************************************************************************/

/* SunWindows supports only one Frame per Trm.  Ideally, we would like to
 * treat each tool window as a Frame, and have a single Trm to own all the
 * Frames that share a common display.  We can't do this because we are forced
 * to use a new window device for each tool window, so each tool window has
 * its own file descriptor for input as well as output.  Instead, we treat
 * each tool window as a Trm, because Trms are already treated as if they may
 * have a different input source than all the others.  Each Trm (tool window)
 * has exactly one Frame, which is a pixwin.
 *
 * Therefore, we don't need a separate object for the Frame; we can keep the
 * Frame information in the Trm object.
 */
typedef struct SWTrm {

    /* Frame information
     */
    FrameIndex	    sw_globalFrameID;	/* the global frame ID of the display
					 * frame associated with this Trm.
					 * This number is unique among all
					 * frames of all Trms.
					 */
    struct pixwin  *sw_pw;		/* pixwin in which we are operating */
    struct rect	    sw_clientRect;	/* rectangle of client window */
    struct rect	    sw_frameRect;	/* rectangle of frame window */
    struct rect	    sw_screenRect;	/* rectangle of enclosing screen */
    boolean	    sw_damageUnRepaired;/* TRUE if we are awaiting damage
					 * repair that was reported as an
					 * input event to the client.  This is
					 * set by SIGWINCH and cleared by
					 * UpdateBegin.
					 */
    boolean	    sw_damageUnReported;/* We are waiting to report frame
					 * damage as an input event to the
					 * client.
					 */
    boolean	    sw_fullScreen;	/* we are in full screen mode */
    struct rect	    sw_damageRect;	/* rect describing damaged area */
    struct pr_pos   sw_margin;		/* the top left margin */
    int		    sw_showCursor;	/* true => "cursor" is on */
    int		    sw_TextOp;		/* current op for printing text */

    /* Trm information
     */
    int		    sw_clientFd;	/* the window we're using */
    int		    sw_frameFd;		/* fd of the parent tool window */
    int		    sw_rootFd;		/* fd of screen */

    int		    sw_numEventsLeft;	/* number of events left in buffer
					 * that have not yet been read by
					 * GetNextSWEvent.  Used by
					 * GetNextSWEvent and
					 * SWCommandEventPending.
					 */
    struct inputevent   *sw_nextEvent;	    /* the next event to be read from
					     * Events by GetNextSWEvent
					     */
    struct inputevent   *sw_nextEventFill;
    struct inputevent    sw_events[NEVENTS]; /*	stores events read from
					      * SunWindows
					      */
} SWTrm;

hidden SWTrm *SWcurTrmStruct;

#define CURSW	SWcurTrmStruct->

#define SWglobalFrameID		CURSW sw_globalFrameID
#define SWpw			CURSW sw_pw

#define SWclientRect		CURSW sw_clientRect
#define SWframeRect		CURSW sw_frameRect
#define SWscreenRect		CURSW sw_screenRect
#define SWdamageRect		CURSW sw_damageRect

#define SWdamageUnRepaired	CURSW sw_damageUnRepaired
#define SWdamageUnReported	CURSW sw_damageUnReported
#define SWfullScreen		CURSW sw_fullScreen
#define SWmargin		CURSW sw_margin
#define SWshowCursor		CURSW sw_showCursor
#define SWTextOp		CURSW sw_TextOp

#define SWclientFd		CURSW sw_clientFd
#define SWframeFd		CURSW sw_frameFd
#define SWrootFd		CURSW sw_rootFd

#define SWnumEventsLeft		CURSW sw_numEventsLeft
#define SWevents		CURSW sw_events
#define SWnextEvent		CURSW sw_nextEvent
#define SWnextEventFill		CURSW sw_nextEventFill

#define SWfont			FNdriverData


/***************************************************************************\
*									    *
*			    Trm management				    *
*									    *
\***************************************************************************/

/* Here we use the global terminal index used by the rest of Emacs to refer in
 * our internal tables to the terminals we maintain.
 *
 * We do no range checking on the Trm indices, assuming instead that the
 * functions that call us will never give us an out-of-range index.
 */
hidden SWTrm *SWTrms[MAXFRAMES];

hidden TrmIndex SWnumTrms;	    /* number of terms actually open */

hidden TrmIndex SWhighWaterTrm;	    /* index of the highest slot in SWTrms
				     * occupied by an open SWTrm, or -1 if no
				     * terminals open.  This is used by
				     * SWCheckTrmDamage to avoid checking
				     * unused slots.
				     */
hidden int SWkbdOutFd;		    /* Holds the file descriptor open on the
				     * keyboard device used to ring the bell,
				     * if there is one.  This is set by SWtone
				     * which opens the keyboard device the
				     * first time.  The device is closed, and
				     * this is cleared, by SWCloseWinDev when
				     * it notices that we are closing the last
				     * terminal on this workstation.
				     */


visible
SWCreateTrm (ti)
TrmIndex ti;
{
    if (SWTrms[ti])
	return (ti);

    DoMalloc (SWcurTrmStruct, (SWTrm *), sizeof(SWTrm), return (FAIL),
	      "SWCreateTrm");
    SWTrms[ti] = SWcurTrmStruct;
    SWnumTrms++;
    if (ti > SWhighWaterTrm)
	SWhighWaterTrm = ti;

    SWpw		= NULL;	    /* so SWResumeFrame will open new pixwin */
    SWframeFd	        = FAIL;
    SWrootFd		= FAIL;

    return (ti);		    /* return FAIL if it didn't work */
}

visible
SWSwitchTrm (ti)
TrmIndex ti;
{
    SWcurTrmStruct = SWTrms[ti];
}

visible
SWDestroyTrm (ti)
TrmIndex ti;
{
    DoFree (SWTrms[ti], "SWDestroyTrm");
    SWTrms[ti] = NULL;
    SWnumTrms--;

    /* Set highwater mark to the index of the last term in the list, or -1 if
     * there are no more.
     */
    SWhighWaterTrm = -1;
    for (ti = MAXTERMS-1; ti >= 0; ti--) {
	if (SWTrms[ti]) {
	    SWhighWaterTrm = ti;
	    break;
	}
    }
}

extern SWsigwinch ();

hidden success
SWResumeTrm (ti)
TrmIndex ti;
{
    if (SWGetWinDev (SWTrms[ti]) != SUCCEED)
	return (FAIL);

    Trms[ti]->t_inStream = SWTrms[ti]->sw_clientFd;
    Trms[ti]->t_outStream = SWTrms[ti]->sw_clientFd;

    SWInitInput (SWTrms[ti]);
    /* If we're starting the first one, enable the sigwinch handler.
     */
    if (SWnumTrms == 1)
	(void) signal (SIGWINCH, SWsigwinch);

    return (SUCCEED);
}


hidden
SWSuspendTrm (ti)
TrmIndex ti;
{
    /* if we're about to close the last one, disable sigwinch handler
     */
    if (SWnumTrms <= 1)
	(void) signal (SIGWINCH, SIG_IGN);
    SWCloseWinDev (SWTrms[ti]);
}

/********************  "raw" window device open/close  ***********************/

/* The Trm level of the SunWindows driver manages the raw window device, which
 * is accessed as a Unix special file.  The Frame level opens a pixwin on it.
 * It is at the Trm level that we distinguish between "running under SunTools"
 * and "full-screen mode".
 */

/* SWGetTermDeviceName sets TTtermDeviceName to the name of the window device
 * that is to be used as the display for this Trm.  It returns a pointer to
 * the name, or NULL if the display already given by TTtermDeviceName is not
 * suitable for use as a SunWindows display.
 */
hidden char *
SWGetTermDeviceName ()
{
    register char   *gfxwin = TTtermDeviceName;
    extern char *rindex ();

    /* If TTtermDeviceName is already set, then use that value.  Otherwise,
     * use the value of WINDOW_GFX and store it in TTtermDeviceName.
     */
    if (*gfxwin == '\0') {
	register char *dsp = getenv ("WINDOW_GFX");

        if (dsp)
            Strncpy (gfxwin, dsp, MAXDSPLINELEN);
    }

    if (*gfxwin != '\0') {
	register char *tp = rindex (gfxwin, '/');

	if (tp && (strncmp (tp+1, "win", 3) == SAME))
	    return (gfxwin);
    }
    /* If the controlling tty is /dev/console, return that name and leave
     * TTtermDeviceName null.  Later, SWGetWinDev will see that
     * TTtermDeviceName is null, fill it in with /dev/console, and use the
     * full-screen bitmap as the display.
     */
    if (TTttyDevice) {
	gfxwin = TTttyDevice->td_deviceName;
	if (gfxwin) {
	    register char *tp = rindex (gfxwin, '/');

	    if (tp && (strcmp (tp+1, "console") == SAME))
		return (gfxwin);
	}
    }
    return (NULL);
}

/* SWGetWinDev creates a blanket window covering the WINDOW_GFX window, if
 * under SunTools, or one that takes up the whole screen if not under
 * SunTools.  TTtermDeviceName is assumed to contain the name of the window
 * device that we are to use, having been set up by a previous call to
 * SWGetTermDeviceName.  TTtermDeviceName will be a null string if we are to
 * use the entire screen or if SunWindows cannot be used at all.  SWclientFd is
 * opened on the window device that we are to use.
 *
 * The "covered" window is the one that we were given as the display device
 * (-D flag or $EMACS_DEVICE).  The "client" window is the one that we create
 * here to cover the covered window; it is a child of the covered window.  The
 * "frame" window is the parent of the covered window; it is assumed to be a
 * tool window, and is the one that is manipulated by set-frame-size,
 * set-frame-location, etc.  The "root" window is the parent of the frame
 * (tool) window; it is normally the window at the top of the hierarchy,
 * usually /dev/win0.
 */
hidden success
SWGetWinDev (swt)
SWTrm *swt;
{
#if SUNTOOLS
    char   *gfxwin = TTtermDeviceName;	   /* previously set by
					    * SWGetTermDeviceName
					    */
    int	    coveredFd;

    if (gfxwin && *gfxwin  && !SWfullScreen && (coveredFd = open (gfxwin, 2)) >= 0) {
	char    name[WIN_NAMESIZE];

	if ((swt->sw_clientFd = win_getnewwindow ()) < 0) {
	    (void) close (coveredFd);
	    return (FAIL);
	}
        /* can't test the return value here; insertblanket seems to lie
         * sometimes
         */
	(void) win_insertblanket (swt->sw_clientFd, coveredFd);

	win_numbertoname (win_getlink (coveredFd, WL_PARENT), name);
	close (coveredFd);

	swt->sw_frameFd = open (name, 2);
	if (swt->sw_frameFd >= 0) {
	    win_numbertoname (win_getlink (swt->sw_frameFd, WL_PARENT), name);
	    /* LATER: share root fd among many frames */
	    swt->sw_rootFd = open (name, 2);
	    if (swt->sw_rootFd >= 0)
		win_getrect (swt->sw_rootFd, &SWscreenRect);
	}

	TTinWindowMgr = TRUE;
    } else
#endif
    {				    /* not running under SunTools */
	char   *argv[2];
	struct screen   scr;

	argv[0] = "emacs";
	argv[1] = 0;
	win_initscreenfromargv (&scr, argv);
	if ((swt->sw_clientFd = win_screennew (&scr)) < 0)
	    return (FAIL);
	Strncpy (TTtermDeviceName, "/dev/console", MAXDSPLINELEN);
	TTinWindowMgr = FALSE;
	SWfullScreen = TRUE;
    }
    return (SUCCEED);
}


hidden
SWCloseWinDev (swt)
SWTrm *swt;
{

#if SUNTOOLS
    if (TTinWindowMgr) {
	(void) win_removeblanket (swt->sw_clientFd);
	(void) close (swt->sw_clientFd);
	(void) close (swt->sw_frameFd);
	(void) close (swt->sw_rootFd);
    } else
#endif
    {
	(void) win_removeblanket (swt->sw_clientFd);
	(void) close (swt->sw_clientFd);
    }

    /* If we are closing the last terminal on this workstation, close the
     * keyboard beeping device.  If a new terminal is created, it will be
     * opened again the first time it beeps.
     */
    if (SWnumTrms <= 1 && SWkbdOutFd >= 0) {
	close (SWkbdOutFd);
	SWkbdOutFd = -1;
    }
}


/***************************************************************************\
*									    *
*			    Frame management				    *
*									    *
\***************************************************************************/

/* SunWindows supports only one Frame per Trm, because each Trm is a tool
 * window, which corresponds to a frame on modern systems.  Therefore, we
 * don't need a separate object for the Frame; we keep the Frame information
 * in the Trm object.
 *
 * The argument is the global frame ID that uniquely identifies the frame
 * among all frames in the session, including those on other terminals.  This
 * number is placed in the frame field of the events generated by this frame.
 * Returns a term frame ID which identifies this frame only among the others
 * on this terminal; that number will be used to refer to this frame in calls
 * to SWResumeFrame, SWSwitchFrame, SWSuspendFrame, and SWDestroyFrame.  The
 * global frame ID is assigned by Emacs; the term frame ID is assigned here by
 * us.
 */
hidden TrmFrameIndex
SWCreateFrame (globalID)
FrameIndex globalID;
{
    SWglobalFrameID	= globalID;
    SWdamageUnReported	= FALSE;
    SWdamageUnRepaired	= FALSE;
    return (0);			    /* each Trm has only frame 0 */
}

hidden
SWSwitchFrame (fi)
FrameIndex fi;
{
#ifdef lint
    fi = fi;
#endif
    /* Trm has only one frame, so there's no other to switch to! */
}

hidden
SWDestroyFrame (fi)
FrameIndex fi;
{
    /* the "Frame" is part of the Trm, so it will go away when the Trm does */
#ifdef lint
    fi = fi;
#endif
}

hidden
SWSuspendFrame (fi)
{
    register SWTrm *swf = SWcurTrmStruct;

#ifdef SUN_LINKSVC
    (void) WUnRegisterWithLinksvc();
#endif      
    if (!TTinWindowMgr)	    /* clear the screen to avoid raggedy edges */
	pw_writebackground (swf->sw_pw, 0, 0,
			    swf->sw_clientRect.r_width, 
			    swf->sw_clientRect.r_height, PIX_CLR);
    pw_close (swf->sw_pw);
#ifdef lint
    fi = fi;
#endif
}

hidden success
SWResumeFrame (fi)
{
    register SWTrm *swf = SWcurTrmStruct;

    SuppressSpuriousVAllocs = TRUE;
    swf->sw_pw = pw_open (swf->sw_clientFd);
    SuppressSpuriousVAllocs = FALSE;
    if (swf->sw_pw == NULL)
	return (FAIL);
#if 0			/* untested as of 14-May-87 -mg */
    pw_use_fast_monochrome (swf->sw_pw);
#endif

    win_getrect (swf->sw_clientFd, &swf->sw_clientRect);

    /* if in full-screen mode (i.e., not under SunTools), move mouse cursor to
     * center of screen and arrange for a blank border around the edges
     */
    if (TTinWindowMgr) {
	swf->sw_margin.x = swf->sw_margin.y = 0;
    } else {
	win_setmouseposition (swf->sw_clientFd,
				swf->sw_clientRect.r_width/2,
				swf->sw_clientRect.r_height/2);
	swf->sw_margin.x = swf->sw_margin.y = 10;
    }
#ifdef lint
    fi = fi;
#endif

#ifdef SUN_LINKSVC
    (void) WRegisterWithLinksvc();
#endif

    return (SUCCEED);
}

/***************************************************************************\
* 									    *
*	    Conversion to/from character & screen coordinates		    *
* 									    *
\***************************************************************************/

/* Char width/height to pixels width/height
 */
#define CtoPX(cx) ((cx) * FNcharWidth)
#define CtoPY(cy) ((cy) * FNcharHeight)

/* Pixel width/height to character width/height
 */
#define PtoCX(px)	(((px) - 2 * SWmargin.x) / FNcharWidth)
#define PtoCY(py)	(((py) - 2 * SWmargin.y) / FNcharHeight)

/* Chars to screen coords.  Note that we speak in zero origin.
 */
#define CtoSX(cx) ((cx) * FNcharWidth + SWmargin.x)
#define CtoSY(cy) ((cy) * FNcharHeight + SWmargin.y)

/* Screen coords to chars
 */
#define StoCX(sx) (((sx) - SWmargin.x) / FNcharWidth)
#define StoCY(sy) (((sy) - SWmargin.y) / FNcharHeight)


/***************************************************************************\
* 									    *
* 			      mouse cursors				    *
* 									    *
\***************************************************************************/

/* A better cursor -- one man's opinion */
/* we should probably make this configurable...(!?) */
hidden short carrow_cursor_data[16] = {
    0x8000, 0xe000, 0xfc00, 0xf000, 0xf000, 0x9800, 0x8c00, 0x0700,
    0x03e0, 0x00e0, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000
};

/* A better cursor -- another man's opinion */
hidden short arrow_cursor_data[16] = {
/* Format_version=1, Width=16, Height=16, Depth=1, Valid_bits_per_item=16 */
      0x8000, 0xC000, 0xE000, 0xF000, 0xF800, 0xFC00, 0xFE00, 0xF000,
      0xD800, 0x9800, 0x0C00, 0x0C00, 0x0600, 0x0600, 0x0300, 0x0300
};

/* diamond cursor - for mode line */
hidden short diamond_cursor_data[16] = {
	0x0000, 0x0000, 0x0100, 0x0380, 0x07C0, 0x0FE0, 0x1FF0, 0x3FF8,
	0x1FF0, 0x0FE0, 0x07C0, 0x0380, 0x0100, 0x0000, 0x0000, 0x0000,
};

/* hand cursor - for scrolling by dragging views */
/* Format_version=1, Width=16, Height=16, Depth=1, Valid_bits_per_item=16
 */
hidden short hand_cursor_data[16] = {
	0x0380,0x0A98,0x1694,0x56B4,0xF6A4,0xB6E8,0xB6C8,0xB6D8,
	0x9693,0x8035,0xC025,0x4029,0x403A,0x4032,0x4002,0x6004
};

hidden mpr_static(carrow_cursor_mpr, 16, 16, 1, carrow_cursor_data);
hidden mpr_static(arrow_cursor_mpr, 16, 16, 1, arrow_cursor_data);
hidden mpr_static(diamond_cursor_mpr, 16, 16, 1, diamond_cursor_data);
hidden mpr_static(hand_cursor_mpr, 16, 16, 1, hand_cursor_data);

struct cursor carrow_cursor = {0,0,PIX_SRC|PIX_DST,&carrow_cursor_mpr};
struct cursor arrow_cursor = {0, 0, PIX_SRC|PIX_DST, &arrow_cursor_mpr};
struct cursor diamond_cursor = {8, 8, PIX_SRC^PIX_DST, &diamond_cursor_mpr};
struct cursor hand_cursor = {8, 8, PIX_SRC^PIX_DST, &hand_cursor_mpr};

struct cursor *SWMouseCursors[] = {
    &carrow_cursor,
    &diamond_cursor,
    &arrow_cursor,
    &hand_cursor,
};
#define NUMCURSORS  (sizeof SWMouseCursors / sizeof SWMouseCursors[0])


/**************  run-time cursor loading and selection   ***************/

/* SWMouseCursor sets the mouse cursor image to the one whose index is given.
 */
hidden
SWMouseCursor (index)
unsigned index;		/* index # of cursor to use hereafter */
{
    if (index >= NUMCURSORS)
	index = 0;
    win_setcursor (SWclientFd, SWMouseCursors[index]);
    return (index);
}

/* SWMouseCursorToXY moves the mouse cursor to the given character position.
 */
hidden
SWMouseCursorToXY (x, y)
int	x, y;
{
    win_setmouseposition (SWclientFd, CtoSX (x) + CtoPX (1) / 2,
				   CtoSY (y) + CtoPY (1) / 2);
}


/***********************************************************************\
* 								        *
* 		  Macros for inquiring about input events	        *
* 								        *
\***********************************************************************/

/*
 * The following take an event code (ie->ie_code) as argument:
 *   IsNonDragMotion	satisfied by non-dragging mouse motion events
 *   IsMotion		satisfied by any mouse motion event
 *
 * The following take a (struct inputevent *) as argument:
 *   event_is_up	    satisfied if event is an UP event
 *   event_shift_is_down    satisfied if event has SHIFT modifier
 *   event_ctrl_is_down	    satisfied if event has CTRL modifier
 *   event_meta_is_down	    satisfied if event has META modifier
 *   event_pendable	    satisfied by events that are to be seen as pending
 *			    input by SWCommandEventPending, i.e., key or
 *			    button down events
 */
#ifndef LOC_DRAG			    /* Sun 2.0 */
#   define LOC_DRAG LOC_MOVEWHILEBUTDOWN
#endif

/* The following are defined in /usr/include/sunwindow/win_input.h on Sun 3.0
 * but are missing in Sun 2.0.
 */
#ifndef event_id
#define	event_id(ie)			((ie)->ie_code)
#define	event_shiftmask(ie)		((ie)->ie_shiftmask)
#define	event_x(ie)			((ie)->ie_locx)
#define	event_y(ie)			((ie)->ie_locy)

#define	event_is_up(ie)			(win_inputnegevent((ie)))
#define	event_shift_is_down(ie)		(event_shiftmask(ie) & SHIFTMASK)
#define	event_ctrl_is_down(ie)		(event_shiftmask(ie) & CTRLMASK)
#ifdef META_SHIFT_MASK	    /* Sun 2.0 lacks META_SHIFT_MASK */
#   define	event_meta_is_down(ie)	(event_shiftmask(ie)&META_SHIFT_MASK)
#else
#   define	event_meta_is_down(ie)	FALSE
#endif
#define	event_is_button(ie)		\
   ((event_id(ie) >= BUT_FIRST) && (event_id(ie) <= BUT_LAST))
#endif /* event_id */


#if USE_LOC_STILL
#   define IsNonDragMotion(c)	((c==LOC_MOVE)||(c==LOC_WINENTER) \
				 ||(c==LOC_STILL))
#else
#   define IsNonDragMotion(c)	((c==LOC_MOVE)||(c==LOC_WINENTER))
#endif

#ifdef LOC_DRAG
#   define  IsMotion(c)  (IsNonDragMotion(c)||c==LOC_DRAG)
#else
#   define  IsMotion(c)  IsNonDragMotion(c)
#endif

#define	event_is_key(event)		\
   ((event_id(event) >= ASCII_FIRST) && (event_id(event) <= META_LAST))

#define	event_pendable(ie)    (!IsMotion((ie)->ie_code)&&!event_is_up(ie))



/***************************************************************************\
* 									    *
* 			    Input Event Buffering			    *
* 									    *
\***************************************************************************/

/* The SunWindows library tells us only whether input is pending or not -- we
 * cannot tell whether the pending input consists of only mouse motions, or
 * whether there are keyboard keys or mouse buttons mixed in with mouse
 * motions, etc.  We really need to be able to distinguish those cases, so we
 * have to collect *all* input events in our own buffer, which we can scan
 * when necessary to find out whether any non-mouse-motion (i.e., key or
 * button) events have been queued.
 *
 * HOPEFULLY, Sun will provide in some future release a way to tell what sorts
 * of events are pending.  A nice way to do this might be to have a
 * win_pendinginputmask that would set bits in an input event mask (struct
 * inputmask), which is already defined to specify interesting classes of
 * input events via the win_setinputmask primitive.
 */


/* StepToNextEvent points ptr, which must be an lvalue, at the next event in
 * the buffer, wrapping around to beginning of the buffer if necessary
 */
#define StepToNextEvent(ptr) if (++ptr >= EventBufferEnd) ptr = SWevents; else


#define EventBufferFull	    (SWnumEventsLeft == NEVENTS)
#define EventBufferEmpty    (SWnumEventsLeft == 0)
#define EventBufferEnd	    (&SWevents[NEVENTS]) /* next byte after SWevents */

#define InitEventBuffer(swt)  if(NLINT) {   swt->sw_nextEventFill = NULL; \
					    swt->sw_numEventsLeft = 0; \
					} else

/* FillEventBuffer fills as much as it can of the input buffer SWevents with
 * events read from SunWindows.  If block is FALSE, returns FAIL if no input
 * is waiting to be read into the buffer.
 */
hidden success
FillEventBuffer (block)
boolean block;
{
    boolean pending;
    register int n, cc = 0, numread = 0;

    if (SWnextEventFill == NULL) {
	SWnextEventFill = SWevents;
	SWnextEvent = SWevents;
    }
    if (EventBufferFull)	    /* buffer is full; implies fp == ep */
	return (SUCCEED);
    pending = EngineInputAvailable ();
    if (!block && !pending)
	return (FAIL);
    if (SWnextEventFill >= SWnextEvent) {	/* fp > ep, or buffer empty */
	/* Gap is at either end.  Try filling tail gap, from fp to EOB. */
	n = EventBufferEnd - SWnextEventFill;	    /* size of "tail" gap */
	if (n > 0) {
	    cc = read (SWclientFd, (char *) SWnextEventFill,
			    n * sizeof (*SWnextEvent));
	    pending = EngineInputAvailable ();
	    if (cc <= 0 || SWCheckTrmDamage () >= 0)
		return (FAIL);
	    numread += cc;
	}    
	/* Now try filling head gap, from BOB to ep.  Don't try if the last
	 * read didn't fill the entire tail, or if there is no room at the
	 * head, or if there isn't any pending input anyway.
	 */
	cc -= n*sizeof(*SWnextEvent); /* if this is 0, read filled the tail */
	n = SWnextEvent - SWevents;		    /* size of "head" gap */
	if (pending && n > 0 && cc == 0) {
	    cc = read (SWclientFd, (char *) SWevents,
			n * sizeof (*SWnextEvent));
	    if (cc <= 0)
		return (FAIL);
	    numread += cc;
	}
    } else {					    /* fp < ep */
	/* Gap is in the middle.  Fill from fp to ep */
	n = SWnextEvent - SWnextEventFill;	/* size of "middle" gap */
	if (n > 0) {
	    cc = read (SWclientFd, (char *) SWnextEventFill,
			    n*sizeof(*SWnextEvent));
	    if (cc <= 0)
		return (FAIL);
	    numread += cc;
	}
    }
    numread /= sizeof (*SWnextEvent);
    SWnumEventsLeft += numread;
    SWnextEventFill += numread;
    if (SWnextEventFill >= EventBufferEnd)
	SWnextEventFill -= NEVENTS;
    return (SUCCEED);
}


/* GetNextSWEvent returns a pointer to the next input event read from
 * SunWindows, or NULL if an error occurred while doing so.  It collapses
 * multiple motion-only events, returning only the last such event read by the
 * single read call.
 */
hidden struct inputevent *
GetNextSWEvent (block)
boolean block;		    /* if TRUE, block if no input is available */
{
    register struct inputevent   *rv;

    do {
	if (EventBufferEmpty)			/* if buffer is empty */
	    if (FillEventBuffer (block) == FAIL)
		return (NULL);			/* return if error occurred
						   or if no input available */
	rv = SWnextEvent;
	StepToNextEvent (SWnextEvent);
	SWnumEventsLeft--;
    } while (IsMotion (rv->ie_code) && SWnumEventsLeft > 0
		 && IsMotion (SWnextEvent->ie_code));
    return (rv);
}

/* SWInitInput informs the window-system of the types of input we are
 * interested in, so that events in those classes will appear in the input
 * queue read by FillInputBuffer.
 */
hidden
SWInitInput (swt)
SWTrm *swt;
{
    struct inputmask im;

    InitEventBuffer (swt);	/* clear event input buffer (in case this is a
				 * dumped image)
				 */
    input_imnull (&im);
    im.im_flags |= IM_ASCII | IM_ANSI | IM_META | IM_NEGEVENT;
    win_setinputcodebit (&im, MS_LEFT);
    win_setinputcodebit (&im, MS_MIDDLE);
    win_setinputcodebit (&im, MS_RIGHT);

#   if USE_LOC_STILL
    win_setinputcodebit (&im, LOC_STILL);
#   endif
#   ifdef LOC_DRAG
    win_setinputcodebit (&im, LOC_DRAG);
#   endif
    win_setinputcodebit (&im, LOC_MOVE);
    win_setinputcodebit (&im, LOC_WINENTER);

    win_setinputmask (swt->sw_clientFd, &im, 
			(struct inputmask *) 0, WIN_NULLLINK);
}


/***************************************************************************\
* 									    *
* 			    Input Event Handling			    *
* 									    *
\***************************************************************************/

/* The following are installed as driver input event handling functions.  They
 * are called by event.c, Kbd.c, display.c.
 */

/* SWBufEventPending returns TRUE if there are any input events pending
 * (including mouse motion or commands) that have already been read from the
 * window system.  When this is TRUE, SWGetEvent will return an event
 * immediately.  This knows only about those events that have already been
 * read.  There may be events waiting to be read from SunWindows; these will
 * be detected as input on TTinStream by select, which will cause SWGetEvent
 * to be called.
 */
hidden
SWBufEventPending (ch)
Channel *ch;
{
#ifdef lint
    ch = ch;
#endif
    return (!EventBufferEmpty || (SWCheckTrmDamage () >= 0));
}

/* SWCommandEventPending returns TRUE if there is an event that could be a
 * command (i.e., a non-motion event).  waiting to be read by GetNextSWEvent
 * (and hence SWGetEvent).
 */
hidden boolean
SWCommandEventPending (ch)
Channel *ch;
{
    struct inputevent *ie;
    int left;

#ifdef lint
    ch = ch;
#endif

/*  if (EventBufferEmpty)*/
	(void) FillEventBuffer (FALSE);/* don't block if no input available */
    /* see if any non-mouse-motion input */
    ie = SWnextEvent;
    left = SWnumEventsLeft;
    while (left--) {
	if (event_pendable (ie))
	    return (TRUE);
	StepToNextEvent (ie);
    }
    return (FALSE);
}



/* SWGetEvent is called when SWBufEventPending or AwaitEvent (through select)
 * says there is input pending from SunWindows.  It fills up the buffer
 * identified by p and n.  This calls GetNextSWEvent to read input events from
 * SunWindows, one at a time.
 *
 * Only one encoded mouse button event will be returned per call to
 * SWGetEvent, guaranteeing that the mouse position recorded in the InputEvent
 * will be valid.
 */
/*ARGSUSED*/
hidden
SWGetEvent (ch, evp)
Channel *ch;
InputEvent *evp;
{
    register struct inputevent *ie;
    register int		code;

#ifdef lint
    ch = ch;
#endif

    for (;;) {
	int ti = SWCheckTrmDamage ();

	if (ti >= 0) {			/* return damage report, if any */
	    register SWTrm *swf = SWTrms[ti];

	    swf->sw_damageUnReported = FALSE;

	    SetEventFrame (evp, swf->sw_globalFrameID);
	    SetEventCode    (evp, EC_RepairDamage);

			    /* bloody 1-origin coordinate systems */
	    SetEventXLoc    (evp, StoCX (swf->sw_damageRect.r_left) + 1);
	    SetEventYLoc    (evp, StoCY (swf->sw_damageRect.r_top) + 1);
	    SetEventWidth   (evp, PtoCX (swf->sw_damageRect.r_width) + 1);
	    SetEventHeight  (evp, PtoCY (swf->sw_damageRect.r_height) + 1);
	    pw_writebackground (SWpw, swf->sw_damageRect.r_left,
				      swf->sw_damageRect.r_top,
				      swf->sw_damageRect.r_width,
				      swf->sw_damageRect.r_height,
				      PIX_CLR);
	    
	    break;
	}

	SetEventFrame (evp, SWglobalFrameID);

	ie = GetNextSWEvent (FALSE);	    /* don't block if no input */
	if (ie == NULL) {		    /* if an error occurred */
	    SetEventCode (evp, EC_Ignore);  /* or no input available */
	    break;
	}

	SetEventXLoc (evp, StoCX (event_x (ie)) + 1);
	SetEventYLoc (evp, StoCY (event_y (ie)) + 1);

	code		= event_id (ie);

	if (code == LOC_WINENTER) {
	    SetEventCode (evp, EC_EnterFrame);
	    break;
	}
	if (code == LOC_WINEXIT) {
	    SetEventCode (evp, EC_ExitFrame);
	    break;
	}
	if (IsNonDragMotion (code)) {
	    SetEventCode (evp, EC_MouseMove);
	    break;
	}

#	ifdef LOC_DRAG
	if (code == LOC_DRAG) {
	    SetEventCode (evp, EC_MouseDrag);
	    break;
	}
#	endif

	if (event_is_key (ie)) {  /* ascii keyboard key, possibly meta-ized */
	    SetEventChar (evp, code);
	    break;
	}
	if (code == MS_LEFT)
	    SetEventButton (evp, 1);
	else if (code == MS_MIDDLE)
	    SetEventButton (evp, 2);
	else if (code == MS_RIGHT)
	    SetEventButton (evp, 3);
	else {
	    SetEventCode (evp, EC_Ignore); /* ignore other events */
	    break;
	}

	SetEventCtrl (evp, event_ctrl_is_down (ie));
	SetEventMeta (evp, event_meta_is_down (ie));
	SetEventShift (evp, event_shift_is_down (ie));
	SetEventDouble (evp, FALSE);	/* no doubleclick support yet */
	SetEventCode (evp, event_is_up (ie) ? EC_MouseUp : EC_MouseDown);
	break;
    }
}



/* SWsigwinch is invoked whenever the window system sends Emacs a SIGWINCH
 * signal to indicate that the window has been uncovered, resized, or
 * otherwise damaged.  When we receive a SIGWINCH, we simply note that
 * something has happened.  Since signals interrupt select calls, this works.
 */
hidden
SWsigwinch ()
{
    register int i;
    register SWTrm *swf;

    for (i = 0; i <= SWhighWaterTrm; i++) {
	swf = SWTrms[i];
	if (!swf || !swf->sw_pw)
	    continue;
	pw_damaged (swf->sw_pw);
	swf->sw_damageRect = swf->sw_pw->pw_clipdata->pwcd_clipping.rl_bound;
/*	if (!rect_isnull (&swf->sw_damageRect)) {*/
	    swf->sw_damageUnReported = TRUE;
	    swf->sw_damageUnRepaired = TRUE;
	    ((Channel *) curTrm)->ch_inputPending = TRUE;
/*	}*/
	pw_donedamaged (swf->sw_pw);
    }
}

/* SWCheckTrmDamage returns the trm index of the first damaged trm found
 * in the trm list.  Returns FAIL if no damage is detected in any trm.
 *
 * Note that this report on the first damaged trm found in the list; other
 * damaged trms will be reported upon subsequent calls.
 */
hidden
SWCheckTrmDamage ()
{
    register TrmIndex i;
    register SWTrm *swf;

    for (i = 0; i <= SWhighWaterTrm; i++) {
	swf = SWTrms[i];
	if (swf && swf->sw_damageUnReported)
	    return (i);
    }
    return (FAIL);
}



/***************************************************************************\
* 									    *
* 		    Trm device control terminal driver functions	    *
* 									    *
\***************************************************************************/

/* To create the serial keyboard device:
 *	/etc/mknod kbdzs c 12 2; chmod 666 kbdzs
 */
hidden
SWtone (on)
boolean on;
{
    if (on) {
	if (SWkbdOutFd == -2) {
	    TTputc (7);
	    return;
	}
	if (SWkbdOutFd == -1) {
	    SWkbdOutFd = open ("/dev/kbdzs", 1);
	    if (SWkbdOutFd < 0) {
		SWkbdOutFd = -2;
		return;
	    }
	}
	(void) write (SWkbdOutFd, "\002", 1);
    } else {
	(void) write (SWkbdOutFd, "\003", 1);
    }
}

hidden
SWbeep ()
{
    SWtone (TRUE);
    WaitDS (4, FALSE);	    /* don't stop for pending input */
    SWtone (FALSE);
}

hidden
SWflash ()
{
    pw_writebackground (SWpw, 0, 0, 
	    SWclientRect.r_width, SWclientRect.r_height,
	    PIX_NOT (PIX_DST));
    WaitDS (1, FALSE);	    /* don't stop for pending input */
    pw_writebackground (SWpw, 0, 0,
	    SWclientRect.r_width, SWclientRect.r_height,
	    PIX_NOT (PIX_DST));
}

/***************************************************************************\
* 									    *
* 		    General frame terminal driver functions		    *
* 									    *
\***************************************************************************/

hidden
SWUpdateBegin ()
{
    /* theoretically, we should be able to just rewrite the right parts of the
     * window, by picking up the right clipping lists at the beginning of the
     * next screen redraw, but Emacs's idea of what the screen *should* look
     * like by now may be completely different from what it *does* look like
     * now, so....
     */
    if (SWdamageUnRepaired) {
	SWdamageUnRepaired = FALSE;
#if 1
	pw_damaged (SWpw);
	pw_donedamaged (SWpw);
	pw_exposed (SWpw);	/* can I get away with this here? */
#endif
    }
/*  pw_exposed (SWpw); */
    pw_lock (SWpw, &SWclientRect);
    SWcursor (SWshowCursor = FALSE);
}

hidden
SWUpdateEnd ()
{
    SWcursor (SWshowCursor = TRUE);
    pw_unlock (SWpw);
}

hidden success
SWUpdateFrame ()
{
    int l, w;

    win_getrect (SWclientFd, &SWclientRect);
    l = SWclientRect.r_height;
    w = SWclientRect.r_width;
    PostFrameClientSize (TRUE, PtoCX (w), PtoCY (l));

    if (SWframeFd >= 0) {
	win_getrect (SWframeFd, &SWframeRect);
	PostFrameSize (TRUE, SWframeRect.r_width, SWframeRect.r_height);
	PostFrameLocation (TRUE, SWframeRect.r_left,
	    SWscreenRect.r_height - SWframeRect.r_top - SWframeRect.r_height);
    }
    return (FAIL);	    /* so DoDsp will update the frame */
}

/***************************************************************************\
* 									    *
* 		    Text frame terminal driver functions		    *
* 									    *
\***************************************************************************/

hidden
SWreset ()
{
    SWcursor (FALSE);
    SWwipescreen ();
    TTcurX = TTcurY = 0;
    SWcursor (SWshowCursor = TRUE);
}

hidden
SWcursor (on)
boolean on;
{
    static boolean is_on;

    if (on == is_on)
	return;
    pw_writebackground (SWpw, CtoSX (TTcurX), CtoSY (TTcurY),
	    CtoPX (1), CtoPY (1), PIX_NOT (PIX_DST));
    is_on = !is_on;
}

hidden
SWHLmode (on)
boolean on;
{
    SWTextOp = on ? PIX_NOT(PIX_SRC) : PIX_SRC;
}

hidden
SWwipeline (oldHL, oldwidth)
{
    register int n = oldwidth /* - TTcurX */ + 1;

#ifdef lint
    oldHL = oldHL;
#endif
    if (n > 0)
	pw_writebackground (SWpw, CtoSX (TTcurX), CtoSY (TTcurY),
		CtoPX (n), CtoPY (1), PIX_CLR);
}

hidden
SWwipescreen ()
{
    pw_writebackground (SWpw, 0, 0,
	SWclientRect.r_width, SWclientRect.r_height, PIX_CLR);
}

hidden
SWblanks (n)
{
    pw_writebackground (SWpw, CtoSX (TTcurX), CtoSY (TTcurY),
	    CtoPX (n), CtoPY (1), SWTextOp);
    TTcurX += n;
}

#ifdef SUN_LINKSVC

/*
 * Boolean predicate to determine whether a glyph should be painted.
 * The decision is based on the first character of the line to be
 * painted. That it is the first character is insured by checking
 * (TTcurX == 0). Note that the glyph is represented in ascii by a
 * '@'. This signals to PainGlyphP that there should be a glyph painted
 * if were are in the right mode to paint glyphs. 
 */
hidden boolean
PaintGlyphP (first_char)
char first_char;
{
    return (mode_cache.md_ShowLinks
	    && (TTcurX == 0)
	    && first_char
	    && first_char == '@'
	    && ((FNpointSize == 0) || (FNpointSize >= 8)));
}
#endif /* SUN_LINKSVC */

hidden
SWwritechars (start, end)
char *start, *end;
{
    register int n = end - start + 1;
    char c = start[n];

    if (n < 0)
	return;

    start[n] = '\0';

#ifdef SUN_LINKSVC
  /*
   * We are asked to write some characters pointed to by 'start' to
   * the screen. Normally, these would be written out using the function
   * pw_text. However, if PaintGlyphP returns non-zero then we will 
   * paint the linksvc glyph on the first column of the screen and
   * ignore the actual first character of start.
   */
    if (PaintGlyphP(*start)) { /* paint the linksvc glyph */

       /* first paint a blank right after where the glyph will go to clear
	* garbage
        */
	pw_text (SWpw, CtoSX (TTcurX+1), CtoSY (TTcurY) + FNbaseLine,
		 SWTextOp, SWfont, " ");

	/* now paint the glyph */
	pw_write(SWpw, CtoSX (TTcurX), CtoSY (TTcurY),
		 link_glyph_pr.pr_width, link_glyph_pr.pr_height,
		 SWTextOp, &link_glyph_pr, 0, 0);

	/* now trick emacs into thinking the glyph was two characters long */
	/* we do this simply by writing out 'start' at the third column.   */
	if ((n-2) > 0)
	  pw_text (SWpw, CtoSX (TTcurX+2), CtoSY (TTcurY) + FNbaseLine,
		   SWTextOp, SWfont, start+2);
    }
    else
#endif /* SUN_LINKSVC */
    pw_text (SWpw, CtoSX (TTcurX), CtoSY (TTcurY) + FNbaseLine,
	    SWTextOp, SWfont, start);
    start[n] = c;
    TTcurX += n;
}

hidden
SWtopos (row, col)
{
    SWcursor (0);
    TTcurX = col - 1;
    TTcurY = row - 1;
    if (SWshowCursor)
	SWcursor (1);
}

/***********************************************************************\
* 								        *
* 			     Insert/delete line			        *
* 								        *
\***********************************************************************/


#if INSDELLINES
hidden
SWinslines (n)			/* {8} */
register int	n;
{
    register int	nlines = TTcurScrRegBottom - TTcurY - n /*+ 1*/;

    if (nlines <= 0)
	return;
#if 0
    if (SWdamageUnRepaired) {
	/*
	 * This isn't completely safe since the source of the copy
	 * could be a damaged area we haven't fixed up yet.
	 * So we set ScreenGarbaged to be sure to repaint everything.
	 */
	DFscreenGarbaged = TRUE;
    }
#endif
    pw_copy (SWpw,		/* Destination */
    	CtoSX (0), CtoSY (TTcurY + n),
	CtoPX (DFframeClientWidth), CtoPY (nlines),
	PIX_SRC, SWpw,	/* Source */
	CtoSX (0), CtoSY (TTcurY));
#if 0
    if (! rl_empty (&SWpw->pw_fixup)) {
	/* This could probably use RepairScreen somehow... mg 24-Jul-89
	 */
	/*
	 * The copy failed due to part of the window being obscured.
	 * We can't handle this now or later without extreme effort,
	 * so we bail out and tell emacs we can no longer insert or
	 * delete lines.  And we tell it to repaint.
	 */
	TTILov = MissingFeature;
	DFscreenGarbaged = TRUE;
	rl_free (&SWpw->pw_fixup);
	SWpw->pw_fixup = rl_null;
    }
#endif
    pw_writebackground (SWpw,
			CtoSX (0), CtoSY (TTcurY),
			CtoPX (DFframeClientWidth), CtoPY (n),
			PIX_CLR);
}

hidden
SWdellines (n)			/* {8} */
register int	n;
{
    register int	nlines = TTcurScrRegBottom - TTcurY - n /*+ 1*/;

    if (nlines <= 0)
	return;
#if 0
    if (SWdamageUnRepaired) {
	/*
	 * This isn't completely safe since the source of the copy
	 * could be a damaged area we haven't fixed up yet.
	 * So we set ScreenGarbaged to be sure to repaint everything.
	 */
	DFscreenGarbaged = TRUE;
    }
#endif
    pw_copy (SWpw,			/* Destination */
    	CtoSX (0), CtoSY (TTcurY),
	CtoPX (DFframeClientWidth), CtoPY (nlines),
	PIX_SRC, SWpw,		/* Source */
	CtoSX (0), CtoSY (TTcurY + n));
#if 0
    if (! rl_empty (&SWpw->pw_fixup)) {
	/* This could probably use RepairScreen somehow... mg 24-Jul-89
	 */
	/*
	 * The copy failed due to part of the window being obscured.
	 * We can't handle this now or later without extreme effort,
	 * so we bail out and tell emacs we can no longer insert or
	 * delete lines.  And we tell it to repaint.
	 */
	TTILov = MissingFeature;
	DFscreenGarbaged = TRUE;
	SWpw->pw_fixup = rl_null;
    }
#endif
    pw_writebackground (SWpw,
			CtoSX (0), CtoSY (TTcurY + nlines),
			CtoPX (DFframeClientWidth), CtoPY (n),
			PIX_CLR);
}

hidden success
SWSetScrollRegion (n)		/* {8} */
int	n;
{
    TTcurScrRegBottom = n <= 0 ? DFframeClientHeight : n;
    return (SUCCEED);
}
#endif	/* INSDELLINES */

/***************************************************************************\
* 									    *
* 		font, cursor, colormap loading and selection		    *
* 									    *
\***************************************************************************/



/* Try to open the given font, using a default if that fails or if the given
 * name is NULL.  Set the dimensions of the font and indicate the graphic
 * characters in it.  We simply have to assume that the font is fixed width
 * and hope for the best.  Also, there is no really good way to find its
 * baseline, so we use this here hack.
 */
hidden success
SWOpenFont (fn)
EmacsFont *fn;
{
    register struct pixfont *swf = NULL;
    register    i;

    if (fn->fn_fullName[0]) {
	char name[PATHLEN];

	sprintf (name, "%s%s", DFLFONTDIR, fn->fn_fullName);
	swf = pf_open (name);
    }

    if (swf == NULL)
	swf = pf_default ();

    fn->fn_driverData	= (char *) swf;
    fn->fn_charWidth	= swf->pf_defaultsize.x;
    fn->fn_charHeight	= swf->pf_defaultsize.y;
    fn->fn_baseLine	= -swf->pf_char['A'].pc_home.y;

    /* indicate which characters this font can display
     */
    for (i = 0x20; i <= 0xff; i++)
	fn->fn_charWidths[i] = (swf->pf_char[i].pc_adv.x != 0);
    return (SUCCEED);
}

hidden
SWCloseFont (fn)
EmacsFont *fn;
{
    pf_close ((struct pixfont *) fn->fn_driverData);
}

hidden
SWSetFrameFont (fn)
EmacsFont *fn;
{
    /* SWfont is defined to be FNdriverData, which is always set to the
     * current pixfont, so we needn't do anything here.
     */
#ifdef lint
    fn = fn;
#endif
}

/***********************************************************************\
* 								        *
* 		    Suntools text selection functions		        *
* 								        *
\***********************************************************************/

#if SELECTION

hidden char    *sel_start;
hidden bufpos	sel_length;

/* sel_write is called by SunWindows to write out the selection.
 */
/*ARGSUSED*/
hidden
sel_write (sel, fp)
struct selection    *sel;
FILE		    *fp;
{
    (void) fwrite (sel_start, sizeof (char), (int) (sel_length), fp);
}

/* sel_read is invoked by SunWindows to read in the selection.
 */
success
sel_read (sel, fp)
struct selection	*sel;
FILE		*fp;
{
    register bufpos	i, n;
    register char	*cp;

    DoMalloc (cp, (char *), (unsigned) sel->sel_items, return (FAIL),
	      "sel_read");

    n = fread (cp, sizeof (char), sel->sel_items, fp);
    if (n > sel->sel_items) {
	errorstr ("fread botch in sel_read");
	return (FAIL);
    } else if (n < 0) {
	errorstr ("Error reading selection");
	return (FAIL);
    }

    /* The shelltool select saves newlines as carriage returns,
     * but emacs wants newlines.
     */
    for (i = 0; i < n; i++) {
	if (cp[i] == '\r')
	    cp[i] = '\n';
    }
    InsCStr (cp, n);
    DoFree (cp, "sel_read");
    return (SUCCEED);
}

hidden
sel_clear ()
{
}

/* WSetSelection makes the current region between dot and mark be the
 * SunWindows selection so that it may be stuff into tty emulator windows,
 * etc.
 */
hidden WiredFunction
WSetSelection ()
{
#ifdef SUN_LINKSVC
    int  i;
    char *sst;
    bufpos left;
#endif

    if (GetRegion (&sel_start, &sel_length) >= 0) {
	struct selection	selection;

	selection.sel_type	= SELTYPE_CHAR;
	selection.sel_items	= sel_length;
	selection.sel_itembytes = 1;
	selection.sel_pubflags	= 1;

	selection_set (&selection, sel_write, sel_clear, SWclientFd);
#ifdef SUN_LINKSVC
	/* copy the selection to Linksvc_Selection but only the first line
	 * should be copied since we only allow one-line links.
	 */

	/* make sure we get all of the first line.  In other words, make sure
	 * that if the Dot is not at the beginning of the line then we still
	 * copy the entire line.
	 */
	left = ToMark (bf_cur->b_mark);
	GetLineAtPos ((dot < left) ? dot : left, Linksvc_Selection, FALSE,256);
	nselink_set_seln (sel_clear);
#endif
    }
    return (0);
}

/* WGetSelection inserts the SunWindows selection at the dot location.
 */
hidden WiredFunction
WGetSelection ()
{
    selection_get (sel_read, SWclientFd);
    return (0);
}

#endif /* SELECTION */


#ifdef SUN_LINKSVC
/*******************************************************************\
*   	    	    	    	    	    	    	    	    *
*   	    	    Integration with the Link Service	    	    *
*   	    	    	    	    	    	    	    	    *
\*******************************************************************/

/*
 * The code to integrate with the link service is heavily dependent on
 * the library 'uitl' which provides utilities for integrating text-editors
 * with the link service. See the documentation in SunLinksvcDoc/uitl.doc.
 *	   
 *	   This is probably better off in its own file in D.sun. - mg
 */



hidden 
WRegisterWithLinksvc ()
{
/*
    Procedure: register with linksvc.
    Method:
    	1. call up nselink_register.

	2. Any required initialization of uitl should occur here.

    Comment: this function should be called in the InitXxx and ResumeXxx
             functions.
*/
  int SearchAsk(),
      CompareNodes(),
      GotoAndSelectNode(),
      SwitchToFile(),
      Redisplay(),
      PopWindow();

   char   *GetCurrentFile(), *GetCurrentSelection();

  uitl_set_ops(SearchAsk,
	       GotoAndSelectNode,
	       GetCurrentFile,
	       GetCurrentSelection,
	       SwitchToFile,
	       Redisplay,
	       PopWindow,
	       CompareNodes);
  uitl_register("UniPress Emacs");
}





hidden
  WUnRegisterWithLinksvc ()
{
  /*
    Procedure: unregister with linksvc.
    Method:
    1. call nselink_unregister and if it succeeds set an appropiate flag.
    
    2. do any cleaning up of uitl data structures.
    
    Comment: this function should be called in the QuitXxx and SuspendXxx
    routines.
    */
  
  uitl_unregister();
}






hidden WiredFunction
  WGotoNextLink ()
{
  /*
    Purpose: goto the previous link in the buffer relative to
    the current position.
    
    Method:
      1. Call GotoNextOrPrevLinks with 1 to indicate we
         want the previous link.
    */

  switch (uitl_GotoNextOrPrevLink(1)) {
  case UITL_OK:
    break;
  case UITL_NO_FILE:
    message (FALSE, "No file associated with this buffer.");
    break;
  case UITL_NO_LINKS:
    message (FALSE, "No links in this buffer.");
    break;
  case UITL_NO_NEXT_LINK:
    message (FALSE, "No next link.");
    break;
  case UITL_NO_PREVIOUS_LINK:
    message (FALSE, "No previous link.");
    break;
  }
  return(0);
}



hidden WiredFunction
  WGotoPrevLink ()
{
  /*
    Purpose: goto the previous link in the buffer relative to
    the current position.
    
    Method:
      1. Call GotoNextOrPrevLinks with FALSE to indicate we
         want the previous link.
    */

  switch (uitl_GotoNextOrPrevLink(0)) {
  case UITL_OK:
    break;
  case UITL_NO_FILE:
    message (FALSE, "No file associated with this buffer.");
    break;
  case UITL_NO_LINKS:
    message (FALSE, "No links in this buffer.");
    break;
  case UITL_NO_NEXT_LINK:
    message (FALSE, "No next link.");
    break;
  case UITL_NO_PREVIOUS_LINK:
    message (FALSE, "No previous link.");
    break;
  }
  return(0);
}





hidden
  SetMarkToBpos(bpos)
bufpos bpos;
{
  /* this is taken from SetMarkCommand (in bufcmd.c)     */
  /* It allows one to set the mark to the given position */
  /* in the current buffer.                              */

  if (bf_cur->b_mark == NULLMARKER)
    bf_cur->b_mark = NewMark ();
  SetMark (bf_cur->b_mark, bf_cur, bpos);
}



visible WiredFunction
  WSetSelectionAtDot ()
{
  /* This function is mainly provided to provide mouse button    */
  /* compatibility with textedit. It sets the linksvc selection  */
  /* to be the line where the dot is and the sun selection to be */
  /* the character where the dot is at.                          */

  bufpos oldmark = ToMark(bf_cur->b_mark);

  SetMarkToBpos(dot + 1);
  WSetSelection();

  if (oldmark > 0)
    SetMarkToBpos(oldmark);

  return(0);
}




hidden WiredFunction
  WShowLinks ()
{
  /*
    Purpose: display links in current buffer.
    Method:
        1. Set the buffer mode flag to ShowLinks mode. The code
	   in DspTextFrame.c will do the rest.
   */
  mode_cache.md_ShowLinks = TRUE;
  return(0);
}



hidden WiredFunction
  WHideLinks ()
{
  /*
    Purpose: hide links in current buffer.
    Method:
        1. UnSet the buffer mode flag from ShowLinks mode. The code
	   in DspTextFrame.c will do the rest.    
   */
  mode_cache.md_ShowLinks = FALSE;
  return(0);
}


hidden WiredFunction
  WShowAllLinks ()
{
  BUFFER *cbuf = bf_cur;
  BUFFER *b;

  DefaultShowLinks = TRUE;
  /* now go throgh all the buffers */
  for (b = buffers; b; b = b->b_next) {
    SetBfp(b);
    if (b->b_kind == FileBuffer)
       mode_cache.md_ShowLinks = TRUE;
  }
  SetBfp(cbuf);
  return(0);
}



hidden WiredFunction
  WHideAllLinks ()
{
  BUFFER *cbuf = bf_cur;
  BUFFER *b;

  DefaultShowLinks = FALSE;
  /* now go throgh all the buffers */
  for (b = buffers; b; b = b->b_next) {
    SetBfp(b);
    if (b->b_kind == FileBuffer)
       mode_cache.md_ShowLinks = FALSE;
  }
  SetBfp(cbuf);
  return(0);
}




visible int
  LinkExistsInLine(lineno, bpos)
int    lineno;
bufpos bpos;
{
  /*
    This function is used by the DumpBfl function in DspTextFrame.c to
    determine whether the line given by lineno contains a link. We do
    a linear scan through all the nodes to determine this.
    */
  
  ask_node_ptr ask_list;
  ask_node_ptr tmp;
  bufpos lpos, linepos, CalcBposFromLine();
  char   line[256];
  
  if ((bf_cur->b_fname == NULL) ||
      (ask_list = uitl_get_nodelist(bf_cur->b_fname)) == NIL) {
    return(0);
  }
  bpos = CalcBposFromLine(lineno);
  linepos = GetLineAtPos(bpos, line, TRUE, 256);
  for (tmp=ask_list; tmp != NIL; tmp=tmp->next) {
    if (strcmp(line, tmp->search_string) == 0) {
      /* we have to search every time because the link might have */
      /* moved behind our back.                                   */
      lpos = (bufpos)SearchAsk(tmp);
      if ((lpos != -1) && (lpos == linepos))
	return(1);
      else
	return(0);
    }
  }
  return(0);
}

hidden bufpos
  CalcBposFromLine (lineno)
int lineno;
{
  int line = 1;
  int bpos = 1;
  TextFrame *tf = curTextFrame;

  while (line != lineno) {
    if (EndsTextLine(CharAt(bpos)))
      line++;
    bpos++;
  }
  return(bpos);
}
     

hidden bufpos
  GetLineAtPos(bpos, buf, append_nl, maxlen)
bufpos  bpos;
char    *buf;
boolean append_nl;
int     maxlen;
{
  char *sst;
  int i;

  if ((bpos < s1_cache) && ((bpos + maxlen) >= s1_cache))
    GapTo(bpos);
  buf[i=0] = 0;
  if (EndsTextLine(CharAt(bpos))) { /* blank line */
    if (append_nl)
      buf[i++] = '\n';
    buf[i] = 0;
    return(bpos);
  }
  for (; bpos != 1; bpos--) {
    if (EndsTextLine(CharAt(bpos))) {
      bpos++;
      break;
    }
  }
  sst = &CharAt (bpos);
  
  /* now make sure we copy only until the first newline */
  
  while (*sst) {
    if (EndsTextLine(*sst))
      break;
    else
      buf[i++] = *sst;
    sst++;
  }
  if (append_nl)
    buf[i++] = '\n';
  buf[i] = 0;
  return(bpos);
}


/*
 * PopWindow, CompareNodes, GetCurrentFile, GetCurrentSelection, SwitchToFile,
 * Redisplay, GotoAndSelectNode, and SearchAsk are routines used by the 
 * functions defined in uitl to provide a consistent user-interface to the
 * link service. 
 */


hidden int
  PopWindow()
{
  if (!wmgr_iswindowopen(SWframeFd)) { /* window is closed, open it. */
     wmgr_open(SWframeFd, SWrootFd); /* open the window and   */
     wmgr_top(SWframeFd, SWrootFd);  /* bring it to the front */
  }
}



hidden int
  CompareNodes(a, b)
ask_node_ptr a, b;
{
  bufpos apos = (a == NIL) ? dot : a->aux_count;
  
  if (apos < b->aux_count)
    return(-1);
  else if (apos == b->aux_count)
    return(0);
  else
    return(1);
}



hidden char
  *GetCurrentFile()
{
  return(bf_cur->b_fname);
}

hidden char
  *GetCurrentSelection()
{
  return(Linksvc_Selection);
}


hidden int
  SwitchToFile(fname)
char *fname;
{
  if (VisitFile(fname, FALSE, TRUE) == FAIL)
    return(! UITL_OK);
  else
    return(UITL_OK);
}

hidden int
  Redisplay()
{
  DoDsp(TRUE);
}




hidden
  GotoAndSelectNode(node)
ask_node_ptr node;
{
 SetDot((bufpos)node->aux_count);
 SetMarkToBpos((bufpos)node->aux_count + strlen(node->search_string));
 WSetSelection();
}


hidden int
  SearchAsk(node)
ask_node_ptr node;
{
  /*
    This function is the function all other functions use to search
    for an ask given its search_string. It assumes the current buffer
    is the one where the search_string is presumed to exist. If the
    search_string is found then its buffer position is returned.

    Warning: This function should *not* write any messages out to the
    	     user using the function 'message'. Since some of the
	     display functions (notably DumpBfl) use this function one
	     could get in a recursive loop if SearchAsk calls a
	     function that displays stuff that ends up calling this
	     function, etc., etc.
  */

  char *search_string = node->search_string;
  bufpos askpos;
  bufpos cdot = 1;
  extern SysIntVar WatchReplaceString;
  extern boolean   InsideReplaceString;
  int oldWatch;
  boolean oldInside;
  
 /* First we set things up so 'search' won't try to echo the search */
 /* string out as it's searching.                                   */

  oldWatch = WatchReplaceString;
  WatchReplaceString = FALSE;
  oldInside = InsideReplaceString;
  InsideReplaceString = TRUE;

  while (1) {
    askpos = search(search_string, 1, cdot, FALSE);
    switch (askpos) {
    case FAIL:
    case NULL:
      WatchReplaceString = oldWatch;
      InsideReplaceString = oldInside;
      return(node->aux_count = -1);
    default:
      /* Since we always search forward, 'search' gives us the buffer */
      /* position at the end of the search string so we subtract.     */

      askpos -= strlen(search_string);

      /* Now make sure the search_string is preceded by a newline */

      if ((askpos <= 1) || EndsTextLine(CharAt(askpos - 1))) {
        WatchReplaceString = oldWatch;
	InsideReplaceString = oldInside;
	return(node->aux_count = askpos);
      }
      else /* have to search again... */
        cdot = askpos+1;
      break;
    }
  }
}
#endif /* SUN_LINKSVC */


/*******************************************************************\
* 								    *
* 		    SunTools frame management functions		    *
* 								    *
\*******************************************************************/

#if SUNTOOLS

hidden struct rect  SmallRect;

hidden WiredFunction
WMakeMidsize ()
{
    if (SWframeFd >= 0 && wmgr_iswindowopen (SWframeFd)) {
	win_getrect (SWframeFd, &SWframeRect);
	if (rect_equal (&SWframeRect, &SWscreenRect) && SmallRect.r_width)
	    win_setrect (SWframeFd, &SmallRect);
    }
    return (0);
}

hidden WiredFunction
WMakeFullsize ()
{
    if (SWframeFd >= 0 && wmgr_iswindowopen (SWframeFd)) {
	win_lockdata (SWclientFd);
	win_getrect (SWframeFd, &SWframeRect);
	if (! rect_equal (&SWframeRect, &SWscreenRect)) {
	    SmallRect = SWframeRect;
	    win_setrect (SWframeFd, &SWscreenRect);
	    wmgr_top (SWframeFd, SWrootFd);
	}
	win_unlockdata (SWclientFd);
    }
    return (0);
}

/* move frame to so lower left corner lies at x, y
 */
hidden
SWSetFrameLocation (x, y)
{
    if (SWframeFd < 0)
	return;
    win_lockdata (SWclientFd);
    win_getrect (SWframeFd, &SWframeRect);
    SWframeRect.r_left = x;
    SWframeRect.r_top = SWscreenRect.r_height - y - SWframeRect.r_height;
    win_setrect (SWframeFd, &SWframeRect);
    win_unlockdata (SWclientFd);
}

hidden
SWGetFrameLocation (xp, yp)
int *xp, *yp;
{
    if (SWframeFd < 0)
	return;
    win_getrect (SWframeFd, &SWframeRect);
    *xp = SWframeRect.r_left;
    *yp = SWscreenRect.r_height - SWframeRect.r_top - SWframeRect.r_height;
}


/**********************************************************************/

hidden
SWSetFrameSize (w, h)
int w, h;
{
    if (SWframeFd < 0)
	return;
    win_lockdata (SWclientFd);
    win_getrect (SWframeFd, &SWframeRect);
    if (w) SWframeRect.r_width = w;
    if (h) SWframeRect.r_height = h;
    win_setrect (SWframeFd, &SWframeRect);
    win_unlockdata (SWclientFd);
}

hidden
SWGetFrameSize (wp, hp)
int *wp, *hp;
{
    if (SWframeFd < 0)
	return;
    win_getrect (SWframeFd, &SWframeRect);
    *wp = SWframeRect.r_width;
    *hp = SWframeRect.r_height;
}


/**********************************************************************/

hidden
SWSetFrameClientSize (w, h)
int w, h;
{
    if (SWframeFd < 0)
	return;
    SWSetFrameSize (
	w ? CtoSX (w) + SWframeRect.r_width - SWclientRect.r_width : 0,
	h ? CtoSY (h) + SWframeRect.r_height - SWclientRect.r_height : 0);
}

hidden
SWGetFrameClientSize (wp, hp)
int *wp, *hp;
{
    win_getrect (SWclientFd, &SWclientRect);
    *wp = SWclientRect.r_width;
    *hp = SWclientRect.r_height;
}


/**********************************************************************/

/* Frame shape is a string of nine integers:
 *	open	x y w h	    x y w h
 *	flag	open rect   icon rect
 */
hidden
SWSetFrameShape (s)
FrameShape *s;
{
    int ox, oy, ow, oh, cx, cy, cw, ch, isOpen;

    if (SWframeFd < 0)
	return;
    if (s && sscanf (s, "%d %d %d %d %d %d %d %d %d",
			&isOpen,
			&ox, &oy, &ow, &oh, 
			&cx, &cy, &cw, &ch) == 9) {
	Rect or;    /* open rect */
	Rect cr;    /* closed rect */

	or.r_left   = ox;
	or.r_top    = oy;
	or.r_width  = ow;
	or.r_height = oh;

	cr.r_left   = cx;
	cr.r_top    = cy;
	cr.r_width  = cw;
	cr.r_height = ch;

	if (isOpen)
	    SWOpenFrame ();
	else
	    SWCloseFrame ();
	win_setrect (SWframeFd, isOpen ? &or : &cr);
	win_setsavedrect (SWframeFd, isOpen ? &cr : &or);
    }
}

hidden
SWGetFrameShape (s, maxlen)
char *s;
int maxlen;
{
    Rect or;	    /* open rect */
    Rect cr;	    /* closed rect */
    int isOpen;

#ifdef lint
    maxlen = maxlen;
#endif

    if (SWframeFd < 0)
	return;
    SWFrameIsOpen (&isOpen);
    win_getrect (SWframeFd, isOpen ? &or : &cr);
    win_getsavedrect (SWframeFd, isOpen ? &cr : &or);

    Sprintf (s, "%d  %d %d %d %d  %d %d %d %d",
		isOpen,
		or.r_left, or.r_top, or.r_width, or.r_height,
		cr.r_left, cr.r_top, cr.r_width, cr.r_height
    );
}

hidden
SWCloseFrame ()
{
    if (SWframeFd < 0)
	return;
    if (wmgr_iswindowopen (SWframeFd))
	wmgr_close (SWframeFd, SWrootFd);
}

hidden
SWOpenFrame ()
{
    if (SWframeFd < 0)
	return;
    if (!wmgr_iswindowopen (SWframeFd))
	wmgr_open (SWframeFd, SWrootFd);
}

hidden
SWFrameIsOpen (open)
int *open;
{
    *open = SWframeFd >= 0 ? wmgr_iswindowopen (SWframeFd) : TRUE;
}

hidden
SWFrameToBottom ()
{
    if (SWframeFd < 0)
	return;
    wmgr_bottom (SWframeFd, SWrootFd);
}

hidden
SWFrameToTop ()
{
    if (SWframeFd < 0)
	return;
    wmgr_top (SWframeFd, SWrootFd);
}


#endif /* SUNTOOLS */

#if MENU
/***********************************************************************\
* 								        *
* 			 SunWindows menu interface		        *
* 								        *
\***********************************************************************/

#define range(v, l, u)	(v >= l && v <= u)
#define MaxItems	35
#define StartStrArgs	 5

/* CopyStrArg copies a string argument passed to the procedure into private
 * storage
 */
hidden char *
CopyStrArg (argn)
int	argn;
{
    register char	*result;

    if (StringArg (argn) == FAIL)
	return (0);
    DoMalloc (result, (char *), ResultLength + 1, return ((char *) NULL),
		"CopyStrArg");
    Bcopy (ResultString, result, ResultLength);
    result[ResultLength] = '\0';
    return (result);
}

hidden WiredFunction
WMenu ()
{
    register int	x,
			y,
			i,
			button;
    struct menu		menu,
			*mp = &menu;
    struct menuitem	items[MaxItems],
			*itemp = &items[0];
    struct inputevent	event,
			*ep = &event;

    /* Set up menu: insert header string and point to items. */
    menu.m_imagetype = MENU_IMAGESTRING;
    menu.m_imagedata = CopyStrArg (1);
    menu.m_items = itemp;
    menu.m_next = 0;
    menu.m_data = 0;

    /* Fake an input event based on the parameters */
    x = NumericArg (EI.Nis);
    y = NumericArg (EI.Nis);
    button = NumericArg (EI.Nis);
    if (! range (button, 1, 3)) {
	errorstr ("Bad button value");
    }
    event_id (ep) = BUT (button);
    event_x (ep)  = CtoSX (x-1);    /* convert from char pos to pixel pos */
    event_y (ep)  = CtoSY (y-1);

    /* Get menu items and store in item array. */
    i = 1;
    while (! Emacs_Err && ArgsAreLeft () &&
			ArgNum < MaxItems+StartStrArgs) {
	itemp->mi_imagetype = MENU_IMAGESTRING;
	itemp->mi_imagedata = CopyStrArg (ArgNum);
	itemp->mi_data = (caddr_t) i++;	    /* ugly cast! */
	itemp++;
    }
    if (Emacs_Err)
	return (0);

    /* Bring up menu. */
    menu.m_itemcount = ArgNum - StartStrArgs;
    itemp = (struct menuitem *) menu_display (&mp, ep, SWclientFd);

    /* Return selected item */
    if (itemp) {
	MenuSelectionNumber = (int) itemp->mi_data;
	SetResultString (itemp->mi_imagedata, FREE);
    }
    else {
	MenuSelectionNumber = 0;
	SetResultString ("", NOFREE);
    }

    /* Free private string storage. */
    DoFree (menu.m_imagedata, "Menu");
    x = menu.m_itemcount;
    while (0 < x--)
	if (itemp != &items[x])
	    DoFree (items[x].mi_imagedata, "Menu");

    return (0);
}
#endif /* MENU */

/* SWDefSyms makes symbols accessible through the extension language.  This is
 * called by emacs.c$DefWiredSymbols.  It may be called more than once per
 * session, because the session may be re-attached or reanimated after being
 * dumped.
 */
hidden
SWDefSyms ()
{
    static BeenHere;	    /* only do this once! */

    if (BeenHere)
	return;
    BeenHere = TRUE;

#   if MENU

    DefIntVar("sun-menu-selection-number", &MenuSelectionNumber);

    DefOperator ("sun-menu",		WMenu);

#   endif


#   if SELECTION

    DefOperator ("sun-get-selection",	WGetSelection);
    DefOperator ("sun-set-selection",	WSetSelection);

#   endif


#  ifdef SUN_LINKSVC
   
    DefOperator ("sun-goto-next-link",     WGotoNextLink);
    DefOperator ("sun-goto-previous-link", WGotoPrevLink);
    DefOperator ("sun-show-links",         WShowLinks);
    DefOperator ("sun-show-all-links",     WShowAllLinks);
    DefOperator ("sun-hide-links",         WHideLinks);
    DefOperator ("sun-hide-all-links",     WHideAllLinks);
    DefOperator ("set-selection-at-dot",   WSetSelectionAtDot);

#   endif
    
#   if SUNTOOLS

    DefOperator ("make-fullsize",	WMakeFullsize);
    DefOperator ("make-midsize",	WMakeMidsize);

#   endif
}

/***************************************************************************\
* 									    *
* 				Driver setup				    *
* 									    *
\***************************************************************************/

visible int
TrmSun ()
{
    if (TTdspIsBitmap == FALSE)    /* if Trm.c forces non-use of bitmap */
	return (FAIL);		 /* use the full-screen driver */

    if (TTdspIsBitmap == DONTCARE)
        if (!SWGetTermDeviceName ())
	    return (FAIL);

    TTdriverName		= "TrmSun (SunWindows bitmap driver)";

    SWkbdOutFd			= FAIL;	    /* so SWbeep will set it later */

    TTsingleFrame		= TRUE;
    TTdspIsBitmap		= TRUE;
    TTkbdIsTty			= FALSE;   /* tell Emacs that we are not using
					    * the controlling terminal for
					    * input, so it needn't set its tty
					    * modes.
					    */
    TTHasMeta			= TRUE;

    /* set screen length & width arbitrarily; init routine will fix them
     */
    TTColumns = TTLines = 40;

#if INSDELLINES
    TTILpf			= 5.0;
    TTILov			= 10;
    TTILnpf			= 0.0;
    TTILnov			= 0;
    TTDLpf			= 5.0;
    TTDLov			= 10;
    TTDLnpf			= 0.0;
    TTDLnov			= 0;
#endif

    SetTT (t_DefSyms,		SWDefSyms);

    SetTT (t_reset,		SWreset);
    SetTT (t_UpdateBegin,	SWUpdateBegin);
    SetTT (t_UpdateEnd,		SWUpdateEnd);
    SetTT (t_UpdateFrame,	SWUpdateFrame);
    SetTT (t_OpenFont,		SWOpenFont);
    SetTT (t_CloseFont,		SWCloseFont);
    SetTT (t_SetFrameFont,	SWSetFrameFont);
    SetTT (t_SetMouseCursor,	SWMouseCursor);
    SetTT (t_MouseCursorToXY,	SWMouseCursorToXY);
    SetTT (t_flash,		SWflash);
    SetTT (t_beep,		SWbeep);
    SetTT (t_tone,		SWtone);

    SetTT (t_GetEvent,		SWGetEvent);
    SetTT (t_CommandEventPending, SWCommandEventPending);
    SetTT (t_BufEventPending,	SWBufEventPending);

    SetTT (t_CreateTrm,		SWCreateTrm);
    SetTT (t_DestroyTrm,	SWDestroyTrm);
    SetTT (t_SwitchTrm,		SWSwitchTrm);
    SetTT (t_ResumeTrm,		SWResumeTrm);
    SetTT (t_SuspendTrm,	SWSuspendTrm);
    SetTT (t_FlushOutput,	NoOperation);
    SetTT (t_putc,		NoOperation);

    SetTT (t_CreateFrame,	SWCreateFrame);
    SetTT (t_DestroyFrame,	SWDestroyFrame);
    SetTT (t_SwitchFrame,	SWSwitchFrame);
    SetTT (t_ResumeFrame,	SWResumeFrame);
    SetTT (t_SuspendFrame,	SWSuspendFrame);

#if SUNTOOLS && FRAMEMGR
    SetTT (t_SetFrameLocation,		SWSetFrameLocation);
    SetTT (t_GetFrameLocation,		SWGetFrameLocation);
    SetTT (t_SetFrameSize,		SWSetFrameSize);
    SetTT (t_GetFrameSize,		SWGetFrameSize);
    SetTT (t_SetFrameClientSize,	SWSetFrameClientSize);
    SetTT (t_GetFrameClientSize,	SWGetFrameClientSize);

    SetTT (t_SetFrameShape,	SWSetFrameShape);
    SetTT (t_GetFrameShape,	SWGetFrameShape);

#if 0	    /* how to do these? */
    SetTT (t_SetFrameLabel,	SWSetFrameLabel);
    SetTT (t_GetFrameLabel,	SWGetFrameLabel);
    SetTT (t_SetIconImage,	SWSetIconImage);
    SetTT (t_GetIconImage,	SWGetIconImage);
    SetTT (t_SetIconLabel,	SWSetIconLabel);
    SetTT (t_GetIconLabel,	SWGetIconLabel);
#endif

    SetTT (t_CloseFrame,	SWCloseFrame);
    SetTT (t_OpenFrame,		SWOpenFrame);
    SetTT (t_FrameIsOpen,	SWFrameIsOpen);
    SetTT (t_FrameToBottom,	SWFrameToBottom);
    SetTT (t_FrameToTop,	SWFrameToTop);
#endif /* FRAMEMGR */

#if INSDELLINES
    SetTT (t_inslines,		SWinslines);
    SetTT (t_dellines,		SWdellines);
    SetTT (t_SetScrollRegion,	SWSetScrollRegion);
#endif
    SetTT (t_wipeline,		SWwipeline);
    SetTT (t_wipescreen,	SWwipescreen);
    SetTT (t_blanks,		SWblanks);
    SetTT (t_writechars,	SWwritechars);
    SetTT (t_topos,		SWtopos);
    SetTT (t_HLmode,		SWHLmode);

    return (SUCCEED);
}

#endif /* sun */
