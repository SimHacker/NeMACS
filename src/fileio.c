/* fileio.c	read/write buffer contents to/from files
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module is responsible for reading and writing the contents of
 * buffers to and from files.  It is the same on all systems (Unix, VMS,
 * PCDOS, etc.) and uses the system-dependent module file.c (e.g., in
 * D.unix).
 *
 *
 * VisitFile
 * readfile
 * WriteFile
 * FileModtime
 * isdirp
 * InitFIO
 *
 * Note: these history entries refer to functions that are now in filecmds.c.
 *
 * HISTORY
 * {20}	 9-Jun-85  Mike Gallaher (mg) at unipress
 * 	Added fix  from  nsc!glenn  to  keep visit-file  from reusing old
 * 	buffers for new files.  
 *
 * {18}	26-Apr-85  Mike Gallaher (mg) at unipress
 * 	files-should-end-with-newline  can   now  be   negative  to  make
 * 	write-current-file, etc.  just go ahead and add a newline without
 * 	asking.  
 * 
 * {16}	24-Apr-85  David Medinets (dm) at unipress
 * 	I  added  a  primitive  called isdirp  which returns  true if its
 * 	argument (char *) is the name of an existing directory.
 * 
 * {15}	15-Mar-85  David Medinets (dm) at unipress
 * 	This fixes some relativistic time  problems that  can occur which
 * 	using a distributed file system:  it avoids  comparing the values
 * 	generated  by  the  clock  on  the  current  machine  with values
 * 	generated  by  the  clock at  the place  where the  file is being
 * 	stored.  - from JAG 
 * 
 * {14}	12-Mar-85  David Medinets (dm) at unipress
 * 	There was a  problem with  UnlinkFile:   The function GetFileName
 * 	was  clobbering  the  setup  of  MLvalue  at   the  beginning  of
 * 	UnlinkFile.  The fix was to move the  setup of  MLvalue after the
 * 	call to GetFileName.
 * 
 * {13}	12-Mar-85  David Medinets (dm) at unipress
 * 	WriteCurrentFile will now ask the user for a name to  the file to
 * 	write if the current buffer has no filename of it's own.
 * 
 * {12}	 8-Mar-85  David Medinets (dm) at unipress
 * 	I  made  read-file  sensitive  to  whether  the  user  has  write
 * 	privileges and if he does then the buffer is set Read-Only.
 * 
 * {11}	 7-Mar-85  Mike Gallaher (mg) at unipress
 * 	Changed  compile-time  PREPENDEXTENSION  to  initialized variable
 * 	PrependExtension.
 * 
 * {10}	 4-Mar-85  David Medinets (dm) at unipress
 *	Jamie Watson gave me a good  enhancement:   If the  user does not
 *	have write privilege for the file being read in then that buffer
 *	should automatically be set read-only.
 *
 * {9}	 1-Feb-85  David Medinets (dm) at unipress
 *	When read-file encountered a file that the user  had no privileges
 *	for it assumed that it would be either a new file or  no file and
 *	it did not print out a 'real'  error message.   I  fixed this and
 *	now it does print an error  message.
 *
 * {8}	18-Jan-85  Mike Gallaher (mg) at unipress
 *	Added  CheckpointUmask  variable  (MLisp "umask-for-checkpoints")
 *	from Pyramid.
 *
 * {7}	17-Jan-85  Mike Gallaher (mg) at unipress
 *	Modified CheckpointEverything to indicate that it is checkpointing
 *	by setting the global Checkpointing.  DumpMode in window.c then
 *	expands the %C format specifier to 'C' if Checkpointing is true,
 *	and to ' ' if it is not.  Changed WriteFile so it does not print
 *	"wrote the file ..." and "Cannot write the file ..." when
 *	writing checkpoint files; and so that it does not complain if
 *	I/O error occurred from write(2) when the file is a checkpoint
 *	file.
 *
 * {6}	26-Nov-84  David Medinets (dm) at unipress
 *	I separated out the code that path-of used to track down the file
 *	through the EPATH and called that function findfile.   Also fixed
 *	the  bug  where  path-of  would  not  expand   tildes  into  home
 *	directories.
 *
 * {5}	31-Oct-84  David Medinets (dm) at unipress
 *	PathOf core dumped when a ^G was typed.  The fix was  to check to
 *	see if the string returned from getstr is null.
 *
 * {4}	 2-Oct-84  David Medinets (dm) at unipress
 *	PathOf  now  returns  a  value  via  the  mlisp return structure.
 *
 * {3}	 2-Oct-84  David Medinets (dm) at unipress
 *	The  function  DoAuto  was  calling  strlen with  a null argument
 *	because  the  call was  done before  the argument  was checked, I
 *	simply put the call to strlen inside the check.
 *
 * {2}	29-Sep-84  David Medinets (dm) at unipress
 *	I am trying to make the PathOf function callable from C.  To this
 *	end I have added several if (interactive) statements.  
 *
 * {1}	10-Sep-84  Mike Gallaher (mg) at Unipress Software
 *	Put in fix to ReadFile from Matt Crawford at U. of Chicago
 *	The bug was that visiting a file, then doing an insert-file, then
 *	saving the file back again would produce the "file-so-and-so has
 *	been modified ..."  message.  This turned out to be due  to  the
 *	readfile subroutine always updating  the buffer's  idea  of  the
 *	file st_mtime.  The fix causes emacs not to use the  st_mtime of
 *	a file being inserted.
 *	CN #1007
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"	    /* DoFree only */

