/* keyboard.c	reads characters from keyboard, dispatches keyboard commands
 *
 *		Copyright(c) 1988,1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module reads characters from the keyboard device (Kbd) abstraction
 * presented by SysKbd.c.  (SysKbd.c interacts with the terminal driver
 * (Trm*.c) and with the tty device itself (SysTty.c) to implement this
 * abstraction.)  This module contains the keyboard command dispatcher
 * ProcessKeys, which reads keyboard commands and executes the functions
 * (exobs) that are bound to them.  This dispatcher is what maintains the
 * idea of local and global keymaps, and "walks" them appropriately as each
 * command character is typed.  That is, if a character turns out to be
 * bound to another keymap, ProcessKeys reads another character and looks
 * it up in that keymap, etc.  A "keyboard command" is a sequence of
 * characters (keys) to which some function (exob) is bound.  A command may
 * be one character long if it is directly bound to a function in a
 * top-level keymap, or many characters long if the leading characters are
 * bound to keymaps.  A character that is bound directly to a function
 * rather than a keymap signals the end of the command sequence.
 * When ProcessKeys is waiting for the first key in a command sequence, it
 * is said to be at "top-level"; the current local and global maps are said
 * to be "top-level keymaps".  Keymaps that are bound to the leading keys
 * in a mult-character sequence are called "intermediate keymaps".
 *
 *    -	code to read chars from keyboard
 *	    the push-back facility
 *	    last-keys-struck (keystroke history)
 *
 *    - keyboard macros
 *	    remembering and executing, see macros.c for naming them
 *
 *
 * The following functions may be called by other modules to control the
 * reading of command keystroke sequences from the keyboard by the command
 * dispatcher (ProcessKeys).
 *
 * ResetKeyboardCommand	resets the keyboard command reader (ProcessKeys) to
 *			its "top-level" state, canceling any partial
 *			command key sequence that may have been read by
 *			ProcessKeys.
 *
 * SetNextKeymap	arranges that ProcessKeys will interpret the next key
 *			typed according to the given keymap.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define	DEBUGSTDERR	TRUE	/* uncomment to enable debugging */
#include "debuglog.h"

#include "emalloc.h"
#include "buffer.h"

#include "keyboard.h"

#include "event.h"		/* for InputEvent */

#include "mlgen.h"		/* for SuspendGeneration (WRecursiveEdit) */
#include "mldebug.h"		/* SingleStep */

#include "exob.h"

#include "Trm.h"	/* TTinputPending DisableAllDisplay curTrm Channel */
#include "DspTextFrame.h"
#include "window.h"

#include "states.h"

#ifdef SUN_LINKSVC
# include <suntool/sunview.h>
  extern Notify_error notify_dispatch();
#endif

/* Defining VoidResult as a macro avoids function call overhead.
 */
#ifndef VoidResult
#define VoidResult() if (NLINT) { FreeResult(); SetResultVoid(); } else
#endif


/***************************************************************************\
* 									    *
* 			      Command dispatcher			    *
* 									    *
\***************************************************************************/

visible CmdDispatcher *curCmdDispatcher;

visible SysIntVar KeyTimeoutInterval;	/* deciseconds between keyboard read
					 * timeouts.  Key echoing is done upon
					 * the first timeout after read is
					 * called.  Process output is serviced
					 * upon all timeouts.  LATER: make
					 * this be a cmd dispatcher field.
					 */
visible SysIntVar AutoUndoBoundary;	/* If TRUE, undo boundaries are
					 * automatically set down before
					 * reading each command.  If FALSE, no
					 * boundaries are laid automatically;
					 * it is up to the command-read or
					 * key-timeout hook or the commands
					 * themselves, to lay down the undo
					 * boundaries.
					 */


/***************************************************************************\
* 									    *
* 			 Dispatching on input keys			    *
* 									    *
\***************************************************************************/


#define E_EXIT	    -1
#define E_UNBOUND   0
#define E_KEYMAP    1
#define E_LEAF	    2

/* ExecBinding executes the exob bound to the key in the map.  It is invoked
 * by DispatchOnKey as it walks down the local and global keymaps.
 *
 * Returns  E_EXIT	if the exob believes that this edit should be exited
 *			(i.e., if ExecuteBound returns FAIL).
 *	    E_UNBOUND	if the key was not bound
 *	    E_KEYMAP	if the key was bound to a keymap exob
 * 	    E_LEAF	if the key was bound to anything but a keymap (i.e.,
 *			a wired function, ext. lang. function, kbd macro, etc.)
 */
#if KANJI
#   define IFKANJI(bresult)
	if ((CMDkanjiState != FALSE) || Is2ByteChar(c)) { \
	    bresult = E_UNBOUND; \
	    break; \
	}
#else
#   define IFKANJI(bresult)
#endif

