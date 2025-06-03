/* minibuf.c	primitives to display messages in and read from minibuffer
 *
 *		Copyright(c) 1987,1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Routines to handle the minibuffer (the one-line display at the bottom of
 * the screen)
 *
 * BrGetstr	    reads a string from terminal or arg list
 * InitMinibuf	    setup defaults and functions
 *
 * WErrorAndExit    calls error with abort message and exit
 * WReviewMessage    redisplay the message
 * WSelfInsertAndExit calls SelfInsert and exits
 * error	    prints an error message in the minibuf
 * ReportError	    reports the most recent error to the user
 * message	    prints a message in the minibuf
 */


/*
 * HISTORY
 * {23}	13-Mar-85  Mike Gallaher (mg) at unipress
 * 	Undid edit 22,  because the  "fix" caused  barfage when executing
 * 	keyboard  macros  whose  definitions  had  word completion within
 * 	them.  
 * 
 * {22}	12-Feb-85  David Medinets (dm) at unipress
 *	getword when called  via MLisp  still did  the command expansion.
 *	This was not a good thing to do because it could lead to returning,
 *	for instance, the wrong buffer.  getword doesn't do expansion now.
 *
 * {19}	 2-Jan-85  David Medinets (dm) at unipress
 *	made getword print its final match.  see edit tag.
 *
 * {18}	 2-Jan-85  David Medinets (dm) at unipress
 *	I Made the functions error, message, and ReviewMessage update the
 *	Minibuffer directly instead of waiting for the refresh cycle.
 *
 * {16}	24-Dec-84  David Medinets (dm) at unipress
 *	changed  the  error function  to use  an integer  as an argument.
 *
 * {15}	20-Dec-84  David Medinets (dm) at unipress
 *	I combined the function of extmessage and message  with a logical
 *	argument  extend.    I  have  changed  all  of  the  places where
 *	extmessage and message are called.
 *
 * {12}	19-Dec-84  David Medinets (dm) at unipress
 *	message and extmessage now take char pointers instead of argument
 *	lists.
 *
 *  {2}	 4-Sep-84 Mike Gallaher (mg) at Unipress Software
 *	Added code from genrad!chris to echo full command name after
 *	command completion. CN #1001
 */


#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"

#include "exob.h"
#include "mlgen.h"		/* for Generate */
#include "mldebug.h"

#include "keyboard.h"		/* ResetKeyboardCommand, ArgState */

#include "DspTextFrame.h"	/* TFdumpMiniBuf */
#include "window.h"

#include "states.h"


#define MINIBUFLEN  200		/* max size of minibuf contents */

/*************************  variables  ***********************************/

hidden char buf[MINIBUFLEN + 1];	/* Holds messages to be placed in
					 * minibuffer
					 */

int         Emacs_Err;		    /* nonzero if Err_buf represents an error
				     * message that has not been reported.
				     * This is set by error, and reset by
				     * DoDsp.
				     */
SysIntVar   Last_msg;		    /* The last message reported by Emacs. */

SysIntVar   StatusMessageMask;	    /* Only status messages whose bit is on in
				     * the integer mask status-message-mask
				     * will be displayed by status_message.
				     */
SysIntVar       ShowFunctionInError;	/* TRUE to have error messages show
					 * the name of the function that
					 * raised the error
					 */

/***********************************************************************\
* 								        *
* 			Displaying announcements		        *
* 								        *
\***********************************************************************/


hidden char *AnnounceMsg;

/* Announce displays an announcement message to the user.  This is used by the
 * internal error handler (and error-message) to report errors, and by the
 * message function to display user-defined messages.  If there is an
 * announcement hook installed, execute it.  If there is no hook, or if it
 * returns failure, arrange that the announcement appears in the minibuffer
 * upon the next screen update (DoDsp).  Thus if the hook succeeds by
 * returning a nonzero MLisp value, it is assumed to have displayed the
 * message, so nothing further is done about it.  If the hook fails by
 * returning a zero value, it is taken to mean that the hook decided not to
 * display the message itself, so the message is displayed by the default
 * announcement mechanism.  The hook can retrieve the text of the message by
 * invoking the announcement-message function.
 */
