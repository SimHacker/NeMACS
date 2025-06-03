/* D.unix/file.c	unix-specific file handling for Emacs
 *
 *		Copyright(c) 1987	Unipress Software, Inc.
 *
 * These are supposed to provide file primitives that are different between
 * Unix, VMS, MSDOS, etc.  so the rest of Emacs need not worry about it.
 * Each system has its own version of this file in its system-specific
 * directory.
 *
 * Functions defined here:
 *  file_exists
 *  file_isdir
 *  file_modtime
 *  file_size
 *  file_links
 *  file_clear_cache
 *  file_get_owner
 *  file_set_owner
 *  file_is_symlink
 *  file_get_permissions
 *  file_set_permissions
 *  file_rename
 *  file_set_tag
 *  file_identical
 *  file_mkdir
 *  file_rmdir
 *  file_error
 *  file_leaf_name	
 *  file_fd_size
 *  file_fd_modtime
 *  file_fd_identical
 *  home_dir
 *  user_memfile
 */


#include "config.h"
#include "defs.h"
#include "messages.h"

#include "SysTypes.h"
#include "SysError.h"
#include "SysDir.h"
#include "portfile.h"

#include <pwd.h>		/* password file (user-name/home-dir) */


/****************  Globals available to all modules *********************/

visible char   *NullDev = "/dev/null";


/**********   maintain stat structure for "current file"   **************/

visible struct stat cur_st;	/* status data on the last file tested */

hidden char    *cur_name;	/* last filename a function was called on */
hidden boolean  cur_exists;	/* TRUE if last stat succeeded */
visible int	cur_umask;	/* umask of this process */

/* CheckStat ensures that cur_st contains stat info on the given file
 */
#define CheckStat(name)	\
    if (name != cur_name) { \
	cur_name = name; \
	cur_exists = (stat (name, &cur_st) == SUCCEED); \
	if (!cur_exists) { \
	    cur_st.st_dev = 0; \
	    cur_st.st_mtime = 0; \
	} \
    } else

/* file_clear_cache invalidates the name cache, forcing the stat to be done by
 * the next file_exists, file_modtime, etc.  It should be called anytime the
 * file's stat information is known or suspected to have changed, as after a
 * write.
 */
visible
file_clear_cache ()
{
    cur_name = NULL;
}

/**************   return info on given file   ******************
 *
 * Results are not defined if name is NULL.
 */

/* Return TRUE if file exists, FALSE otherwise
 */
visible boolean
file_exists (name)
char           *name;		/* filename to test */
{
    CheckStat (name);
    return (cur_exists);
}


visible boolean
file_isdir (name)
char           *name;
{
    CheckStat (name);
    return (cur_exists && (cur_st.st_mode & S_IFDIR));
}

/* return the last-modified time of the given file, or 0 if it doesn't exist.
 *
 */
visible         time_t
file_modtime (name)
char           *name;		/* filename to test */
{
    CheckStat (name);
    return (cur_exists ? cur_st.st_mtime : 0);
}

/* return the size in bytes of a file, or 0 if it doesn't exist.
 */
visible long
file_size (name)
char	*name;		/* filename to test */
{
    CheckStat (name);
    return (cur_exists ? cur_st.st_size : 0);
}

visible int
file_links (fn)
char *fn;
{
    CheckStat (fn);
    return (cur_st.st_nlink);
}

#if HAS_SYMLINKS
visible boolean
file_is_symlink (fn)
char *fn;
{
    struct stat lst;
    register boolean rv = (lstat (fn, &lst) == SUCCEED);

    return (rv && ((lst.st_mode & S_IFMT) == S_IFLNK));
}
#endif


/*  file_fd_size    returns the size in bytes of the file whose descriptor
 *		    is given.
 */
visible long
file_fd_size (fd)
int fd;
{
    struct stat     statb;

    (void) fstat (fd, &statb);
    return (statb.st_size);
}

/*  file_fd_modtime returns the modification time of the file whose
 *		    descriptor is given.
 */
visible time_t
file_fd_modtime (fd)
int fd;
{
    struct stat     statb;

    (void) fstat (fd, &statb);
    return (statb.st_mtime);
}

/* file_fd_identical accepts two file descriptors and returns TRUE if the
 * files are identical.
 */
visible boolean
file_fd_identical (fd1, fd2)
int fd1, fd2;
{
    struct stat st1, st2;

    if (fstat (fd1, &st1) != SUCCEED || fstat (fd2, &st2) != SUCCEED)
	return (FALSE);

    return (st1.st_dev == st2.st_dev
	    && st1.st_ino == st2.st_ino
	    && st1.st_size == st2.st_size);
}

/************   set/get file owner and associated group   **************/

visible
file_get_owner (fn, owner)
char *fn;
fileowner *owner;
{
    CheckStat (fn);
    owner->o_user   = cur_st.st_uid;
    owner->o_group  = cur_st.st_gid;
}

visible
file_set_owner (fn, owner)
char *fn;
fileowner *owner;
{
    (void) chown (fn, (int) owner->o_user, (int) owner->o_group);
}


/***************  set/get file access permissions   ******************/

visible
file_get_permissions (fn, permp)
char	   *fn;
fileperms  *permp;
{
    CheckStat (fn);
    *permp = cur_st.st_mode;
}