#define ExecBinding(bresult, m, c)   for (;;) { \
    register struct exob *p; \
 \
    IFKANJI (bresult); \
 \
    if ((p = m->k_binding[c]) == NULL) { \
	bresult = E_UNBOUND; \
	break; \
    } \
 \
    if (p->b_type != KeyBound) { \
	CMDthisCommand = CMDlastKeyStruck; \
	EchoFinal (); \
    } \
 \
    /* If p is a keymap-exob, then executing it does a SetNextKeymap so \
     * that its keymap will be used by the next DispatchOnKey. \
     */ \
    if (ExecuteBound (p) < SUCCEED) { \
	bresult = E_EXIT; \
	break; \
    } \
    VoidResult (); \
 \
    if (ArgState != PreparedArg) \
	CMDpreviousCommand = CMDthisCommand; \
 \
    bresult = (p->b_type == KeyBound ? E_KEYMAP : E_LEAF); \
    break; \
}

/* DispatchOnKey executes the binding of the given key, walking down the
 * keymaps as necessary and invoking the key-echo functions (see keyecho.c).
 * This is invoked by the event dispatcher with each key read from the
 * keyboard (or keyboard macro).  Returns ED_EXIT if this dispatcher loop
 * (i.e., ProcessKeys) should be exited, or ED_COMMAND if it should continue
 * to read commands.
 */
visible int
DispatchOnKey (evp)
InputEvent *evp;
{
    static KEYMAP   NullMap;	    /* all entries always unbound */
    register KEYMAP *m;
    register CmdDispatcher *cd = curCmdDispatcher;
    register int bresult;
    register int c = EventCharOf (evp);

    EchoRead (c);

    cd->cd_lastKeyStruck = CharMask (c);
    cd->cd_keystrokes++;

    switch (cd->cd_dispatchState) {
	case DS_Literal:
	    InsertLiteralCharacter (c);
	    cd->cd_dispatchState = DS_Command;
	    return (ED_COMMAND);

	case DS_GetChar:
	    return (ED_EXIT);	    /* exit this dispatcher loop with char in
				     * cd->cd_lastKeyStruck
				     */

	case DS_Command:
	    SetKeyEcho (c);	    /* record this key for possible echoing */
	    /* fall-through */
    }

    if (cd->cd_nextGlobalMap == NULLKEYMAP)
	cd->cd_nextGlobalMap = cd->cd_curGlobalMap;

    if (cd->cd_nextLocalMap == NULLKEYMAP)
	cd->cd_nextLocalMap = MD_KEYS;

    if (m = cd->cd_nextLocalMap) {
	cd->cd_nextLocalMap = NULLKEYMAP;

	if (cd->cd_dispatchState == DS_GetKey) {
	    bresult = dispatchGetKey (m, c, TRUE);  /* may return E_UNBOUND */
	} else
	    ExecBinding (bresult, m, c);

	if (bresult == E_EXIT)
	    return (ED_EXIT);
	if (bresult != E_UNBOUND) {
	    if (cd->cd_nextLocalMap == NULLKEYMAP
			    || cd->cd_nextGlobalMap == NULLKEYMAP) {
		cd->cd_nextGlobalMap = NULLKEYMAP;
		cd->cd_nextLocalMap = NULLKEYMAP;
		return (ED_COMMAND);
	    }

	    /* If the local map (the one set by SetNextKeymap) is the global
	     * map, then don't look at it again as the global map.
	     */
	    if (cd->cd_dispatchState == DS_GetKey) {
		cd->cd_nextGlobalMap = &NullMap;
		return (ED_COMMAND);
	    }

	    /* If we just did a local keymap transition, we must ignore a
	     * global non-keymap transition, if any.  nextGlobalMap is not
	     * null here, or we would have exited above.
	     */
	    if (bresult == E_KEYMAP) {
		register struct exob *p;

		p = (cd->cd_nextGlobalMap)->k_binding[c];
		if (p && p->b_type != KeyBound) {
		    cd->cd_nextGlobalMap = &NullMap;
		    return (ED_COMMAND);
		}
	    }
	}
    }

    /* Either there is no local keymap, or the key has no binding in it, or
     * there was just a local keymap transition whose parallel in the global
     * map did not terminate.
     */
    if (m = cd->cd_nextGlobalMap) {
	register KEYMAP *klocal;

	klocal = cd->cd_nextLocalMap;
	cd->cd_nextGlobalMap = NULLKEYMAP;
	cd->cd_nextLocalMap = NULLKEYMAP;

	if (cd->cd_dispatchState == DS_GetKey) {
	    bresult = dispatchGetKey (m, c, FALSE); /* no E_UNBOUND */
	} else
	    ExecBinding (bresult, m, c);

	if (bresult == E_EXIT)
	    return (ED_EXIT);
	if (bresult != E_UNBOUND) {
	    if (cd->cd_nextLocalMap) {
		cd->cd_nextGlobalMap = cd->cd_nextLocalMap;
		cd->cd_nextLocalMap = klocal ? klocal : &NullMap;
	    } else {
		cd->cd_nextGlobalMap = klocal ? &NullMap : NULLKEYMAP;
		cd->cd_nextLocalMap = klocal;
	    }
	    return (ED_COMMAND);
	} else {
	    cd->cd_nextGlobalMap = klocal ? &NullMap : NULLKEYMAP;
	    cd->cd_nextLocalMap = klocal;
	}
    }
    if (cd->cd_nextLocalMap == NULLKEYMAP) {
	ResetKeyEcho ();
	(void) WIllegalOperation ();
    } else
	cd->cd_nextGlobalMap = &NullMap;

#if KANJI
    if (cd->cd_kanjiState)
	cd->cd_kanjiState = FALSE;
    else
	cd->cd_kanjiState = Is2ByteChar(c);
#endif

    return (ED_COMMAND);
}


