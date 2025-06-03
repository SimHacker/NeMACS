/* keymem.c	remembers input keystrokes in keyboard macros and push-back
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"
#include "exob.h"

#include "keyboard.h"		/* GlobalMap */
#include "event.h"		/* InputEvent */

#if MALLOC_KBD_MACROS
#include "emalloc.h"
#endif


#include "DspTextFrame.h"
#include "window.h"



/***************************************************************************\
* 									    *
* 		 Key memory for kbd macros and last-keys-struck		    *
* 									    *
\***************************************************************************/

/* GetKeyMemoryEvent sets up the given event to be a key input event for the
 * next character on the push-back stack (as placed there by the input
 * encoding mechanism or by push-back-character), or from the keyboard macro
 * currently being played back, if any.  Returns SUCCEED if the event has been
 * filled in with a stored event, or FAIL if no such characters are available.
 * Returns an EC_EOF event if the end of a keyboard macro has been reached.
 */
visible int
GetKeyMemoryEvent (evp)
InputEvent *evp;
{
    register KeyMem *km = &curCmdDispatcher->cd_keyMem;

    if (km->km_pushedBack > km->km_pushedBackStackBottom
	|| km->km_pushedBack > km->km_pushedCharStack) {
	SetEventChar (evp, CharMask (*--km->km_pushedBack));
    } else {
	if (!ReplayingKbdMacro ())
	    return (FAIL);

	if (--km->km_memLen < 0 || Emacs_Err) {
	    km->km_memLen = 0;
	    km->km_memPtr = NULLCHARP;
	    SetEventCode (evp, EC_EOF);
	    return (SUCCEED);
	}
	SetEventChar (evp, CharMask (*km->km_memPtr++));
    }
    return (SUCCEED);
}

/* Remember places the given character in the keystroke history (KMlastKeys)
 * where it may be recalled by last-keys-struck, and appends it to the
 * currently open keyboard macro if there is one open.
 */
visible
Remember (c)
int c;
{
    register KeyMem *km = &curCmdDispatcher->cd_keyMem;

    if (km->km_lastKeysNext >= LASTKEYMEMLEN)
	km->km_lastKeysNext = 0;
    km->km_lastKeys[km->km_lastKeysNext++] = c ? c : 0200;
    if (!km->km_remembering)
	return;
    km->km_memBuf[km->km_memNext++] = c;
    if (km->km_memNext >= MAXKBDMACLEN) {
	km->km_remembering = FALSE;
	error (Err_kbd1);
    }
}



/* execute-string executes the given string as if it were the body of a
 * keyboard macro, according to the current local and global keymaps.
 */
hidden WiredFunction
WExecuteString ()
{
    register char  *s;
    bufpos	    len;

    if (s = GetCStr (&len, ": execute-string ")) {
	char       *buf;

	DoMalloc (buf, (char *), len, return (0), "WExecuteString");
	Bcopy (s, buf, len);
	(void) ExecStr (buf, len);
	DoFree (buf, "WExecuteString");
    }
    VoidResult ();
    return (0);
}


visible WiredFunction
WStartRemembering ()
{
    if (KMremembering)
	error (Err_kbd2);
    else if (!ReplayingKbdMacro ()) {
	KMremembering = TRUE;
	KMmemUsed = KMmemNext = 0;
	message (FALSE, Msg_remembering);
    }
    TFSetCant1LineOpt (TRUE);    /* so mode line will update */
    return (0);
}

visible WiredFunction
WStopRemembering ()
{
    if (KMremembering) {
	KMremembering = FALSE;
	message (FALSE, Msg_kybdmacrodefed);
    }
    TFSetCant1LineOpt (TRUE);    /* so mode line will update */
    return (0);
}


/* ExecuteKeyboardMacro executes the current keyboard macro.  It will not allow
 * itself to execute recursively.
 */
visible WiredFunction
WExecuteKeyboardMacro ()
{
    register KeyMem *km = &curCmdDispatcher->cd_keyMem;

    if (km->km_remembering) {
	error (Err_kbd3);		    /* already defining kbd macro */
	km->km_remembering = FALSE;
	SetInputSource (NULLCHARP, 0);	    /* future input comes from kbd */
    } else if (km->km_executing)
	error (Err_kbd4);		    /* executing prev. kbd macro */
    else if (km->km_memUsed == 0)
	error (Err_kbd5);		    /* no kbd macro defined */
    else {
	register bufpos i = PrefixArg;

	SetPfxArg (1, NoArg);
	km->km_executing = TRUE;
	do {
	    (void) ExecStr (km->km_memBuf, km->km_memUsed);
	} while (!Emacs_Err && --i > 0);
	km->km_executing = FALSE;
    }
    return (0);
}


/************  pushing chars back into the keyboard input queue  **********/

/*
 * PushBack
 * PushBackString
 * PushBackCharacter
 */

