/* D.term/TrmPS.c	PS window system driver.
 *
 *              Copyright (c) 1987 UniPress Software
 *
 * This driver works for NeWS.
 * 
 * HISTORY
 *
 *  {4} 18-Oct-87  Mike Gallaher (mg) at unipress
 *	Rewrote to fit new terminal driver protocol in Emacs 2.20,
 *	mostly having to do with new input mechanism and multiple frames.
 *	There's not much of the original code left...
 *
 *  {3} 4-Jun-87  Rehmi Post (rehmi) at unipress
 *	Rewrote display server protocol and much of the the display
 *	server PS code; it now implements Emacs screens as objects of the
 *	class EmacsDisplay, and does its own auto-repeat.
 *
 *  {2} 11-Oct-86  Glenn Skinner (glenn) at ivrel
 *      Added code for font support; made other revisions to fit
 *      it into T2.11.
 *
 *  {1}  2-Jun-86  James Gosling (jag) at norquay
 *      Initially written
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/time.h>

#include "config.h"
#include "defs.h"
#include "messages.h"

/* #define DEBUGSTDERR	TRUE	    /* uncomment to enable debug logging */
#include "debuglog.h"

#include "Trm.h"		/* terminal driver interface definitions */
#include "event.h"		/* for EC_* */
#include "emalloc.h"		/* for DoMalloc, DoFree */

#include "exob.h"		/* for DefOperator */


#ifdef lint
#   define static	/* avoid "defined but not used" on _CPS_xxx arrays */
#endif
#include "psio.h"

#ifdef lint
#   undef static	/* only needed for TrmPS.h */
    /*VARARGS*/
    pprintf( f, s ) PSFILE *f; char *s; {s=s;f=f;}
#endif

#ifndef PSFILE		/* early NeWS */
#   define PSFILE FILE
#   define psio_fileno	fileno
#   define psio_error	ferror
#   define psio_clearerr clearerr
#   define psio_eof	feof
#   define psio_close	fclose
#   define psio_flush	fflush
#endif

#include "TrmPS.h"

#define __PSCTAB__
#include "TrmPScodes.h"

/* Naming conventions used in this driver:
 *
 *	PSxxx	    frame-specific variable
 *	PsXxx	    hidden function installed as a TT handler
 *	Psxxx	    hidden variable installed as a TT instance variable
 *
 */

/***************************************************************************\
*									    *
* 		    Frame and terminal data structures			    *
*									    *
\***************************************************************************/

typedef struct PSFrame {

    FrameIndex	pf_globalFrameID;	/* identifies this frame among all
					 * Frames belonging to all Trms; used
					 * in reporting input events.
					 */
    boolean	pf_damageUnRepaired;	/* the frame has been damaged, but the
					 * client has not repaired it yet.
					 */
    boolean	pf_cursorState;

} PSFrame;

#define PSglobalFrameID		CURPSF	pf_globalFrameID
#define PSdamageUnRepaired	CURPSF  pf_damageUnRepaired
#define PScursorState		CURPSF  pf_cursorState

PSFrame *PScurFrame;
#define CURPSF	PScurFrame->


typedef struct PSTrm {

    boolean	pf_detachHappened;	/* TRUE if server has detached but we
					 * haven't yet decommisioned the Trm
					 * that was connected to it.
					 */
    int		pf_engineType;		/* Type of PS engine we've got */
    int		pf_frameBufferWidth;	/* fb width in its coord system */
    int		pf_frameBufferHeight;	/* fb height in its coord system */

    /* Engine input
     */
    PSFILE     *pf_psoutfile;		/* psfile through which we send
					 * commands to server.
					 */
    PSFILE     *pf_psinfile;		/* psfile through which we read
					 * input from server.
					 */
    int		pf_engineEventType;	/* non-null implies buffer full */
    EngineEvent	pf_engineEvent;
    boolean	pf_commandEventPending;
    int		pf_focusFrame;		/* frame that has input focus */
    int		pf_curFontIndex;	/* index of font whose attributes are
					 * being received from server
					 */

    PSFrame    *pf_frames[MAXPSFRAMES];	/* Here we keep only the addresses of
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
    int		pf_pressed[8];		/* records mouse buttons pressed */
    int		pf_shifts;
    int		pf_button;

} PSTrm;

PSTrm	*PScurTrm;
#define CURPST	PScurTrm->

#define PSdetachHappened	CURPST  pf_detachHappened
#define PSengineType		CURPST  pf_engineType
#define PSframeBufferWidth	CURPST  pf_frameBufferWidth
#define PSframeBufferHeight	CURPST  pf_frameBufferHeight
#define PSpsinfile		CURPST  pf_psinfile
#define PSpsoutfile		CURPST  pf_psoutfile
#define PSengineEventType	CURPST  pf_engineEventType
#define PSengineEvent		CURPST  pf_engineEvent
#define PScommandEventPending	CURPST  pf_commandEventPending
#define PSfocusFrame		CURPST	pf_focusFrame
#define PScurFontIndex		CURPST	pf_curFontIndex
#define PSframes		(CURPST	pf_frames)

#define PSpressed		CURPST  pf_pressed
#define PSshifts		CURPST  pf_shifts
#define PSbutton		CURPST  pf_button

#define MarkBufferEmpty()	    PSengineEventType = RSRVD
#define EngEvtInBuffer		    (PSengineEventType != RSRVD)
#define EngEvtInit()		    MarkBufferEmpty()

/***************************************************************************\
* 									    *
* 			       Trm Control				    *
* 									    *
\***************************************************************************/

/* Here we keep only the addresses of the PSTrms we create.  We do no range
 * checking on the Trm indices, assuming instead that the functions that
 * call us will never give us an out-of-range index.
 */
hidden PSTrm *PSTrms[MAXTERMS];