/***********************************************************************\
* 								        *
* 		DispatchUserInput, the master event dispatcher		*
* 								        *
\***********************************************************************/

/* DispatchUserInput performs the correct action for the given event.  The
 * context (current terminal, frame, window, buffer) in which the action will
 * be executed is assumed to have already been set up.  Command keys are given
 * to DispatchOnKey, which usually executes their bindings.
 * 
 * Returns:
 * 
 *	ED_EXIT	    if no more events should be processed, as when
 *		    exit-emacs is invoked, or the end of a keyboard macro is
 *		    reached.
 *	ED_COMMAND  if the event changed something requiring a screen refresh
 *		    to be done before reading the next event.
 *	ED_RETRY    if the event should not cause a screen refresh.
 */
DispatchUserInput (evp)
InputEvent *evp;
{
    /* Go to input context specified by event
     */
    SwitchFrame (EventFrameOf (evp));
    ToWindowBuffer (curWin);

    if (IsKeyEvent (evp)) {

	/* Tell ProcessKeys to force the input focus to the frame specified by
	 * this event.
	 */
	CMDgrabInputFocus = TRUE;

	/* DispatchOnKey returns ED_EXIT if the exob bound to the key
	 * thinks that this edit should exit (e.g., exit-emacs).
	 */
	return (DispatchOnKey (evp));	/* ED_EXIT or ED_COMMAND */
    }
    switch (EventCodeOf (evp)) {
	case EC_Ignore:	    break;

	case EC_Error:			/* error occurred while reading */
	    ReportException ("error reading from kbd\r\n");
	case EC_Abort:
	    curTrm->t_termAborted=TRUE;	/* terminal was taken down without our
					 * consent; set this so we won't try
					 * to do anything further to it, and
					 * fall through to take down the Emacs
					 * side of the terminal object.
					 */
	case EC_EOF:			/* end of file */
	    ChanEOT ((Channel *) curTrm);
	    return (ED_COMMAND);

	case EC_Interrupt:		/* read was interrupted */
	    FlushInput ((Channel *) curTrm);
	    (void) WIllegalOperation ();
	    return (ED_COMMAND);

	case EC_MouseDown:	CheckMouseDown (evp);	    break;
	case EC_MouseDrag:	CheckMouseDrag (evp);	    break;
	case EC_MouseMove:	CheckMouseMove (evp);	    break;
	case EC_MouseUp:	CheckMouseUp (evp);	    break;

	/* Common frame events
	 */
	case EC_DestroyFrame:
	    DeleteFrame (EventFrameOf (evp));
	    break;

	/* We return ED_COMMAND here so that ProcessKeys will do the screen 
	 * update.
	 */
	case EC_Redisplay:		/* driver wants incremental repaint */
	    return (ED_COMMAND);
	case EC_FullRedisplay:		/* driver wants to do full repaint */
	    DFscreenGarbaged = TRUE;
	    return (ED_COMMAND);

	/* Here we update the screen ourselves, so we go return ED_RETRY so
	 * ProcessKeys will not do its own screen update.
	 */
	case EC_RepairDamage:
	    if (DFscreenGarbaged)
		return (ED_COMMAND);
	    VSRepairScreen (EventYLocOf (evp),
			    EventXLocOf (evp),
			    EventYLocOf (evp) + EventHeightOf (evp),
			    EventXLocOf (evp) + EventWidthOf (evp));
	    break;


	/* Here we want to update the screen but preserve the contents of
	 * the ministring, so we call DoDsp ourselves.  If we were to return
	 * ED_COMMAND, ProcessKeys would call DoDsp (FALSE) and
	 * wipe out the ministring.
	 */
	case EC_EnterFrame:
	    PostEnterFrame (TRUE);
	    break;
/*	    return (ED_COMMAND);*/	/* removes miniwindow message */
	case EC_ExitFrame:
	    PostExitFrame (TRUE);
	    break;

	case EC_FocusIn:
	    PostFocusIn (TRUE);
	    break;
	case EC_FocusOut:
	    PostFocusOut (TRUE);
	    break;

	case EC_InhibitDisplay:
	    DFinhibitDisplay = TRUE;
	    break;
	case EC_EnableDisplay:
	    DFinhibitDisplay = FALSE;
	    if (DFupdatePending)
		return (ED_COMMAND);
	    break;

	case EC_FrameResized:
	    PostFrameSize (TRUE, EventWidthOf (evp), EventHeightOf (evp));
	    return (ED_COMMAND);
	case EC_FrameMoved:
	    PostFrameLocation (TRUE,  EventXLocOf (evp), EventYLocOf (evp));
	    return (ED_COMMAND);
	case EC_FrameGeometry: 
	    PostFrameSize (TRUE, EventWidthOf (evp), EventHeightOf (evp));
	    PostFrameLocation (TRUE,  EventXLocOf (evp), EventYLocOf (evp));
	    PostFrameClientSize (TRUE, EventClientWidthOf (evp),
					EventClientHeightOf (evp));
	    return (ED_COMMAND);
	case EC_IconMoved:
	    PostIconLocation (TRUE,  EventXLocOf (evp), EventYLocOf (evp));
	    return (ED_COMMAND);
	case EC_FrameClientResized:
	    PostFrameClientSize (TRUE, EventWidthOf (evp), EventHeightOf (evp));
	    return (ED_COMMAND);

	case EC_OpenFrame:	PostFrameOpen (TRUE, TRUE);	    break;
	case EC_CloseFrame:	PostFrameOpen (TRUE, FALSE);	    break;
	case EC_FrameMapped:	PostFrameMapped (TRUE, TRUE);	    break;
	case EC_FrameUnmapped:	PostFrameMapped (TRUE, FALSE);	    break;
    }
    return (ED_RETRY);	/* all others */
}

