/* DspFrame.c	display frame manager
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *
 * This module handles aspects of frame management common to all types of
 * frames.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#define DFLFRAMELABEL	"UniPress Emacs X2.20"
#define DFLICONLABEL	"Emacs"

/*#define DEBUGSTDERR	TRUE	    /* uncomment to enable debug logging */
#include "debuglog.h"

#include "emalloc.h"

#include "buffer.h"

#include "Trm.h"

#include "DspTextFrame.h"

#include "exob.h"
#include "keyboard.h"		/* NoArg */

#include "Chan.h"		/* StreamPair */

visible DspFrame  *Frames[MAXFRAMES];
visible FrameIndex  numFrames;

visible FrameIndex  curFrameIndex;
visible DspFrame   *curFrame;

/***************************************************************************\
*									    *
* 			     Update current frame			    *
*									    *
\***************************************************************************/

/* DoDsp does an incremental update of the current frame, taking possible
 * shortcuts into account.  It does things applicable to all types of frames
 * and invokes the incremental update function for this class of frame.
 */
visible
DoDsp (SaveMiniBuf)
boolean	SaveMiniBuf;
{
    register DspFrame *df = curFrame;

    df->df_updatePending = TRUE;
    if (DisableAllDisplay)
	return;

    /* If the session has no current terminal, or the current terminal is
     * inactive or has no frames, there is no display frame to update (the
     * current frame is the zombie root textframe).
     */
    if (!IsChanRunning ((Channel *) curTrm) || curTrm->t_numFrames == 0)
	return;

    df->df_updatePending = FALSE;

    if (!IsTrmStarted (curTrm))
	ChanStart ((Channel *) curTrm);

    /* Inform the driver of posted changes to the frame attributes.
     */
    if (df->df_attrsChanged)
	SendChangedAttrs (df);

    /* Give the driver a chance to post changes to the frame attributes.
     * TTUpdateFrame may invoke PostXxx functions to inform Emacs of the
     * actual values of the frame attributes, which may be different from the
     * hoped-for values we may have just tried to set via SendChangedAttrs.
     * If the TTUpdateFrame succeeds, we presume that it did whatever was
     * necessary to update the display, and do nothing further here.  If it
     * fails, we presume that it did nothing to update the display, and update
     * it here.  This is for use by drivers that cannot signal the attribute
     * changes through EC_Xxx events.
     */
    if (TTUpdateFrame () == SUCCEED)
	return;

    /* Don't update the client if the frame is closed.
     */
    if (df->df_inhibitDisplay || !df->df_isOpen)
	return;

    CheckMouseCursor ((InputEvent *) NULL);

    switch (curFrame->df_type) {
	case DF_TEXT:
	    UpdateTextFrame (SaveMiniBuf);
	break;
	case DF_PS:
	
	break;
    }

    /* If an error occurred, error will have left the message in the frame's
     * ministring, so we just displayed it.  Beep now to emphasize the error
     * and reset Emacs_Err now that the error has been reported.
     */
    if (Emacs_Err) {
	(void) WBeep ();
	Emacs_Err = FALSE;
    }
}

/* SendChangedAttrs reports to the terminal driver the frame attributes that
 * have changed since the last update.
 */
hidden
SendChangedAttrs (df)
register DspFrame *df;
{
    register int attrs = df->df_attrsChanged;

#if FRAMEMGR
    if (attrs & FR_CLIENTSIZE)
	TTSetFrameClientSize (df->df_frameClientWidth,
			      df->df_frameClientHeight);
    if (attrs & FR_LABEL)
	TTSetFrameLabel (df->df_frameLabel);
    if (attrs & FR_ICONLABEL)
	TTSetIconLabel (df->df_iconLabel);
    if (attrs & FR_ICONIMAGE)
	TTSetIconImage (df->df_iconImage);
    if (attrs & FR_ICONLOCATION)
	TTSetIconLocation (df->df_iconX, df->df_iconY);
    if (attrs & FR_SIZE)
	TTSetFrameSize (df->df_frameWidth, df->df_frameHeight);
    if (attrs & FR_LOCATION)
	TTSetFrameLocation (df->df_frameX, df->df_frameY);
#if COLOR
    if (attrs & FR_COLORSCHEME)
	TTSetColorScheme (df->df_colorScheme);
#endif

    if (attrs & FR_OPEN) {
	if (df->df_isOpen)
	    TTOpenFrame ();
	else
	    TTCloseFrame ();
    }
    if (attrs & FR_MAPPED) {
	if (df->df_isMapped)
	    TTShowFrame ();
	else
	    TTHideFrame ();
    }
#endif /* FRAMEMGR */

    df->df_attrsChanged = 0;
    TTFlushOutput ();		/* so the changes take effect */
}

/***********************************************************************\
* 								        *
* 		Posting changes to frame attributes		        *
* 								        *
\***********************************************************************/

/* The "Post" methods are invoked either by the event dispatcher in response
 * to an event received on the terminal channel, by the terminal driver itself
 * (e.g., TTUpdateFrame), or by other parts of Emacs (e.g.  WSetFrameSize).
 * These post changes to the frame attributes (size, location, etc.), which
 * will be serviced on the next update (DoDsp).  The remoteKnows argument is
 * TRUE if the remote side already knows about the change and needn't be
 * informed of it.
 */

