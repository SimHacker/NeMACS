/* portfile.h	portable file system definitions
 *
 *	    Copyright 1985,1986  Unipress Software Inc.
 *
 * This file is used on all systems to define a system-independent method
 * for handling files, hiding the differences between various systems
 * (Unix, VMS, PCDOS) from the top-level files that #include it.  This file
 * first includes the system-dependent SysFile.h, which in turn includes
 * the relevant system #include files (e.g.  <sys/stat.h> on Unix).
 * SysFile.h resides in the system's source subdirectory (e.g., D.unix),
 * and works in conjunction with file.c and filebig.c, also in that
 * directory.  Together, SysFile.h, file.c, and filebig.c provide the
 * following user-callable primitives.  These may be implemented as macros
 * in SysFile.h or as functions in file.c; exactly which is which is not
 * defined to make them easier to implement.  In particular, do not use
 * these names with #ifdef, or use them as function addresses.  All the
 * file_xxx primitives accept the name of a file as a string.
 *
 *  file_init	    called before any other file_xxx operations
 *  file_writable   TRUE if this user can write the given file
 *  file_readable   TRUE if this user can read the given file
 *  file_visible    TRUE if this user can detect the given file
 *  file_exists	    TRUE if given file exists.  May be equivalent to
 *		    file_visible.
 *  file_is_temp    TRUE if file is temporary (scratch) file
 *  file_is_root    TRUE if file is the root directory
 *  file_newer	    TRUE if file a was written after file b
 *  file_isdir	    TRUE if given file is a directory
 *  file_modtime    the time the file was last written
 *  file_size	    number of bytes in the given file
 *
 * The above functions may keep some information about the last file
 * inquired about in a cache,  so that future inquiries about the same file
 * may be taken from the cache.  The following function forces the cache to
 * be updated upon the next inquiry, even if no other file had been inquired
 * about since the last inquiry.
 *
 *  file_clear_cache	invalidates the name cache, forcing the stat to be
 *			done by the next file_exists, file_modtime, etc.
 *			It should be called anytime the file's stat
 *			information is known or suspected to have changed,
 *			as after a write.
 *
 *
 *  file_error	    signal last file-operation error, using the Emacs
 *		    error mechanism
 *  file_set_tag    sets the given unique-file tag to identify the given
 *		    file
 *  file_identical  TRUE if the given file is identified by the given
 *		    unique-file tag
 *
 *  file_leaf_name  returns the leaf name of the given file (i.e., trims
 *		    off the directory part)
 *
 * The following may not be defined on some systems.
 *
 *  file_links	    number of links (names) that the given file has.
 *		    This is only defined on systems that allow a physical
 *		    file to be accessible via more than one name.
 *
 *  file_is_symlink TRUE if the given file is a symbolic link.
 *
 * On some systems, such as Unix and VMS, a file is "owned" by a user.  The
 * ownership of the file determines who may access the file.  Some systems
 * also assign a group to the file, to permit any of a group users to
 * access the file without making it readable by all users.  The fileowner
 * abstraction defines an object type "fileowner" that may be used to store
 * the ownership of a file, and to set it from a previously stored value.
 *
 *  file_get_owner	    sets the given fileowner object to reflect the
 *			    owner and associated group, if that makes
 *			    sense, currently assigned to the given file.
 *  file_set_owner	    assigns the owner and associate group, if that
 *			    makes sense, dictated by the given fileowner
 *			    object to the given file.
 *
 * Some systems assign "permissions" to a file to determine which users may
 * examine or modify a file.  The "fileperms" abstraction defines an object
 * type "fileperms" that may be used to store the permissions assigned to a
 * file and to set them from previously stored value.
 *
 *  file_get_permissions    sets the given fileperms object to reflect the
 *			    permissions currently assigned to the given file
 *  file_set_permissions    assigns the permissions dictated by the given
 *			    fileperms object to the given file.
 *
 * The following read and write large files (long than 32k).  This is
 * important on machines where an int is 16 bits wide, because the standard
 * C library functions read and write accept an int as their third size
 * argument, limiting the number of bytes that can be read or written at
 * once to the highest number that can be expressed as an int.  This also
 * handles cases where write only writes part of the given block per call
 * (perhaps because it can internally handle a limited size).
 *
 *  file_open	    opens the file whose name is given, returning an
 *		    integer identifying the file that may be given to
 *		    file_read, file_write, and file_close.
 *  file_create	    opens the file whose name is given, creating it if it
 *		    doesn't already exist.
 *
 *  file_close	    closes the file previously open by file_open.
 *
 *  file_read	    reads a number of characters from the file into memory.
 *		    Arguments are treated the same as the standard "read"
 *		    function, except that the third (size) argument is a
 *		    bufpos.
 *
 *  file_write	    writes a number of characters from memory into the file.
 *		    Arguments are treated the same as the standard "write"
 *		    function, except that the third (size) argument is a
 *		    bufpos.
 *
 *  file_copy	    copies the entire contents of one file to another.
 *
 *  file_seek	    moves the file pointer, which specifies the position of
 *		    the next byte to be read or written, to the given
 *		    position of the file.  Arguments are treated the same
 *		    as the standard Unix "lseek" function.
 *
 *  file_rename	    gives a new name to an existing file, replacing the name
 *		    that it used to have.  The file will no longer be
 *		    accessible through its old name.
 * 
 * The following file_fd_xxx functions accept file descriptors, which are the
 * objects returned by file_open.  These are much faster than the name-based
 * file_xxx functions, although they do not keep a cache of the file info.
 *
 *  file_fd_size    returns the size in bytes of the file whose descriptor
 *		    is given.
 *
 *  file_fd_modtime returns the modification time of the file whose
 *		    descriptor is given.
 *
 *  file_fd_identical	returns TRUE if the two files whose descriptors are
 *		    given are exactly the same file.
 * 
 *
 * Some systems support file locking, wherein a process may temporarily claim
 * exclusive access to a file while it performs some critical operation.
 * While the file is locked, any other process that tries to access it will be
 * forced to wait until the locking process unlocks the file.  The locks
 * supported by this package are "advisory", meaning that programs must
 * consciously obey the locking protocol, and that ill-behaved programs may
 * ignore the protocol and may still do things to a file that some process has
 * locked.  The following functions provide a portable file locking protocol.
 * On some systems, these functions may do nothing.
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
 * 
 * The following return the names of some specially-treated files.
 *
 *  home_dir	    returns the given user's home directory
 *
 *
 *  user_memfile    returns the name of the memory file assigned to the
 *		    current user.  This is the file in which Emacs
 *		    remembers state information across sessions.
 *
 * (The following are certainly NOT system-independent, since they rely on
 * pathnames being concatenated components separated by a single character,
 * and that the filesystem is a rooted hierarchy.  This is true for Unix
 * and PCDOS, but not for VMS...  this will have to be abstracted a bit
 * more.)
 *
 *  PATH_SEPARATOR  
 *  ROOT_DIRECTORY
 *
 *  Files that must be included before this file:
 *	config.h	to define system type
 *	sys/types.h	on system V and 4.1bsd.  Done by SysTypes.h.
 */