/* DispatchOnTimeOut is invoked by the event dispatcher upon each user input
 * event timeout -- it is called periodically whenever the user isn't typing
 * anything.  It calls EchoTimeOut upon the first timeout that elapses after
 * the last command input key was typed.
 */
visible
DispatchOnTimeOut (count)
int count;
{
    if (count == 1 && CMDdispatchState == DS_Command)
	EchoTimeOut ();
}

/***************************************************************************\
* 									    *
* 			     Command dispatcher hooks			    *
* 									    *
\***************************************************************************/

/* The following are invoked at various points within the command dispatching
 * cycle.
 *
 * StartCommand is invoked by the command dispatcher loop just before reading
 *		an event of any sort, whether there is pending keyboard input
 *		or not.  It sets things up for any command event that may
 *		be dispatched by ProcessEvents.
 *
 * KeyUpdate	is invoked by GetUserInputEvent just before reading a user
 *		input event, but only if there is no pending keyboard input.
 */

FrameIndex		LcurFrameIndex;

/* StartCommand is invoked by the command dispatcher loop just before reading
 * and dispatching on a input event, which may come from the key memory
 * (push-back stack or keyboard macro), or typed by the user.  If this event
 * would be the first key in a command sequence, this marks the command
 * boundary in the key memory, and invokes the CommandReadHook.
 */
#define StartCommand(fail) if (NLINT) { \
    if (CMDdispatchState == DS_Command && CMDnextGlobalMap == NULLKEYMAP) { \
	RestoreInputContext (&CMDinputContext);\
	MakeInactiveContext (&CMDinputContext);\
	if (CMDresult == ED_COMMAND) { \
	    extern struct exob *CommandReadHook; \
\
	    RememberCommandBoundary (); \
	    if (CommandReadHook) \
		if (ExecuteHook (&CommandReadHook, PrefixArg, ArgState) < 0) \
		    fail; \
	    if (ArgState != HaveArg \
		    && AutoUndoBoundary \
		    && !ReplayingKbdMacro () && !IsMiniBuffer (bf_cur)) \
		(void) WUndoBoundary (); \
	    if (CMDprevBuffer != bf_cur) \
		bf_recent = CMDprevBuffer; \
	    CMDprevBuffer = bf_cur; \
	} \
    } \
    if (curTrm) \
	EchoInit (); \
}

/* KeyUpdate is invoked just before awaiting an event from the keyboard device
 * if there is no input pending.
 * It brings the screen up to date, and executes the checkpoint hooks when
 * necessary.
 */
KeyUpdate ()
{
    DoDsp (FALSE);
    if (CMDcheckpointFrequency > 0 && CMDkeystrokes > CMDcheckpointFrequency) {
	TouchTty ();
	(void) Checkpoint (0);
	CMDkeystrokes = 0;
    }
}


/***************************************************************************\
* 									    *
* 			    Input reader loop				    *
* 									    *
\***************************************************************************/



/* ResetKeyboardCommand arranges that ProcessKeys will interpret the next
 * command key read as if it were the first in a (possibly multi-key)
 * sequence.  It is invoked by the following:
 *	keybind.c$LocalBindToKey    when a new local keymap is made
 *	keymap.c$DeAllocMap	    when a keymap is deleted
 *	keymap.c$UseMap		    when a new keymap is installed
 *	minibuf.c$error		    when an error is raised
 *	minibuf.c$MBtypein	    just before input is read from the minibuf
 *	keyboard.c$ProcessKeys	    before reading the first command key
 */
visible
ResetKeyboardCommand ()
{
    if (CMDdispatchState == DS_Command) {
	CMDnextLocalMap = CMDnextGlobalMap = NULLKEYMAP;
#if KANJI
	CMDkanjiState = FALSE;
#endif
    }
}

