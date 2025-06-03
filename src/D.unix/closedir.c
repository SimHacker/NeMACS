/* closedir	C library extension routine
 *
 *	last edit:	21-Jan-1984	D A Gwyn
 */

/*LINTLIBRARY*/
#include "config.h"
#if !HAS_BSD_DIR			/* not needed on bsd systems */

#include "nonbsddir.h"

extern void	free();
extern int	close();

void
closedir( dirp )
	register DIR	*dirp;		/* stream from opendir() */
	{
	(void)close( dirp->dd_fd );
	free( (char *)dirp );
	}
#else /* not bsd */
#   ifndef lint
    DummyCloseDir () {}	    /* to keep symbol table from being empty */
#   endif
#endif /* not bsd */
