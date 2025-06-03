/* pad.c	default pad function for terminal drivers */

#include <stdio.h>
#include "config.h"
#include "defs.h"
#include "Trm.h"

/* Called by terminal drivers when padding is required: first argument is
   number of times to repeat, second is time delay in microseconds. */
pad (n, t)
int n;
register long t;
{
    t +=  5L;
    t /= 10L;			/* actual resolution in 10us chunks */
    t *= (long) n;
    /* try very hard to avoid overflow */
    if (TTYbaudRate >= 1200 || TTYbaudRate == 0) {
	t *= (long) (TTYbaudRate / 100);
	t +=  5000L;
	t /= 10000L;
    }
    else if (TTYbaudRate >= 150) {
	t *= (long) (TTYbaudRate / 10);
	t +=  50000L;
	t /= 100000L;
    }
    else {
	t *= (long) TTYbaudRate;
	t +=  500000L;
	t /= 1000000L;
    }
    while (--t >= 0)
	TTputc (TTpadc);
}