/* PostFrameClientSize is invoked by the event dispatcher when it receives a
 * "frame client changed size" event.  The dimensions are given in client
 * coordinates (character rows and columns for textframes).  Values may be
 * given as zero to indicate that no change is to take place in that
 * dimension.
 */
visible
PostFrameClientSize (remoteKnows, newwidth, newheight)
boolean remoteKnows;
register int newwidth, newheight;
{
    boolean changed = FALSE;

    if (newwidth >= MaxDspColumns)
	newwidth = MaxDspColumns - 1;
    if (newheight >= MaxDspLines)
	newheight = MaxDspLines - 1;

    if (newheight && newheight != DFframeClientHeight) {
	DFframeClientHeight = newheight;
	changed = TRUE;
    }

    if (newwidth && newwidth != DFframeClientWidth) {
	DFframeClientWidth = newwidth;
	changed = TRUE;
    }

    if (changed) {
	if (!remoteKnows)
	    DFattrsChanged |= FR_CLIENTSIZE;
	DFscreenGarbaged = TRUE;	/* force full repaint */
	switch (DFtype) {
	    case DF_TEXT:
		PostVScreenSize (newwidth, newheight);
		PostWindowSize (newwidth, newheight);
		break;
	    case DF_PS:

	    break;
	}
    }
}

#if FRAMEMGR

/* PostFrameSize is invoked by the event dispatcher when it receives a
 * "frame changed size" event.  Values may be given as zero to indicate that
 * no change is to take place in that dimension.
 */
visible
PostFrameSize (remoteKnows, newwidth, newheight)
boolean remoteKnows;
register int newwidth, newheight;
{
    boolean changed = FALSE;

    if (newheight && newheight != DFframeHeight) {
	DFframeHeight = newheight;
	changed = TRUE;
    }

    if (newwidth && newwidth != DFframeWidth) {
	DFframeWidth = newwidth;
	changed = TRUE;
    }

    if (changed) {
	if (!remoteKnows)
	    DFattrsChanged |= FR_SIZE;
    }
}

/* PostFrameLocation is invoked by the event dispatcher when it receives a
 * "frame moved" event.
 */
visible
PostFrameLocation (remoteKnows, newx, newy)
boolean remoteKnows;
register int newx, newy;
{
    DFframeX = newx;
    DFframeY = newy;
    if (!remoteKnows)
	DFattrsChanged |= FR_LOCATION;
}

/* PostIconLocation is invoked by the event dispatcher when it receives a
 * "icon moved" event.
 */
visible
PostIconLocation (remoteKnows, newx, newy)
boolean remoteKnows;
register int newx, newy;
{
    DFiconX = newx;
    DFiconY = newy;
    if (!remoteKnows)
	DFattrsChanged |= FR_ICONLOCATION;
}

/* PostFrameMapped is invoked by the event dispatcher when it receives a
 * "frame mapped" or a "frame unmapped" event.
 */
visible
PostFrameMapped (remoteKnows, mapped)
boolean remoteKnows, mapped;
{
    if (mapped != DFisMapped) {
	if (!remoteKnows)
	    DFattrsChanged |= FR_MAPPED;
	DFisMapped = mapped;
    }
}

/* PostFrameOpen is invoked by the event dispatcher when it receives a
 * "frame open" or a "frame closed" event.
 */
visible
PostFrameOpen (remoteKnows, open)
boolean remoteKnows, open;
{
    if (open != DFisOpen) {
	if (!remoteKnows)
	    DFattrsChanged |= FR_OPEN;
	DFisOpen = open;
    }
}

/* PostFrameLabel is invoked by the event dispatcher when it receives a
 * "frame label", and by WSetFrameLabel.
 */
visible
PostFrameLabel (remoteKnows, label)
boolean remoteKnows;
char *label;
{
    if (strcmp (label, DFframeLabel) != SAME) {
	if (!remoteKnows)
	    DFattrsChanged |= FR_LABEL;
	strncpy (DFframeLabel, label, MAXLABELLEN);
    }
}

/* PostIconLabel is invoked by the event dispatcher when it receives a
 * "icon label", and by WSetIconLabel.
 */
visible
PostIconLabel (remoteKnows, label)
boolean remoteKnows;
char *label;
{
    if (strcmp (label, DFiconLabel) != SAME) {
	if (!remoteKnows)
	    DFattrsChanged |= FR_ICONLABEL;
	strncpy (DFiconLabel, label, MAXLABELLEN);
    }
}

/* PostIconImage is invoked by the event dispatcher when it receives a
 * "icon image", and by WSetIconImage.
 */
visible
PostIconImage (remoteKnows, image)
boolean remoteKnows;
char *image;
{
    if (strcmp (image, DFiconImage) != SAME) {
	if (!remoteKnows)
	    DFattrsChanged |= FR_ICONIMAGE;
	strncpy (DFiconImage, image, MAXLABELLEN);
    }
}

#endif	/* FRAMEMGR */