#include "SysError.h"

#include "SysDir.h"
#include "portfile.h"

#include "buffer.h"

#include "DspTextFrame.h"	/* for EOLchar */

#include "keyboard.h"

#include "exob.h"
#include "mlgen.h"		/* for SuspendGeneration */

#if	FULL_EMACS
#include "undo.h"
#endif	/* FULL_EMACS */



/* +++ CONFIG +++ */

#define HAS_LINKS   SYS_UNIX
				/* TRUE if filesystem supports links (i.e.,
				   more than one name for the same physical
				   file) */

/* --- CONFIG --- */



/* extern declarations */

extern char    *RelativeFN ();	/* Convert file name to current directory
				   relative (to speed up Unix file calls) */
extern char    *ConcoctName ();

/* variables */

/*
 * MLisp accessible variables
 */

SysIntVar       FilesShouldEndWithNewline;	/* If 1, then if the user
						   tries to write out a
						   buffer that doesn't end in
						   a newline then they'll get
						   asked about it. If -1, 
						   then goes ahead and adds
						   the newline without
						   asking. I almost called
						   this variable "kazar-mode"
						   but good taste prevailed */

SysIntVar       BackupBeforeWriting;	/* if true, then file being written
					   will be backed up just before the
					   first time that it is written. */
SysIntVar       BkpByCopy;		/* if true, then when a backup is
					   made, it will be made by copying
					   the file, rather than by fancy
					   footwork with links (this is for
					   folks who like to preserve links
					   to files) */
SysIntVar       BkpByCopyWhenLinked;	/* Forces backups for linked files
					   to be made by copying.  Values
					   specify what sort of links force
					   the copying:

					      0   don't force copy
					      1   multiple hard links only
					      2   symbolic links only
					      3   either hard or symbolic link
					 */


/* Although CkpPerms and BkpPerms are made available as MLisp-accessible system
   variables, it may not make sense to access them this way on every
   system.  They should be considered "internal" variables for now. */

fileperms	CkpPerms;		/* access permissions given to
					   checkpoint files.  The
					   interpretation of the value of
					   this variable is
					   system-dependent. */

fileperms	BkpPerms;		/* access permissions given to
					   backup files.  The
					   interpretation of the value of
					   this variable is
					   system-dependent. */



/***************************************************************************\
* 									    *
* 				   Reading Files			    *
* 									    *
\***************************************************************************/


