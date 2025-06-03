/* D.unix/dsleep.c	sleep for n deciseconds
 *
 * HISTORY
 * {1}	5-Nov-82  Chris Torek (chris) at University of Maryland
 *	Created.
 */
#include "config.h"
#include "defs.h"

#include "SysSignal.h"

static          alarmed;
/*int             (*sigset ()) ();*/

/* This tries not to interfere with other alarms.  If an alarm is scheduled to
   go off during the sleep interval,  the sleep ends at that time and the
   alarm is delivered 1 second later. */
dsleep (n)
unsigned        n;		    /* deciseconds */
{
    int             sleepx ();
    unsigned        altime;
    int             (*alsig) ();

    if (n == 0)
	return;
    altime = dalarm (10000);	/* time to maneuver */
    if (altime) {		/* alarm already set */
	if (altime > n)
	    altime -= n;	/* alarm should go off again later */
	else {
	    n = altime;		/* sleep ends early */
	    altime = 1;		/* and alarm goes off again later */
	}
    }
    alsig = sigset (SIGALRM, sleepx);
    sighold (SIGALRM);
    alarmed = 0;
    dalarm (n);
    while (!alarmed) {
	sigpause (SIGALRM);
	sighold (SIGALRM);
    }
    (void) sigset (SIGALRM, alsig);
    dalarm (altime);
    sigrelse (SIGALRM);
}

static
sleepx ()
{
    alarmed++;
}
