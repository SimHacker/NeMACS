/* D.unix/SysError.h
 */
#include <errno.h>
extern int      errno;
extern int      sys_nerr;
extern char    *sys_errlist[];

#define SysErrorString	((errno > 0 && errno <= sys_nerr) \
			    ? sys_errlist[errno] \
			    : "unknown reason")

