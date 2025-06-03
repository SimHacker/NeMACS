/* mouse.c	system-independent parts of mouse support
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *
 * If MOUSE is turned on, the following functions will be compiled
 * in this module:
 *
 *	EncodeMouseAsKeys
 *	MoveDotToXY
 *
 * The terminal driver can then encode mouse events into the input stream
 * along with normal keypresses.
 */
#include <ctype.h>	    /* for islower */
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "event.h"	    /* for InputEvent */
#include "mouse.h"

#if MOUSE
#include "buffer.h"	    /* for now, only for LINENUMBER for window.h */

#include "Trm.h"	    /* curTrm */
#include "DspTextFrame.h"
#include "window.h"	    /* only for struct window */

#include "exob.h"


/* These give the last known position of the mouse in the frame coordinate
 * system.  For textframes, these specify a (1,1)-based character cell grid.
 * They are set by UpdateMousePosition, which gets called (indirectly through
 * CheckMouseXxx) by the input event manager upon all mouse events.  They are
 * also set by WMouseToXY and WMouseToDot.
 */
hidden SysIntVar	MouseFrameX;
hidden SysIntVar	MouseFrameY;

hidden SysIntVar	MouseButton;	    /* number of last button mouse
					     * button hit
					     */

hidden SysIntVar	TrackMouseWindow;   /* TRUE if the Emacs cursor should
					     * move to the window in which the
					     * mouse cursor has just moved
					     */

/* These hold the index into the cursor table (maintained inside the terminal
 * driver) for each of the distinct cursors.
 */
SysIntVar   MouseTextCursor;
SysIntVar   MouseModelineCursor;
SysIntVar   MouseDragCursor;


/* UpdateMousePosition returns TRUE if the mouse position has changed since
 * the last time it was called.
 */
hidden boolean
UpdateMousePosition (evp)
InputEvent *evp;
{
    /* We have to save our own copies here because MouseFrameX and
     * MouseFrameY may change due to mouse-to-dot, mouse-to-xy.
     */
    static LastX, LastY;
    register int rv, row = EventYLocOf (evp), col = EventXLocOf (evp);

    rv = (row != LastY) || (col != LastX);
    DFmouseFrameX = MouseFrameX = LastX = col;
    DFmouseFrameY = MouseFrameY = LastY = row;
    return (rv);
}


/* We might be able to implement button-up-hook on systems that couldn't
 * otherwise do it by invoking the hook upon the first non-drag motion after a
 * drag motion.  This means that you would have to move the mouse after
 * letting up on the button to invoke the hook, but that's better than not
 * being able to do it at all.
 */
extern struct exob *MouseDragHook;	    /* in hook.c */
extern struct exob *MouseUpHook;	    /* in hook.c */

visible
CheckMouseUp (evp)
register InputEvent *evp;
{
    /* ignore return value; we don't care if it moved past a character or not
     */
    (void) UpdateMousePosition (evp);

    if (MouseUpHook)
	(void) ExecuteBound (MouseUpHook);

    MouseDragHook = NULLEXOB;
    MouseUpHook = NULLEXOB;

    /* Switch cursor from drag cursor.  We do this after setting the
     * MouseUpHook to NULL because CheckMouseCursor decides whether to
     * use the "dragging" cursor by looking at MouseUpHook.
     */
    CheckMouseCursor (evp);
}

visible
CheckMouseMove (evp)
InputEvent *evp;
{

    if (!UpdateMousePosition (evp))		/* if mouse didn't move */
	return;

    MouseDragHook = NULLEXOB;

    /* Switch cursor if we've moved into or out of a mode line.
     */
    CheckMouseCursor (evp);

    if (TrackMouseWindow)
	SetWinLine (EventYLocOf (evp));
}

visible
CheckMouseDrag (evp)
InputEvent *evp;
{
    if (!UpdateMousePosition (evp))		/* if mouse didn't move */
	return;

    CheckMouseCursor (evp);

    if (MouseDragHook)
	(void) ExecuteBound (MouseDragHook);
}

/*******************************************************************\
* 								    *
* 		  Encoding mouse buttons as keystrokes		    *
* 								    *
\*******************************************************************/


/* CheckMouseDown is invoked for mouse down events by the input event
 * dispatcher (event.c).
 *
 * Encodes a given mouse down event as a sequence of keystrokes.  The encoded
 * characters are pushed back into the command input stream via PushBack.
 * Note that CheckMouseDown returns no error indication.  In particular,
 * out-of-range coordinates produce unpredictable results.
 *
 * The character position of the mouse on the screen is made available to user
 * code through the variables mouse-x and mouse-y.  The button that was
 * pressed, and what modifier keys were pressed with it (ctrl, meta, or shift)
 * is encoded in the input stream as a string of the form "<prefix-string>-c",
 * where <prefix-string> is the string given by mouse-prefix-string, and c is
 * a single eight-bit character which has the button and shift information
 * encoded as follows:
 *
 *	  6	      5		4	 3	  2	 1	     0
 *  +-----------------------------------------------------------------+
 *  |  double  |  modeline  |  meta  |  ctrl  |  shift  |  button id  |
 *  +-----------------------------------------------------------------+
 *
 *
 *			    0x04	0x08	0x10	0x20	 0x40
 *	button	unmodified  shift	ctrl	meta   modeline double
 *	------	----------  -----	----	----   -------- ------
 *	 left	    1	    0x05	0x09	0x11	 0x21	 0x41
 *	middle	    2	    0x06	0x0a	0x12	 0x22	 0x42
 *	 right	    3	    0x07	0x0b	0x13	 0x23	 0x43
 *
 * The driver describes the mouse event by giving the button, modifier flags,
 * row and column arguments.
 *
 *	button	    is an integer identifying the button pressed, numbering
 *		    buttons from 1, 2, 3, ...  from left to right.
 *
 *	ctrl, meta, shift, doubleclick
 *		    The first three are flags that are non-zero if the
 *		    mouse key was pressed while the control, meta, or shift
 *		    key was down.  doubleclick is set if the key was
 *		    pressed twice in succession.
 *
 *	row, col    are abolute screen coordinates giving the character
 *		    position upon which the mouse cursor is resting.
 *
 */
