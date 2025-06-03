/* getwd.c	function to return the current working directory
 *
 * NOTE: this module cannot use any library function (/lib/libc.a)
 * that is not already linked into the Emacs image by because it is
 * loaded AFTER the system library.  Functions in this module are
 * intended to be used if the system library does not have them.
 */

/* Set FASTGETWD TRUE to use a fast algorithm for determining the current
 * working directory by walking up the path to the root directory.
 * This works on most Unix systems, but fails on those that have non-standard
 * directory formats and some remote files systems.  Setting FASTGETWD FALSE
 * causes getwd to invoke the /bin/pwd program in a subprocess.
 */

/*#define FASTGETWD   !(MACH_HP9K5 || MACH_APOLLO)*/

/* [5 Oct 1988 AJ Broderick] 4/26/88 rfp@UUCS modified to use the PWD
 * variable that the Korn Shell provides - if no PWD, CRDS must use the 
 * "slow: algorithm.  Added MACH_CRDS to tail of the following line. -AJB
 */

#define FASTGETWD   !(MACH_HP9K5 || MACH_APOLLO || MACH_SGI || MACH_HP9K3 || MACH_HP9K8 || MACH_CRDS)

/* This is necessary on Apollo in order to find cwd while cwd is on another
 * node in the network.
 */
 				/* TRUE to use fast inline code */
				/* FALSE to use popen on pwd */

#include <ctype.h>		/* for isspace */
#include "config.h"
#include "defs.h"

#include "SysTypes.h"
#include "portfile.h"
#include "SysDir.h"

#if	MACH_CRAY
extern char *getcwd();

char *
getwd(c)
char *c;
{
    return( getcwd (c,PATHLEN+1) );
}
#else	    /* for every other unix */

#if	FASTGETWD

/* concatl	copies source-1 followed by source-2 into dest */

hidden
concatl (d, l, s1, s2)
register char  *d, *s1, *s2;
register int    l;
{
    int             count = 2;

    while (count--) {
	while (l-- && (*d = *s1++))
	    d++;
	*d = '\0';
	s1 = s2;
    }
}

/* getwd - get current working directory  (algorithm from /bin/pwd)
 *
 *  Author:  Mike Accetta, 19-May-78
 *
 **********************************************************************
 * HISTORY
 * 10-Jul-83 Chris Torek at Umcp-Cs
 *	#ifdefs for new directory vs. straight open/read
 * 10-Jun-83 Chris Kent (cak) at DecWRL
 *	Upgraded to new directory access routines for 4.1cBSD.
 * 20-Nov-79  Steven Shafer (sas) at Carnegie-Mellon University
 *	Modified (by Mike Accetta) for VAX.  I tried using a "popen" on "pwd"
 *	to achieve the same effect; there's less risk since errors in pwd
 *	don't trash the current directory of the calling program; however,
 *	it takes about two full seconds (this routine takes about zero time).
 *	This routine wins.
 *
 **********************************************************************
 *
 *  Remarks:
 *
 *     The name of the current working directory is copied into
 *  the supplied string `wdir'.  The current working directory
 *  is changed during the execution of the routine and restored
 *  at the end by a chdir(wdir).  If an error occurs the current
 *  working directory is undefined.
 */
visible char *
getwd (wdir)
char           *wdir;
{
    struct direct  *dirp;
    register DIR   *fd;
    char            temp[PATHLEN];
    struct stat     sb, sbc, root;
    register int    found;

    /* This code is MACH_CRDS specific.  [AJ Broderick 5 Oct 1988] */
    /* can we do this the easy way? */
    char *temptr;   
    extern char * getenv ();

    if (temptr = getenv("PWD")) {
	strcpy(wdir, temptr);
	return wdir;
    }
    /* End of MACH_CRDS specific code */

    /* Initially root  */
    wdir[0] = '/';
    wdir[1] = '\0';
    (void) stat ("/", &root);

    for (;;) {
	if (stat (".", &sbc) < 0)
	    return (NULL);
	if (sbc.st_ino == root.st_ino && sbc.st_dev == root.st_dev)
	    return (chdir (wdir) ? NULL : wdir);
	if ((fd = opendir ("..")) == (DIR *) NULL)
	    return (NULL);
	if (fstat (fd->dd_fd, &sb) < 0)
	    goto out;
	if (sbc.st_ino == sb.st_ino && sbc.st_dev == sb.st_dev) {
	    closedir (fd);
	    (void) chdir ("/");
	    if ((fd = opendir (".")) == (DIR *) NULL)
		return (NULL);
	    if (fstat (fd->dd_fd, &sb) < 0)
		goto out;
	    /* scan the root directory for directory with same device  */
	    if (sbc.st_dev != sb.st_dev) {
		while (dirp = readdir (fd)) {
		    if (stat (dirp->d_name, &sb) < 0)
			goto out;
		    if (sbc.st_dev == sb.st_dev) {
			concatl (temp, sizeof (temp), dirp->d_name, wdir);
			Strcpy (wdir + 1, temp);
			closedir (fd);
			return (chdir (wdir) ? NULL : wdir);
		    }
		}
	    } else {
		closedir (fd);
		return (chdir (wdir) ? NULL : wdir);
	    }
	}
	/* scan parent directory for file with inode of current directory  */
	found = 0;
	while (dirp = readdir (fd)) {
	    concatl (temp, sizeof (temp), "../", dirp->d_name);
	    if (stat (temp, &sb) >= 0
		&& sb.st_ino == sbc.st_ino
		&& sb.st_dev == sbc.st_dev) {
		found++;
		(void) chdir ("..");
		concatl (temp, sizeof (temp), dirp->d_name, wdir);
		Strcpy (wdir + 1, temp);
		break;
	    }
	}
	closedir (fd);
	if (!found)
	    return (NULL);
    }
out:
    closedir (fd);
    return (NULL);
}

#else	/* FASTGETWD */
/* getwd	(the hard way)
 *
 * Return the current working directory.  This calls up /bin/pwd to do the
 * dirty work, but it is slow.  (friedl at kentvax)
 */
#ifndef stdout
#   undef NULL
#   undef EOF
#   include <stdio.h>		/* for stdout */
#endif

#include "SysSignal.h"

visible char *
getwd (dir)
register char  *dir;
{
    register FILE  *fp;
    register char  *rdir = dir;
    FILE           *popen ();

    SIGTYPE             (*oldfunc) () = signal (SIGCHLD, SIG_DFL);

    /* This is MACH_CRDS specific code. [5 Oct 1988 AJ Broderick] */
    /* can we do this the easy way? */
    char *temptr;
    if (temptr = getenv("PWD")) {
	Strcpy (dir, temptr);
	return (dir);
    }
    /* End of MACH_CRDS specific code */

    if ((fp = popen ("/bin/pwd", "r")) == NULL)
	return (NULL);
    (void) fgets (dir, 200, fp);
    if (pclose (fp) < 0)
	rdir = NULL;
    (void) signal (SIGCHLD, oldfunc);
    while (*dir && !isspace (*dir))	/* strip trailing */
	dir++;
    *dir = '\0';
    return (rdir);
}

#endif	/* FASTGETWD */

#endif /* MACH_CRAY */
