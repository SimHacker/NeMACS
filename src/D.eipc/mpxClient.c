/* mpxClient.c  connect to an Emacs session using MPX file
 *
 * This is the other side of the unexpected process handling system for
 * use with Gosling Emacs.  This routine should be loaded in with a
 * program that wants to access another terminal while the user of that
 * terminal is running Emacs.
 *
 *	example:	char *ttyptr;
 *			if ((fd = mpxconnect (ttyptr)) == -1) {
 *			    perror (ttyptr);
 *			    return;
 *			}
 *
 * where ttyptr points to "/dev/ttyXX" (ie what you would normally open
 * to write directly to the terminal).
 *
 * If mtyconnect() doesn't return -1, then it returns a valid fd.  You can
 * use this descriptor for read()s and write()s.  To close the connection,
 * just close() it.  If it does return -1, you probably want to go open
 * the tty directly.  (The "perror" in the example is really not right.)
 */

#include "config.h"
#include "defs.h"

#include "SysTypes.h"
#include "SysSignal.h"
#include "Chan.h"

#if MPXcode
#include <sys/stat.h>

static al () {}			/* To break out of open */

#define	ALWAIT	8

mpxconnect (tty)
char *tty;
{
	int fd;
	char mpxf[40];
	struct stat s;
	int oldalarm;
	time_t t1, t2, time ();
	int (*oldfunc) (), (*signal ()) ();

	if (strncmp (tty, "/dev/", 5))
		return -1;

	/*
	 * Tty is "/dev/ttyXX"; we want to open "/tmp/dev_ttyXX".
	 */

	Sprintf (mpxf, "/tmp/dev_%s", &tty[5]);
	if (stat (mpxf, &s) == 0 && ((s.st_mode & S_IFMT) == S_IFMPC)) {
		/*
		 * Get old alarm settings, and find out what time it is.
		 * Set alarm for ALWAIT and try to open the mpx file.
		 * If the open succeeds then done, otherwise reset the
		 * alarm to make it go off as close as possible to the
		 * original time (if any), and return -1.
		 */

		oldalarm = alarm (0);
		t1 = time ((time_t *) 0);
		oldfunc = signal (SIGALRM, al);
		alarm (ALWAIT);
		fd = open (mpxf, 2);
		alarm (0);
		(void) signal (SIGALRM, oldfunc);
		t2 = time ((time_t *) 0);
		if (oldalarm) {
			oldalarm -= (t2 - t1);
			if (oldalarm <= 0)
				oldalarm = 1;
			alarm (oldalarm);
		}
		return fd;
	}
	return -1;
}

/*
 * ttyname (f) int f;
 * Return the the name of the tty belonging to file f,
 * or NULL if it is not a tty.
 */

#define	NULL	0

#include <sys/dir.h>

static char dev[] = "/dev/", tmp[] = "/tmp/";

char *
ttyname (f) int f; {
	struct stat fsb, tsb;
	struct direct db;
	static char rbuf[32];
	register int df;

	if (fstat (f, &fsb) < 0)
		return NULL;

	/*
	 * If multiplexed, look in /tmp
	 */

	if ((fsb.st_mode & S_IFMT) == S_IFMPC) {
		if ((df = open (tmp, 0)) < 0)
			return NULL;
		while (read (df, (char *) &db, sizeof db) == sizeof db) {
			if (db.d_ino == 0 || db.d_ino != fsb.st_ino)
				continue;
			Sprintf (rbuf, "%s%.*s", tmp,
					sizeof db.d_name, db.d_name);
			if (stat (rbuf, &tsb))
				continue;
			if (tsb.st_dev == fsb.st_dev) {
				(void) close (df);
				/* lie a little */
				Sprintf (rbuf, "%s%.*s", dev,
						sizeof db.d_name - 4,
						&db.d_name[4]);
				return rbuf;
			}
		}
		(void) close (df);
	}

	/*
	 * The isatty test is a little weird, but better do it for
	 * compatibility.
	 */
	if (isatty (f) == 0)
		return NULL;
	if ((fsb.st_mode & S_IFMT) != S_IFCHR)
		return NULL;
	if ((df = open (dev, 0)) < 0)
		return NULL;
	while (read (df, (char *) &db, sizeof db) == sizeof db) {
		if (db.d_ino == 0 || db.d_ino != fsb.st_ino)
			continue;
		Sprintf (rbuf, "%s%.*s", dev, sizeof db.d_name,
				db.d_name);
		if (stat (rbuf, &tsb) < 0)
			continue;
		if (tsb.st_dev == fsb.st_dev) {
			(void) close (df);
			return rbuf;
		}
	}
	(void) close (df);
	return NULL;
}
#else /* MPXcode */
int mtydummy;		    /* to keep symbol table from being empty */
#endif /* MPXcode */