#ifndef SetNextKeymap

/* SetNextKeymap is called when a keymap is executed (by ExecuteBound).  It
 * arranges that ProcessKeys will look up the next command character read in
 * the given keymap.
 */
visible
SetNextKeymap (km)
struct keymap *km;
{
    CMDnextLocalMap = (km);
}
#endif

extern struct exob *ExitEmacsHook;
extern struct exob *EnterEmacsHook;


SysIntVar   StallKeyUpdate;	/* If TRUE, the inter-command redisplay will
				 * be postponed if pending input is detected
				 * on the current terminal.  If FALSE, the
				 * inter-command redisplay will always be
				 * done.
				 */

/* ProcessKeys reads keystrokes and interprets them according to the given
 * keymap and its inferior keymaps.  It invokes the edit entry and exit hooks
 * when appropriate (if given a nonzero argument).  Minibuffer input is read
 * using a recursive edit, but we are not interested in those as recursive
 * edits, so we don't call the hooks for them.  If it turns out to be useful
 * to hook those as well, just take out the tests for bf_cur != minibuf.  The
 * hook functions could then themselves check
 *     (if (= (current-buffer-name) " Minibuf") ...  )
 * to see if it is a minibuffer recursion.
 *
 * If the hook function returns a negative MLisp integer (signifying
 * "failure"), the exit will not be taken and Emacs will stay at that edit
 * level.
 */
visible
ProcessKeys (hooks, initstate)
int             hooks;
int		initstate;
{
    int			LDState;
    struct buffer      *LrecentBuffer;
    struct buffer      *LprevBuffer;

    DisableAllDisplay	= FALSE;		/* enable screen updates */
    LDState		= CMDdispatchState;
    LrecentBuffer	= bf_recent;
    LprevBuffer		= CMDprevBuffer;

    if (hooks && EnterEmacsHook && !IsMiniBuffer (bf_cur))
	(void) ExecuteBound (EnterEmacsHook);
    for (;;) {
	CMDdispatchState = initstate;
	CMDupdateDisplay = TRUE;	    /* update on first pass */
	CMDgrabInputFocus = TRUE;	    /* grab input focus first time */
	ResetKeyboardCommand ();

	if (ReplayingKbdMacro ()) {
	    InputEvent	    ev;

	    /* We're reading from a keyboard macro.  Dispatch on each stored
	     * event without servicing any channels.
	     */
	    for (;;) {
#ifdef SUN_LINKSVC
	        (void) notify_dispatch ();
#endif
		StartCommand (break);
		if (GetKeyMemoryEvent (&ev) < SUCCEED)
		    break;
		if (EventCodeOf (&ev) == EC_EOF)
		    break;
		if (DispatchOnKey (&ev) == ED_EXIT)
		    break;
	    }	    
	} else {
	    /* We're reading commands interactively.  Update the display in
	     * between commands (if there is no input pending on the current
	     * terminal), and service events on all channels.
	     */
	    for (;;) {

#ifdef SUN_LINKSVC
	        (void) notify_dispatch ();
#endif
		StartCommand (break);	/* go to CMDinputContext */

		CMDresult = ED_RETRY;

		if (PushBackIsPending ()) {
		    ProcessEvent (TRUE, TRUE);
		} else {
		    if (CMDupdateDisplay
			    && (!StallKeyUpdate
				 || !ChanCheckCmdPending ((Channel *) curTrm))
		       ) {
			extern struct exob *KeyUpdateHook;

			/* If the last event said it didn't want to grab the
			 * input focus for future events, then pretend
			 * haven't changed frames, so that the key-update-hook
			 * will not do its on-acquiring-input-focus dance.
			 */
			if (!CMDgrabInputFocus)
			    LcurFrameIndex = curFrameIndex;

			CMDupdateDisplay = FALSE;

			/* If we are switching to a different frame,
		         * update the miniwindow of the most recent frame.
			 */
			if (LcurFrameIndex != curFrameIndex) {
			    FrameIndex  oldfi = curFrameIndex;

			    SwitchFrame (LcurFrameIndex);
			    WUpdateMiniWindow ();
			    SwitchFrame (oldfi);
			}
			
			/* The key update hook is called when the display is
			 * updated just before reading a command.  It is given
			 * a nonzero prefix argument if this is the first key
			 * read after the frame has become current, so the
			 * hook can signal an input focus change, for example.
			 * If the hook succeeds by returning an extension
			 * language value of zero, the screen will not be
			 * updated, on the assumption that the hook has
			 * already updated it.
			 */
			if (!ExecuteHook (&KeyUpdateHook,
				 (bufpos) (LcurFrameIndex != curFrameIndex),
				 HaveArg))
			    KeyUpdate ();
			CMDgrabInputFocus = FALSE;
			LcurFrameIndex = curFrameIndex;
			SetEventTimeOut ((unsigned) KeyTimeoutInterval);
		    }
		    ProcessEvent (TRUE, FALSE);
		}
		if (CMDresult == ED_EXIT)
		    break;			/* exit this dispatch loop */
		if (CMDresult == ED_COMMAND)
		    CMDupdateDisplay = TRUE;    /* update on next pass */
		/* else must be ED_RETRY */
	    }
	}
	if (hooks && ExitEmacsHook && !IsMiniBuffer (bf_cur)) {
	    (void) ExecuteBound (ExitEmacsHook);
	    if (ResultIsInteger && ResultInteger < 0)
		continue;
	}
	break;
    }

    CMDdispatchState	= LDState;
    bf_recent		= LrecentBuffer;
    CMDprevBuffer	= LprevBuffer;
}