#if COLOR
/* PostColorScheme is invoked by the event dispatcher when it receives a
 * "color scheme", and by WSetColorScheme.
 */
visible
PostColorScheme (remoteKnows, scheme)
boolean remoteKnows;
char *scheme;
{
    if (strcmp (scheme, DFcolorScheme) != SAME) {
	if (!remoteKnows)
	    DFattrsChanged |= FR_COLORSCHEME;
	strncpy (DFcolorScheme, scheme, MAXCOLORLEN);
    }
}
#endif	/* COLOR */


/***************************************************************************\
*                                                                           *
* 			Enter/Exit, FocusIn/FocusOut                        *
*                                                                           *
\***************************************************************************/

/* These are not really attributes in the same sense that frame size,
 * location, color scheme, etc are.
 */

PostEnterFrame (remoteKnows)
boolean remoteKnows;
{
    DoDsp (TRUE);
}

PostExitFrame (remoteKnows)
boolean remoteKnows;
{
    /* do nothing for now */
}

/* PostFocusIn is invoked when Emacs detects that a frame has acquired the
 * input focus.  It does so when command key events start coming from it, or
 * when the mouse pointer enters the frame and there is no other focus frame.
 * The "focus frame" is the frame that Emacs considers to be the one that
 * the user is typing into.
 */
PostFocusIn (remoteKnows)
boolean remoteKnows;
{
    TTfocusFrameIndex = curFrameIndex;
    TTFocusIn ();
}

PostFocusOut (remoteKnows)
boolean remoteKnows;
{
    TTfocusFrameIndex = -1;
    TTFocusOut ();
}

/***************************************************************************\
*									    *
* 			   Generic frame methods			    *
*									    *
\***************************************************************************/

/* These do the things appropriate for all frames, mainly dealing with
 * creating and destroying frame objects.  They call upon the methods of the
 * particular subclass of frame.
 */

#define IsValidFrameIndex(fi) \
	((fi) >= 0 && (fi) < MAXFRAMES && Frames[(fi)] != NULL)


hidden	DspFrame   *rootFrame;
hidden	boolean	    rootIsZombie;   /* TRUE if rootFrame is now a zombie */


/* NewFrame creates a frame on the terminal whose index is given.  It returns
 * the global frame index of the newly created frame, or FAIL if the frame
 * could not be created.  If parentTrm is FAIL, creates a zombie frame with
 * no display (i.e., no VScreen or other terminal-related things).  NewFrame
 * is called from the 'new' methods of the frame subclasses, such as
 * NewTextFrame.
 */
visible FrameIndex
NewFrame (parentTrm, type, structsize)
TrmIndex parentTrm;
FrameType type;
int structsize;		    /* size of structure to allocate */
{
    register FrameIndex fi;
    register DspFrame *df;
    FrameIndex oldfi = curFrameIndex;	/* to restore in case of failure */

    /* Find an unused slot in the frame table and take it over, or raise an
     * error and return if there are no slots left.
     */
    for (fi = 0; fi < MAXFRAMES; fi++)
	if (!Frames[fi])
	    break;
    if (fi == MAXFRAMES) {
	errorstr ("Too many frames (max MAXFRAMES )");
	return (FAIL);
    }

    /* If we have created a root previously and it is still a zombie, then
     * take it over and turn it into a real live frame.  Otherwise, allocate a
     * new frame and enter it into the table.
     */
    if (rootFrame && rootIsZombie && type == DF_TEXT) {
	df = curFrame = rootFrame;
	curFrameIndex = fi = 0;
    } else {
	DoMalloc (curFrame, (DspFrame *), structsize, return (NULL),
		  "NewFrame");
	df = curFrame;
	df->df_frameIndex = curFrameIndex   = fi;
	if (fi == 0) {
	    rootFrame = curFrame;   /* we just created the rootFrame */
	    rootIsZombie = TRUE;    /* which is initially a zombie */
	}
	Frames[fi]	= curFrame;
	numFrames++;
    }

    /* TTCreateFrame may modify these if it wants to.
     */
    df->df_type		    = type;
    df->df_buffer	    = bf_cur;
    df->df_inhibitDisplay   = FALSE;
    df->df_attrsChanged	    = 0;
    df->df_curFontIndex	    = 0;    /* default font is this Trm's font zero */

#if FRAMEMGR
    df->df_isOpen	    = TRUE; /* assume it's initially open */
    df->df_isMapped	    = TRUE; /* assume it's initially mapped */
    df->df_iconImage[0]	    = '\0';
    Strcpy (df->df_frameLabel, DFLFRAMELABEL);
    Strcpy (df->df_iconLabel, DFLICONLABEL);
#endif

    /* If we're creating a non-zombie frame, associate the new frame with a
     * terminal.
     */
    if (parentTrm != FAIL) {
	register Trm *trm = Trms[parentTrm];
	register FrameIndex trmfi;

	trmfi = (*trm->t_CreateFrame) (fi);

	/* If the terminal can't create another frame, undo what we just did
	 * and bail out.
	 */
	if (trmfi < 0) {
	    DoFree (df, "NewFrame");
	    numFrames--;
	    Frames[fi] = NULL;
	    SwitchFrame (oldfi);
	    errorstr ("terminal couldn't create new frame");
	    return (FAIL);
	}
	df->df_trmFrame = trmfi;
	df->df_parentTrm = parentTrm;
	trm->t_frames[trmfi] = fi;
	trm->t_curFrameIndex = fi;
	trm->t_numFrames++;
	rootIsZombie = FALSE;
    }
    return (curFrameIndex);
}