visible
Announce (msg)
char *msg;
{
    extern struct exob *AnnounceHook;
    char *lmsg;
    boolean lerr = Emacs_Err;
    FrameIndex	oldframe = curFrameIndex;

    Emacs_Err = FALSE;
    lmsg = AnnounceMsg;
    AnnounceMsg = msg;
    /* ExecuteHook returns zero if the hook fails by returning a nonzero
     * value.
     */
    if (!AnnounceHook || ExecuteHook (&AnnounceHook, (bufpos) 1, NoArg) == 0) {
	SetMiniString (msg);
    }
    Emacs_Err = lerr;
    AnnounceMsg = lmsg;
    SwitchFrame (oldframe);
}

hidden WiredFunction
WAnnouncementMessage ()
{
    SetResultString (AnnounceMsg ? AnnounceMsg : "", NOFREE);
    return (0);
}



/* error  raises the error condition whose integer code is given.  This sets
 * Emacs_Err to the code, and places a formatted error message in Err_buf
 * (unless the error code is Err_see_errbuf, when the string that is alread
 * there will be left alone).  If an extension language error hook is,
 * installed, it is called; if it succeeds by returning zero, it is
 * assumed to have reported the error, so nothing further happens.  If no
 * hook is installed, or if it fails by returning nonzero, the error is
 * reported in the ministring, where it will be displayed upon the next
 * frame refresh (usually just before the next command key is read), and
 * the stack trace is generated in the stack trace buffer.
 * 
 * If error is called before a display frame has been set up, it assembles
 * the error message into Err_buf but it does nothing else.  This
 * accomodates things like ChooseDriver, which raise errors very early in
 * the initialization of the session.
 */
visible
error (n)
int             n;
{
    extern int      InsideErrorOccurred;

    /* The first error message probably makes the most sense so we suppress
     * subsequent ones.
     */
    if (Emacs_Err)
	return;

    Emacs_Err = TRUE;
    Last_msg = n;

    /* This must be done after the setting of Emacs_Err and Last_msg so that
     * whoever did the error-occurred can find out what the error was via
     * last-error-message.
     */
    if (InsideErrorOccurred)
	return;

    buf[0] = '\0';

    if (curFrame) {
	/* Errors interrupt the reading of command key sequences.
	 */
	ResetKeyboardCommand ();

	if (ShowFunctionInError && EI.FuncName) {
	    Strcpy (buf, EI.FuncName);
	    Strcat (buf, ": ");
	}
    }

    Strcat (buf, (n == Err_see_errbuf) ? Err_buf : Err[n]);

    Strncpy (Err_buf, buf, MAXDSPLINELEN);	/* for WLastErrorMessage */
    buf[sizeof(buf)-1] = '\0';

    if (curFrame) {
	FrameIndex    oldframe = curFrameIndex;

	{
	    /* Execute the error hook if one has been installed.  Force
	     * Emacs_Err FALSE so that the hook will execute properly without
	     * aborting.  While the hook is executing, set InErrorHook so that
	     * it won't get called recursively in case an error occurs in the
	     * hook.  The hook can get the error message associated with the
	     * error that occurred via the last-error-message function.  If
	     * the hook "succeeds" by returning an integer value of zero, then
	     * we assume that it did everything necessary to handle the error,
	     * and we don't do anything further.
	     */
	    extern struct exob   *ErrorHook;
	    static boolean	    InErrorHook;

	    if (ErrorHook && !InErrorHook) {
		Emacs_Err = FALSE;
		InErrorHook = TRUE;		/* prevent recursive calls */
		(void) ExecuteBound (ErrorHook);
		InErrorHook = FALSE;
		Emacs_Err = TRUE;
		if (ResultIsInteger && ResultInteger == 0) {
		    SwitchFrame (oldframe);
		    return;
		}
	    }
	}
	SetMiniString (buf);
	MLDebugError ();	/* tell the MLisp debugger (mldebug.c)
				 * that an error occurred.  This might
				 * dump a stack trace.
				 */
	SwitchFrame (oldframe);
    }
}				/* error */


/* message dumps an announcement message to the minibuf, unless there is
 * already an active error message.  If extend is TRUE, appends the string
 * to the last message and displays the result.
 */