visible
PushBack (c)
int             c;
{
    if (KMpushedBack >= KMpushedCharStack + PUSHEDCHARSTACKSIZE)
	error (Err_kbd6);
    else
	*KMpushedBack++ = c;
}

hidden WiredFunction
WPushBackString ()
{
    register char  *s;
    bufpos	    n;

    s = GetCStr (&n, ": push-back-string ");
    if (s) {
	s += n;
	/* push the string starting from the end. */
	while (--n >= 0 && !Emacs_Err)
	    PushBack ((int) *--s);
    }
    return (0);
}


hidden WiredFunction
WPushBackCharacter ()
{
    register char  *c;

    c = getkey (&MAPglobal, ": push-back-character ");
    if (c != NULLCHARP && !Emacs_Err)
	PushBack ((int) *c);
    return (0);
}


/***************************************************************************\
* 									    *
* 			      Wired functions				    *
* 									    *
\***************************************************************************/


/* WLastKeys returns the last N keys struck.
 */
hidden WiredFunction
WLastKeys ()
{
    register int    i;
    register char  *s;

    s = KMlastKeysBuf;
    /* Sigh...  the things we do in the name of efficiency.  Unrotate the
     * string as it's in a circular buffer.
     */
    if (KMlastKeys[LASTKEYMEMLEN]) {
	for (i = KMlastKeysNext; i < LASTKEYMEMLEN;)
	    *s++ = CharMask (KMlastKeys[i++]);
	for (i = 0; i < KMlastKeysNext;)
	    *s++ = CharMask (KMlastKeys[i++]);
	i = LASTKEYMEMLEN;
    } else {
	for (i = 0; i < KMlastKeysNext;)
	    *s++ = CharMask (KMlastKeys[i++]);
    }
    /* i now holds the number of characters in the memory */
    {
	register int    n;

	if (HasArg (1)) {
	    n = NumericArg (1);
	    if (n == 0)		/* if given zero, try to get last command */
		n = KMlastKeysNext - KMlastCommandBoundary;
	} else
	    n = 0;		/* if given no arg, return all keystrokes */
	if (n < 0)
	    n = 0;
	if (n == 0 || n > i)    /* return all of them if given no arg */
	    n = i;
	SetResultCString (KMlastKeysBuf + i - n, n, NOFREE);
    }
    return (0);
}

/* WSaveInputRedirection saves the currently executing string and stops
 * executing it.  Also saves any pushed-back characters for later.  The
 * intention is for routines that really need to go directly to the terminal
 * for information, such as the single-step handler.
 */
hidden WiredFunction
WSaveInputRedirection ()
{
    register int    rv;
    char           *LPushed = KMpushedBackStackBottom;

    KMpushedBackStackBottom = KMpushedBack;

    PushInputSource (NULLCHARP, 0);
	rv = WProgN ();
    PopInputSource ();

    KMpushedBackStackBottom = LPushed;
    return (rv);
}

IntFunc (WRemembering, KMremembering);
IntFunc (WReplayingKbdMacro, ReplayingKbdMacro ());

/***************************************************************************\
* 									    *
* 			   Module Initialization			    *
* 									    *
\***************************************************************************/

visible
AllocKeyMem (km)
KeyMem *km;
{
#if MALLOC_KBD_MACROS
    DoMalloc (km->km_memBuf, (char *), MAXKBDMACLEN,
	      return (FAIL), "InitKeyMem:memBuf");
    DoMalloc (km->km_lastKeys, (char *), LASTKEYMEMLEN,
	      return (FAIL), "InitKeyMem:lastKeys");
    DoMalloc (km->km_lastKeysBuf, (char *), LASTKEYMEMLEN + 1,
	      return (FAIL), "InitKeyMem:lastKeysBuf");
#endif
    return (SUCCEED);
}

visible success
InitKeyMem (km)
register KeyMem *km;
{
    km->km_pushedBack = km->km_pushedBackStackBottom
	= km->km_pushedCharStack;
    km->km_memPtr = NULL;
    km->km_memLen = 0;		/* probably not necessary */
    km->km_memUsed = 0;
    km->km_remembering = km->km_executing = FALSE;
    km->km_lastKeysNext = FALSE;
    return (SUCCEED);
}

SymsOfKeyMem ()
{
    DefOperator ("execute-keyboard-macro", WExecuteKeyboardMacro);
    DefOperator ("execute-string",	WExecuteString);
    DefOperator ("start-remembering",	WStartRemembering);
    DefOperator ("stop-remembering",	WStopRemembering);
    DefOperator ("remembering-keystrokes", WRemembering)
    DefOperator ("replaying-keyboard-macro", WReplayingKbdMacro)
    DefOperator ("last-keys-struck",	WLastKeys);
    DefOperator ("save-input-redirection", WSaveInputRedirection);
    DefOperator ("push-back-character", WPushBackCharacter);
    DefOperator ("push-back-string",	WPushBackString);
}