/* VisitFile
 *
 * Ensure that there is a buffer visiting the given file.  If CreateNew is
 * TRUE, no error will be raised if the file does not exist.  If
 * DisplayInWindow is TRUE, the buffer will be made visible in a window.
 * Return SUCCEED if it worked, FAIL otherwise.
 *
 * If an old file is read in, adjust the ReadOnly variable
 * AFTER the file is read in.  (KSU)
 */

visible int
VisitFile (fn, CreateNew, DisplayInWindow)
char           *fn;
boolean         CreateNew, DisplayInWindow;
{
    register BUFFER *b, *oldb = bf_cur;
    char            fullname[PATHLEN + 1];
    time_t	    filemodtime;	/* modification time of file */
    boolean	    HookSucceeded;	/* TRUE if visit-file-hook succeeded */

    if (fn && *fn == '\0')
	fn = BufferFileName (bf_cur);

    if (STRNULL (fn) && !Emacs_Err)
	error (Err_nofn);

    if (Emacs_Err)
	return (FAIL);

    Strcpy (fullname, SaveAbs (fn));

    file_clear_cache ();	/* force it to read file info afresh */

    filemodtime = file_modtime (fullname);


    /* Look for a buffer that already contains the file.  We deem this to be
       the case if one of two criteria is satisfied: the names are the same,
       or the system claims that the files are otherwise identical.
       (On Unix, this is true if the devices and inodes are the same -- see
       D.unix/file.c). */

    for (b = buffers; b; b = b->b_next) {
	if (BufferFileName (b) == NULL)
	    continue;
	if (strcmp (fullname, BufferFileName (b)) == SAME)
	    break;
	if (file_identical (fullname, &b->b_filetag))
	    break;
    }
    if (b) {
	SetBfp (b);

	if (strcmp (fullname, BufferFileName (b)) != SAME)
	    SetBufFile (b, fullname);

	if (filemodtime > b->b_readtime) {
	    extern struct exob *VisitFileHook;

	    /* Note:  this will leave read-only FALSE if the hook
	     * succeeds or if the file is more recent than the buffer.
	     */
	    mode_cache.md_ReadOnly = FALSE;	/* reset this because
						   readfile will set it. */
	    HookSucceeded = FALSE;
	    if (VisitFileHook) {
		if (ExecuteHook (&VisitFileHook, 1, NoArg)) {
		    HookSucceeded = TRUE;
		    b->b_readtime = filemodtime;
		}
	    } 
	    if (!HookSucceeded) {
		if (modified_buffer_cache) {
		    error2 (Err_fileio1, fullname);
		} else
		    (void) readfile (fullname, TRUE, CreateNew);
	    }
	}
    } else {
	/* Make a new buffer, whose name is based on that of the file in some
	 * system-dependent way (see D.<system>/SysFile.c).  If that name is
	 * already taken, tack an integer suffix onto it to make it unique.
	 */
	{
	    char           bufname[PATHLEN + 1];

	    if (BufUniqueName (bufname, "%s<%d>",
			       BufferFromFile (fullname), TRUE) != SUCCEED)
		return (FAIL);		/* user aborted prompt with ^G */
	    (void) SetBfn (bufname);
	}
	mode_cache.md_ReadOnly = FALSE;	/* reset this because readfile will
					 * set it.  Reading a file into a
					 * read-only buffer is uncool.
					 */
	SetBufFile (bf_cur, fullname);
	ResetCkpFileName (bf_cur);

	{
	    extern struct exob *VisitFileHook;

	    HookSucceeded = FALSE;
	    if (VisitFileHook) {
		if (ExecuteHook (&VisitFileHook, 1, NoArg)) {
		    bf_cur->b_readtime = filemodtime;
		    HookSucceeded = TRUE;
		}
	    }
	    if (!HookSucceeded) {
		if (!readfile (fullname, TRUE, CreateNew)) {
		    /* An error occurred (non-existent file or
		     * read error).  If it is because of an Emacs error (out
		     * of memory) or if we were supposed to read an existing
		     * file, report the error.		     
		     */
		    if (Emacs_Err || !CreateNew) {
			SetBfp (oldb);
			return (FAIL);
		    }
		}
#		if	FULL_EMACS
		mode_cache.md_ReadOnly =
		    (!file_writable (fullname) && file_visible (fullname))
			    ? TRUE : DefaultReadOnly;
#		endif
		bf_cur->b_kind = FileBuffer;
	    }
	}
    }
    if (DisplayInWindow)
	WindowOn (bf_cur, TRUE);
#if	FULL_EMACS
    /* b is NULL if the buffer was just created now.  We assume that the
     * visit-file-hook will have done whatever is necessary instead of the
     * auto-execute procedure if it claims to have succeeded.  We also assume
     * that if the hook succeeded, then the buffer is not really a file, but is
     * some other type of text (e.g., a directory listing, a database entry,
     * etc.  so we fake the rest of Emacs into thinking it is a "scratch"
     * buffer (in the old sense of the term) so that it will not complain if it
     * is modified upon exit, etc.
     */
    if (b == NULLBUFFER) {
	if (HookSucceeded) {
	    bf_cur->b_kind = ScratchBuffer;
	} else {
	    DoAuto (BufferFileName (bf_cur));
	}
    }
#endif
    return (SUCCEED);
}


