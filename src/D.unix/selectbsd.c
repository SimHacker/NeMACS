/* selectbsd.c	    Berkeley-style select
 *
 *		Copyright(c) 1987	Unipress Software, Inc.
 *
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#if HAS_SELECT

#include "event.h"		/* for SELECT ChanEventMask et al */
#include "Trm.h"		/* only for TTinStream */

#include <sys/time.h>		/* for timeval arg to select */

extern int	    select ();

#if	FD_SETSIZE > 32
/*
 * The following three routines implement setting, clearing, and checking
 * multiple descriptors in fd_sets on machines where it can't be done
 * with macros because the fd_set.fds_bits array has more than one element.
 */

void
fd_setm (bits, target)
    fd_set	*bits,
		*target;
{
    register int	i = sizeof bits->fds_bits / sizeof bits->fds_bits[0];

    while (--i >= 0)
	target->fds_bits[i] |= bits->fds_bits[i];
}

void
fd_clrm (bits, target)
    fd_set	*bits,
		*target;
{
    register int	i = sizeof bits->fds_bits / sizeof bits->fds_bits[0];

    while (--i >= 0)
	target->fds_bits[i] &= ~bits->fds_bits[i];
}

/*
 * fd_issetm returns TRUE iff any of the bits set in bits are set in target
 * as well.
 */
boolean
fd_issetm (bits, target)
    fd_set	*bits,
		*target;
{
    register int	i = sizeof bits->fds_bits / sizeof bits->fds_bits[0];

    while (--i >= 0)
	if (target->fds_bits[i] & bits->fds_bits[i])
	    return (TRUE);
    return (FALSE);
}
#endif	/* FD_SETSIZE > 32 */


/* DoSelect calls select with the proper arguments.
 * Note that the timeout 'timo' is in deciseconds.
 */
#define DoSelect(result,nfd,inp,outp,timo)  if (NLINT) { \
	struct timeval tv; \
    	tv.tv_sec = timo / 10; \
    	tv.tv_usec = (timo * 100000) % 1000000; \
	result = select (nfd, (int *) inp, (int *) outp, (int *) NULL, &tv); \
    } else



/* SelectAwaitEvent waits for one or more of the events specified in the mask
 * to occur, and returns the number of events in the mask.
 */
visible int
SelectAwaitEvent (evm)
ChanEventMask *evm;
{
    register int cc;
    extern unsigned int EventTimeout;

    DoSelect (cc, NOFILE, &evm->ichans, &evm->ochans, EventTimeout);
    evm->timeout = (cc == 0) ? EC_Timeout : 0;
    return (cc);
}


/* EngineInputAvailable returns TRUE if there are any user input events
 * waiting to be read from the input engine stream, or returns FALSE
 * immediately if no events are pending.  When this returns TRUE, GetNextEvent
 * will read an event immediately.  The event may not be a command event; it
 * may also be a mouse motion event, refresh event, etc.  To test only for
 * pending command events (e.g., to decide whether to pause screen refresh),
 * use TTCommandEventPending.
 */
visible boolean
EngineInputAvailable ()
{
#if 1
    fd_set  c_ichans;
    int cc;

    FD_ZERO (&c_ichans);
    FD_SET (TTinStream, &c_ichans);
    DoSelect (cc, NOFILE, &c_ichans, NULL, 0);
    return (cc > 0);
#else
    int in;
    struct timeval tv;

    tv.tv_sec = tv.tv_usec = 0;		/* poll */
    in = 1 << TTinStream;
    return ( select (NOFILE, &in, (int *) 0, (int *) 0, &tv) > 0 );
#endif
}

/* SelectWaitMS waits for the given number of milliseconds.  It cannot be
 * interrupted.
 */
visible
SelectWaitMS (milliseconds)
int milliseconds;
{
    struct timeval tv;

    tv.tv_sec	= milliseconds / 1000;
    tv.tv_usec	= (milliseconds * 1000) % 1000000;

    (void) select (NOFILE, (int *) 0, (int *) 0, (int *) 0, &tv);
    
}

/* SelectWaitDS uses the select system call to pause for a given number of
 * deciseconds, optionally interruptible by the appearance of pending input.
 * This is invoked by wait-for and sit-for.  Returns zero if timed out, or 1
 * if interrupted by pending input.
 */
visible int
SelectWaitDS (deciseconds, StopOnPendingInput)
unsigned int deciseconds;
boolean StopOnPendingInput;
{
    fd_set inmask;
    int cc;

    FD_ZERO (&inmask);
    if (StopOnPendingInput && TTinStream >= 0)
	FD_SET (TTinStream, &inmask);

    DoSelect (cc, NOFILE, &inmask, NULL, deciseconds);
    return (cc);
}

#endif	/* HAS_SELECT */