#ifndef _emacs_file_

#include "SysTypes.h"	    /* no-op if already included */
#include "SysFile.h"	    /* no-op if already included */

/****************   Definitions for all systems ************************/

/* Buffered file I/O mechanism
 *
 * If USE_STDIO_BUFFER is TRUE, the stdio library supplied with the C compiler
 * is used for buffered I/O.  Otherwise, the buffered I/O package implemented
 * in filebuf.c is used.  The latter is much less general than the standard
 * stdio package, so it's somewhat smaller and faster.  On systems that lack a
 * usable stdio library, there isn't any choice but to use it anyway.  We also
 * use it on other systems that have a stdio that is more complicated (bigger)
 * than we really need (e.g., LightSpeedC on the Mac).
 */

#define USE_STDIO_BUFFER	FALSE

#if USE_STDIO_BUFFER

#   ifndef FILE
#	undef NULL
#	include <stdio.h>
#   endif

#   define  BufferedFile    FILE
#   define  BufOpen	    fopen
#   define  BufClose	    (void) fclose
#   define  BufRead	    fread
#   define  BufWrite	    fwrite
#   define  BufPutC	    Putc
#   define  BufGetC	    getc
#   define  BufUnGetC	    ungetc
#   define  BufGetS	    fgets
#   define  BufPutS	    fputs
#   define  BufFlush	    Fflush