#if SYS_MAC
#   define NormalFN(fn)	    fn
#else
#   define NormalFN(fn)	    RelativeFN (fn)
#endif


/* readfile opens and reads a file.  If erase is TRUE then the new buffer is
 * erased.  If CreateNew is TRUE, then no error will be raised if the file
 * does not exist.  Returns FALSE if an error occurred while reading the file,
 * TRUE otherwise.
 */
visible int
readfile (fn, erase, CreateNew)
char           *fn;
int             erase;
boolean         CreateNew;
{
    register char  *rfn;
    register int    fd, newfile;

    if (fn == NULL)
	return (FALSE);

    rfn = NormalFN (fn);
    if (!erase) {
	CHECKREADONLY ( return(FALSE) );
    }
    if (*fn == '\0') {
	error (Err_nofn);
	return (FALSE);
    }
    newfile = FALSE;
    file_clear_cache ();	/* force file_exists to do a fresh stat */
    if (!file_exists (rfn) || (fd = file_open (rfn, O_RDONLY)) < 0) {
#if !SYS_MAC
	if (errno == EACCES) {			    /* {9} */
	    file_error (fn, "Couldn't read");
	    return (FALSE);
	}
#endif
	if (CreateNew) {
	    Sprintf (Msg_buf, Err[Err_newfile], fn);
	    message (FALSE, Msg_buf);
	    newfile = TRUE;	    /* forces return after erasing buffer */
	} else {
	    error2 (Err_nofile, fn);
	    return (FALSE);
	}
    }
    TFSetCant1LineOpt (TRUE);
    TFSetRedoModes (TRUE);
    WIDENREGION ();
    if (erase) {
	/* We're now committed to zapping things. Make sure we can do so by
	   stomping on ReadOnly. */
	mode_cache.md_ReadOnly = FALSE;
	EraseBf (bf_cur);
    }
    if (newfile || Emacs_Err)
	return (FALSE);
    if (erase) {
	/* set this buffer's unique-file tag to identify the file */
	file_set_tag (rfn, &bf_cur->b_filetag);
    }

    Sprintf (Msg_buf, "Reading file %s ...", fn);
    status_message (1, Msg_buf);
    {
	bufpos fsize = file_size (fn);
	register bufpos n;

	GapTo (dot);
	DoneIsDone ();
	if (GapRoom ((bufpos) fsize))
	    return (FALSE);

	n = file_read (fd, p1_cache + s1_cache + 1, (bufpos) fsize);
	file_close (fd);
	if (n > 0) {
	    s1_cache += n;
	    gap_cache -= n;
	    p2_cache -= n;
	}
	if (n == 0)
	    message (FALSE, Msg_emptyfile);
	if (n < 0) {
	    error2 (Err_readingfile, fn);
	}
    }
    if (erase) {
	register struct buffer *b = bf_cur;

	SetBufFile (b, fn);
	ResetCkpFileName (b);

	b->b_readtime	= file_modtime (fn);	/* {1} */
    }
#if	FULL_EMACS
#if	SYS_MAC	    /* until file_writable and file_visible work right on the mac */
    mode_cache.md_ReadOnly = DefaultReadOnly;
#else
    /* {11} test if the file can be written and then check if it exists. */
    mode_cache.md_ReadOnly = (!file_writable (fn) && file_visible (fn))
				? TRUE
				: DefaultReadOnly;
#endif
#endif
    return (!Emacs_Err);
}