/* PsCreateTrm creates a PSTrm object in this process, and connects to the
 * display server and creates the server half of the PSTrm object.  Returns
 * the index of the PSTrm, which may be passed to PSSwitchTrm, PSSuspendTrm,
 * et al.  Returns FAIL if it could not be created.
 */
hidden success
PsCreateTrm (ti)
TrmIndex ti;
{
    if (PSTrms[ti])
	return (ti);

    DoMalloc (PScurTrm, (PSTrm *), sizeof(PSTrm), return (FAIL),
	      "PSCreateTrm");
    PSTrms[ti] = PScurTrm;

    PSpsinfile		= NULL;
    PSpsoutfile		= NULL;
    PSdetachHappened	= FALSE;
    PScommandEventPending = FALSE;
    PSfocusFrame	= 0;
    PSshifts		= 0;
    PSbutton		= 0;
    Bzero (PSframes, sizeof (PSframes));
    Bzero (PSpressed, sizeof (PSpressed));
    EngEvtInit ();

    if (ServerConnect () < 0)
	return (FAIL);

    TToutFILE = (FILE *) PostScript;	/* for send-string-to-terminal */
DEBUG ("ps_createtrm ();\n");
    ps_createtrm ();
    return (ti);		/* return FAIL if it didn't work */
}

/* This is called even after the server connection has been aborted
 * (i.e., after the server has exited), leaving the Emacs orphaned.
 */
hidden
PsSwitchTrm (ti)
TrmIndex ti;
{
    PScurTrm = PSTrms[ti];
    PostScript = PSpsoutfile;
    PostScriptInput = PSpsinfile;
}

/* NOTE:  The DestroyTrm method is called after PsSwitchTrm has switched to
 * the proper PSTrm, so PostScript and PostScript input are set properly.
 * 
 * This is called even after the server connection has been aborted
 * (i.e., after the server has exited), leaving the Emacs orphaned.
 */
hidden
PsDestroyTrm (ti)
TrmIndex ti;
{
    register PSTrm *pst = PSTrms[ti];

    ps_close_PostScript ();	    /* This closes both PostScript and
				     * PostScriptInput PSFILEs.
				     */

    DoFree (pst, "PsDestroyTrm");
    PSTrms[ti] = NULL;
}

/* This is called even after the server connection has been aborted
 * (i.e., after the server has exited), leaving the Emacs orphaned.
 */
hidden
PsSuspendTrm (ti)
TrmIndex ti;
{
#ifdef lint
    ti = ti;
#endif
}

hidden
PsResumeTrm (ti)
TrmIndex ti;
{
#ifdef lint
    ti = ti;
#endif
}



/***************************************************************************\
* 									    *
* 			       Frame Control				    *
* 									    *
\***************************************************************************/


/* PsCreateFrame creates a new frame on the current terminal (server).  The
 * argument is the global frame ID that uniquely identifies the frame among
 * all frames in the session, including those on other terminals.  This number
 * is placed in the frame field of the events generated by this frame.
 * Returns a term frame ID which identifies this frame only among the others
 * on this terminal; that number will be used to refer to this frame in calls
 * to PsResumeFrame, PsSwitchFrame, PsSuspendFrame, and PsDestroyFrame.  The
 * global frame ID is assigned by Emacs; the term frame ID is assigned here by
 * us.
 */
hidden TrmFrameIndex
PsCreateFrame (globalID)
FrameIndex globalID;
{
    int fi, serverfi;

    /* Find an unused slot in the frame table and take it over, or raise an
     * error and return if there are no slots left.
     */
    for (fi = 0; fi < MAXPSFRAMES; fi++)
	if (!PSframes[fi])
	    break;
    if (fi >= MAXPSFRAMES)
	return (FAIL);

    DEBUG ("/*before ps_createframe...*/  ");
    ps_createframe (fi /*, &serverfi*/); /* LATER: this might set serverfi */
    serverfi = fi;
    DEBUG3 ("ps_createframe (%d, &i); /* => %d */\n",
	    fi, serverfi);

    if (serverfi < 0)
	return (FAIL);

    DoMalloc (PScurFrame, (PSFrame *), sizeof(PSFrame), return (FAIL),
	      "PSCreateFrame");

    PSframes[serverfi] = PScurFrame;

    PSglobalFrameID	= globalID;
    PSdamageUnRepaired	= FALSE;

    return (serverfi);
}

/* This is called even after the server connection has been aborted
 * (i.e., after the server has exited), leaving the Emacs orphaned.
 */
hidden
PsSwitchFrame (fi)
FrameIndex fi;
{
    if (!PSdetachHappened) {
	DEBUG2 ("ps_switchframe (%d);\n", fi);
	ps_switchframe (fi);
/* #ifdef INCREDIBLE_FLUSHING */
	PsFlushOutput ();
/* #endif */
    }
    PScurFrame = PSframes[fi];
}

/* This is called even after the server connection has been aborted
 * (i.e., after the server has exited), leaving the Emacs orphaned.
 */
hidden
PsDestroyFrame (fi)
FrameIndex fi;
{
    if (!PSdetachHappened) {
	DEBUG2 ("ps_destroyframe (%d);\n", fi);
	ps_destroyframe (fi);
	PsFlushOutput ();
    }

    DoFree (PSframes[fi], "PsDestroyFrame");
    PSframes[fi] = NULL;
}

/* This is called even after the server connection has been aborted
 * (i.e., after the server has exited), leaving the Emacs orphaned.
 */
hidden
PsSuspendFrame (fi)
FrameIndex fi;
{
    if (!PSdetachHappened) {
	DEBUG2 ("ps_suspendframe (%d);\n", fi);
	ps_suspendframe (fi);
#ifdef INCREDIBLE_FLUSHING
	PsFlushOutput ();
#endif
    }
}

hidden
PsResumeFrame (fi)
FrameIndex fi;
{
    DFinhibitDisplay = TRUE;
    DEBUG2 ("ps_resumeframe (%d);\n", fi);
    ps_resumeframe (fi);
#ifdef INCREDIBLE_FLUSHING
    PsFlushOutput ();
#endif
}