/* ExecStr executes the given keystroke sequence as keyboard commands
 */
visible int
ExecStr (s, len)
char           *s;
int             len;
{
    PushInputSource (s, len);

    SaveInteractive ();
    FakeInteractive ();
    ProcessKeys (FALSE, DS_Command);
    RestoreInteractive ();

    PopInputSource ();
    return (0);
}

/***************************************************************************\
* 									    *
* 		     getkey:  reads keystroke sequence			    *
* 									    *
\***************************************************************************/


hidden char     getkeyPromptBuf[MAXDSPLINELEN + 1];
hidden char    *getkeyPrompt;
hidden char     getkeyKeyBuf[MAXKEYSEQLEN + 1];
hidden char    *getkeyKeys;
hidden int	getkeyNKeys;


/* getkey reads the name of a key.  It will walk down any keymaps that the
 * keys are bound to.  Alas, you can't type a control-G, since that aborts
 * the key name read.  If interactive, echos a "readable" representation of
 * the characters in the minibuffer as they are typed.  Leaves the raw
 * keystroke sequence (exactly as typed) in the global result variable, and
 * returns a pointer to an internal (static) copy of it.
 *
 * Returns NULL if aborted
 *         ptr to the string of chars entered
 */
visible char   *
getkey (map, prompt)
register KEYMAP *map;
char           *prompt;
{
#if	FULL_EMACS
    if (!interactive) {

	PushPfxArg (1, NoArg);
	    (void) EvalArg (ArgNum);
	PopPfxArg ();

	if (Emacs_Err)
	    return (NULL);
	if (ResultIsString)
	    return (ResultString);
	getkeyKeyBuf[0] = ResultInteger;
	getkeyKeyBuf[1] = '\0';
	SetResultCString (getkeyKeyBuf, 1, NOFREE);
	return (getkeyKeyBuf);
    }
#endif	/* FULL_EMACS */

    /* Set the following up for use by getkeyDispatch, which will be
     * invoked once for each of the next few keys typed, until a full
     * sequence has been typed.
     */
    SetNextKeymap (map);
    getkeyKeys = getkeyKeyBuf;
    getkeyNKeys = 0;
    getkeyPrompt = prompt;

    Strncpy (getkeyPromptBuf, prompt, MAXDSPLINELEN);
    SetMiniString (getkeyPromptBuf);

    STATE (STATE_MINIBUFINPUT);
    TFinMiniBuf = TRUE;		    /* make cursor rest in minibuf */
    ProcessKeys (FALSE, DS_GetKey);
    TFinMiniBuf = FALSE;
    STATE_AND_DISPLAY (STATE_NORMAL);

    if (Emacs_Err)
	return (NULL);

    getkeyKeyBuf[getkeyNKeys] = '\0';
    SetResultCString (getkeyKeyBuf, getkeyNKeys, NOFREE);
#   if	GENERATE
	if (Generate)
	    GenStrC (getkeyKeyBuf);
#   endif

    return (getkeyKeyBuf);
}				/* getkey */


/* dispatchGetKey is parallel to ExecBinding.  It is invoked for each key
 * typed at the command dispatcher instance started by getkey (in DS_GetKey
 * state).  If unboundok is TRUE, the user may type sequences that have no
 * binding yet; this is most often used by things like bind-to-key.
 * 
 * Returns: E_KEYMAP if there are more keys to be read in the sequence
 *	    E_LEAF  if the key is a terminal, i.e., it ends a sequence.
 *	    E_EXIT if the user aborts the sequence (^G) or an error occurs.
 *	    E_UNBOUND if the key is not bound and unboundok is false.
 */
hidden int
dispatchGetKey (m, c, unboundok)
struct keymap *m;
char c;
boolean unboundok;	/* TRUE if doing local map */
{
    register struct exob *p;

    if (c == Ctl ('G')) {
	error (Err_aborted);
	return (E_EXIT);
    }

    if (!(p = m->k_binding[c]) && unboundok)
	return (E_UNBOUND);

    if (++getkeyNKeys >= sizeof (getkeyKeyBuf)) {
	error (Err_minibuf1);
	return (E_EXIT);
    }
    *getkeyKeys++ = c;

    /* If p is a keymap-exob, then executing it does a SetNextKeymap so
     * that its keymap will be used by the next DispatchOnKey.
     */
    if (p && p->b_type == KeyBound)
	(void) ExecuteBound (p);

    /* Do our equivalent of echo -- should probably use Echo
     */
    Sprintf (getkeyPromptBuf, "%s%s%s", getkeyPrompt,
		    KeyToStr (getkeyKeyBuf, getkeyNKeys),
		    CMDnextLocalMap ? "-" : "");
    if (interactive)
	SetMiniString (getkeyPromptBuf);

    if (!CMDnextLocalMap)
	return (E_EXIT);
    return ( (p && p->b_type == KeyBound) ? E_KEYMAP : E_LEAF);
}