visible
file_set_permissions (fn, permp)
char	   *fn;
fileperms  *permp;
{
    register fileperms perm = *permp;

/*  if ((perm & ~cur_umask) != perm)*/
	(void) chmod (fn, perm);
}

/*************************  rename file  ******************************/

file_rename (old, new)
char *old, *new;
{
    (void) unlink (new);
    (void) link (old, new);
    (void) unlink (old);
}


/****************  unique-file identification  ********************/

/* Two files are the same if their names or their (dev,ino) pairs match.  This
 * is used to deal with symbolic links properly.
 */

/* file_set_tag sets the given unique-file tag to identify the given file.  If
 * name is null, sets the tag to identify no file -- file_identical will never
 * match it with any file.
 */
visible
file_set_tag (name, uf)
char *name;
register struct uniquefile *uf;
{
    if (name == NULL) {
	/* set tag so no file will match it */
	uf->uf_name[0] = '\0';
	uf->uf_dev = 0;
	uf->uf_ino = 0;
	return;
    }
    CheckStat (name);
    Strncpy (uf->uf_name, name, PATHLEN);
    uf->uf_dev = cur_st.st_dev;
    uf->uf_ino = cur_st.st_ino;
}

/* file_identical returns TRUE if the given file is identical to the given
 * unique-file tag.  and updates the tag while we're at it.  Between the times
 * of recording the stat info in the unique-file tag, the original file could
 * have been unlinked and a new one created using the same inode.  This
 * situation causes a spurious match.  Thus, we're forced into regarding the
 * buffer's recorded stat info as only a hint and must reobtain it when we get
 * a possible match.
 */
visible boolean
file_identical (name, uf)
char *name;
struct uniquefile *uf;
{
    struct stat     bsb;

    CheckStat (name);

    if (cur_st.st_dev == 0
	|| uf->uf_dev == 0
	|| cur_st.st_dev != uf->uf_dev
	|| cur_st.st_ino != uf->uf_ino
	)
	return (FALSE);

    /* We have a tentative stat info match.  Verify it. */
    if (stat (uf->uf_name, &bsb) != SUCCEED) {
	/* The file the tag identifies no longer exists. */
	uf->uf_dev = 0;
	return (FALSE);
    } else {
	/* Update the tag's stat info. */
	uf->uf_dev = bsb.st_dev;
	uf->uf_ino = bsb.st_ino;
    }
    /* Recheck. */
    if (cur_st.st_dev == uf->uf_dev && cur_st.st_ino == uf->uf_ino)
	return (TRUE);
    return (FALSE);
}


/************************   error handling   ****************************/

/* Signal an error indicating why the last file operation failed.  Accepts the
 * name of the file and a message to print in case the last error didn't make
 * sense for a file operation.
 */
visible void
file_error (name, message)
char           *name;		/* filename to test */
char           *message;	/* descriptive message to print */
{
    char *sysmsg = (errno <= sys_nerr) ? sys_errlist[errno] : "";

    Sprintf (Err_buf, "%s %s: %s", message, name, sysmsg);
    error (Err_see_errbuf);
}

/*************************   miscellaneous   ***************************/

/* home_dir returns the name of the given user's home directory.  If the user
 * name is not NULL, reads that user's home directory from the passwd file.
 * If the user name is given as NULL, reads the current user's home
 * directory from the environment (HOME or LOGDIR).  Returns the null string
 * if the user's home directory could not be determined.
 */
visible char   *
home_dir (user)
char *user;
{
    if (user && *user) {
	register struct passwd *pw;
	extern struct passwd *getpwnam ();

	pw = getpwnam (user);

	return ((pw && pw->pw_dir) ? pw->pw_dir : "");

    } else {
	char           *home, *getenv ();

	if (home = getenv ("HOME"))
	    return (home);
	else if (home = getenv ("LOGDIR"))
	    return (home);
	else
	    return ("");
    }
}

/* user_memfile returns the name of the memory file for this user.
 */
visible void
user_memfile (buf)
char           *buf;
{
    Sprintf (buf, ".emacs_%d", getuid ());
}

/* file_leaf_name returns the last component of the file name (the part after
 * the last '/')
 */
char    *
file_leaf_name (s)
register char  *s;
{
    register char  *t = s;

    while (*s)
    if (*s++ == '/' && *s)
	t = s;
    return (t);
}

/* file_mkdir creates a directory with the given name.
 */
visible int
file_mkdir (name)
char           *name;
{
    int             status;

#if SYS_4_2
    status = mkdir (name, 0775);
#else
    {
	char            cmdbuf[MAXSHCOMLEN];

	Sprintf (cmdbuf, "mkdir %s ; chmod 775 %s ", name, name);
	status = system (cmdbuf);
    }
#endif
    return (status);
}

/* file_rmdir removes the given directory.
 */
visible int
file_rmdir (name)
char           *name;
{
    int             status;

#if SYS_4_2
    status = rmdir (name);
#else
    {
	char            cmdbuf[MAXSHCOMLEN];

	Sprintf (cmdbuf, "rmdir %s", name);
	status = system (cmdbuf);
    }
#endif
    return (status);
}

