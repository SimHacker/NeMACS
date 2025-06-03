/* D.unix/SysFile.h	Unix-specific file system definitions
 *
 *	    Copyright 1985,1986  Unipress Software Inc.
 *
 * This file is used on Unix systems to define Unix-specific data types and
 * macros.  It is automatically included by portfile.h; see that file for
 * documentation on what this file is expected to define.  This file
 * implements some of the "functions" as macros; others are functions in
 * file.c or filebig.c.
 *
 *  Files that must be included before this file:
 *	config.h	to define system type
 *	sys/types.h	on system V and 4.1bsd.  Done by SysTypes.h.
 */

/****************  Unix-specific definitions ****************/
#ifndef SysFileH
#define SysFileH

#if SYS_UNIX
#include <sys/stat.h>	    /* needs <sys/types.h> */
#ifndef MACH_IBMRT
typedef struct stat STAT;
#endif

#if	SYS_4_2
#   include <sys/file.h>
#endif
#if	SYS_III || SYS_V 
#   include <fcntl.h>
#endif

/* The following O_xxx are given as the flag argument to file_open.  They are
 * supposed to be defined in one of the above included files, but we define
 * them here in case they aren't.
 */
#ifndef	    O_RDONLY
#   define O_RDONLY	0
#endif
#ifndef	    O_RDWR
#   define O_RDWR	2
#endif

#ifndef R_OK
 /* constants for file access(2) checks -- 4.2 and Vr2 already have these */
#define R_OK	04		/* check for read accessibility */
#define W_OK	02		/* check for write accessibility */
#define X_OK	01		/* check for execute (search) accessibility */
#define F_OK	00		/* check for existence */
#endif

/* file_writable   TRUE if this user can write the given file
 * file_readable   TRUE if this user can read the given file
 * file_visible    TRUE if this user can detect the given file
 */
#define file_writable(fn)  (access (fn, W_OK) == SUCCEED)
#define file_readable(fn)  (access (fn, R_OK) == SUCCEED)
#define file_visible(fn)   (access (fn, F_OK) == SUCCEED)

#define PATH_SEPARATOR	'/'
#define ROOT_DIRECTORY	"/"

#define file_is_root(fn)    ((fn)[0] == PATH_SEPARATOR && (fn)[1] == '\0')
#if 1
#   define file_is_temp(fn)	(strncmp((fn), "/tmp/", 5) == SAME)
#else
#   define file_is_temp(fn)	(fn[0] == '/' && fn[1] == 't' \
				    && fn[2] == 'm' && fn[3] == 'p' \
				    && fn[4] == '/')
#endif

/* file_newer evaluates nonzero if file a was written after file b was.  a and
 * b are (char *).
 */

#define file_newer(a, b)   (file_modtime(a) > file_modtime(b))

/* file_open and file_close have the same arguments and semantics as the Unix
 * system calls open and close.  On Unix, these are just wrappers for those
 * functions, except that file_open will not accept a third "mode" argument.
 * If you find yourself wanting to use the mode argument, use file_create
 * instead.
 */
#define file_open(name, f)	open (name, f)
#define file_close(fd)		(void) close (fd)

#define file_seek(fd, pos, whence)  lseek (fd, pos, whence)
extern long lseek ();

/* file access permissions */
#define file_create(fn, perm)	creat (fn, *perm)

#define file_init()    (void) umask (cur_umask = umask (077));
extern int cur_umask;

typedef int fileperms;
/* may be used to initialize a fileperms */
#define setperm(p, v)	p = (v)
#define PrivatePerms	0600	    /* restricts access to owner */
#define PublicPerms	0666	    /* permits access to all */

/* IsPermWild returns TRUE if the given value represents a wildcard permission
 * value.  Giving such a wildcard value typically allows the system license to
 * set the protection as it sees fit, usually from the protection of some
 * already existing file.
 */
#define IsPermWild(p)	((p) == -1)


/* owner/group information, indicates user that owns the file and the group
 * associated with the file.  See file.c$file_get_owner and file_set_owner.
 */
#if SYS_4_2
    typedef int sysPid_t;	    /* type of pid value */
#else
    typedef ushort sysPid_t;
#endif

typedef struct {
    sysPid_t   o_user;	/* uid of user that owns this file */
    sysPid_t   o_group;	/* gid associated with this file */
} fileowner;

/* unique-file tag, used to tell if files are identical.  See
 * file.c$file_identical and file_set_tag.
 */

/* AJ Broderick  (from Herb Kuta @SGI)  On the 3k only, the type of the st_ino
 * field of the stat structure was changed from ino_t to long when we
 * went to 32 bit nodes in GL2-W3.6  I am not sure why they did not change
 * the definition ino_t, but they didn't.  As far as I can tell, (grep-ing
 * for ino_t) the only files that this affects are:
 * D.unix/SysFile.h and D.unix/readdir.c.
 * The changes are below.
 */
 
#if MACH_IRIS && !MACH_MIPS   /* AJB */
# define INO_T	long
#else
# define INO_T	ino_t
#endif

struct uniquefile {
    char    uf_name[PATHLEN+1];	/* name of file */
    dev_t   uf_dev;		/* device on which file RESIDES */
    INO_T   uf_ino;		/* inode number within filesystem  -- AJB */
};


extern boolean	file_exists (), file_isdir ();
extern bufpos	file_read ();
extern bufpos	file_write ();
extern success	file_copy ();
extern time_t	file_modtime (), file_fd_modtime ();
extern long	file_size (), file_fd_size ();
extern void	file_error ();
extern		file_set_tag ();
extern boolean	file_identical (), file_fd_identical ();

extern		file_get_permissions ();
extern		file_set_permissions ();
extern		file_get_owner ();
extern		file_set_owner ();

extern char    *file_leaf_name ();
extern char    *home_dir ();
extern void     user_memfile ();

extern success	file_fd_lock (), file_fd_unlock ();

extern char    *NullDev;

#endif /* SYS_UNIX */

#endif	/* SysFileH */