/***************************************************************************\
* 									    *
* 			     Miscellaneous functions			    *
* 									    *
\***************************************************************************/

IntFunc (WInteractive,		CallerIsInteractive);
IntFunc (WLastKeyStruck,	CMDlastKeyStruck);
IntFunc (WPreviousCommand,	CMDpreviousCommand);

/* illegal-operation signals an error.  It is bound to ^G by default.
 */
visible WiredFunction
WIllegalOperation ()
{
    Emacs_Err = TRUE;
    SetPfxArg (1, NoArg);
    return (0);
}

/* WExitEmacs exits the current recursive edit or the main session.
 */
hidden WiredFunction
WExitEmacs ()
{
    return (FAIL);
}

/* WQuoteCharacter causes the next character typed at command level to be
 * inserted literally into the buffer via InsertLiteralCharacter.  It sets the
 * input dispatcher state so it will treat the next character typed as a
 * literal to be inserted, rather than as a command to be interpreted.
 */
hidden WiredFunction
WQuoteCharacter ()
{
    CMDdispatchState = DS_Literal;
    return (0);
}


/* execute-extended-command executes the exob whose name is given.
 */
hidden WiredFunction
WExecuteExtendedCommand ()
{
    register struct exob *exob;
    register int    rv;

    if ((exob = ProcArg (": ")) == NULLEXOB)
	return (0);
    {
	extern char *TypeinClient;  /* defined in typein.c */
	char *LTIC = TypeinClient;

	TypeinClient = exob->b_name;
	rv = ExecuteBound (exob);
	TypeinClient = LTIC;
    }
    if (interactive && !Emacs_Err && !ResultIsVoid) {
	Sprintf (Msg_buf, Msg_commandreturn, exob->b_name);
	message (FALSE, Msg_buf);
	PrintResult ();
    }
    return (rv);
}


/* WRecursiveEdit invokes an inner instance of the command dispatcher loop.
 *
 * The use of InsideErrorOccurred here is a kludge fix that prevents recursive
 * edits inside of error-occurred from not displaying error messages.  It is
 * not really the right way to fix the problem...
 */
visible WiredFunction
WRecursiveEdit ()
{
    extern int      InsideErrorOccurred;
    int             oldIEO = InsideErrorOccurred;
    boolean	    oldSingleStep = SingleStep;

    TFSetCant1LineOpt (TRUE);
    TFSetRedoModes (TRUE);
    InsideErrorOccurred = FALSE;
    SingleStep = FALSE;
    CMDrecurseDepth++;

    SuspendGeneration ();

    SaveInteractive ();
    FakeInteractive ();
    ProcessKeys (TRUE, DS_Command);
    RestoreInteractive ();

    ResumeGeneration ();

    CMDrecurseDepth--;
    SingleStep = oldSingleStep;
    InsideErrorOccurred = oldIEO;
    TFSetCant1LineOpt (TRUE);
    TFSetRedoModes (TRUE);

    return (0);
}

IntFunc (WRecursionDepth, CMDrecurseDepth);


/***************************************************************************\
* 									    *
*			Command input context				    *
* 									    *
\***************************************************************************/

/* save-command-context notes the current frame, window, and dot as the
 * command context that will be restored just before reading the next command.
 * This is used by keymap hooks and point actions that change the context so
 * that it may be restored afterward.
 */
hidden WiredFunction
WSaveCommandContext ()
{
    SaveInputContext (&CMDinputContext);
    return (0);
}

/* restore-command-context reverts to the frame, window, and dot saved by the
 * most recent save-command-context.
 */
hidden WiredFunction
WRestoreCommandContext ()
{
    RestoreInputContext (&CMDinputContext);
    MakeInactiveContext (&CMDinputContext);
    return (0);    
}

/* in-command-context temporarily restores the context most recently saved by
 * save-command-context, progns its args, and reverts to the previous context.
 * This is used by point actions that want to execute something in the
 * context where dot was when they were invoked, rather than where the
 * pointing device was pointing.
 * 
 */
hidden WiredFunction
WInCommandContext ()
{
    int rv;

    if (IsActiveContext (&CMDinputContext)) {
	InputContext ic;

	InitInputContext (&ic);
	SaveInputContext (&ic);

	RestoreInputContext (&CMDinputContext);
	rv = WProgN ();

	RestoreInputContext (&ic);
	RetireInputContext (&ic);
    } else {
	/* There is no special command context; do the args in whatever
	 * context we are already in.
	 */
	rv = WProgN ();	
    }
    return (rv);
}