visible
message (extend, msg)
int             extend;
char           *msg;
{
    if (!interactive || Emacs_Err)
	return;

    if (!extend)
	buf[0] = '\0';
    Strncat (buf, msg, MINIBUFLEN);

    Announce (buf);
}

/* status_message
 */
status_message (bit, msg)
int bit;
char *msg;
{
    if (bit & StatusMessageMask) {
	message (FALSE, msg);
	WUpdateMiniWindow ();
	message (FALSE, "");
    }
}

/* ReportError reports the most recent error (in Err_buf)
 * to the user.  It appends the given message to the error log buffer,
 * followed by the most recent error message.  This is intended to be called
 * by things that generate errors not directly caused by the user, such as
 * errant library files.
 *
 * NOTE: This could really stand to be integrated into the dump-stack-trace
 * and stack-trace-on-error facility.
 */
visible
ReportError (fmt, arg)
char           *fmt, *arg;
{
    char	        dbuf[MAXDSPLINELEN+1];

    Sprintf (dbuf, fmt, arg);

    (void) SetBfn ("*errors*");
    MD_NEEDSCKP = FALSE;
    WindowOn (bf_cur, TRUE);
    InsStr (dbuf);
    Sprintf (dbuf, "Last message was \"%s\"\n", Err_buf);
    InsStr (dbuf);
/*    Emacs_Err = FALSE;*/
}

/* WReviewMessage    redisplay the last message printed in the minibuffer.
 */
visible WiredFunction
WReviewMessage ()
{
    Announce (Err_buf);
    return (0);
}


/****************   MLisp-accessible announcement   *********************/

/* WLastErrorMessage returns the message associated with the last error that
 * occurred as a string to MLisp.
 */
hidden WiredFunction
WLastErrorMessage ()
{
    FreeResult ();
    SetResultString (Err_buf, NOFREE);
    return (0);
}

hidden WiredFunction
WMessage ()
{
    (void) WConcat ();
    if (Emacs_Err)
	return (0);
    FakeInteractive ();
    if (!Emacs_Err && ResultString) {
	Strncpy (Msg_buf, ResultString, MAXDSPLINELEN);
	message (FALSE, Msg_buf);
    }
    VoidResult ();
    return (0);
}

/* set-mini-string arranges that the given string will be displayed in the
 * miniwindow on the next display update, so that it appears to be prepended
 * to the contents of the minibuffer.  This is useful by announcement and
 * error hooks.  This differs from the message function in that the
 * announcement hook is not called to display the message; it is forced to
 * appear in the miniwindow even if announcements are displayed elsewhere.
 */
hidden WiredFunction
WSetMiniString ()
{
    char *s = getstr (FALSE, ": set-mini-string ");
    /* this next one makes my teeth itch, believe you me... 12-Apr-89 rehmi */
    static char buf[MINIBUFLEN+1];

    if (s) {
	Strncpy (buf, s, MINIBUFLEN);
	SetMiniString (buf);
    }

    return (0);
}


hidden WiredFunction
WErrorMessage ()
{
    /* concat calls StringArg who calls EvalArg and THAT checks if interactive
     *
     */
    (void) WConcat ();
    if (Emacs_Err)
	return (0);
    InheritCallersEI ();
	error2 (Err_string, ResultString);
    RevertEI ();
    VoidResult ();
    return (0);
}


/* WErrorAndExit
 */
hidden WiredFunction
WErrorAndExit ()
{
    error (Err_aborted);
    return (FAIL);
}


/* WSelfInsertAndExit
 */
hidden WiredFunction
WSelfInsertAndExit ()
{
    (void) WSelfInsert (-1);
    return (FAIL);
}




/*******************************************************************\
* 								    *
*		Reading typein from the minibuffer		    *
* 								    *
\*******************************************************************/

#define MINIBUFNAME  "  Minibuf"	
				    /* name of typein buffer used to collect
				     * command input from the user
				     */


