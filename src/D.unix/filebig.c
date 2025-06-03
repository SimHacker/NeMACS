/* D.unix/filebig.c	unix-specific code to read and write large files
 *
 *		Copyright(c) 1987	Unipress Software, Inc.
 *
 * This module defines functions necessary to read and write large files
 * (longer than 32k).  This is important on machines where an int is 16 bits
 * wide, because the standard C library functions read and write accept an
 * int as their third size argument, limiting the number of bytes that can be
 * read or written at once to the highest number that can be expressed as an
 * int.  This also handles cases where write only writes part of the given
 * block per call (perhaps because it can internally handle a limited size).
 *
 * These are supposed to provide file primitives that are different between
 * Unix, VMS, MSDOS, etc.  so the rest of Emacs need not worry about it.
 * Each system has its own version of this file in its system-specific
 * directory.
 *
 * Functions defined here:
 *  file_read
 *  file_write
 *  file_copy
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "SysTypes.h"
#include "SysError.h"
#include "portfile.h"

/********************  Read and write large files  ********************/

#ifndef MAXINT
#   define MAXINT	(1 << (8*sizeof(int) - 1)) - 1
#endif

#define	COPYBUFLEN	2048	/* length of buffer used by file_copy */

visible bufpos
file_read (fd, p, fsize)
int fd;
register char *p;
register bufpos fsize;
{
    register bufpos i, n = 0;

    do {
	i = fsize - n;			/* number of bytes left to read */
	if (i > MAXINT)
	    i = MAXINT;
	if (i > 0) {
	    i = read (fd, p + n, (int) i);
	    n += i;
	}
    } while (i > 0);
    return (i < 0 ? FAIL : n);
}

/* If the write failed because the file couldn't accept any more data
 * (e.g., a pty or pipe's buffers became full), bsd will return -1
 * with errno == EWOULDBLOCK. System V will simply return zero, at least on
 * Suns.
 */
#ifdef EWOULDBLOCK
#   define FileFull(cc)	    ((cc == 0) || (cc < 0 && errno == EWOULDBLOCK))
#else
#   define FileFull(cc)	    (cc == 0)
#endif

visible bufpos
file_write (fd, p, fsize)
int fd;
char *p;
bufpos fsize;
{
    register bufpos i, n;

    for (n = 0; i = fsize - n ;) {

	if (i > MAXINT)
	    i = MAXINT;

	i = write (fd, p + n, (int) i);

	/* If the write failed due to full buffers, just try again.  This
	 * leads to tight loops around a system call!  We should find a better
	 * way, preferably using the existing select-based mechanism.  At
	 * least wait here until select says we can write again...
	 */
	if (FileFull (i))
	    continue;
	if (i < 0)
	    return (FAIL);
	n += i;
    }
    return (n);
}


visible success
file_copy (ofd, ifd)
int ofd, ifd;
{
    int		n;
    char        buf[COPYBUFLEN];

    while ((n = read (ifd, buf, sizeof (buf))) != 0) {
	if (n < 0)
	    return (FAIL);		/* error reading */
	if (write (ofd, buf, n) < 0)
	    return (FAIL);		/* error writing */
    }
    return (SUCCEED);
}