/* PsUpdateFrame is called upon every frame update.  If it returns FAIL, the
 * default frame update mechanism will be invoked.  If it returns SUCCEED,
 * nothing further will be done to update the frame.
 */
hidden
PsUpdateFrame ()
{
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
PsSetFrameLocation (x, y)
{
    DEBUG3 ("ps_setframelocation (%d, %d);\n", x, y);
    ps_setframelocation (x, y);
}

/**********************************************************************/

hidden
PsSetFrameSize (w, h)
int w, h;
{
    DEBUG3 ("ps_setframesize (%d, %d);\n", w, h);
    ps_setframesize (w, h);
}


/**********************************************************************/

hidden
PsSetFrameClientSize (w, h)
int w, h;
{
    DEBUG3 ("ps_setclientsize (%d, %d);\n", w, h);
    ps_setclientsize (w, h);
}

/**********************************************************************/

hidden
PsOpenFrame ()
{
    DEBUG ("ps_openframe ();\n");
    ps_openframe ();
}

hidden
PsCloseFrame ()
{
    DEBUG ("ps_closeframe ();\n");
    ps_closeframe ();
}

hidden
PsShowFrame ()
{
    DEBUG ("ps_mapframe ();\n");
    ps_mapframe ();
}

hidden
PsHideFrame ()
{
    DEBUG ("ps_unmapframe ();\n");
    ps_unmapframe ();
}


hidden
PsFrameToBottom ()
{
    DEBUG ("ps_frametobottom ();\n");
    ps_frametobottom ();
}

hidden
PsFrameToTop ()
{
    DEBUG ("ps_frametotop ();\n");
    ps_frametotop ();
}


/****************  frame and icon shape, label, image  **************************/

hidden
PsSetFrameDefaultShape (s)
FrameShape *s;
{
    int x, y, w, h;

    if (s && sscanf (s, "%d %d %d %d", &x, &y, &w, &h) == 4) {
	DEBUG5 ("ps_setdefaultframeshape (%d, %d, %d, %d);\n",
		x, y, w, h);
	ps_setdefaultframeshape (x, y, w, h);
    }
}

hidden
PsSetFrameColorScheme (s)
char *s;
{
    DEBUG2 ("ps_setframecolorscheme (%s);\n", s);
    ps_setframecolorscheme (s);
}

hidden
PsSetFrameShape (s)
FrameShape *s;
{
    int x, y, w, h;

    if (s && sscanf (s, "%d %d %d %d", &x, &y, &w, &h) == 4) {
	DEBUG5 ("ps_setframeshape (%d, %d, %d, %d);\n",
		x, y, w, h);
	ps_setframeshape (x, y, w, h);
    }
}

hidden
PsSetFrameLabel (s)
char *s;
{
    DEBUG2 ("ps_setframelabel (\"%s\");\n", s);
    ps_setframelabel (s);
}

hidden
PsSetIconLabel (s)
char *s;
{
    DEBUG2 ("ps_seticonlabel (\"%s\");\n", s);
    ps_seticonlabel (s);
}

hidden
PsSetIconLocation (x, y)
int x, y;
{
    DEBUG3 ("ps_seticonlocation (%d, %d);\n", x, y);
    ps_seticonlocation (x, y);
}

hidden
PsSetIconImage (s)
char *s;
{
    DEBUG2 ("ps_seticonimage (\"%s\");\n", s);
    ps_seticonimage (s);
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
    if (PScurTrm)
	PSdetachHappened = TRUE;
}
#endif


/* MayFindServer returns TRUE if we have a chance of connecting to a display
 * server.  When we actually try to connect later, the attempt may still fail.
 */
hidden boolean
MayFindServer ()
{
    extern char *getenv ();
    register char *dsp;

    /* Now try to find a NeWS server. */
    dsp = getenv("NEWSSERVER");

    /* If the terminal type implies that the PS server is to be used, do our
     * best to use the value in TTtermDeviceName for NEWSSERVER.  (That will
     * still fail if it isn't a valid server name.)  Otherwise, use the
     * present value of NEWSSERVER, and record in it TTtermDeviceName.
     */
    if (strcmp (TTtermTypeName, "ps") == SAME ||
	strcmp (TTtermTypeName, "PostScript") == SAME ) {

	static char buf[MAXDSPLINELEN];

	Sprintf (buf, "NEWSSERVER=%s", TTtermDeviceName);
	(void) putenv (buf);
	dsp = TTtermDeviceName;
    } else if (dsp) {
	Strncpy (TTtermDeviceName, dsp, MAXDSPLINELEN);
    }
    if (dsp && *dsp) {
	/* DISPLAY names the PS server we are to use.  Set the terminal type
	 * name to "ps", so that terminal-type-name will return "ps", and so
	 * that the next time we're called (by create-terminal) we will try to
	 * create another PS server connection.
	 */
	Strcpy (TTtermTypeName, "ps");
	return (TRUE);
    }
    return (dsp != NULL);
}


/* ServerConnect opens a connection to the display server.  Returns SUCCEED if
 * it worked, FAIL if not.
 */
hidden success
ServerConnect ()
{
    if (PSpsinfile)
	return (SUCCEED);

    /* If we have no hope of connecting to a display server, return FAIL.
     */
    if (!MayFindServer ())
        return (FAIL);

    PostScript = NULL;
    PostScriptInput = NULL;
    (void) ps_open_PostScript ();
    PSpsinfile = PostScriptInput;
    PSpsoutfile = PostScript;

    if (PSpsinfile == NULL)
	return (FAIL);

#if SIGPIPEHANDLER
    (void) signal (SIGPIPE, sigpipehandler);
#endif

    ps_lite ();

    {
	int i = 0;
	char *initfn = getenv ("PRESENTATION");
	
	if (initfn) {
	    ps_runfile (&i, initfn);	/* tell server to run this file */
	    if (i)
		Printf ("Loaded %s into display server\r\n", initfn);
	    else
		Printf ("Encountered an error loading %s into display server\r\n",
		        initfn);
	} else {			/* if no file, and wrong version */
	    ps_versionok (&i);
	    if (i)
		Printf ("Server has already loaded the proper PS code\r\n");
	}

	/* i is zero if PRESENTATION was not set, or if the file was not
	 * found or incurred an error, or if the compiled-in PS code is a
         * different version than what is already loaded in the server, or
	 * if the server doesn't have the Emacs PS code loaded at all.
	 */
	if (! i) {			/* if no file, or wrong version */
	    ps_presentation_code ();	/* then teach it how to be an Emacs
					 * presentation engine this way
					 */
	    Printf ("Loaded compiled-in PS code into display server\r\n");
	}
	Fflush (stdout);
    }
    /* init server connection and get engine type */

    ps_initialize (&PSengineType, &PSframeBufferWidth, &PSframeBufferHeight);

    TTkbdIsTty = FALSE;
    TTinStream = psio_fileno (PSpsinfile);
#ifdef SIOCSPGRP
    {
	int pgrp = getpid ();

	(void) setpgrp (0, pgrp);
	(void) ioctl (TTinStream, SIOCSPGRP, &pgrp);
    }
#endif
    return (SUCCEED);
}



/****************************************************************************\
*									     *
*			Character and Screen dimensions			     *
*									     *
\****************************************************************************/

/* Char size to screen unit size
 */
#define SCtoSX(cx)        cx
#define SCtoSY(cy)        cy

/* Screen-unit size (dimensions) to character dimensions
 */
#define SStoCX(sx)	  sx
#define SStoCY(sy)	  sy

/* Char position to screen unit position (of bottom left of char)
 */
#define PCtoSX(cx)        cx
#define PCtoSY(cy)        cy


/***********************************************************************\
*									*
*	  PSBufferedEventPending and PsCommandEventPending		*
*									*
\***********************************************************************/


/* PsBufferedEventsPending returns nonzero if there are any events (including
 * mouse motions) that have been read from the engine into the driver's input
 * buffer.  These events will be read by the next call to PsGetEvent.  When
 * either PsBufferedEventsPending or AwaitEvent (which uses select(2) on bsd
 * Unix) claims that there are such events pending, the event dispatcher
 * (event.c) will call PsGetEvent to read them.
 */
hidden int
PsBufferedEventPending ()
{
    int rv = EngEvtInBuffer || PSdetachHappened;
    /*DEBUG2 ("BufEventPend = %d\n", rv);*/

    if (!rv)
	PsFlushOutput ();

    return (rv);
}

/* PsCommandEventPending returns nonzero if there are command (non-motion)
 * events waiting to be read by PsGetEvent.  This will inhibit the updating of
 * the display, until the pending input has been read by PsGetEvent and
 * dispatched.
 */
hidden int
PsCommandEventPending ()
{
    fillbuffer (FALSE);		    /* don't block if no input available */
    /*DEBUG2 ("CmdEventPend = %d\n", PScommandEventPending);*/
    return (PScommandEventPending);
}

/* fillbuffer reads an event from the engine stream into an internal buffer.
 * It sets PScommandEventPending to TRUE if the event is a command
 * (non-motion) event.  If the block argument is true, it will wait for input
 * to become available.  If block is FALSE, it will return immediately.
 * If an error or EOF is detected on the PS input stream, sets
 * PSdetachHappened and PScommandEventPending.
 *
 * Note that fillbuffer and PsGetEvent are the only functions in this module
 * that have knowledge of the conversion from EngineEvents to Emacs
 * InputEvents, including the detection of pending nonmotion input.
 */
hidden
fillbuffer (block)
boolean block;
{
    if (psio_eof (PSpsinfile)
		|| psio_error (PSpsinfile)
		|| psio_error (PSpsoutfile)) {
	PSdetachHappened = TRUE;
	PScommandEventPending = TRUE;
	return;
    }

    if (EngEvtInBuffer || PSdetachHappened)
	return;

    if (!block && !EngineInputAvailable ()) {
	PScommandEventPending = FALSE;
	return;
    } 

    MarkBufferEmpty ();

    if (GetEngineEvent (&PSengineEvent) <= 0) {	    /* if error */
	PSdetachHappened = TRUE;
	PScommandEventPending = TRUE;
	return;
    }

    PSengineEventType = EngEvtType (PSengineEvent);
/*  DEBUG3 (" read %s [%02x]\n", EngEvtName (PSengineEvent), PSengineEvent);/**/

    PScommandEventPending = IsEngEvtCommandType (PSengineEventType);

#if 0
    if (IsEngPendCtl (PSengineEventType))
	MarkBufferEmpty ();	/* we've handled it already */
#endif
}

/* PsGetEvent reads engine events from the engine-to-client stream.  If given
 * a non-NULL InputEvent pointer, it translates that engine input event into
 * the given Emacs InputEvent.
 *
 */
visible
PsGetEvent (ch, evp)
Channel *ch;
InputEvent *evp;
{
#ifdef lint
    ch = ch;
#endif

    fillbuffer (TRUE);		/* block if no input available */

    if (PSdetachHappened) {
	if (psio_error (PSpsinfile) || psio_error (PSpsoutfile)) {
	    psio_clearerr (PSpsinfile);
	    SetEventCode (evp, EC_Error);
	    return (0);
	}
	SetEventCode (evp, EC_Abort);
	return (0);
    }

    SetEventCode (evp, EC_Ignore);

    if (!EngEvtInBuffer)
	return (0);	/* no event was available */

#   define BarfCode(name)  if (NLINT) { \
      Fprintf (stderr, "illegal stream code %02x, type name\n", \
		       PSengineEvent);\
      Fflush (stderr); } else

    switch (PSengineEventType) {
        default:	BarfCode (unknown);		break;
        case RSRVD:	BarfCode (RSRVD);		break;
        case ERROR:	BarfCode (ERROR);		break;
        case NUSED:	BarfCode (NUSED);		break;

	case NODSP:
DEBUG ("/*NODSP*/\n");
	    SetEventCode (evp, EC_InhibitDisplay);	break;

	case ENDSP:
DEBUG ("/*ENDSP*/\n");
	    SetEventCode (evp, EC_EnableDisplay);	break;
	
	case FMRSZ:
	    EngToEmacsWH (&PSengineEvent, evp);
DEBUG3 ("/*FMRSZ: %d %d*/\n", EventWidthOf (evp), EventHeightOf (evp));
	    SetEventCode (evp, EC_FrameResized);	break;

	case FMMOV:
	    EngToEmacsXYLoc (&PSengineEvent, evp);
DEBUG3 ("/*FMMOV: %d %d*/\n", EventXLocOf (evp), EventYLocOf (evp));
	    SetEventCode (evp, EC_FrameMoved);	break;
	
	case ICONMOVED:
	    EngToEmacsXYLoc (&PSengineEvent, evp);
DEBUG3 ("/*ICONMOVED: %d %d*/\n", EventXLocOf (evp), EventYLocOf (evp));
	    SetEventCode (evp, EC_IconMoved);	break;
	
	case FRAME:
	    {
		unsigned char ff;

		GetEngineByte (&ff);
		PSfocusFrame = ff;
DEBUG2 ("/*FRAME: %d*/\n", PSfocusFrame);
	    }
	    break;

	case FMZAP: SetEventCode (evp, EC_DestroyFrame);
DEBUG ("/*FMZAP*/\n");
	    break;
	case FMOPN: SetEventCode (evp, EC_OpenFrame);
DEBUG ("/*FMOPN*/\n");
	    break;
	case FMCLS: SetEventCode (evp, EC_CloseFrame);
DEBUG ("/*FMCLS*/\n");
	    break;
	case FMMAP: SetEventCode (evp, EC_FrameMapped);
DEBUG ("/*FMMAP*/\n");
	    break;
	case FMUNM: SetEventCode (evp, EC_FrameUnmapped);
DEBUG ("/*FMUNM*/\n");
	    break;
	case FMENT: SetEventCode (evp, EC_EnterFrame);
DEBUG ("/*FMENT*/\n");
	    break;
	case FMEXT: SetEventCode (evp, EC_ExitFrame);
DEBUG ("/*FMEXT*/\n");
	    break;

	case FCRSZ:
	    DFinhibitDisplay = TRUE;
	    EngToEmacsWH (&PSengineEvent, evp);
DEBUG3 ("/*FCRSZ: %d %d*/\n", EventWidthOf (evp), EventHeightOf (evp));
	    SetEventCode (evp, EC_FrameClientResized);	break;

	case FCPNT:
DEBUG ("/*FCPNT*/\n");
	    DFinhibitDisplay = FALSE;
	    PSdamageUnRepaired = TRUE;
	    SetEventCode (evp, EC_FullRedisplay);	break;

	case FCDAM:
	    DFinhibitDisplay = FALSE;
	    PSdamageUnRepaired = TRUE;
	    EngToEmacsXYLoc (&PSengineEvent, evp);
	    EngToEmacsWH (&PSengineEvent, evp);
DEBUG5 ("/*FCDAM: %d %d %d %d*/\n", EventXLocOf (evp), EventYLocOf (evp),
				   EventWidthOf (evp), EventHeightOf (evp));
	    SetEventCode (evp, EC_RepairDamage);	break;


	/* This should really post the fontinfo to something in font.c; this
	 * driver really has no business messing with EmacsFont's.
	 */
	case FONTINDEX:
	    {
		unsigned char fi;

		GetEngineByte (&fi);
		PScurFontIndex = fi;
	    }
DEBUG2 ("/*FONTINDEX: %d */\n", PScurFontIndex);
	    break;
	case FONTSIZE:
	    {
		unsigned char fi;

		GetEngineByte (&fi);
		TTfonts[PScurFontIndex]->fn_pointSize = fi;
	    }
DEBUG2 ("/*FONTSIZE: %d */\n", TTfonts[PScurFontIndex]->fn_pointSize);
	    break;
	case FONTWIDTHS:
	    GetEngineString (TTfonts[PScurFontIndex]->fn_charWidths);
DEBUG ("/*FONTWIDTHS*/\n");
	    break;
	case FONTNAME:
	    {
		EmacsFont *fn = TTfonts[PScurFontIndex];

		GetEngineZString (fn->fn_familyName);
		Sprintf (fn->fn_fullName, "%s.%d",
			 fn->fn_familyName, fn->fn_pointSize);
DEBUG2 ("/*FONTNAME: '%s' */\n", TTfonts[PScurFontIndex]->fn_familyName);
	    }
	    break;


	case FRAMELABEL:
	    GetEngineZString (DFframeLabel);  /* zero-terminate the string */
DEBUG2 ("/*FRAMELABEL: '%s' */\n", DFframeLabel);
	    break;
	case ICONLABEL:
	    GetEngineZString (DFiconLabel);    /* zero-terminate the string */
DEBUG2 ("/*ICONLABEL: '%s' */\n", DFiconLabel);
	    break;
	case ICONIMAGE:
	    GetEngineZString (DFiconImage);    /* zero-terminate the string */
DEBUG2 ("/*ICONIMAGE: '%s' */\n", DFiconImage);
	    break;
#if COLOR
	case COLORSCHEME:
	    GetEngineZString (DFcolorScheme);  /* zero-terminate the string */
#endif
DEBUG2 ("/*COLORSCHEME: '%s' */\n", DFcolorScheme);
	    break;

	case BUCKY:	PSshifts = EngEvtBuckyBits (PSengineEvent);	break;

	case ASCII:
	    PSengineEvent = EngEvtAsciiBits (PSengineEvent);
	    if ((PSshifts >> 7) & PC_CTRL)
		PSengineEvent = PSengineEvent & 0x1f;
	    if ((PSshifts >> 7) & PC_META)
		PSengineEvent = PSengineEvent | 0x80;
	    SetEventChar (evp, PSengineEvent & 0xff);
	    break;

	case BUTDN:
	case BUTUP:
	    PSbutton = EngEvtButton (PSengineEvent);
	    SetEventButton (evp, PSbutton);
	    SetEventCtrl (evp, (PSshifts >> 7) & PC_CTRL);
	    SetEventMeta (evp, (PSshifts >> 7) & PC_META);
	    SetEventShift (evp, (PSshifts >> 7) & PC_SHIFT);
	    SetEventDouble (evp, FALSE);
	    EngToEmacsXYLoc (&PSengineEvent, evp);

	    if (PSpressed [PSbutton] = (PSengineEventType == BUTDN))
		SetEventCode (evp, EC_MouseDown);
	    else
		SetEventCode (evp, EC_MouseUp);
	    break;

	case MDRAG:
	    EngToEmacsXYLoc (&PSengineEvent, evp);
	    if (PSpressed [PSbutton])
		SetEventCode (evp, EC_MouseDrag);
	    else
		SetEventCode (evp, EC_MouseMove);
	    break;
    }

    MarkBufferEmpty ();

    /* If the event is from a now-dead frame (this can happen just after a
     * frame has been deleted), return an Ignore event (the frame field is
     * ignored in such events).  If we were to return the actual event without
     * setting the frame to focusFrame, the event would get sent to whatever
     * frame is now current.  That may be desirable, but for now we'll just
     * ignore ghost events.
     */
    if (!PSframes[PSfocusFrame])
	SetEventCode (evp, EC_Ignore);	/* ignore this event */
    else
	SetEventFrame (evp, PSframes[PSfocusFrame]->pf_globalFrameID);

/*    fillbuffer(FALSE); /* XXX */

    /*DEBUG3 ("returning event %s [%02x]\n",
		EngEvtName (PSengineEvent), PSengineEvent);*/
    return (0);
}


