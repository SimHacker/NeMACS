/* event.h	portable event distributor
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 */

#ifndef EventH

/* SELECT is TRUE if using select(2) to check for input from various sources
 * rather than polling them.
 */
#define SELECT	    HAS_SELECT

/**********************************************************************/

/* EC's 0 to 255 are the character read
 */
#define EC_Null		    -1		/* no event occurred yet */
#define EC_Error	    256		/* error occurred while reading */
#define EC_Timeout	    257		/* timeout occurred */
#define EC_Interrupt	    258		/* interrupt occurred */
#define EC_EOF		    259		/* suggests that Emacs take it down */
#define EC_Abort	    260		/* tells Emacs it's already down */
#define EC_Ignore	    261		/* try reading again */
#define EC_Redisplay	    262		/* restart from DoDsp */
#define EC_FullRedisplay    263
#define EC_RepairDamage     264
#define EC_MouseMove	    265
#define EC_MouseDrag	    266
#define EC_MouseDown	    267
#define EC_MouseUp	    268
#define EC_Key		    269		/* single input key */


#define EC_EnterFrame	    270		/* mouse entered frame */
#define EC_ExitFrame	    271		/* mouse left frame */

#define EC_FocusIn	    272
#define EC_FocusOut	    273

#define EC_OpenFrame	    274		/* frame opened (de-iconified) */
#define EC_CloseFrame	    275		/* frame closed (iconified) */
#define EC_FrameMapped	    276		/* frame mapped (made visible) */
#define EC_FrameUnmapped    277		/* frame unmapped (made invisible) */
#define EC_DestroyFrame	    278		/* frame was destroyed */

#define EC_FrameResized	    279		/* frame changed size */
#define EC_FrameMoved	    280		/* frame changed location */
#define EC_FrameGeometry    281
#define EC_FrameClientResized 282	/* frame client size now */
#define EC_IconMoved	    283		/* icon moved */

#define EC_InhibitDisplay   284
					/* inhibits frame updates until next
					 * EnableDisplay
					 */
#define EC_EnableDisplay    285
					/* enables frame updates after
					 * InhibitDisplay
					 */

/* Channel events.  Track changes made here in the tables in Chan.c.
 */
#define EC_Deferred	    EC_Null
					/* Things that are expected to do
					 * something and return an event (such
					 * as closing a file descriptor and
					 * returning EC_Close) return
					 * EC_Deferred when the thing they did
					 * should not be handled immediately,
					 * but instead will result in an event
					 * being queued later.  For instance,
					 * SysProcSig sends a signal to a
					 * process and returns EC_Deferred;
					 * when the process actually dies, an
					 * EC_ChanSignaled event will be
					 * queued.
					 */
#define EC_ChanBase	    300		/* dummy;marks first chan event code */

#define EC_ChanSuspend	    300
					/* Channel operation temporarily
					 * suspended until the next
					 * EC_ChanResume.
					 */
#define EC_ChanResume	    301
					/* Channel resumed operation after
					 * having been previously suspended.
					 */
#define EC_ChanStart	    302
					/* Channel was just created
					 */
#define EC_ChanClose	    303		/* Entire channel was terminated */

#define EC_ChanSignaled	    304		
					/* Channel received an out-of-band
					 * message (signal)
					 */
#define EC_ChanInDone	    305
					/* Channel read a batch of data into
					 * its internal buffer successfully
					 */
#define EC_ChanOutDone	    306		
					/* output has been sent; no more
					 * remains to be sent.
					 */
#define EC_ChanOutPending   307
					/* output has been sent; more remains
					 * to be sent.
					 */
#define EC_ChanInPending   308
					/* There is input waiting to be read
					 * from the SysStreams into the
					 * channel buffers.
					 */


/* Modifiers field of InputEvent */
#define MOUSE_DOUBLE_MASK	0x40
#define MOUSE_MODELINE_MASK	0x20
#define MOUSE_META_MASK		0x10
#define MOUSE_CTRL_MASK		0x08
#define MOUSE_SHIFT_MASK	0x04
#define MOUSE_BUTTON_MASK	0x03

struct _InputEvent {
    short   Code;		/* event code (EC_Xxx) */
    short   Button;		/* ID number of mouse button */
    short   XLoc;		/* X coord of event (char, not pixel) */
    short   YLoc;		/* Y coord of event (char, not pixel) */
    short   Width;		/* width of damaged region (chars) */
    short   Height;		/* height of damaged region (chars) */
    short   ClientWidth;	/* width in client coordinates (chars) */
    short   ClientHeight;	/* height in client coordinates (chars) */
    short   Modifiers;		/* shift, meta, ctrl */
    short   Frame;		/* FrameIndex of associated frame */
};

#define InputEvent		struct _InputEvent

#define IsNullEvent(evp)	((evp)->Code < 0)
#define IsKeyEvent(evp)		((evp)->Code < 256) && !IsNullEvent (evp)

#define SetEventChar(evp,c)	(evp)->Code	= (0xFF & (c))
#define SetEventCode(evp,c)		(evp)->Code	= (c)
#define SetEventButton(evp,but)		(evp)->Button	= (but)
#define SetEventXLoc(evp,loc)		(evp)->XLoc	= (loc)
#define SetEventYLoc(evp,loc)		(evp)->YLoc	= (loc)
#define SetEventWidth(evp,dim)		(evp)->Width	= (dim)
#define SetEventHeight(evp,dim)		(evp)->Height	= (dim)
#define SetEventClientWidth(evp,dim)	(evp)->ClientWidth = (dim)
#define SetEventClientHeight(evp,dim)	(evp)->ClientHeight = (dim)
#define SetEventFrame(evp,fi)		(evp)->Frame	= (fi)

#define SetEventCtrl(evp,s)	(evp)->Button	|= (s) ? MOUSE_CTRL_MASK:0
#define SetEventMeta(evp,s)	(evp)->Button	|= (s) ? MOUSE_META_MASK:0
#define SetEventShift(evp,s)	(evp)->Button	|= (s) ? MOUSE_SHIFT_MASK:0
#define SetEventDouble(evp,s)	(evp)->Button	|= (s) ? MOUSE_DOUBLE_MASK:0

#define EventCharOf(evp)		(evp)->Code
#define EventCodeOf(evp)		(evp)->Code
#define EventButtonOf(evp)		(evp)->Button
#define EventXLocOf(evp)		(evp)->XLoc
#define EventYLocOf(evp)		(evp)->YLoc
#define EventWidthOf(evp)		(evp)->Width
#define EventHeightOf(evp)		(evp)->Height
#define EventClientWidthOf(evp)		(evp)->ClientWidth
#define EventClientHeightOf(evp)	(evp)->ClientHeight
#define EventFrameOf(evp)		(evp)->Frame

#define EventCtrlOf(evp)	((evp)->Button & MOUSE_CTRL_MASK)
#define EventMetaOf(evp)	((evp)->Button & MOUSE_META_MASK)
#define EventShiftOf(evp)	((evp)->Button & MOUSE_SHIFT_MASK)
#define EventDoubleOf(evp)	((evp)->Button & MOUSE_DOUBLE_MASK)

/* The system-dependent event header files define the following:
 *	EM_UserInput
 *	EM_EipcConnect
 */
#include "SysEvent.h"

#define EventH
#endif	/* EventH */