/* CheckMiniBuffer verifies that the given frame's minibuffer exists and
 * switches to it.  If the given frame's minibuffer pointer is NULL or if it
 * points at a deleted buffer, CheckMiniBuffer creates a buffer, assigning a
 * unique name to it, and makes it be the current frame's minibuffer.  If the
 * current textframe has a miniwindow, it is made to view the newly created
 * minibuffer.
 * 
 * This is called by things that require that the minibuffer exist.  Although
 * the functions that delete and rename buffers explicitly refuse to act on
 * the frame's minibuffer, the minibuffer could be deleted while another frame
 * is current.  Rather than change all those places to check all frames, it is
 * better to check just before doing something that requires the buffer to
 * exist.
 */
CheckMiniBuffer (tf)
TextFrame *tf;
{
    register struct buffer *b = tf->tf_miniBuffer;

    if (b == NULLBUFFER || b->b_kind == DeletedBuffer) {
	char mbname[sizeof(MINIBUFNAME) + 5];
	register struct window *w = tf->tf_miniWindow;

/*	BufUniqueName (mbname, "%s%d", MINIBUFNAME, FALSE); /* don't ask */
	Sprintf (mbname, "%s%d", MINIBUFNAME, ((DspFrame *)tf)->df_frameIndex);
	SetBfn (mbname);
	MD_NEEDSCKP = FALSE;
	MD_WINFLAGS = WF_nomodeline;	/* win flags set from this */
	bf_cur->b_AutoFillHook = NULL;
	mode_cache.md_RightMargin = 9999;
	if (w)
	    TieWin (w, bf_cur);
	tf->tf_miniBuffer = bf_cur;
    } else {
	SetBfp (b);
    }
}

/* MBtypein reads typein from the minibuffer in the miniwindow.  If breaksp is
 * TRUE, exits when a SPACE is typed; otherwise, SPACE is treated just as any
 * other input character.  prompt is continuously displayed in the ministring
 * (which appears prepended to the minibuffer contents) while the user is
 * entering input, and serves to describe what is being asked for.  prefix is
 * the initial input string, as if the user had typed it.  MBtypein assumes
 * that ArgState == NoArg.
 */
