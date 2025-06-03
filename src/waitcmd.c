/* waitcmd.c	
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *
 * This module contains functions that wait for specified intervals.
 * Some update the display before waiting, others do not.
 * Some may be interrupted by typing input, others may not.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGSTDERR	TRUE	    /* uncomment to enable debug logging */
#include "debuglog.h"

#include "event.h"		/* for EC_* */
#include "Trm.h"		/* for curTrm, TTinputPending */

#include "DspTextFrame.h"

#include "exob.h"



/* These choose which of several functions to use to pause for a given time.
 *
 * WAIT_SELECT	    uses the select(2) system call
 *
 * WAIT_PADCHARS    wait by sending the proper number of pad characters.
 *		    This only works well on serial tty lines.
 *
 * WAIT_SLEEP	    sleep cannot be interrupted by pending input, so
 *		    StopOnPendingInput is ineffective here.  This should
 *		    only be used if there is no other way.
 */
#define WAIT_SELECT	FALSE	/* TRUE to use select(2) system call */
#define WAIT_PADCHARS	TRUE	/* TRUE to compile WaitPadChars */
#define WAIT_SLEEP	FALSE	/* TRUE to compile WaitSleep */


#if HAS_SELECT
#   undef   WAIT_PADCHARS
#   undef   WAIT_PADSLEEP
#   undef   WAIT_SELECT
#   define  WAIT_PADCHARS   FALSE
#   define  WAIT_PADSLEEP   FALSE
#   define  WAIT_SELECT	    TRUE
#endif

#if SYS_MAC
#   undef   WAIT_PADCHARS
#   define  WAIT_PADCHARS   FALSE
#endif

#if MACH_NTDV1
#   undef   WAIT_SLEEP
#   define  WAIT_SLEEP	    TRUE
#endif


/* WaitDS is installed as the default SysWait function used by DoWait.
 * It returns after the number of tenth-seconds have elapsed, or, if the
 * StopOnPendingInput argument is nonzero, when it detects pending input.
 */
/*ARGSUSED*/
visible
WaitDS (deciseconds, StopOnPendingInput)
unsigned int deciseconds;
boolean StopOnPendingInput;
{
#if WAIT_SELECT
    SelectWaitDS (deciseconds, StopOnPendingInput);
#endif
#if WAIT_PADCHARS
    WaitPadChars (deciseconds, StopOnPendingInput);
#endif
#if WAIT_SLEEP
    register unsigned int t = DSecToSec (deciseconds);
    sleep (t);
#endif
}

/* WaitMS waits for the given number of milliseconds.  It cannot be
 * interrupted.
 */
visible
WaitMS (milliseconds)
int milliseconds;
{
#if WAIT_SELECT
    SelectWaitMS (milliseconds);
#endif
}

/* DoWait updates the display if UpdateDsp is TRUE, and then waits for the
 * given number of deciseconds.  If StopOnPendingInput is TRUE, input typed by
 * the user will 
 */
hidden int
DoWait (t, UpdateDsp, StopOnPendingInput)
register unsigned int t;	/* deciseconds */
boolean UpdateDsp;		/* update display before waiting */
boolean StopOnPendingInput;	/* stop waiting if input becomes pending */
{
    if (UpdateDsp) {
	if (!IsTrmStarted (curTrm) || TTinputPending)
	    return;
	DoDsp (TRUE);
	TFSetCant1LineOpt (TRUE);	/* {2} */
    }

    if (t == 0 || t > 600)	    /* note t is unsigned so can't be < 0 */
	return;
    WaitDS (t, StopOnPendingInput);
    return;
}

/* WWaitFor waits for the given number of deciseconds.  Does not update the
 * screen, and is not interruptible by pending input.  It *is* interruptible
 * by ^G interrupts, or is supposed to be, at least.
 */
hidden WiredFunction
WWaitFor ()
{
    register unsigned t = (unsigned int) getnum (": wait-for ");

    DoWait (t, FALSE, FALSE);
    return (0);
}

/* WSitFor makes the cursor sit for the given number of deciseconds.  Updates
 * screen before waiting.  Wait is interruptible by pending input.
 */
hidden WiredFunction
WSitFor ()
{
    register unsigned t;

    FreeResult ();
    t = (unsigned int) getnum (": sit-for ");
    DoWait (t, TRUE, TRUE);
    return (0);
}


/* WSleepFor sleeps for n seconds without updating the display (ACT 18-Oct-82).
 * This is obsolete; use WaitFor instead.
 */
hidden WiredFunction
WSleepFor ()
{
    register unsigned int t = (unsigned int) getnum (": sleep-for ");

    if (t >= 1 && t <= 10)
	sleep (t);
    return (0);
}

/***************************************************************************\
* 									    *
* 			   Module Initialization			    *
* 									    *
\***************************************************************************/


SymsOfWaitCmd ()
{
    DefOperator ("sit-for",		WSitFor);
    DefOperator ("wait-for",		WWaitFor);
    DefOperator ("sleep-for",		WSleepFor);
}
