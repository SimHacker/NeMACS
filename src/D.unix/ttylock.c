/* ttylock.c	lock terminal to allow only one Emacs per terminal
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *
 * This code implements the terminal locking mechanism used to ensure that
 * only one invocation of Emacs will be allowed to run on a terminal.  This
 * restriction is necessary to work around the mpxio bug in V7 and 4.1bsd.
 *
 * This module is completely self contained.  Its only entry points are
 * LockTty and UnLockTty,  which are only called in emacs.c if
 * ONEEMACSPERTTY is defined TRUE.  Thus if ttylock.o is kept in an
 * archive, then it will only get linked in if ONEEMACSPERTTY is TRUE.
 *
 * HISTORY
 * {2}	 4-Mar-85  David Medinets (dm) at unipress
 *      some compilers didn't like the (char *) fgets line  in   LockTty
 *      so I added an explicit declaration.
 *
 * {1}	 4-Mar-85  David Medinets (dm) at unipress
 *	added  the  STRNULL  macro  and  from  array  to  ptr references
 *	in the LockTty function.
 *
 */

#include <stdio.h>		/* for fgets, used to read response */
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "SysError.h"		/* for errno, etc. */
#include "SysTty.h"		/* for TtyDevice */


#if SYS_4_1

#define Msg_multirun "\
It appears that there are multiple invocations of Emacs running  on  this\n\
terminal.  You probably don't want to do this since there is a bug in the\n\
Unix kernel that prevents this from working properly.  Do you  want me to\n\
ignore this and run anyway? "

#define Quit_emacsalreadyrunning "\
There is already an Emacs running on this terminal.  Since the Unix Kernel\n\
has some rather nasty bugs, if another Emacs starts up all hell will break\n\
loose.  Hence, you'd better get rid of that other Emacs before starting up\n\
a new one.\n"

#else	/* SYS_4_1 */

#define Msg_multirun "\
It appears that there are multiple invocations of Emacs running  on  this\n\
terminal.  You probably don't want to do this because it wastes system\n\
resources.  Do you  want me to ignore this and run anyway? "

#define Quit_emacsalreadyrunning "\
There is already an Emacs running on this terminal.  You'll have to kill\n\
that other Emacs before starting up a new one.\n"

#endif	/* SYS_4_1 */

#define Quit_interlock "\
Something serious is preventing me from interlocking your tty.  Contact\n\
the person who maintains Emacs at your site.\n"


hidden char     LockFile[PATHLEN + 1];	/* The lock file used to determine
					   whether or not multiple emaces are
					   running on this tty */

/*LINTLIBRARY*/	    /* easy way to stop complaints about unused functions */


/* LockTty
 *
 * Try to set the per-tty lock.  If we 
 * fail, exit back to Unix with a message.
 *
 * Modified so that it will see if the file really exists.
 * a creat(2) always returns OK if the super-user tries
 * to open it, regardless of modes.  access(2) returns 0 if
 * the file exists so we can save the su some troubles. [friedl at Kentvax]
 */
visible
LockTty (tty)
TtyDevice *tty;
{
    register int    fd;

#ifdef	FIOCXMOD
    int             ExclusiveMode;

#endif

    Sprintf (LockFile, "/tmp/Emacs-%.*s", sizeof (LockFile) - 11,
		    tty->td_deviceName);
    if (access (LockFile, 0) == SUCCEED)	/* 0 return = exists [KSU] */
	goto multirun;
#ifdef FIOCXMOD			/* use the exclusive access feature if */
				/*   this Unix has it */
    fd = creat (LockFile, 0666);
    ExclusiveMode = FXMWRITE;
    if (fd < 0 && errno != EBUSY) {
	(void) unlink (LockFile);
	fd = creat (LockFile, 0666);
    }
    if (fd < 0 || ioctl ((int) fd, (int) FIOCXMOD,
			 (char *) &ExclusiveMode) < 0)
multirun:
	quit (FAIL, Quit_emacsalreadyrunning);
    (void) chmod (LockFile, 0666);
#else	/* FIOCXMOD */
    if ((fd = creat (LockFile, 000)) < 0) {
	char            buf[10], *c, *fgets ();

multirun:
	/* NOTE: This reads from stdin */
	Printf (Msg_multirun);
	c = fgets (buf, sizeof (buf), stdin);

	if (STRNULL (c) || (*c != 'y' && *c != 'Y'))	/* {1} */
	    quit (FAIL, (char *) NULL);	/* quit removes the lockfile. */
	(void) unlink (LockFile);
	if ((fd = creat (LockFile, 000)) < 0)
	    quit (FAIL, Quit_interlock);
    }
    (void) close (fd);
#endif /* FIOCXMOD */
}


/* UnlockTty allows other Emaces to be created on this tty
 */
visible
UnlockTty (tty)
TtyDevice *tty;
{
#ifdef lint
    tty = tty;
#endif
    (void) unlink (LockFile);
}