hidden char   *
MBtypein (breaksp, prefix, prompt)
boolean         breaksp;
char           *prefix, *prompt;
{
    InputContext    oldInputContext;
    char            outer[MINIBUFLEN + 1];
    bufpos          OuterLen, OuterDot;
    char           *OuterReset;
    char	    sprompt[MINIBUFLEN + 1];
    char	   *result = NULL;
    boolean	    winIsTemp = FALSE;
    struct buffer  *oldb = bf_cur;

    Strncpy (sprompt, prompt, MINIBUFLEN);	/* save prompt in case it
						 * changes while we're reading
						 */
    PushMiniString (sprompt, &OuterReset);

    InitInputContext (&oldInputContext);
    SaveInputContext (&oldInputContext);

    /* Verify that the minibuffer still exists, creating it if necessary, and
     * switch to it.  Switch to the miniwindow, which is supposed to be
     * associated with the minibuffer.  If there is no miniwindow, then create
     * one temporarily by taking over the current window.  (Really this should
     * create a new window taking over just the bottom (or top) line, but the
     * most common case where there is no miniwindow is in one-line frames.
     */
    CheckMiniBuffer (curTextFrame);
    if (TFminiWindow) {
	SetWin (TFminiWindow);
    } else {
	winIsTemp = TRUE;
	WMakeMiniWindow ();
    }

    /* The current buffer is now the minibuffer. */
    PushLocalMap (breaksp ? &MAPmbLocalNS : &MAPmbLocal);

    OuterLen = LastAbsChar;
    if (OuterLen > MINIBUFLEN)
	OuterLen = MINIBUFLEN;
    OuterDot = dot;
    for (dot = 1; dot <= OuterLen; dot++)
	outer[dot - 1] = CharAt (dot);
    EraseBf (bf_cur);
    InsStr (prefix);
    {
	extern	    struct exob *MinibufEntryHook;
	(void) ExecuteHook (&MinibufEntryHook, (bufpos) 1, NoArg);
    }

    CMDminibufDepth++;
    SuspendCheckpointing ();	/* don't checkpoint while reading */
	STATE (STATE_MINIBUFINPUT);
	PushPfxArg (1, NoArg);
	{
	    InputContext oldCommandContext;

	    /* Arrange that dot be forced to the minibuffer by the command
	     * dispatcher before reading the next key.  If we didn't do this
	     * here, dot might jump, for example, to the location of the mouse
	     * if we were invoked by something bound to a mouse key.  In that
	     * case, the mouse had previously set up its own "next key"
	     * context, which we override here.
	     *
	     * We preserve the "next key" command context that the dispatcher
	     * will switch to to read the next key after this recursive edit.
	     */
	    oldCommandContext = CMDinputContext;
	    SaveInputContext (&CMDinputContext);
	    (void) WRecursiveEdit ();
	    CMDinputContext = oldCommandContext;
	}
	PopPfxArg ();
	STATE (STATE_NORMAL);
    ResumeCheckpointing ();
    CMDminibufDepth--;

    /* Verify and switch to the minibuffer in case user moved out of it or it
     * got deleted
     */
    CheckMiniBuffer (curTextFrame);
    PopLocalMap ();

    /* We rely on the fact that characters deleted from the end of a buffer do
     * not actually go away -- they still exist, but the buffer doesn't point
     * to them anymore.  The minibuffer now contains the string as typed by
     * the user.  We insert a zero at the end, making it into a
     * zero-terminated string, which also moves the gap to the end of the
     * buffer (so all the text is now contiguous).  Then we insert the
     * previous minibuffer contents (outer) at the beginning, remembering
     * where the new input begins, and "delete" those new characters from the
     * end of the buffer.  Thus, we wind up with the minibuf buffer containing
     * whatever it used to contain, with result pointing at the
     * zero-terminated new string lying just after it in memory but invisible
     * from the buffer.
     */
    InsertAt ((bufpos) (LastAbsChar + 1), '\0');
    SetDot (1);
    if (OuterLen)
	(void) InsCStr (outer, (bufpos) OuterLen);
    result = Emacs_Err ? NULL : &CharAt (OuterLen + 1);
    SetDot (OuterDot);
    DelBack ((bufpos) (LastAbsChar + 1),
	     (bufpos) (LastAbsChar - OuterLen));

    /* Restore the previous ministring.  If there was one when we started,
     * restore that; otherwise empty the ministring so that it will be cleared
     * on the next display update.
     */
    PopMiniString (sprompt, &OuterReset);

    /* If we created a miniwindow, delete it and revert the window to look at
     * the buffer it saw before.  BUG:  The window may wind up looking at a
     * different part of the buffer than it was before the typein if the
     * buffer is visible in more than one window.
     */
    if (winIsTemp) {
	WDeleteMiniWindow ();
	TieWin (curWin, oldb);
    }
    RestoreInputContext (&oldInputContext);
    RetireInputContext (&oldInputContext);

    /* Arrange that the prompt we just used should appear at the beginning of
     * the next "extended" message.  That is, if something were to call
     * message with the "extend" argument TRUE, that message will be tacked
     * onto our prompt.  Note that we are not displaying the prompt here;
     * anything that wants to display it must call "message (TRUE, msg)".  If
     * an error occurred, we assume that it generated a message of its own, so
     * we avoid stomping on it.
     */
    if (!Emacs_Err)
	Strncpy (buf, sprompt, sizeof (buf)-1);
    return (result);
}				/* MBtypein */


hidden char *TypeInPrompt;
hidden char *TypeInPrefix;
hidden int  TypeInBreakSpace;

StrFunc (WTypeInPrompt,	    TypeInPrompt);
StrFunc (WTypeInPrefix,	    TypeInPrefix);
IntFunc (WTypeInBreakSpace, TypeInBreakSpace);

hidden WiredFunction
WMiniWindowGetTypein ()
{
    int breaksp;
    char prefix[MAXMBUFINLEN + 1];
    char prompt[MAXMBUFINLEN + 1];
    register char *s;

    if (!interactive) {		    /* avoid recursion */
	breaksp = getnum ("");
	if (Emacs_Err)
	    return (0);
	s = getstr (FALSE, "");
	if (!s)
	    return (0);
	strncpy (prefix, s, MAXMBUFINLEN);
	s = getstr (FALSE, "");
	if (!s)
	    return (0);
	strncpy (prompt, s, MAXMBUFINLEN);
	s = MBtypein (breaksp, prefix, prompt);
	SetResultString (s ? s : "", NOFREE);
    }
    return (0);
}