/***************************************************************************\
* 									    *
*		    Creating, destroying CmdDispatchers			    *
* 									    *
\***************************************************************************/

/* There is always a command dispatcher, even if there is no terminal on this
 * session.  This is to accomodate extension language programs that use the
 * push-back-string mechanism to interpret command keys according to a keymap,
 * or that want to simulate user input for some other reason.  The first
 * CmdDispatcher created in this session becomes the root one, which cannot be
 * deleted.  When the session has no terminal, this root dispatcher becomes
 * the current dispatcher, and is known as a "zombie" because it is not
 * attached to a terminal (but it may still have characters push-back'ed by
 * programs).  When the first terminal is created, the root dispatcher is
 * given to it.
 */
hidden CmdDispatcher *rootCmdDispatcher;
hidden boolean	      rootIsZombie;	/* true if root is now a zombie */

/* NewCmdDispatcher creates a new command dispatcher object that may be
 * attached to a Trm channel (see NewTrm).
 */
visible CmdDispatcher *
NewCmdDispatcher ()
{
    register CmdDispatcher    *cd;

    if (rootIsZombie) {
	cd = rootCmdDispatcher;
	rootIsZombie = FALSE;
    } else {
	DoMalloc (cd, (CmdDispatcher *), sizeof (CmdDispatcher),
		  return (NULL), "NewCmdDispatcher");
	(void) AllocKeyMem (&cd->cd_keyMem);  /* LATER:  make cd_keyMem a
					       * pointer, change to NewKeyMem
					       */
	if (!rootCmdDispatcher) {
	    rootCmdDispatcher = cd;
	    rootIsZombie = TRUE;
	}
    }
    curCmdDispatcher = cd;

    (void) InitKeyMem (&cd->cd_keyMem);		/* input stream memory */
    (void) InitKbd (&cd->cd_kbdDevice);		/* key mapping mechanism */
    InitInputContext (&cd->cd_inputContext);	/* input context */
    SetPfxArg (1, NoArg);			/* pfx arg scanner */

    cd->cd_curGlobalMap = &MAPglobal;
    cd->cd_nextGlobalMap = cd->cd_nextLocalMap = NULLKEYMAP;
    cd->cd_dispatchState = DS_Command;
    cd->cd_minibufDepth = 0;
    cd->cd_recurseDepth = 0;
    cd->cd_keystrokes	= 0;
    cd->cd_result	= ED_COMMAND;
    cd->cd_prevBuffer	= bf_cur;

    return (cd);
}

/* This ensures that there is always a current command dispatcher.  It will
 * not delete the root command dispatcher (the first one created in this
 * session).
 */
visible
DestroyCmdDispatcher (cd)
register CmdDispatcher *cd;
{
    RetireInputContext (&cd->cd_inputContext); /* input context */

    if (cd == rootCmdDispatcher)
	rootIsZombie = TRUE;
    else
	DoFree ((char *) cd, "DestroyCmdDispatcher");

    curCmdDispatcher = rootCmdDispatcher;   /* this will be undone by the next
					     * SwitchTrm, which makes the
					     * terminal's dispatcher current.
					     */
}

/***************************************************************************\
* 									    *
* 			     Module Initialization			    *
* 									    *
\***************************************************************************/

visible
InitCmdDispatch ()
{
    LcurFrameIndex = -1;	    /* set this to match no frame so that the
				     * ProcessKeys dispatcher loop will tell
				     * the key-update-hook that the frame
				     * hasn't asked for command input yet.
				     */
    (void) NewCmdDispatcher ();	    /* create first (zombie) CmdDispatcher */
}

visible
SymsOfKeyDispatch ()
{
    CMDcheckpointFrequency = 300;
    KeyTimeoutInterval	= 10;			/* deciseconds */
    AutoUndoBoundary	= TRUE;

    DefIntVar ("key-timeout-interval",		&KeyTimeoutInterval);
    DefIntVar ("auto-undo-boundary",		&AutoUndoBoundary);

    StallKeyUpdate = TRUE;
    DefIntVar ("stall-key-update",		&StallKeyUpdate);

    DefIntVar ("checkpoint-frequency",		&CMDcheckpointFrequency);
    DefIntVar ("this-command",			&CMDthisCommand);

    DefOperator ("previous-command",		WPreviousCommand);
    DefOperator ("last-key-struck",		WLastKeyStruck);

    DefOperator ("quote-character",		WQuoteCharacter);
    DefOperator ("illegal-operation",		WIllegalOperation);
    DefOperator ("exit-emacs",			WExitEmacs);
    DefOperator ("execute-extended-command",	WExecuteExtendedCommand);

    DefOperator ("recursion-depth",		WRecursionDepth);
    DefOperator ("recursive-edit",		WRecursiveEdit);

    DefOperator ("save-command-context",	WSaveCommandContext);
    DefOperator ("restore-command-context",	WRestoreCommandContext);
    DefOperator ("in-command-context",		WInCommandContext);

    /* keyboard low-level */
    DefOperator ("interactive",			WInteractive);

}
