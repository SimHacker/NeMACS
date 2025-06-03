/* morsecmd.c		Emacs commands dealing with Morse code output
 */

#include "config.h"
#include "defs.h"
#include "exob.h"

#include "Trm.h"	    /* curTrm */

Wsetspeed ()
{
    int speed = getnum (": set-morse-speed (wpm) ");

    if (!Emacs_Err)
	MorseSpeed (speed);
    return (0);
}

Wmorse ()
{
    char *s = getstr (FALSE, ": morse ");

    if (s && curTrm)		/* don't try if session is detached */
	MorseSendString (s);
    return (0);
}

InitMorse ()
{
    MorseSpeed (18);
}

SymsOfMorse ()
{
    DefOperator ("set-morse-speed",	Wsetspeed);
    DefOperator ("morse",		Wmorse);
}