/***************************************************************************\
* 									    *
* 				   Writing Files			    *
* 									    *
\***************************************************************************/


/* WriteFile writes the current buffer to the named file; returns true iff
 * successful.  Appends to the file if AppendIt is > 0, does a checkpoint
 * style write if AppendIt is < 0.  Returns SUCCEED if it worked, or FAIL
 * if it did not (Emacs_Err will be set to reflect the error).
 */
#define IsCkp	(AppendIt < 0)

visible int
WriteFile (fn, AppendIt)
register char  *fn;
int             AppendIt;
{
    register int    fd;
    boolean         TempFile;
    register char  *rfn;    /* Holds "relative-ized" version of fn.  Using
			       this form speeds up file operations on Unix. */

    if (STRNULL (fn))
	return (SUCCEED);

    file_clear_cache ();	/* force it to read file info afresh */

    TempFile = file_is_temp (fn);
    rfn = NormalFN (fn);

    if (file_visible (rfn) && !file_writable (rfn)) {
	if (!IsCkp)
	    file_error (rfn, "can't write file");
	return (FAIL);
    }

    if (AppendIt > 0) {
	/* Appending to the file.  Create it if it doesn't exist already. */
	fd = file_open (rfn, 1);
	if (fd < 0) {
	    fileperms permissions;

	    setperm (permissions, PublicPerms);
	    fd = file_create (rfn, &permissions);
	}
	if (fd >= 0) {
	    if (file_seek (fd, (long) 0, 2) < 0) {
		file_close (fd);
		fd = -1;
	    }
	}
    } else {
	/* We're not appending to it -- it is a checkpoint or a normal write */
	char            msg_buf[MAXDSPLINELEN];
	int             exists = file_exists (rfn);
	fileperms	DefaultPerms;
	fileperms	permissions;
	fileowner	owner;

	Sprintf (msg_buf,
		   "%.40s has been modified, do you want to overwrite it? ",
			rfn);
	if (bf_cur->b_readtime != 0
	    && AppendIt == 0
	    && exists
	    && file_modtime (rfn) > bf_cur->b_readtime
	    && !yes (FALSE, msg_buf))
	    return (FAIL);

	/* Set the default permissions.  This may later be overridden by
	   the file's existing permissions (if not a checkpoint). */
	/* Set DefaultPerms to those of the file if it exists, or public if
	   it does not.  This will be used for the checkpoint and backup
	   files. */
	if (exists) {
	    file_get_owner (rfn, &owner);
	    file_get_permissions (rfn, &DefaultPerms);
	} else {
	    setperm (DefaultPerms, PublicPerms);
	}
	setperm (permissions, DefaultPerms);
	if (IsCkp) {	    /* if rfn is a checkpoint file */
	    if (exists && IsPermWild (CkpPerms)) {
		/* give the checkpoint file the permissions of the
		 * "real" file.
		 * WARNING: This currently uses the permissions of the
		 * existing *checkpoint file*, NOT those of the file of
		 * which it is a checkpoint, which is what we really
		 * want here.
		 */
		setperm (permissions, DefaultPerms);
	    } else {
		setperm (permissions, CkpPerms);
	    }
	} else if (BackupBeforeWriting && !TempFile && !bf_cur->b_BackedUp) {
	    if (BackupFile (fn, rfn, exists, DefaultPerms) == FAIL) {
		file_error (rfn, "can't backup file");
		return (FAIL);
	    }
	}
	if ((fd = file_create (rfn, &permissions)) >= 0) {
	    /* if it was an existing file, file_create will not have set
	       its permissions so we make sure to do it here. */
	    if (exists) {
		file_set_permissions (rfn, &permissions);
		file_set_owner (rfn, &owner);
	    }
	}
    }				/* not appending */
    if (fd < 0 && !IsCkp) {
	file_error (rfn, "can't write file");
	return (FAIL);
    }
    /* Add a newline if necessary, if files-should-end-with-newline is
       negative or if it's positive and the user says yes */
    if (!IsCkp && FilesShouldEndWithNewline != 0) {
	char            msg_buf[MAXDSPLINELEN];
	register bufpos nc = s1_cache + s2_cache;
	register char 	c  = CharAt (nc);

	Sprintf (msg_buf,
		 "\"%.40s\" doesn't end with a newline, should I add one? ",
			bf_cur->b_name);
	if (nc > 0 && !EndsTextLine (c))
	    if (FilesShouldEndWithNewline < 0
				|| (interactive && yes (FALSE, msg_buf)))
		InsertAt ((bufpos) (nc + 1), EOLchar);
    }
    if (!TempFile) {
	Sprintf (Msg_buf, "Writing file %s ...", rfn);
	status_message (1, Msg_buf);
    }
    {
	char *p1 = p1_cache + 1;		/* addr of block below gap */
	char *p2 = p1 + s1_cache + gap_cache;	/* addr of block above gap */

	if (file_write (fd, p1, (bufpos) s1_cache) < 0
		|| file_write (fd, p2, (bufpos) s2_cache) < 0) {
	    file_error (rfn, "Error writing file");
	}
    }
    if (!Emacs_Err) {
	modified_buffer_cache = FALSE;
	bf_cur->b_checkpointed = 0;
	if (!IsCkp) {
	    /* If we managed to write the file successfully, make the buffer
	     * writable.  This allows you to visit a read-only file and make
	     * the buffer writable by writing it out to a temp file.
	     *  -mg
	     */
	    mode_cache.md_ReadOnly = FALSE;
	    if (!TempFile) {
		Sprintf (Msg_buf, Msg_wrotefile, fn);
		message (FALSE, Msg_buf);
	    }
	}
    }
    file_clear_cache ();	/* force file_exists to do a fresh stat */
    /* not sure why this is !file_exists(..) -mg */
    if (!AppendIt && !TempFile && !file_exists (rfn)) {
	file_set_tag (rfn, &bf_cur->b_filetag);
    }
    file_close (fd);
    bf_cur->b_readtime = file_modtime (rfn);
    TFSetCant1LineOpt (TRUE);	/* Force update of the mode line */
    return (Emacs_Err ? FAIL : SUCCEED);
}