char MousePrefix[20];

visible
CheckMouseDown (evp)
InputEvent *evp;
{
    register int c;

    (void) UpdateMousePosition (evp);

    CheckMouseCursor (evp);

    c = MouseButton = EventButtonOf (evp);

    if (EventDoubleOf (evp))
	c |= MOUSE_DOUBLE_MASK;
    if (LineIsModeline (EventYLocOf (evp)))
	c |= MOUSE_MODELINE_MASK;
    if (EventMetaOf (evp))
	c |= MOUSE_META_MASK;
    if (EventCtrlOf (evp))
	c |= MOUSE_CTRL_MASK;
    if (EventShiftOf (evp))
	c |= MOUSE_SHIFT_MASK;

    PushBack (c);	    /* push back button identifier */

    {
	register char *s = MousePrefix;
	register int n = strlen (s);

	s += n;
	while (--n >= 0 && !Emacs_Err)
	    PushBack ((int) *--s);
    }
}


/*******************************************************************\
* 								    *
* 			 Mouse cursor pattern			    *
* 								    *
\*******************************************************************/


/* CheckMouseCursor sets the cursor to whatever shape is appropriate for the
 * given mouse position and implicit state of Emacs.  If either coord is zero,
 * uses the position last known for the mouse.
 */
visible
CheckMouseCursor (evp)
InputEvent *evp;
{
    int x = 0, y = 0;

    if (evp) {
	x = EventXLocOf (evp);
	y = EventYLocOf (evp);
    }

    if (x == 0)
	x = MouseFrameX;
    if (y == 0)
	y = MouseFrameY;

    /* if dragging the mouse, use the "drag" cursor
     */
    if (MouseDragHook) {
	SetMouseCursor ((int) MouseDragCursor);
	return;
    } else {
	register int	mc = LineIsModeline (y) ? MouseModelineCursor
						: MouseTextCursor;
	SetMouseCursor (mc);
    }
}

/* SetMouseCursor asks the window system to use the cursor it had previously
 * assigned to the given Emacs cursor index. 
 */
visible
SetMouseCursor (index)
int index;
{
    if (index == DFcurMouseCursor || !curTrm)	/* not when detached! */
	return;
    TTSetMouseCursor (index);
    DFcurMouseCursor = index;
}


/***************************************************************************\
* 									    *
* 			    Wired Functions				    *
* 									    *
\***************************************************************************/

/* WMouseToFrameXY moves the mouse cursor to the point given in the coordinate
 * system of the frame.  For textframes, these are absolute screen character
 * position (X,Y) ([1,1] = upper left).
 */
hidden WiredFunction
WMouseToFrameXY ()
{
    DFmouseFrameX = MouseFrameX = getnum ("X: ");
    if (!Emacs_Err)
	DFmouseFrameY = MouseFrameY = getnum ("Y: ");

    if (!Emacs_Err && curTrm)	    /* not when detached */
	TTMouseCursorToXY (MouseFrameX, MouseFrameY);
    return (0);
}

/* WMouseToDot moves the mouse cursor so that it lies over the position of
 * the text cursor.  The text cursor, in turn, lies over the position of dot
 * (the text insertion point) immediately after a screen update; however,
 * extension-language programs may move dot so that it will not coincide with
 * the text cursor until the next time the screen is updated (DoDsp).
 */
hidden WiredFunction
WMouseToDot ()
{
    /* TTcurX and TTcurY are set by the terminal driver to the current
     * location of the cursor.  BUG:  This may be zero origin or one origin,
     * at the discretion of the driver!
     */
    MouseFrameX = DFmouseFrameX = TTcurX;
    MouseFrameY = DFmouseFrameY = TTcurY;
    if (curTrm)		/* not when detached */
	TTMouseCursorToXY (MouseFrameX, MouseFrameY);
    return (0);
}

IntFunc (WMouseFrameX,	DFmouseFrameX);
IntFunc (WMouseFrameY,	DFmouseFrameY);

/*******************************************************************\
* 								    *
* 			Initialization and setup		    *
* 								    *
\*******************************************************************/


#endif /* MOUSE */

visible
SymsOfMouse ()
{
#   if MOUSE
    Strcpy (MousePrefix, "\033[");

    MouseTextCursor	= 0;
    MouseModelineCursor = 1;
    MouseDragCursor	= 2;

    DefStrVar ("mouse-prefix-string",	  MousePrefix);
    DefIntVar ("mouse-x",		  &MouseFrameX);
    DefIntVar ("mouse-y",		  &MouseFrameY);
    DefIntVar ("mouse-button-number",	  &MouseButton);
    DefIntVar ("track-mouse-window",	  &TrackMouseWindow);
    DefIntVar ("mouse-text-cursor",	  &MouseTextCursor);
    DefIntVar ("mouse-modeline-cursor",	  &MouseModelineCursor);
    DefIntVar ("mouse-drag-cursor",	  &MouseDragCursor);

    DefOperator ("mouse-frame-x",	WMouseFrameX);
    DefOperator ("mouse-frame-y",	WMouseFrameY);
    DefOperator ("mouse-to-frame-x-y",	WMouseToFrameXY);
    DefOperator ("mouse-to-dot",	WMouseToDot);
#   endif
}
