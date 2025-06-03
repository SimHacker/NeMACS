/* D.unix/filelock.c	unix-specific file locking for Emacs
 *
 *		Copyright(c) 1987	Unipress Software, Inc.
 *
 * This module provides file locking primitives that are different on Unix,
 * VMS, MSDOS, etc.  so the rest of Emacs need not worry about it.  Each
 * system has its own version of this file in its system-specific directory.
 *
 * Functions defined here:
 * 
 *  file_fd_lock    claims an exclusive lock on the file whose descriptor
 *		    is given.  This must be matched by a later call to
 *		    file_fd_unlock so that other processes can get at the
 *		    file.  If a process calls file_fd_lock while
 *		    some process has an outstanding lock, file_fd_lock will
 *		    not return until the other process has unlocked the file.
 *		    Returns SUCCEED if the lock was acquired, FAIL if it was
 *		    not.
 *
 *  file_fd_unlock  releases the exclusive lock claimed by an earlier
 *		    file_fd_lock.  Returns SUCCEED if the lock was released,
 *		    FAIL if it was not.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "SysTypes.h"
#include "SysError.h"
#include "portfile.h"

/*#define LOCKLOCKF   defined (F_LOCK)
				/* TRUE to use lockf system call to lock
				 * database files.  This works over networks.
				 * Locks made this way work properly with
				 * those made by fcntl, but NOT with those
				 * made by flock.
				 */
/* This is a hack to get it to work on this god forsaken machine (IBM RT,
   cc=xlc, 10/5/89) */
#define LOCKFCNTL 1
/*#define LOCKFCNTL defined(F_WRLCK)
				/* TRUE to use fcntl F_WRLCK to lock database
				 * files.  This works over networks.  Locks
				 * made this way work properly with those
				 * made by lockf, but NOT with those
				 * made by flock.
				 */

/*#define LOCKFLOCK defined (LOCK_EX)
				/* TRUE to use flock system call to lock
				 * database files.  This does NOT work over
				 * networks.  Locks made this way do NOT
				 * work properly with those made by lockf or
				 * fcntl.
				 */



visible success
file_fd_lock (fd)
int fd;
{
#   if LOCKLOCKF
    if (file_seek (fd, 0L, L_SET) < 0)
	return (FAIL);
    if (lockf (fd, F_LOCK, 0L) < 0)
	return (FAIL);
#   endif
#   if LOCKFCNTL
    {
	struct flock    dlock;

	dlock.l_type = F_WRLCK;
	dlock.l_start = dlock.l_whence = dlock.l_len = 0;

	if (fcntl (fd, F_SETLK, &dlock) < 0)
	    return (FAIL);
    }
#   endif
#   if LOCKFLOCK
    if (flock (fd, LOCK_EX) < 0)
	return (FAIL);
#   endif
    
}

visible success
file_fd_unlock (fd)
int fd;
{
#if LOCKLOCKF
    if (file_seek (fd, 0L, L_SET) < 0)
	return (FAIL);
    if (lockf (fd, F_ULOCK, 0L) < 0)
	return (FAIL);
#endif
#if LOCKFCNTL
    {
	struct flock    dlock;

	dlock.l_type = F_UNLCK;
	dlock.l_start = dlock.l_whence = dlock.l_len = 0;

	if (fcntl (fd, F_SETLK, &dlock) < 0)
	    return (FAIL);
    }
#endif
#   if LOCKFLOCK
    if (flock (fd, LOCK_UN) < 0)
	return (FAIL);
#   endif
}