/* DestroyFrame releases storage used by the frame object.  This must be
 * done after SuspendFrame.  NOTE: This cannot assume that the frame to be
 * destroyed is current!  In particular, it must not do SwitchFrame to the
 * doomed frame.  The terminal driver's DestroyFrame function similarly must
 * not make the doomed frame current.
 */
DestroyFrame (fi)
FrameIndex fi;
{
    register DspFrame *df  = Frames[fi];

    if (df == rootFrame && rootIsZombie)
	return;

    /* Make this frame be associated with no buffer, so we won't loop when we
     * delete this frame's minibuffer, if there is one.   Otherwise
     * DelWinAssocWithBuf might try to delete the frame if it finds that it
     * is associated with its own minibuffer.
     */
    df->df_buffer = NULL;

    switch (curFrame->df_type) {
	case DF_TEXT:
	    DestroyTextFrame (fi);
	break;
	case DF_PS:
	
	break;
    }

    if (df->df_parentTrm != FAIL) {
	register Trm *trm = Trms[df->df_parentTrm];

	(*trm->t_DestroyFrame) (df->df_trmFrame);
	trm->t_frames[df->df_trmFrame] = -1;
	trm->t_numFrames--;
    }

    if (df == rootFrame) {	/* don't completely destroy the root frame */
	rootIsZombie = TRUE;
	df->df_parentTrm = FAIL;
#if FRAMEMGR
	df->df_isOpen = FALSE;
#endif
    } else {
	Frames[fi] = NULL;
	DoFree (df, "DestroyFrame");
    }
    if (numFrames > 1)		    /* root frame always exists */
	numFrames--;

    /* Here's where we want to delete the minibuffer.
     */
}

/* SuspendFrame shuts down the given frame so that it may be restarted later
 * by ResumeFrame or destroyed by DestroyFrame.  This first switches to the
 * frame, and leaves the frame current after it is suspended.  Callers must
 * beware to switch to a different frame if they want to get input, etc.
 */
SuspendFrame (fi)
FrameIndex fi;
{
    register DspFrame *df   = Frames[fi];
    register Trm *trm	    = Trms[df->df_parentTrm];

    SwitchFrame (fi);

    if (trm && trm->t_termStarted && !trm->t_termAborted)
	DoDsp (TRUE);			/* final update of modeline, etc. */

    switch (curFrame->df_type) {
	case DF_TEXT:
	    SuspendTextFrame (fi);
	break;
	case DF_PS:
	
	break;
    }
    (*trm->t_SuspendFrame) (df->df_trmFrame);
}

/* ResumeFrame starts the given frame, either after it has been newly created
 * or suspended.
 */
ResumeFrame (fi)
FrameIndex fi;
{
    register DspFrame *df = Frames[fi];
    register Trm *trm	  = Trms[df->df_parentTrm];

    SwitchFrame (fi);

    df->df_screenGarbaged = TRUE;   /* Force the screen to be refreshed */
    df->df_curMouseCursor = -1;	    /* this forces SetMouseCursor to set
				     * the initial cursor
				     */
    (*trm->t_ResumeFrame) (df->df_trmFrame);

#if COLOR
    df->df_curColor = df->df_normalColor;	/* initial character color */
    df->df_curStripeColor = df->df_blankColor;	/* and stripe color */
#endif

    SetMouseCursor (0);

    /* LATER:  this will cause the mouse cursor to jump; it would be better to
     * ask where the mouse is now and set these accordingly.
     */
    df->df_mouseFrameX = 1;
    df->df_mouseFrameY = 1;

    switch (df->df_type) {
	case DF_TEXT:
	    ResumeTextFrame (fi);
	break;
	case DF_PS:
	
	break;
    }
}

/* SwitchFrame makes the frame whose global frame index is given be the
 * current frame.  Its parent terminal becomes the current terminal.  The
 * frame's current window becomes the current window, and that window's
 * buffer becomes the current buffer.  The frame's current font becomes the
 * current font.  If given an invalid frame index, SwitchFrame does nothing.
 */
visible
SwitchFrame (fi)
FrameIndex fi;
{
    if (fi >= 0 && fi < MAXFRAMES && fi != curFrameIndex) {
	register DspFrame *df = Frames[fi];

	if (!df)
	    return;

	curFrameIndex = fi;
	curFrame = df;

	/* If the frame we are switching to is not the zombie root frame, make
	 * its terminal be current.  If it is the zombie root, make no
	 * terminal current.
	 */
	if (df->df_parentTrm != FAIL) {
	    register Trm *trm = Trms[df->df_parentTrm];
	    SwitchTrm (trm);
	    (*trm->t_SwitchFrame) (df->df_trmFrame);
#if COLOR
	    TTSetColor (DFcurColor);
#endif
	    trm->t_curFrameIndex = fi;
	} else {
	    curTrmIndex = FAIL;
	    curTrm = NULL;
	}
	SetFrameFont (df->df_curFontIndex);
	switch (df->df_type) {
	    case DF_TEXT:
		SwitchTextFrame (fi); /* do the text frame-specific things */
	    break;
	}
    }
}

