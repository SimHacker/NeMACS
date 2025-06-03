/* dalarm.c	     sets off a SIGALRM in t deciseconds */

#include "config.h"
#include "defs.h"	    /* only for DSecToSec */

#if SYS_4_2
#include <sys/time.h>

visible unsigned int
dalarm (t)
unsigned int t;	    /* deciseconds */
{
    struct itimerval itv, oitv;
    unsigned int rv;

    itv.it_value.tv_sec = t / 10;
    itv.it_value.tv_usec = (t * 100000) % 1000000;

    setitimer (ITIMER_REAL, &itv, &oitv);
    rv = oitv.it_value.tv_usec * 1000000 + oitv.it_value.tv_sec * 10;
    return (rv);  
}

#else
visible unsigned int
dalarm (t) 
unsigned int t;	    /* deciseconds */
{
    alarm ((unsigned) DSecToSec (t));
}
#endif