/* BrGetstr reads a string from the minibuffer with prompt string prompt.
 * Whitespace will break iff breaksp is true.  The string "prefix" behaves
 * as though the user had typed that first.
 *
 * Returns:	NULL	if err was set
 *			or called from MLisp with non-string arg
 *		pointer to string read from MLisp arg stack,
 *			or read interactively from minibuffer
 *
 */
visible char   *
BrGetstr (breaksp, prefix, prompt)
boolean         breaksp;
char           *prefix, *prompt;
{
    extern struct exob *TypeInHook;
    int		rv;

    if (Emacs_Err)
	return (NULL);

    if (interactive) {
	if (!TypeInHook) {
	    /* We are being called interactively but no extension language
	     * typein handler has been installed.  Read the string from the
	     * miniwindow.
	     */
	    return (MBtypein (breaksp, prefix, prompt));
	}
    }
    if (interactive) {
	/* We are being called interactively, but a handler has been
	 * installed.  Set things up so it can get its parameters and invoke
	 * it.  It will leave the string in the extension language result
	 * variable.  Usually this handler will read a string via a dialog
	 * with the user.
	 */
	extern struct exob *TypeInHook;

	SuspendGeneration ();	/* don't record this as MLisp */
	TypeInPrompt = prompt;
	TypeInPrefix = prefix;
	TypeInBreakSpace = breaksp;
	rv = ExecuteBound (TypeInHook);
	TypeInPrompt = "";
	TypeInPrefix = "";
	ResumeGeneration ();
    } else {
	/* we are being called from an MLisp-called function.  Instead of
	 * prompting for a string we evaluate it from the arg list.
	 */
	PushPfxArg (1, NoArg);
	rv = StringArg (EI.Nis);
	PopPfxArg ();
    }

    if (rv == FAIL || Emacs_Err || !ResultIsString) {
	error (Err_stringexpected);
	return (NULL);
    }

    /* Now the string is in the extension language result, having been put
     * there by the typein hook if interactive, or by the argument of this
     * function.
     */
    if (ResultString == NULL) {
	SetResultFree (FALSE);
	return (NULL);
    } 

    if (ResultString[ResultLength]) {
	/* The result is not null-terminated.  Return a null terminated copy
	 * of ResultString, which is at most MAXMBUFINLEN chars long, in a
	 * static.
	 */
	static char     holdit[MAXMBUFINLEN + 1];
	register bufpos len;

	len = MIN (ResultLength, MAXMBUFINLEN);
	Bcopy (ResultString, holdit, len);
	holdit[len] = '\0';
	return (holdit);
    }
    return (ResultString);
}

hidden WiredFunction
WMiniBuffer ()
{
    SetResultString (TFminiBuffer ? TFminiBuffer->b_name : MINIBUFNAME, NOFREE);
    return (0);
}

/***************************************************************************\
* 									    *
* 			     Module Initialization			    *
* 									    *
\***************************************************************************/


visible
SymsOfMiniBuf ()
{
    StatusMessageMask = 3;

    DefIntVar ("last-msg-number",		&Last_msg);
    DefIntVar ("status-message-mask",		&StatusMessageMask);

#if    FULL_EMACS
    ShowFunctionInError = TRUE;

    DefIntVar ("show-function-in-error",	&ShowFunctionInError);
#endif

    DefOperator ("announcement-message", WAnnouncementMessage);
    DefOperator ("error-and-exit",	WErrorAndExit);
    DefOperator ("message",		WMessage);
    DefOperator ("error-message",	WErrorMessage);
    DefOperator ("review-message",	WReviewMessage);
    DefOperator ("last-error-message",	WLastErrorMessage);
    DefOperator ("self-insert-and-exit", WSelfInsertAndExit);

    DefOperator ("&typein-prompt",	WTypeInPrompt);
    DefOperator ("&typein-prefix",	WTypeInPrefix);
    DefOperator ("&typein-break-space",	WTypeInBreakSpace);

    DefOperator ("set-mini-string",	WSetMiniString);
    DefOperator ("mini-window-get-typein", WMiniWindowGetTypein);
    DefOperator ("mini-buffer",		WMiniBuffer);
}