/* DeleteFrame suspends and destroys the given frame.  It reverts to the frame
 * that was current when it was invoked, or to the next frame if the current
 * frame was the one that got deleted.  This may be invoked at anytime by
 * anything that wants to take down a frame.
 *
 * When asked to delete the last frame, we could do one of the following:
 *  - refuse to do it; let them use delete-terminal instead
 *  - automatically delete the terminal
 *  - leave the terminal but make no terminal current (SwitchTrm (NULL))
 *  - leave the terminal but make the frame update code realize there are no
 *    frames.
 */
visible
DeleteFrame (fi)
FrameIndex fi;
{
    FrameIndex oldfi	    = curFrameIndex;

    /* Bad things happen if we delete frame zero, even though they are not
     * supposed to...  the session winds up coredumping some time later.  So
     * we disable it for now until we find out what's happening.
     */
    if (fi == 0)
	return;
    
    if (!IsValidFrameIndex (fi))
	return;
    SuspendFrame (fi);
    DestroyFrame (fi);
    if (fi == oldfi) {
	WPreviousFrame ();
    } else
	SwitchFrame (oldfi);
}

/* StepFrame switches to the next frame in the list of active frames if fwd is
 * TRUE, or to the previous frame if fwd is FALSE.  Ignores closed
 * (iconified) and unmapped (hidden) frames if openOnly is TRUE.
 */
visible
StepFrame (fwd, openOnly)
boolean fwd, openOnly;
{
    register FrameIndex fi, i;
    boolean any = !openOnly;	/* TRUE if we will settle for a closed frame */

    for (;;) {
	i = MAXFRAMES;
	fi = curFrameIndex;
	while (--i >= 0) {
	    if (fwd) {
		if (++fi >= MAXFRAMES)
		    fi = 0;
	    } else {
		if (fi-- <= 0)
		    fi = MAXFRAMES - 1;
	    }
	    if (Frames[fi]) {
		if (any)
		    break;
		if (Frames[fi]->df_isMapped && Frames[fi]->df_isOpen)
		    break;
	    }
	}
	if (i >= 0)		    /* we are done if we found one */
	    break;
	if (openOnly || any)	    /* or if none could be found */
	    break;
	any = TRUE;		    /* if !openOnly, try any frame this time */
    }

    /* Make the root frame be current if no other frame is found.
     */
    curFrameIndex = -1;		/* force SwitchFrame to do something */
    SwitchFrame (i >= 0 ? fi : (FrameIndex) 0);
}

hidden FrameIndex
NewPSFrame (parentTrm)
{
    if (NewFrame (parentTrm, DF_PS, sizeof (DspFrame)) < 0)
	return (FAIL);
    return (curFrameIndex);
}

/***********************************************************************\
* 								        *
* 		     frame control Wired functions			*
* 								        *
\***********************************************************************/

SysIntVar defaultFrameType;	    /* An integer specifying the class that
				     * new frames should be.  DF_TEXT, DF_PS.
				     */

IntFunc (WCurFrame,		curFrameIndex);
IntFunc (WNumFrames,		numFrames);


/* create-frame creates a new frame using the most recently set defaults for
 * the frame shape and placement.  Returns as an extension-language integer
 * the positive index of the new frame, or -1 if the frame could not be
 * created for some reason.
 */
hidden WiredFunction
WCreateFrame ()
{
    if (curTrm) {
	if (TTsingleFrame) {
	    return (WCreateTrm ());
	} else {
	    int fi;

	    switch (defaultFrameType) {
		default:
		case DF_TEXT:	fi = NewTextFrame (curTrmIndex); break;
		case DF_PS:	fi = NewPSFrame (curTrmIndex); break;
	    }
	    if (fi >= 0)
		ResumeFrame (fi);
	    SetResultInteger (fi);
	}
    }
    return (0);
}

hidden WiredFunction
WDeleteFrame ()
{
    if (curTrm) {
	if (TTsingleFrame) {
	    return (WDeleteTrm ());
	} else {
	    int fi = getnum (": delete-frame ");

	    if (!Emacs_Err)
		DeleteFrame (fi);
	}
    }
    return (0);
}

hidden WiredFunction
WSwitchToFrame ()
{
    FrameIndex fi = getnum (": switch-to-frame ");

    if (!Emacs_Err && IsValidFrameIndex (fi)) {
	FrameIndex oldfi = curFrameIndex;

	SwitchFrame (fi);

	if (HasArg (2)) {
	    int rv = WProgN ();
	    SwitchFrame (oldfi);
	    return (rv);
	}
    }
    return (0);
}

hidden WiredFunction
WNextFrame ()
{
    StepFrame (TRUE, TRUE);	/* forward, ignore closed frames */
    return (0);
}

