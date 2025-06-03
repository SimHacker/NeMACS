/* SysTime.h	    portable time definitions
 *
 *              Copyright (c) 1988 UniPress Software
 *
 * Include this file where you would otherwise include <time.h> or
 * <sys/time.h>.
 * 
 * Every unix seems to define the time structures in a different place...
 * Here we want the one that has the struct tm stuff (ctime), rather than
 * struct timeval, though of course it doesn't hurt if we get that too.
 */
#if SYS_4_2
#   include <sys/time.h>    /* most systems */
#else
#   if SYS_4_1
#	if MACH_PIXEL
#	    include <sys/time.h>
#	else
#	    include <time.h>
#	endif
#	ifndef major
#	    include <sys/types.h>   /* must include this for timeb.h on 4.1 */
#	endif
#	include <sys/timeb.h>	    /* this needs <sys/types.h> */
#   else
#	include <time.h>	    /* for usg and everything else non-bsd */
#   endif
#endif

time_t time ();