/****************************************************************************\
*									     *
* 				Mouse cursor				     *
*									     *
\****************************************************************************/

/* PsMouseCursorToXY moves the mouse cursor to the given character position.
 */
hidden
PsMouseCursorToXY (x, y)
int	x, y;
{
    DEBUG3 ("ps_setmouseposition (%d, %d);\n", SCtoSX(x), SCtoSY(y));
    ps_setmouseposition (SCtoSX (x), SCtoSY (y));
    PsFlushOutput ();
}

/* PsSetMouseCursor moves the mouse cursor to the given character position.
 */
hidden
PsSetMouseCursor (ci)
int ci;
{
    DEBUG2 ("ps_setmousecursor (%d);\n", ci);
    ps_setmousecursor (ci);
    PsFlushOutput ();
}


/****************************************************************************\
*									     *
* 				Display font				     *
*									     *
\****************************************************************************/

/* PsOpenFont opens the font named by fontname, if possible.  If given
 * an erroneous name, opens the terminal's default font.
 */
hidden success
PsOpenFont (fn)
EmacsFont *fn;
{
    DEBUG3 ("ps_OpenFont (\"%s\", %d);\n", fn->fn_familyName, fn->fn_pointSize);
    ps_OpenFont (fn->fn_fontIndex, fn->fn_familyName, fn->fn_pointSize);
    PsFlushOutput ();
    return (SUCCEED);
}