hidden WiredFunction
WPreviousFrame ()
{
    StepFrame (FALSE, TRUE);	/* backward, ignore closed frames */
    return (0);
}


#if FRAMEMGR

hidden WiredFunction
WOpenFrame ()
{
    if (HasArg (1) || interactive) {
	FrameIndex fi = getnumDefault (": open-frame ", curFrameIndex);	    

	if (!Emacs_Err && IsValidFrameIndex (fi)) {

	    FrameIndex oldfi = curFrameIndex;
	    SwitchFrame (fi);

	    PostFrameOpen (FALSE, TRUE);
	    DoDsp (TRUE);

	    SwitchFrame (oldfi);
	}
    } else {
        PostFrameOpen (FALSE, TRUE);
        DoDsp (TRUE);
    }
    return (0);
}

/* Theory to close a specific frame:
    1) accept a frame number
    2) test to see if it is a valid frame number
    3) switch to that frame
    4) close the frame
    5) switch back to the original frame
*/
hidden WiredFunction
WCloseFrame ()
{
    if (TTsingleFrame)
	return (0);
    
    if (HasArg (1) || interactive) {
	FrameIndex fi = getnumDefault (": close-frame ", curFrameIndex);

	if (!Emacs_Err && IsValidFrameIndex (fi)) {

	    FrameIndex oldfi = curFrameIndex;
	    SwitchFrame (fi);

	    PostFrameOpen (FALSE, FALSE);
	    DoDsp (TRUE);

	    SwitchFrame (oldfi);
	}
    } else {
        PostFrameOpen (FALSE, FALSE);
        DoDsp (TRUE);
    }
    return (0);
}

hidden WiredFunction
WFrameIsOpen ()
{
    if (curTrm)
	TTFrameIsOpen (&DFisOpen);
    SetResultInteger (DFisOpen);
    return (0);
}

hidden WiredFunction
WShowFrame ()
{
    if (HasArg (1) || interactive) {
	FrameIndex fi = getnumDefault (": show-frame ", curFrameIndex);	    

	if (!Emacs_Err && IsValidFrameIndex (fi)) {
	    FrameIndex oldfi = curFrameIndex;
	    SwitchFrame (fi);
    
	    PostFrameMapped (FALSE, TRUE);

	    SwitchFrame (oldfi);
	}
    } else {
	PostFrameMapped (FALSE, TRUE);
    }
    return (0);
}

hidden WiredFunction
WHideFrame ()
{
    if (TTsingleFrame)
	return (0);
    if (HasArg (1) || interactive) {
	FrameIndex fi = getnumDefault (": hide-frame ", curFrameIndex);	    

	if (!Emacs_Err && IsValidFrameIndex (fi)) {
	    FrameIndex oldfi = curFrameIndex;
	    SwitchFrame (fi);
    
	    PostFrameMapped (FALSE, FALSE);

	    SwitchFrame (oldfi);
	}
    } else {
	PostFrameMapped (FALSE, FALSE);
    }
    return (0);
}

hidden WiredFunction
WFrameIsVisible ()
{
    SetResultInteger (DFisMapped);
    return (0);
}

hidden WiredFunction
WFrameToBottom ()
{
    if (HasArg (1) || interactive) {
	FrameIndex fi = getnumDefault (": frame-to-bottom ", curFrameIndex); 

	if (!Emacs_Err && IsValidFrameIndex (fi)) {
	    FrameIndex oldfi = curFrameIndex;
	    SwitchFrame (fi);
    
	    if (curTrm)
		TTFrameToBottom ();

	    SwitchFrame (oldfi);
	}
    } else {
	if (curTrm)
	    TTFrameToBottom ();
    }	    
    return (0);
}


hidden WiredFunction
WFrameToTop ()
{
    if (HasArg (1) || interactive) {
	FrameIndex fi = getnumDefault (": frame-to-top ", curFrameIndex); 

	if (!Emacs_Err && IsValidFrameIndex (fi)) {
	    FrameIndex oldfi = curFrameIndex;
	    SwitchFrame (fi);

            if (curTrm)
	        TTFrameToTop ();

	    SwitchFrame (oldfi);
	}
    } else {
        if (curTrm)
	    TTFrameToTop ();
    }
    return (0);
}

hidden WiredFunction
WFrameGrabInputFocus ()
{
    TTFrameGrabInputFocus ();
    return (0);
}

/****************  frame and icon labels, shapes, images  ********************/

/* set-default-frame-shape sets the shape that will be thereafter given to
 * newly created frames.  If the default shape is not set, or is set to a null
 * value (eg all zeros), most drivers will ask the user to shape the frame
 * interactively, perhaps by dragging out its bounding box with the mouse.
 */
hidden WiredFunction
WSetFrameDefaultShape ()
{
    char *s = getstr (FALSE, ": set-frame-default-shape ");

    if (curTrm)
	TTSetFrameDefaultShape (s);
    return (0);
}

hidden WiredFunction
WSetFrameShape ()
{
    char *s = getstr (FALSE, ": set-frame-shape ");

    if (curTrm)
	TTSetFrameShape (s);
    return (0);
}

