/* D.unix/sleep.c   version of sleep that uses 4.1 signal mechanism
 *
 * HISTORY
 * {1}	5-Nov-82  Chris Torek (chris) at University of Maryland
 *	Created.
 */
#include "config.h"

#if SYS_4_1			/* conditionalize the whole file */
#include "SysSignal.h"

static          alarmed;
/*int             (*sigset ()) ();*/

/* This tries not to interfere with other alarms.  If an alarm is scheduled to
   go off during the sleep interval,  the sleep ends at that time and the
   alarm is delivered 1 second later. */
sleep (n)
unsigned        n;
{
    int             sleepx ();
    unsigned        altime;
    int             (*alsig) ();

    if (n == 0)
	return;
    altime = alarm (1000);	/* time to maneuver */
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
    alarm (n);
    while (!alarmed) {
	sigpause (SIGALRM);
	sighold (SIGALRM);
    }
    (void) sigset (SIGALRM, alsig);
    alarm (altime);
    sigrelse (SIGALRM);
}

static
sleepx ()
{
    alarmed++;
}
#else /* SYS_4_1 */
#   ifndef lint
    DummySleep () { }	/* to keep symbol table from being empty */
#   endif
#endif /* SYS_4_1 */
