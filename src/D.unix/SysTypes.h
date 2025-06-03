/* D.unix/SysTypes.h	system-dependent types declarations */

#ifndef _systypes_

#ifndef major
#   include <sys/types.h>
#endif

#if MACH_SGI 
# ifndef major
#  include <sys/sysmacros.h>	/* for major, minor */
# endif
#endif


/* perhaps SysStream and StreamPair want to go in SysFile.h?
 */
typedef int SysStream;	    /* On Unix, this is a file descriptor */

typedef struct {
    /* Process I/O descriptors.  These are used as the channel's I/O
     * descriptors.  The sense of in/out is given relative to the session's
     * point of view.  "Out" means data going out to the channel, "In" means
     * data coming in from the channel.
     */
    SysStream	    sp_inStream; /* input event code for process */
    SysStream	    sp_outStream;/* output event code for process */
    short	    sp_ChanIndex;   /* identifies process chan to system */

} StreamPair;



#   define _systypes_
#endif /* _systypes_ */