/* get-frame-shape returns a string that describes the present shape of the
 * current frame.  When the string is passed to set-frame-shape, the frame
 * will be restored to that shape.  The actual contents of the string are not
 * defined.
 */
hidden WiredFunction
WGetFrameShape ()
{
    char *s;

    DoMalloc (s, (FrameShape *), MAXDSPLINELEN, return (0), "WGetFrameShape");
    if (curTrm)
	TTGetFrameShape (s, MAXDSPLINELEN);
    SetResultString (s, FREE);
    return (0);
}

hidden WiredFunction
WSetFrameLabel ()
{
    char *s = getstr (FALSE, ": set-frame-label ");

    if (s)
	PostFrameLabel (FALSE, s);
    return (0);
}

/* get-frame-label returns a string that describes the image now displayed in
 * the current frame's icon.  When the string is passed to set-frame-label,
 * the icon will be restored to that image.  The actual contents of the
 * string are system dependent and are not defined.
 */
hidden WiredFunction
WGetFrameLabel ()
{
    if (curTrm)
	TTGetFrameLabel (DFframeLabel, MAXLABELLEN);
    SetResultString (DFframeLabel, NOFREE);
    return (0);
}

hidden WiredFunction
WSetIconLabel ()
{
    char *s = getstr (FALSE, ": set-icon-label ");

    if (s)
	PostIconLabel (FALSE, s);
    return (0);
}

/* get-icon-label returns a string that describes the label now displayed in
 * the current frame's icon.  When the string is passed to set-icon-label,
 * the icon will be restored to that label.  The actual contents of the
 * string are system dependent and are not defined.
 */
hidden WiredFunction
WGetIconLabel ()
{
    if (curTrm)
	TTGetIconLabel (DFiconLabel, MAXLABELLEN);
    SetResultString (DFiconLabel, NOFREE);
    return (0);
}

hidden WiredFunction
WSetIconImage ()
{
    char *s = getstr (TRUE, ": set-icon-image ");

    if (s)
	PostIconImage (FALSE, s);
    return (0);
}

/* get-icon-image returns a string that describes the image now displayed in
 * the current frame's icon.  When the string is passed to set-icon-image,
 * the icon will be restored to that image.  The actual contents of the
 * string are system dependent and are not defined.
 */
hidden WiredFunction
WGetIconImage ()
{
    if (curTrm)
	TTGetIconImage (DFiconImage, MAXLABELLEN);
    SetResultString (DFiconImage, NOFREE);
    return (0);
}


/**************************  frame geometry	**************************/

hidden WiredFunction
WSetFrameSize ()
{
    int h, w = getnum (": set-frame-size (width) ");

    if (!Emacs_Err) {
	h = getnum (":_height ");
	if (!Emacs_Err)
	    PostFrameSize (FALSE, w, h);
    }
    return (0);
}

hidden WiredFunction
WSetFrameLocation ()
{
    int y, x = getnum (": set-frame-location (x) ");

    if (!Emacs_Err) {
	y = getnum (":_y ");
	if (!Emacs_Err) 
	    PostFrameLocation (FALSE, x, y);
    }
    return (0);
}

hidden WiredFunction
WSetIconLocation ()
{
    int y, x = getnum (": set-icon-location (x) ");

    if (!Emacs_Err) {
	y = getnum (":_y ");
	if (!Emacs_Err) 
	    PostIconLocation (FALSE, x, y);
    }
    return (0);
}

IntFunc (WGetFrameX,	    DFframeX);
IntFunc (WGetFrameY,	    DFframeY);
IntFunc (WGetFrameWidth,    DFframeWidth);
IntFunc (WGetFrameHeight,   DFframeHeight);
IntFunc (WGetIconX,	    DFiconX);
IntFunc (WGetIconY,	    DFiconY);


hidden WiredFunction
WSetFrameClientSize ()
{
    int h, w = getnum (": set-frame-client-size (width) ");

    if (!Emacs_Err) {
	h = getnum (":_height ");
	if (!Emacs_Err)
	    PostFrameClientSize (FALSE, w, h);
    }
    return (0);
}

#endif /* FRAMEMGR */


IntFunc (WGetFrameClientWidth,	    DFframeClientWidth);
IntFunc (WGetFrameClientHeight,	    DFframeClientHeight);


/* WSetFrameType sets the frame type of the current frame to the given index.
 * This affects the view of the object (i.e., the buffer(s) comprising the
 * object) that the frame presents.
 */
hidden WiredFunction
WSetFrameType ()
{
    return (SetIntValue (": set-frame-type ", &DFtype));
}


hidden WiredFunction
WWithUpdateInhibited ()
{
    boolean saveInhibit = DFinhibitDisplay;
    int rv;

    DFinhibitDisplay = TRUE;
    rv = WProgN ();
    DFinhibitDisplay = saveInhibit;
    return (rv);
}

hidden WiredFunction
WSetFrameBuffer ()
{
    char *bufname = getbufname (": set-frame-buffer ", bf_cur->b_name, FALSE);

    if (bufname)
        DFbuffer = FindBf (bufname);
    return (0);
}