#else

/* Simple homegrown buffered file i/o package
 *
 * This package, implemented in filebuf.c, builds a buffered file mechanism on
 * top of the "raw" system file interface implemented in file.c.  The buffered
 * file mechanism provides a way to read or write characters to or from a file
 * via a buffer in memory, to avoid making many calls to file_read or
 * file_write.  Only one file may be open at a time.
 *
 *  BufOpen	    opens the given file so that subsequent calls to BufRead
 *		    will read from that file, or calls to BufWrite will write
 *		    to that file.
 *  BufClose	    closes the given file that had been previously opened by
 *		    BufOpenRead or BufOpenWrite.
 *  BufRead	    Reads a number of bytes from the given file, which had
 *		    been previously opened by BufOpenRead.
 *  BufWrite	    Reads a number of bytes from the given file, which had
 *		    been previously opened by BufOpenRead.
 *  BufPutC	    Writes a single character to the file.
 *  BufGetC	    Reads a single character from the file.
 *  BufUnGetC	    Replaces the last character read by BufGetC so that the
 *		    next call to BufGetC will return it (again).
 *  BufPutS	    Writes the string to the file, without a terminating
 *		    newline.
 *  BufGetS	    Reads a string from the file, up to a newline or count.
 *  BufFlush	    Writes the characters that have accumulated in the output
 *		    buffer (via BufPutC, BufWrite) out to the file itself.
 */
struct BufFile {
    char           *bufptr;	/* position within buffer pointer */
    bufpos          bufcount;	/* number of valid characters in buffer */
    int             fd;		/* file identifier returned by file_open */
    char	    buffer[1024];   /* buffer to hold characters to/from file */
    char	    filename[PATHLEN];	/* name of file */
};

#define BufferedFile	struct BufFile

#define BufPutC(c, fp)	    if (NLINT) {\
				if ((fp)->bufcount >= sizeof(fp->buffer)) \
				    BufFlush (fp); \
				++(fp)->bufcount; \
				*(fp)->bufptr++ = c; \
			    } else

/* On MACH_TITAN BufGetC is a function in D.unix/filebuf.c to work around a
 * compiler bug.
 */
#if !MACH_TITAN
#define BufGetC(fp)	    ((fp)->bufcount > 0 ? \
				--(fp)->bufcount, *(fp)->bufptr++ & 0xff : \
				_BufFill (fp))
#endif

#define	BufUnGetC(c, fp)    if (c != EOF) { \
				++(fp)->bufcount; \
				*--((fp)->bufptr) = c; \
			    } else

extern BufferedFile *BufOpen ();
extern char *BufGetS ();

#ifndef EOF
#   define EOF -1
#endif

#endif	/* USE_STDIO_BUFFER */

#define NULLFILE    ((BufferedFile *) NULL)

extern	char   *BufferFromFile ();  /* generate buffer name based on the given
				     * file name.  For instance, on Unix, this
				     * just takes the leaf name.
				     */
extern  char   *GetWorkingDirectory ();
				    /* return a pointer to the name of this
				     * session's current working directory.
				     */

#define _emacs_file_
#endif	/* _emacs_file_ */
