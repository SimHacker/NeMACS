/* keyecho.c	echo input keystrokes
 * 
 *		Copyright(c) 1986,1987	Unipress Software, Inc.
 *
 * Functions in this module are called by the key-reader (GetChar) and
 * command-key-dispatcher (ProcessKeys) in keyboard.c to echo keystrokes as
 * they are typed (usually after a timeout has elapsed).
 * 
 *  EchoInit	called just before reading the first key in a sequence.
 *
 *  ResetKeyEcho  called just after reading an unbound key sequence.
 *
 *  SetKeyEcho	called after reading any key in a command sequence.
 *
 *  EchoFinal	called just before executing the binding of the final key
 *		in a sequence.
 *  EchoTimeOut	called when a keyboard read times out for the first time.
 *
 *  EchoRead	called when a character is read (not necessarily command char)
 *
 * NOTE:  EchoRead is called upon every key typed or read from a keyboard
 * macro.  SetKeyEcho is called upon every such key that is part of a command
 * key sequence, while EchoInit and EchoFinal are called at the beginning and
 * end of every command key sequence, respectively.
 */

/* +++ CONFIG +++ */

#define ECHOKEYS	TRUE	/* TRUE if keystrokes to echo in minibuf */

/* --- CONFIG --- */


#include "config.h"
#include "defs.h"
#include "messages.h"

#include "exob.h"		/* for DefOperator */
#include "buffer.h"		/* for mlgen.h */
#include "Chan.h"

#include "mlgen.h"		/* for SuspendGeneration, ResumeGeneration */
#include "keyboard.h"		/* for KeyToStr */

#if ECHOKEYS
visible char     KeyBuf[10];	/* Buffer for keys from GetChar */
visible int      NextK;		/* Next index into KeyBuf */
visible SysIntVar EchoKeys;	/* >= 0 iff we are to echo keystrokes */
visible SysIntVar EchoArg;	/* >= 0 iff we are to echo arg */

visible int      Echo1, Echo2;	/* Stuff for final echo.  Echo1 is set in
				 * EchoThem when a non-final echo occurs.  It
				 * is copied to Echo2 after a key is read, and
				 * then zeroed.  If Echo2 is < 0 (this is set
				 * by the EchoString routine), a final echo
				 * may be done on the way out of GetKey.
				 */

/* EchoThem displays the partially-typed keystroke sequences and prefix
 * arguments in the minibuffer upon the first timeout after AwaitEvent is
 * called.  If notfinal is -1, the display will not be updated.
 */
visible
EchoThem (notfinal)
register int    notfinal;
{
    char           *dash = notfinal ? "-" : "";
    char            ks[40];
    extern struct exob *KeyTimeOutHook;

    /* if there is a key-timeout-hook installed, call it with the value of
       notfinal as a prefix argument.  If it returns nonzero, exit without
       displaying the key sequence. */
    /* NOTE:  The key timeout hook cannot exit Emacs.  To fix this, the
       value returned by ExecuteHook would have to be returned by EchoThem,
       and ProcessKeys would have to exit if EchoThem returns -1. */
    if (notfinal >= 0 && KeyTimeOutHook) {
	int rv;

	SuspendGeneration ();	    /* don't record this boundname as MLisp */
	rv = ExecuteHook (&KeyTimeOutHook, (bufpos) notfinal, HaveArg);
	ResumeGeneration ();

	if (rv != 0)
	    return;
	/* If the hook function "succeeded" by returning a zero integer value,
	   we assume that it did whatever echoing should be done, or that it
	   wants to suppress echoing, so we return without echoing. */
	if (ResultIsInteger && ResultInteger == 0)
	    return;
    }
    if (EchoArg >= 0 && ArgState != NoArg) {
	if (EchoKeys >= 0 && NextK)
	    Sprintf (ks, "Arg: %ld %s%s", (long) PrefixArg,
		     KeyToStr (KeyBuf, NextK), dash);
	else
	    Sprintf (ks, "Arg: %ld", (long) PrefixArg);
    } else {
	if (EchoKeys >= 0 && NextK)
	    Sprintf (ks, "%s%s", KeyToStr (KeyBuf, NextK), dash);
	else
	    return;
    }
    message (FALSE, ks);
    if (notfinal)
	Echo1++;		/* set echoed-flag */
    if (notfinal >= 0)
	DoDsp (FALSE);
}

/* EchoString returns to MLisp the keys typed so far in the current command.
 * This is the string echoed in the message area.  If given a string argument,
 * sets the echoed string to that string.  This is useful for ^Q, for example.
 */
hidden WiredFunction
WEchoString ()
{
    register bufpos	    len;

    if (HasArg (1) && StringArg (1) == SUCCEED) {
	if ((len = ResultLength) >= sizeof KeyBuf)
	    len = sizeof KeyBuf - 1;
	Bcopy (ResultString, KeyBuf, len);
	NextK = len;
	Echo2 = -1;
    }
    SetResultCString (KeyBuf, NextK, NOFREE);
    return (0);
}

SymsOfKeyEcho ()
{
    EchoKeys		= TRUE;
    EchoArg		= TRUE;

    DefIntVar ("echo-keystrokes",		&EchoKeys);
    DefIntVar ("echo-argument",			&EchoArg);

    DefOperator ("echo-string",		WEchoString);
}

#else /* ECHOKEYS */

EchoInit () { }
SetKeyEcho ()	{ }
ResetKeyEcho ()	{ }
EchoFinal ()	{ }
EchoTimeOut ()	{ }
EchoRead () { }
EchoString ()	{ }
SymsOfKeyEcho ()    { }

#endif /* ECHOKEYS */