hidden WiredFunction
WGetFrameBuffer ()
{
    SetResultString (DFbuffer->b_name, NOFREE);
    return (0);
}
 
/***************************************************************************\
* 									    *
* 			     Color stuff 				    *
* 									    *
\***************************************************************************/

#if COLOR

hidden WiredFunction
WMaxColor ()
{
    return (SetIntValue (": max-color ", &DFmaxColor));
}

hidden WiredFunction
WForegroundColor ()
{
    return (SetIntValue (": foreground-color ", &DFnormalColor));
}

hidden WiredFunction
WBackgroundColor ()
{
    return (SetIntValue (": background-color ", &DFblankColor));
}

hidden WiredFunction
WHighlightForegroundColor ()
{
    return (SetIntValue (": highlight-foreground-color ", &DFhighColor));
}

hidden WiredFunction
WHighlightBackgroundColor ()
{
    return (SetIntValue (": highlight-background-color ", &DFhighStripeColor));
}

hidden WiredFunction
WSetColorScheme ()
{
    char *s = getstr (FALSE, ": set-color-scheme ");

    if (s)
	PostColorScheme (FALSE, s);
    return (0);
}

/* get-color-scheme returns a string that describes the color scheme of the
 * current frame.  When the string is passed to set-color-scheme, the color
 * will be restored as it specifies.  The actual contents of the string are
 * system dependent and are not defined here.
 */
hidden WiredFunction
WGetColorScheme ()
{
    SetResultString (DFcolorScheme, NOFREE);
    return (0);
}

#endif	    /* COLOR */

/***************************************************************************\
*									    *
* 			     Module initialization			    *
*									    *
\***************************************************************************/


/* SymsOfFrame makes symbols accessible through the extension language.
 */
SymsOfFrame ()
{
    defaultFrameType = 0;
    DefIntVar ("default-frame-type",	&defaultFrameType);

    DefOperator ("create-frame",	WCreateFrame);
    DefOperator ("delete-frame",	WDeleteFrame);
    DefOperator ("switch-to-frame",	WSwitchToFrame);
    DefOperator ("current-frame",	WCurFrame);
    DefOperator ("number-of-frames",	WNumFrames);
    DefOperator ("next-frame",		WNextFrame);
    DefOperator ("previous-frame",	WPreviousFrame);

#if FRAMEMGR
    DefOperator ("open-frame",		WOpenFrame);
    DefOperator ("close-frame",		WCloseFrame);
    DefOperator ("frame-is-open",	WFrameIsOpen);

    DefOperator ("show-frame",		WShowFrame);
    DefOperator ("hide-frame",		WHideFrame);
    DefOperator ("frame-is-visible",	WFrameIsVisible);

    DefOperator ("frame-to-bottom",	WFrameToBottom);
    DefOperator ("frame-to-top",	WFrameToTop);
    DefOperator ("frame-grab-input-focus", WFrameGrabInputFocus);

    DefOperator ("set-frame-label",	WSetFrameLabel);
    DefOperator ("get-frame-label",	WGetFrameLabel);
    DefOperator ("set-icon-label",	WSetIconLabel);
    DefOperator ("get-icon-label",	WGetIconLabel);
    DefOperator ("set-icon-image",	WSetIconImage);
    DefOperator ("get-icon-image",	WGetIconImage);

    DefOperator ("set-default-frame-shape", WSetFrameDefaultShape);
    DefOperator ("set-frame-shape",	WSetFrameShape);
    DefOperator ("get-frame-shape",	WGetFrameShape);
    DefOperator ("set-frame-size",	WSetFrameSize);
    DefOperator ("set-frame-location",	WSetFrameLocation);
    DefOperator ("set-icon-location",	WSetIconLocation);

    DefOperator ("get-frame-x",		WGetFrameX);
    DefOperator ("get-frame-y",		WGetFrameY);
    DefOperator ("get-frame-width",	WGetFrameWidth);
    DefOperator ("get-frame-height",	WGetFrameHeight);
    DefOperator ("get-icon-x",		WGetIconX);
    DefOperator ("get-icon-y",		WGetIconY);

    DefOperator ("set-frame-client-size",   WSetFrameClientSize);

#endif /* FRAMEMGR */

#if COLOR
    DefOperator ("max-color",			WMaxColor);
    DefOperator ("foreground-color",		WForegroundColor);
    DefOperator ("background-color",		WBackgroundColor);
    DefOperator ("highlight-foreground-color",	WHighlightForegroundColor);
    DefOperator ("highlight-background-color",	WHighlightBackgroundColor);
    DefOperator ("set-color-scheme",		WSetColorScheme);
    DefOperator ("get-color-scheme",		WGetColorScheme);
#endif

    DefOperator ("get-frame-client-height",	WGetFrameClientHeight);
    DefOperator ("get-frame-client-width",	WGetFrameClientWidth);

    DefOperator ("set-frame-type",		WSetFrameType);
    DefOperator ("with-update-inhibited",	WWithUpdateInhibited);

    DefOperator ("set-frame-buffer",		WSetFrameBuffer);
    DefOperator ("get-frame-buffer",		WGetFrameBuffer);
}