/* PsCloseFont closes the given font.
 */
hidden
PsCloseFont (fn)
EmacsFont *fn;
{
    DEBUG2 ("ps_CloseFont (%d);\n",  fn->fn_fontIndex);
    ps_CloseFont (fn->fn_fontIndex);
    PsFlushOutput ();
}

/* PsSetFrameFont switches to the given font.
 */
hidden
PsSetFrameFont (fn)
EmacsFont *fn;
{
    DEBUG2 ("ps_SetFrameFont (%d);\n", fn->fn_fontIndex);
    ps_SetFrameFont (fn->fn_fontIndex);
    PsFlushOutput ();

    /* Set damageUnRepaired so that UpdateBegin will do ps_beginrepair.  The
     * SetFrameFont will cause the server to send us an FCRSZ event with the
     * new size, followed by a FCPNT to update the display.  Set
     * inhibitDisplay to keep DoDsp from updating the client until the FCRSZ
     * and the FCPNT, which re-enables the display, have been processed.
     */
    PSdamageUnRepaired = TRUE;
    DFinhibitDisplay = TRUE;
}


hidden
PsFlash ()
{
    DEBUG ("ps_flash ()\n");
    ps_flash ();
}

hidden
PsBeep ()
{
    DEBUG ("ps_flash ()\n");
    ps_beep ();
#ifdef INCREDIBLE_FLUSHING
    PsFlushOutput ();
#endif
}

