/* D.unix/SysEvent.h	 Unix-specific event definitions
 *
 * Files that must be included before this file
 *  <sys/types.h>   for fd_set (if any)
 *  config.h	    to define system type
 */

#include "SysTypes.h"	/* for fd_set; no-op if already included */


/****************  define FD_SET for select masks  ***********************/

/* 4.3 and V8 style file descriptor mask macros
 * Should be in <sys/types.h> but aren't in 4.2.
 */
#ifndef NOFILE
#   define NOFILE 32
#endif

/* compensate for glitch in Pyramid's merging of fd_set between osx releases
 */
#if MACH_PYRAMID
#   undef HAS_FDSET
#   ifdef FD_SETSIZE			/* thanks, IBM */
#      define HAS_FDSET TRUE
#   else
#      define HAS_FDSET FALSE
#   endif
#endif

#if !HAS_FDSET			    /* defined in config.h */
	typedef struct fd_set {
		int	fds_bits[1];
	} fd_set;
#endif

/* Manipulating single file descriptors
 */
#ifndef FD_SET
#   define	FD_SET(n, p)	((p)->fds_bits[0] |= (1 << (n)))
#   define	FD_CLR(n, p)	((p)->fds_bits[0] &= ~(1 << (n)))
#   define	FD_ISSET(n, p)	((p)->fds_bits[0] & (1 << (n)))
#   define	FD_ZERO(p)	((p)->fds_bits[0] = 0)
#endif

/* Manipulating sets of file descriptors all at once
 *
 * If FD_SETSIZE is large enough to require more than one
 * entry in the fds_bits array, we're forced to rely on
 * routines for these manipulations instead of macros.
 */
#ifndef	FD_SETSIZE
#   define	FD_SETSIZE	32
#endif	FD_SETSIZE
#ifndef FD_SETM
#if	FD_SETSIZE <= 32

#   define	FD_SETM(s, d)	((d)->fds_bits[0] |= (s)->fds_bits[0])
#   define	FD_CLRM(s, d)	((d)->fds_bits[0] &= ~(s)->fds_bits[0])
#   define	FD_ISSETM(s, d)	((d)->fds_bits[0] & (s)->fds_bits[0])

#else	/* FD_SETSIZE <= 32 */

#   define	FD_SETM(s, d)	fd_setm (s, d)
#   define	FD_CLRM(s, d)	fd_clrm (s, d)
#   define	FD_ISSETM(s, d)	fd_issetm (s, d)

extern void	fd_setm (),	/* defined in selectbsd.c */
		fd_clrm ();
extern boolean	fd_issetm ();

#endif	/* FD_SETSIZE <= 32 */
#endif	/* FD_SETM */

/************  Define ChanEventMask in terms of select masks  ****************/

typedef int EventCode;

typedef struct {
    fd_set          ichans;	/* input select mask */
    fd_set	    ochans;	/* output select mask */
    int		    timeout;	/* identifies timer that expired */
} ChanEventMask;

extern ChanEventMask   MasterEvents;


#define EnableInputEvent(e,evmp)	FD_SET ((e), &(evmp)->ichans)
#define DisableInputEvent(e,evmp)	FD_CLR ((e), &(evmp)->ichans)
#define DisableAllInputEvents(evmp)	FD_ZERO (&(evmp)->ichans)

#define EnableOutputEvent(e,evmp)	FD_SET ((e), &(evmp)->ochans)
#define DisableOutputEvent(e,evmp)	FD_CLR ((e), &(evmp)->ochans)
#define DisableAllOutputEvents(evmp)	FD_ZERO (&(evmp)->ochans)

#define DisableTimeoutEvent(e, evmp)	((evmp)->timeout = 0)
#define EnableTimeoutEvent(e, evmp)	((evmp)->timeout = (e))

#define IsInputEvent(e, evmp)		FD_ISSET (e, &(evmp)->ichans)
#define IsInputEvents(m1, m2)	    FD_ISSETM (&(m1)->ichans, &(m2)->ichans)
#define IsOutputEvent(e, evmp)		FD_ISSET (e, &(evmp)->ochans)
#define IsTimeoutEvent(e, evmp)		((evmp)->timeout == (e))

#define DisableAllEvents(evmp)  if (NLINT) { \
	    DisableAllInputEvents (evmp);\
	    DisableAllOutputEvents (evmp);\
	    (evmp)->timeout = 0; } else

/* Event code definitions.
 */
#define EM_UserInput		TTinStream

#if SELECT
#   define SysAwaitEvent	SelectAwaitEvent
#else
#   define SysAwaitEvent	PollAwaitEvent
#endif


/* LATER: alternate definitions of FD_*: */
/*#define FD_SET(n, p) ((p)->fds_bits[(n)/NFDBITS] |= (1 << ((n) % NFDBITS)))*/