/************************  Backup the given file  ************************/

hidden success
BackupFile (fn, rfn, exists, DefaultPerms)
char	   *fn;		    /* full path name */
char	   *rfn;	    /* relative path name */
boolean	    exists;	    /* TRUE if the file exists already */
fileperms   DefaultPerms;   /* permissions to use if BkpPerms is wild */
{
    extern char    *BkpFileName ();
    char           *name = BkpFileName (fn);
    int		    forcecopy = FALSE;	/* force backup by copying */

    file_clear_cache ();
    bf_cur->b_BackedUp++;
    if (exists) {
#if HAS_LINKS
	if (file_links (rfn) > 1)
	    forcecopy = ((int) BkpByCopyWhenLinked & 1);
#endif
#if HAS_SYMLINKS
	if (file_is_symlink (rfn)) {
	    forcecopy |= ((int) BkpByCopyWhenLinked & 2);
	}
#endif
    }
    if (BkpByCopy || forcecopy) {
	int             ofd = -1;
	int		ifd = file_open (rfn, O_RDONLY);
	fileperms	bkpperms;

	if (IsPermWild (BkpPerms)) {
	    setperm (bkpperms, DefaultPerms);
	} else {
	    setperm (bkpperms, BkpPerms);
	}

	if (ifd < 0 || (ofd = file_create (name, &bkpperms)) < 0
		    || file_copy (ofd, ifd) == FAIL) {
		return (FAIL);
	}

	if (ifd >= 0)
	    file_close (ifd);
	if (ofd >= 0)
	    file_close (ofd);
    } else {
	file_rename (rfn, name);
    }
    return (SUCCEED);
}			/* do backup */


