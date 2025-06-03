/* Kbd.c	    read input from user input device
 *
 *		Copyright(c) 1987	Unipress Software, Inc.
 *
 */
#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define	DEBUGSTDERR	TRUE	/* uncomment to enable debugging */
#include "debuglog.h"

#include "emalloc.h"

#include "event.h"		/* MasterEvents */

#include "SysTypes.h"
#include "SysError.h"
#include "sigport.h"

#include "Trm.h"		/* for TTHasMeta */
#include "Chan.h"		/* Channel */
#include "exob.h"		/* DefOperator */


/***************************************************************************\
* 									    *
* 				The Kbd device				    *
* 									    *
\***************************************************************************/


/* GetKbdEvent reads a user input event from the push-back stack, or
 * from the currently executing keyboard macro, or from the keyboard device,
 * in that order.  This will return immediately if called when AwaitEvent says
 * there is EM_UserInput pending; otherwise, it may block waiting for input
 * from the keyboard device.
 */
visible
GetKbdEvent (ch, evp)
register Channel *ch;
register InputEvent *evp;
{
    if (GetKeyMemoryEvent (evp) == SUCCEED)
	return;

    if (ch->ch_inputCount > 0) {
	ch->ch_inputCount--;
	SetEventChar (evp, *ch->ch_inputPointer++ & 0xff);
    } else {
	SysKbdGetEvent (ch, evp);

	if (EventCodeOf (evp) == EC_ChanInDone) {
	    ch->ch_inputPointer = ch->ch_inputBuffer;
	    ch->ch_inputCount--;
	    SetEventChar (evp, *ch->ch_inputPointer++ & 0xff);
	}
    }
    if (IsKeyEvent (evp)) {
	register int c = EventCharOf (evp);
	register KbdDevice *kbd;

	kbd = &(((Trm *) ch)->t_cmdDispatcher->cd_kbdDevice);

#if CHARMAP
	c = kbd->k_charMap[c & (CHARMAPSIZE-1)]; /* below handles c<0 */
#endif
	if (TTHasMeta && (c & 0200)) {	    /* if char had bit 7 on */
	    PushBack (c & 0177);		    /* prefix it with Meta */
	    Remember ((int) kbd->k_metaPrefixChar); /* turn bit 7 off */
	    Remember (c & 0177);
	    c = kbd->k_metaPrefixChar;
	} else {
	    c = CharMask (c);
	    Remember (c);
#if KANJI
	    if (kbd->k_kanjiState)		/* nothing else uses this */
		kbd->k_kanjiState = FALSE;
	    else
		kbd->k_kanjiState = Is2ByteChar(c);
#endif
	}
	SetEventChar (evp, c);
    }
    if (ch->ch_inputCount <= 0)
	ch->ch_inputPointer = ch->ch_inputBuffer;
    ch->ch_inputPending = (ch->ch_inputCount > 0);
}


/***************************************************************************\
* 									    *
* 			    Input Character Mapping			    *
* 									    *
\***************************************************************************/


#if CHARMAP

/* InitCharMap sets the character mapping vector of the given KbdDevice to be
 * the identity vector, i.e., each character maps to itself.
 */
InitCharMap (kbd)
register KbdDevice *kbd;
{
    register int i;

    for (i = 0; i < CHARMAPSIZE; i++)	kbd->k_charMap[i] = i;
}

hidden WiredFunction
WInitCharMap ()
{
    InitCharMap (&CMDkbdDevice);
    return (0);
}

hidden WiredFunction
WMapChar ()
{
    register unsigned int c = CharMask (NumericArg (1));
    int rv;

    if (Emacs_Err)
	return (0);
    rv = KBDcharMap[c];
    if (HasArg (2)) {
	int mapto = NumericArg (2);
	if (!Emacs_Err)
	    KBDcharMap[c] = mapto;
    }
    SetResultInteger (rv);
    return (0);
}
#endif /* CHARMAP */


/***************************************************************************\
* 									    *
* 			    Miscellaneous				    *
* 									    *
\***************************************************************************/

/* pending-input returns MLisp value nonzero if (a) input pending or (b) we
 * can't tell.
 * This does not account for pushed-back characters because they are not
 * supposed to be considered as user input.
 */
hidden WiredFunction
WKeysPending ()
{
    FreeResult ();
    SetResultInteger (ChanCheckCmdPending ((Channel *) curTrm));
    return (0);
}

/* simulate-keyboard-input stuffs the given string into the current terminal
 * exactly as if it had been typed by the user.  The string will be recorded
 * in the keystroke history referenced by last-keys-struck, and in the
 * keyboard macro if one is being recorded.  This differs from
 * push-back-string, which stuffs a string that is *not* remembered by
 * last-keys-struck, and is not recorded in the keyboard macro.
 */
hidden WiredFunction
WSimulateKeyboardInput ()
{
    bufpos len;
    char *s = GetCStr (&len, ": simulate-keyboard-input ");

    if (s)
	ChanSimulateInput ((Channel *) curTrm, s, len);

    return (0);
}

/***************************************************************************\
* 									    *
* 			Init, Suspend, Resume, Quit			    *
* 									    *
\***************************************************************************/

/* InitKbd initializes the internal state of the KbdDevice associated with
 * the given Trm.  It does *not* do anything to the keyboard device itself.
 */
InitKbd (kbd)
KbdDevice *kbd;
{
#if CHARMAP
    (void) InitCharMap (kbd);
#endif
    kbd->k_metaPrefixChar 	= ESC;
}

SymsOfKbd ()
{
    DefIntVar ("meta-prefix-char",		&KBDmetaPrefixChar);
    DefIntVar ("map-meta-to-prefix",		(int *) &TTHasMeta);

    DefOperator ("pending-input",		WKeysPending);
    DefOperator ("simulate-keyboard-input",	WSimulateKeyboardInput);

#if CHARMAP
    DefOperator ("map-input-character",		WMapChar);
    DefOperator ("init-input-character-map",	WInitCharMap);
#endif
}