hidden
PsTone (on)
boolean on;
{
    DEBUG2 ("ps_tone (%d)\n", on);
    ps_tone (on);
    PsFlushOutput ();
}

/****************************************************************************\
*									     *
* 				Display output				     *
*									     *
\****************************************************************************/

hidden
PsFlushOutput ()
{
    if (PSdetachHappened)		    /* just in case */
	return;
    
    DEBUG ("psio_flush (PSpsoutfile);\n");
    psio_flush (PSpsoutfile);
    if (psio_error (PSpsinfile) || psio_error (PSpsoutfile)) {
	PSdetachHappened = TRUE;
	DEBUG ("PsFlushOutput: Detached!\n");
    }
}

hidden
SetCursor (up)
{
    if (PScursorState != up) {
        PScursorState = up;
        if (up) {
	    char str[10];
	    int len;

            (void) PhysScreenAt (str, &len, TTcurX, TTcurY);
	    DEBUG6 ("ps_CursorShow (\"%.*s\", %d, %d, %d);\n",
		    len, str, len, PCtoSX (TTcurX), PCtoSY (TTcurY));
            ps_CursorShow (str, len, PCtoSX (TTcurX), PCtoSY (TTcurY));
        } else {
	    DEBUG ("ps_CursorHide ();\n");
            ps_CursorHide ();
	}
    }
}