/*********************  Checkpoint-style write ****************************/

/* BNEEDSCKP returns TRUE if the given buffer is supposed to be considered
   for checkpointing.  (This really belongs in buffer.h.) */
#if	FULL_EMACS
#   define BNEEDSCKP(b)	    (b)->b_mode.md_NeedsCheckpointing
#else
#   define BNEEDSCKP(b)	    (b)->b_NeedsCheckpointing
#endif

/* CkpBuffer writes a checkpoint file for the given buffer.  It returns
   SUCCEED if it worked, or if the buffer didn't need to be checkpointed in
   the first place.  It returns FAIL if the write failed.  NOTE:  This may
   leave the given buffer as the current buffer, so callers should save and
   restore the current buffer if they care.  We live with it this way
   because CheckpointEverything calls this in a loop, and we don't want the
   overhead of saving/restoring the current buffer here where it would be
   inside the loop.  This may be a silly worry, though.
 */
visible success
CkpBuffer (b)
register struct buffer *b;
{
    register int    modcnt;
    success rv = SUCCEED;

    if (!BNEEDSCKP(b))
	return (SUCCEED);
    modcnt = (b == bf_cur) ? (int) modified_buffer_cache : b->b_modified;
    if (b->b_checkpointed < modcnt) {
	extern char    *CkpFileName ();

	if (b->b_checkpointfn == NULL)
	    b->b_checkpointfn = savestr (CkpFileName (BufferFileName (b)
							? BufferFileName (b)
							: b->b_name));
	/* switch to the buffer and write the file */
	SetBfp (b);
	rv = WriteFile (b->b_checkpointfn, -1);
	b->b_checkpointed = modified_buffer_cache = modcnt;
    }
    return (rv);
}


/***************************************************************************\
* 									    *
* 			       Module Initialization			    *
* 									    *
\***************************************************************************/


visible
InitFIO ()
{
    file_init ();			/* system-specific file package */
    setperm (BkpPerms, PrivatePerms);	/* initially restrict to owner */
    setperm (CkpPerms, PrivatePerms);	/* for both backups and checkpoints */
}

visible
SymsOfFIO ()
{
    BackupBeforeWriting		= TRUE;
    BkpByCopy			= FALSE;
    BkpByCopyWhenLinked		= 0;
    FilesShouldEndWithNewline	= TRUE;

    DefIntVar ("backup-before-writing",		&BackupBeforeWriting);
    DefIntVar ("backup-by-copying",		&BkpByCopy);
    DefIntVar ("backup-by-copying-when-linked",	&BkpByCopyWhenLinked);
    DefIntVar ("files-should-end-with-newline",	&FilesShouldEndWithNewline);

    /* On some systems, it happens that D.<sysname>/file.c and SysFile.h
     * implement the file permissions so that the fileperms object is an
     * integer, and so we can make the checkpoint and backup permissions
     * accessible to the user as an integer-valued Emacs system variable.
     * Systems that implement fileperms as a structure or pointer must set
     * PERMSAREINT to FALSE, so that {checkpoint,backup}-permissions will be
     * undefined.
     */
#   define PERMSAREINT SYS_UNIX	    /* TRUE if fileperm is an int or long */
#   if PERMSAREINT
    DefIntVar ("checkpoint-permissions",	(fileperms *) &CkpPerms);
    DefIntVar ("backup-permissions",		(fileperms *) &BkpPerms);
#   endif
}