/* With no lines left to move, inserting or deleting lines still blanks
 * the scroll region from curY down, as a terminal does: CalcID inserts at
 * the region's last line and then draws the new line as if on a blank one.
 */
hidden
PsBlankToRegionBottom ()
{
    register int row;

    for (row = curY; row <= TTdesScrRegBottom; row++) {
	DEBUG4 ("ps_blanks (%d, %d, %d);\n",
		PCtoSX (1), PCtoSY (row), SCtoSX (TTColumns));
	ps_blanks (PCtoSX (1), PCtoSY (row), SCtoSX (TTColumns));
    }
}

hidden
PsInslines (n)
register int n;
{
    register int nlines = TTdesScrRegBottom - curY + 1 - n;

    if (nlines <= 0) {
	PsBlankToRegionBottom ();
        return;
    }
    DEBUG4 ("ps_inslines (%d, %d, %d);\n",
	    PCtoSY (curY), SCtoSY (n), SCtoSY (nlines));
    ps_inslines (PCtoSY (curY), SCtoSY (n), SCtoSY (nlines));
}

hidden
PsDellines (n)
register int n;
{
    register int        nlines = TTdesScrRegBottom - curY + 1 - n;

    if (nlines <= 0) {
	PsBlankToRegionBottom ();
        return;
    }
    DEBUG4 ("ps_dellines (%d, %d, %d);\n",
	    PCtoSY (curY), SCtoSY (n), SCtoSY (nlines));
    ps_dellines (PCtoSY (curY), SCtoSY (n), SCtoSY (nlines));
}

hidden success
PsSetScrollRegion (n)
int n;
{
    TTdesScrRegBottom = (n <= 0) ? TTLines : n;
    return (SUCCEED);
}

hidden
PsUpdateBegin ()
{
    if (PSdamageUnRepaired) {
	DEBUG ("ps_beginrepair ();\n");
        ps_beginrepair ();
    }
    SetCursor (0);
}

hidden
PsUpdateEnd ()
{
    SetCursor (1);
    if (PSdamageUnRepaired) {
	DEBUG ("ps_endrepair ();\n");
        ps_endrepair ();
#ifdef INCREDIBLE_FLUSHING
	PsFlushOutput ();
#endif
        PSdamageUnRepaired = FALSE;
    }
}


hidden
PsHLmode (on)
{
    if (CurHL != on) {
        CurHL = on;
        if (on) {
	    DEBUG ("ps_setHL1 ();\n");
            ps_setHL1 ();
	} else {
	    DEBUG ("ps_setHL0 ();\n");
            ps_setHL0 ();
	}
    }
}

hidden
PsWritechars (start, end, OldLen)
register char       *start, *end;
int     OldLen;		    /* The old length of the current line */
{
    register int        len, erlen;

    if ((len = end - start + 1) > 0) {
        if (FALSE && CurHL)
	    erlen = len;
	else if ((erlen = OldLen + 1 - curX) > 0)
	    erlen = MIN (erlen, len);

	if (erlen >= 0) {
	    DEBUG4 ("ps_blanks (%d, %d, %d);\n",
		    PCtoSX (curX), PCtoSY (curY), SCtoSX (erlen));
	    ps_blanks (PCtoSX (curX), PCtoSY (curY), SCtoSX (erlen));
	}

	DEBUG6 ("ps_writechars (%d, %d, \"%.*s\", %d);\n",
		PCtoSX (curX), PCtoSY (curY), len, start, len);
        ps_writechars (PCtoSX (curX), PCtoSY (curY), start, len);
        curX += len;
    }
}

hidden
PsBlanks (n)
int n;
{
    DEBUG4 ("ps_blanks (%d, %d, %d);\n",
	    PCtoSX (curX), PCtoSY (curY), SCtoSX (n));
    ps_blanks (PCtoSX (curX), PCtoSY (curY), SCtoSX (n));
    curX += n;
}

hidden
PsTopos (row, column)
register    row, column;
{
    curX = column;
    curY = row;
}

hidden
PsReset ()
{
    PsWipeScreen ();
}

hidden
PsWipeScreen ()
{
    TTcurX = 0;
    TTcurY = 0;
    DEBUG ("ps_wipescreen ();\n");
    ps_wipescreen ();
    PScursorState = 0;
}

/* ARGSUSED */
hidden
PsWipeLine (oldHL, OldWidth)
{
/*  register    n = (CurHL || oldHL ? TTColumns : OldWidth) + 1 - curX;*/
/*  register    n = OldWidth + 1 - curX; */
    register    n = OldWidth;

    if (n > 0) {
	DEBUG4 ("ps_blanks (%d, %d, %d);\n",
		PCtoSX (curX), PCtoSY (curY), SCtoSX (n));
        ps_blanks (PCtoSX (curX), PCtoSY (curY), SCtoSX (n));
    }
}

PSWriteCStr(s, len)
char *s;
int len;
{
    if (TToutFILE)
	(void) psio_write (s, sizeof (*s), len, TToutFILE);    
}

/***************************************************************************\
* 									    *
* 			      Wired Functions				    *
* 									    *
\***************************************************************************/

hidden WiredFunction
WPsPaintFrame ()
{
    DEBUG ("ps_paintframe ();\n");
    ps_paintframe ();
    return (0);
}

hidden WiredFunction
WPsEngineType ()
{
    SetResultInteger (PSengineType);
    return (0);
}

hidden WiredFunction
WPsFrameBufferWidth ()
{
    SetResultInteger (PSframeBufferWidth);
    return (0);
}

hidden WiredFunction
WPsFrameBufferHeight ()
{
    SetResultInteger (PSframeBufferHeight);
    return (0);
}

hidden WiredFunction
WPsSendCPSString ()
{
    extern char *GetCStr ();
    int	len;
    char *s;

    if (s = GetCStr (&len, ": send-cps-string "))
    	pprintf(PSpsoutfile, "%*s", 3, len, s);

    VoidResult ();
    return (0);
}

/* PsDefSyms makes symbols accessible through the extension language.
 */
PsDefSyms ()
{
    static boolean      BeenHere;

    if (BeenHere)
	return;

    BeenHere = TRUE;	    /* avoid "may be used before set" */

    DefOperator ("paint-frame",		WPsPaintFrame);
    DefOperator ("ps-engine-type",	WPsEngineType);
    DefOperator ("framebuffer-width",	WPsFrameBufferWidth);
    DefOperator ("framebuffer-height",	WPsFrameBufferHeight);
    DefOperator ("send-cps-string",	WPsSendCPSString);
}

/***********************************************************************\
* 								        *
* 			   Driver setup function		        *
* 								        *
\***********************************************************************/

visible
TrmPS ()
{
    /* if Trm.c$ChooseDriver has decided to use a character terminal rather
     * than a bitmap display, it will have set DspIsBitmap to FALSE.  Since
     * we're a well-behaved bitmap driver, we'll respect its wishes.
     */
    if (TTdspIsBitmap == FALSE)
        return (FAIL);

    /* If we have no hope of connecting to a display server, return FAIL.
     */
    if (!MayFindServer ())
	return (FAIL);

    TTdspIsBitmap = TRUE;

    TTdriverName		= "TrmPS (PS presentation driver)";
    TTsupfile			= "NeWS.ml";
    TTsingleFrame		= FALSE;

    TTILpf			= 5;
    TTILov 			= 10;
    TTDLpf			= 5;
    TTDLov			= 10;

    TTICmf 			= MissingFeature;
    TTICov 			= MissingFeature;
    TTDCmf 			= MissingFeature;
    TTDCov 			= MissingFeature;

    SetTT (t_DefSyms,			PsDefSyms);

    SetTT (t_CreateTrm,			PsCreateTrm);
    SetTT (t_DestroyTrm,		PsDestroyTrm);
    SetTT (t_SwitchTrm,			PsSwitchTrm);
    SetTT (t_ResumeTrm,			PsResumeTrm);
    SetTT (t_SuspendTrm,		PsSuspendTrm);

    SetTT (t_CreateFrame,		PsCreateFrame);
    SetTT (t_DestroyFrame,		PsDestroyFrame);
    SetTT (t_SwitchFrame,		PsSwitchFrame);
    SetTT (t_ResumeFrame,		PsResumeFrame);
    SetTT (t_SuspendFrame,		PsSuspendFrame);
    SetTT (t_UpdateFrame,		PsUpdateFrame);

#if FRAMEMGR

    SetTT (t_SetFrameLocation,		PsSetFrameLocation);
    SetTT (t_SetFrameSize,		PsSetFrameSize);
    SetTT (t_SetFrameClientSize,	PsSetFrameClientSize);

    SetTT (t_CloseFrame,		PsCloseFrame);
    SetTT (t_OpenFrame,			PsOpenFrame);
    SetTT (t_ShowFrame,			PsShowFrame);
    SetTT (t_HideFrame,			PsHideFrame);
    SetTT (t_FrameToBottom,		PsFrameToBottom);
    SetTT (t_FrameToTop,		PsFrameToTop);

#if COLOR
    SetTT (t_SetColorScheme,		PsSetFrameColorScheme);
#endif
    SetTT (t_SetFrameDefaultShape,	PsSetFrameDefaultShape);
    SetTT (t_SetFrameShape,		PsSetFrameShape);
    SetTT (t_SetFrameLabel,		PsSetFrameLabel);
    SetTT (t_SetIconImage,		PsSetIconImage);
    SetTT (t_SetIconLabel,		PsSetIconLabel);
    SetTT (t_SetIconLocation,		PsSetIconLocation);

#endif

    SetTT (t_GetEvent,			PsGetEvent);
    SetTT (t_BufEventPending,		PsBufferedEventPending);
    SetTT (t_CommandEventPending,	PsCommandEventPending);

    SetTT (t_OpenFont,			PsOpenFont);
    SetTT (t_CloseFont,			PsCloseFont);
    SetTT (t_SetFrameFont,		PsSetFrameFont);

    SetTT (t_MouseCursorToXY,		PsMouseCursorToXY);
    SetTT (t_SetMouseCursor,		PsSetMouseCursor);
    SetTT (t_UpdateBegin,		PsUpdateBegin);
    SetTT (t_UpdateEnd,			PsUpdateEnd);
    SetTT (t_reset,			PsReset);

    SetTT (t_HLmode,			PsHLmode);

    SetTT (t_inslines,			PsInslines);
    SetTT (t_dellines,			PsDellines);

    SetTT (t_blanks,			PsBlanks);
    SetTT (t_wipeline,			PsWipeLine);
    SetTT (t_wipescreen,		PsWipeScreen);
    SetTT (t_topos,			PsTopos);
    SetTT (t_writechars,		PsWritechars);
    SetTT (t_flash,			PsFlash);
    SetTT (t_beep,			PsBeep);
    SetTT (t_tone,			PsTone);
    SetTT (t_SetScrollRegion,		PsSetScrollRegion);
    SetTT (t_FlushOutput,		PsFlushOutput);
    SetTT (t_writecstr,			PSWriteCStr);

    return (SUCCEED);
}

