/* filecmds.c	file IO commands for Emacs 
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module implements user-accessible commands that call upon the
 * low-level file I/O functions in fileio.c.
 *
 * HISTORY
 * {23}	 1-May-85  Mike Gallaher (mg) at unipress
 * 	Installed fix filecmd-01, which  makes write-current-file savestr
 * 	the  file  name  instead  of  leaving  it  in a  static that gets
 * 	overwritten by the next call.
 * 
 * {7}	17-Jan-85  Mike Gallaher (mg) at unipress
 *	Modified WCheckpointEverything to indicate that it is checkpointing
 *	by setting the global Checkpointing.  DumpMode in window.c then
 *	expands the %C format specifier to 'C' if Checkpointing is true,
 *	and to ' ' if it is not.  Changed WriteFile so it does not print
 *	"wrote the file ..." and "Cannot write the file ..." when
 *	writing checkpoint files; and so that it does not complain if
 *	I/O error occurred from write(2) when the file is a checkpoint
 *	file.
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

#include "SysDir.h"
#include "portfile.h"

#include "buffer.h"

#include "keyboard.h"		/* CMDcheckpointFrequency, PrefixArg */
#include "DspTextFrame.h"

#include "exob.h"
#include "mlgen.h"		/* SuspendGeneration, ResumeGeneration */

#include "states.h"
#if	FULL_EMACS
#include "undo.h"
#endif


/* variable definitions */

SysIntVar       UnlinkCheckpointFiles;	/* if true, then when a file is
					 * written out the corresponding
					 * checkpoint file is deleted -- some
					 * people don't like to have .CKP
					 * files cluttering up their
					 * directories, but some people like
					 * the added security.
					 */

/***************************************************************************\
* 									    *
* 			 internally used functions			    *
* 									    *
\***************************************************************************/


/* WriteNukingCheckpoint writes the current buffer to its associated file
 * and unlinks the buffer's checkpoint file, if there is one, if
 * UnlinkCheckpointFiles is TRUE.  Returns SUCCEED if it worked, FAIL
 * otherwise.
 */
hidden success
WriteNukingCheckpoint ()
{
    register int    rv;

    if (BufferFileName (bf_cur) == NULL) {
	error (Err_nofilewithbuf);
	return (FAIL);
    }

    rv = WriteFile (BufferFileName (bf_cur), FALSE);

    if (UnlinkCheckpointFiles) {
	if (!Emacs_Err && bf_cur->b_checkpointfn)
	    (void) unlink (bf_cur->b_checkpointfn);
	bf_cur->b_checkpointed = FALSE;
    }

    return (rv);
}

/* ModWrite writes all modified buffers that have associated files
 * to those files.  Returns SUCCEED if it worked, FAIL otherwise.
 */
visible success
ModWrite ()
{
    register BUFFER *b;
    BUFFER	       *old = bf_cur;
    register boolean	WriteErrors = FALSE;
    char		msg_buf[MAXDSPLINELEN + 1];

    for (b = buffers; b; b = b->b_next) {
	SetBfp (b);
	Sprintf (msg_buf,
		  "Can't write buffer %.30s, can I ignore it? ", b->b_name);
	if (bf_cur->b_kind == FileBuffer &&
	    modified_buffer_cache &&
	    WriteNukingCheckpoint () != SUCCEED &&
	    !yes (FALSE, msg_buf)) {
	    WriteErrors = TRUE;
	}
	Emacs_Err = FALSE;
    }
    SetBfp (old);
    return ((!Emacs_Err && !WriteErrors) ? SUCCEED : FAIL);
}


/***************************************************************************\
* 									    *
* 			 user-accessible functions			    *
* 									    *
\***************************************************************************/


/********************  Read files into buffers  **************************/

/* read-file reads a file into the current buffer.  Performs the
 * auto-execute action, if any.
 */
hidden WiredFunction
WReadFile ()
{
    register char  *fn;

    fn = SaveAbs (GetFileName (": read-file ", NULLCHARP, TRUE));
    if (fn == NULL && !Emacs_Err)
	fn = SaveAbs (BufferFileName (bf_cur));

#if 0
    if (Emacs_Err) {
	DoDsp (TRUE);		/* added this to print out error message. -
				   readfile */
	return (0);
    }
#endif
    if (interactive && modified_buffer_cache)
	if (!yes (TRUE,
		  "The current buffer is modified, still read the file? "))
	    return (0);

    /* read in a file (don't create if not there) and erase the buffer. */
    (void) readfile (fn, TRUE, FALSE);

#if	FULL_EMACS
    DoAuto (BufferFileName (bf_cur));
#endif

    VoidResult ();
    return (0);
}


hidden WiredFunction
WInsertFile ()
{
    char *fn = GetFileName (": insert-file ", NULLCHARP, TRUE);

    if (fn) {
	register int save_readonly = (int) mode_cache.md_ReadOnly;

	(void) readfile (SaveAbs (fn), FALSE, FALSE);
	modified_buffer_cache = TRUE;
	mode_cache.md_ReadOnly = save_readonly;
    }
    VoidResult ();
    return (0);
}


/* removing files */
#if	FULL_EMACS
/* delete-file deletes the file whose name is given.
 *
 *  1> no file-name given -> raises error.
 *  2> file not found interactively -> raises error.
 *  3> file deleted   interactively -> prints message.
 *  4> file not found called by MLisp proc -> returns FAIL.
 *  5> file deleted  called by MLisp proc -> returns SUCCEED.
 */
hidden WiredFunction
WDeleteFile ()
{
    char           *fn;
    char            scratch[MAXDSPLINELEN + 1];
    char            filename[PATHLEN + 1];
    int             extrv = FAIL, flag = TRUE;

    file_clear_cache ();
    fn = GetFileName (": delete-file ", NULLCHARP, TRUE);
    if (fn == NULL || Emacs_Err) {
	error (Err_nofn);
	return (0);
    }
    (void) abspath (fn, filename);
    if (interactive) {
	Sprintf (scratch, "Delete \"%s\"? ", filename);
	flag = yes (TRUE, scratch);
    }
    if (!Emacs_Err && flag) {	/* If we should go ahead and rm it */
	if (unlink (filename) == FAIL) {
	    /* extrv already set FAIL */
	    if (interactive) {			/* it didn't work */
		file_error (filename, "not deleted");
	    }
	} else {				/* it did work */
	    extrv = SUCCEED;
	    if (interactive) {
		char msg_buf[MAXDSPLINELEN + 1];
		Sprintf (msg_buf, Msg_filedeleted, filename);
		message (FALSE, msg_buf);
	    }
	}
    }			/* we should rm it */
    if (!interactive)
	SetResultInteger (extrv);
    else
	VoidResult ();		/* toku@dit */
    return (0);
}



/*************************  Writing to files *****************************/


/* write-modified-files writes all the modified buffers that have associated
 * files to those files.
 */
hidden WiredFunction
WWriteModifiedFiles ()
{
    (void) ModWrite ();
    return (0);
}

/* write-file-exit writes all modified files, and exits Emacs (by returning
 * FAIL) if it did it successfully.
 */
hidden WiredFunction
WWriteFileExit ()
{
    return ((ModWrite () == SUCCEED) ? FAIL : SUCCEED);
}

/* write-current-file writes the current buffer to its associated file.
 */
hidden WiredFunction
WWriteCurrentFile ()
{
    char           *prompt = ": write-current-file (to file) ";
    extern struct exob *WriteFileHook;

    if (BufferFileName (bf_cur) == NULL) {
	char           *fn = GetFileName (prompt, NULLCHARP, FALSE);

	if (STRNULL (fn)) {
	    if (!Emacs_Err)	/* if it wasn't aborted by ^G */
		error (Err_nofn);
	    return (0);
	}
#if !SYS_MAC	    /* JRC 7/14/87   (this is not really correct -mg) */
	SetBufFile (bf_cur, SaveAbs (fn));
#endif
    }

    if (WriteFileHook) {
	int rv = ExecuteHook (&WriteFileHook, PrefixArg, ArgState);

	/* if the hook succeeds (by returning an extension language value
	   of zero), ExecuteHook will return 1.  If so, we assume that the
	   hook managed to write the file itself or decided not to write it
	   at all, and return SUCCESS. */
	if (rv != 0)
	    return (rv);
    }

    (void) WriteNukingCheckpoint ();

    VoidResult ();
    return (0);
}


/* write-named-file changes the current buffer's associated file to the given
 * name and writes it into that file.  If given a null file name, writes
 * buffer to the associated file it already has, if any.
 */
hidden WiredFunction
WWriteNamedFile ()
{
    register char  *fn = GetFileName (": write-named-file ", NULLCHARP, FALSE);

    if (fn == NULL)
	return (0);
    if (*fn == '\0')
	fn = BufferFileName (bf_cur);
    if (STRNULL (fn)) {
	error (Err_nofn);
	return (0);
    }
    SetBufFile (bf_cur, SaveAbs (fn));
    ResetCkpFileName (bf_cur);
    (void) WWriteCurrentFile ();
    return (0);
}



/* append-to-file
 */
hidden WiredFunction
WAppendToFile ()
{
    register char  *fn = GetFileName (": append-to-file ", NULLCHARP, FALSE);
    /*
     * If only C had real strings.  Then I would not have to
     * resort to returning strings  in  static  and  getting 
     * bitten by later overwrites.
     */
    char            fnbuf[PATHLEN + 1];

    if (STRNULL (fn)) {
	error (Err_nofn);
	return (0);
    }
    Strcpy (fnbuf, SaveAbs (fn));
    (void) WriteFile (fnbuf, TRUE);
    return (0);
}


visible WiredFunction
WCheckpoint ()
{
    return (Checkpoint (-1));
}

/* Checkpoint invokes the extension language checkpoint action.
 * 
 * signum controls the prefix argument passed to the hook.  signum is positive
 * when this is invoked from the system signal handler (D.<system>signal.c);
 * the hook is passed signum itself as its prefix argument.
 * signum is negative when called interactively; the prefix argument is
 * inherited from the parent.  Thus, you can invoke checkpoint
 * interactively with a prefix argument to simulate receipt of signals.
 *
 * If the hook succeeds by returning an extension language value of zero,
 * nothing further is done.  If the hook fails by returning nonzero, then
 * Checkpoint does the default checkpoint action of checkpointing
 * all the buffers.  
 * 
 * Errors that occur during the hook are ignored.  The hook may execute
 * exit-emacs, however.
 */
visible
Checkpoint (signum)
int signum;
{
    register success    WriteErrors = SUCCEED;
    extern struct exob *CheckpointHook;

    STATE_AND_DISPLAY (STATE_CHECKPOINT);	/* {18} */

    SetResultInteger (TRUE);	/* pretend the hook failed */

    if (CheckpointHook) {
	int rv;
	bufpos	pfxarg = signum < 0 ? (ArgState == HaveArg ? PrefixArg : 0)
				    : signum;
	ARGSTATES argstate = signum < 0 ? ArgState : HaveArg;

	SuspendGeneration ();	    /* don't record this boundname as MLisp */
	rv = ExecuteHook (&CheckpointHook, pfxarg, argstate);
	ResumeGeneration ();
	if (rv != 0)
	    return (rv);
    }
    if (!ResultIsInteger || ResultInteger) { /* hook not installed, failed */
	register BUFFER *b;
	BUFFER         *old = bf_cur;

	for (b = buffers; b; b = b->b_next) {
	    WriteErrors |=  CkpBuffer (b);	/* may change bf_cur */
	}
	SetBfp (old);
    }
    STATE_AND_DISPLAY (STATE_NORMAL);

    /* To avoid having errors during checkpoints blow away functions in the
     * middle of execution, we ignore errors that occurred from CkpBuffer.
     */
    if (WriteErrors != SUCCEED)
	Emacs_Err = FALSE;
    return (0);
}


/* visit-file
 */
hidden WiredFunction
WVisitFile ()
{
    char           *p = GetFileName (": visit-file ", NULLCHARP, FALSE);

    (void) VisitFile (p, TRUE, TRUE);	/* don't complain if the file does
					   not already exist, display it in
					   a window. */
    VoidResult ();
    return (0);
}



/* change-current-filename changes the filename associated with the current
 * buffer (or sets it in the first place, if it was a scratch buffer).
 */
hidden WiredFunction
WChangeCurrentFilename ()
{
    char  *fn;

    fn = GetFileName (": change-current-filename (to) ", NULLCHARP, FALSE);
    if (fn && !Emacs_Err) {
	SetBufFile (bf_cur, SaveAbs (fn));
	ResetCkpFileName (bf_cur);
    }
    return (0);
}


/* file-is-directory returns nonzero to extension language if file is a
 * directory
 */
hidden WiredFunction
WFileIsDirectory ()
{
    register int    extrv;
    register char  *p = getstr (FALSE, ": file-is-directory ");

    file_clear_cache ();
    if ((p = SaveAbs (p)) != NULL && !Emacs_Err) {
	extrv = file_isdir (p);
    } else {
	extrv = FALSE;
    }
    SetResultInteger (extrv);
    return (0);
}



/* create-directory
 * When invoked interactively create-directory will respond with
 * messages telling what is happening. When invoked from MLisp
 * it will return a FALSE if the dir could not be created and 
 * TRUE if the dir was created.
 */
hidden WiredFunction
WCreateDirectory ()
{
    char           *p = getstr (FALSE, ": create-directory ");

    if (p != NULL && !Emacs_Err) {
	int             status;

	p = SaveAbs (p);

	file_clear_cache ();
	status = file_mkdir (p);
	SetResultInteger (status);
	if (interactive) {
	    if (status == FAIL)
		file_error (p, "directory create failed.");
	    else {
		Sprintf (Err_buf, "%.80s has been created.", p);
		message (FALSE, Err_buf);
	    }
	}
    }
    return (0);
}

/* delete-directory
 *
 * When invoked interactively delete-directory will respond with
 * messages telling what is happening. When invoked from MLisp
 * it will return a FALSE if the dir was not deleted and a TRUE
 * if it was.
 */
hidden WiredFunction
WDeleteDirectory ()
{
    register char   *p = getstr (FALSE, ": delete-directory ");

    if (p != NULL && !Emacs_Err) {
	int             status;

	p = SaveAbs (p);
	file_clear_cache ();
	status = file_rmdir (p);
	SetResultInteger (status);
	if (interactive) {
	    if (status == FAIL)
		file_error (p, "directory delete failed.");
	    else {
		Sprintf (Err_buf, "%.80s has been deleted.", p);
		message (FALSE, Err_buf);
	    }
	}
    }
    return (0);
}


/****************   Returning information about files *******************/

/* mod-exist  returns the number of modified buffers [friedl at kentvax]
 */
hidden WiredFunction
WModExist ()
{
    SetResultInteger (ModExist ());
    return (0);
}

/* file-exists returns nonzero if the given file exists
 */
hidden WiredFunction
WFileExists ()
{
    register char  *fn;
    int             n;

    file_clear_cache ();
    fn = SaveAbs (GetFileName (": file-exists ", NULLCHARP, FALSE));
    n = STRNULL (fn) ? 0
		     : file_writable (fn) ? 1
					   : file_readable (fn) ? -1
								: 0;
    SetResultInteger (n);
    return (0);
}


/* file-modtime returns, as an integer, the time the given file was last
 * written.
 */
hidden WiredFunction
WFileModtime ()
{
    char  *fn = SaveAbs (GetFileName (": file-modtime ", NULLCHARP, TRUE));

    if (fn == NULL)
	return (0);
    file_clear_cache ();
    SetResultInteger (file_modtime (fn));
    return (0);
}

/* file-size returns to MLisp the size of the given file
 */
hidden WiredFunction
WFileSize ()
{
    char  *fn = SaveAbs (GetFileName (": file-size ", NULLCHARP, TRUE));

    if (fn == NULL)
	return (0);
    file_clear_cache ();
    SetResultInteger (file_size (fn));
    return (0);
}
#endif	/* FULL_EMACS */

/* change-directory changes the session's working directory so that relative
 * file names will thereafter be considered to be relative to that directory.
 */
hidden WiredFunction
WChangeDirectory ()
{
    register char  *nd = getstr (FALSE, ": change-directory ");

    if (!STRNULL (nd) && SetWorkingDirectory (nd) < SUCCEED)
	error2 (Err_dir1, nd);
    return (0);
}

hidden WiredFunction
WWorkingDirectory ()
{
    SetResultString (GetWorkingDirectory (), NOFREE);
    return (0);
}


/* path-of returns the full name of the given library file.  It looks in each
 * directory named by library-search-path.
 */
hidden WiredFunction
WPathOf ()
{
    char           *s = getstr (TRUE, ": path-of ");
    static char     filename[PATHLEN + 1];

    if (STRNULL (s))
	return (0);
    if (findlibfile (s, filename) == NULL) {
	error2 (Err_pathofnotfound, s);
	return (0);
    }
    FreeResult ();
    SetResultString (filename, NOFREE);
    return (0);
}

/* expand-file-name returns the absolute pathname of the file given by its
 * string argument.
 */
hidden WiredFunction
WExpandFileName ()
{
    register char  *fn = getstr (FALSE, ": expand-file-name ");
    static char     buf[PATHLEN + 1];

    if (!STRNULL (fn)) {
	if (abspath (fn, buf) < 0) {
	    error2 (Err_noexpansion, fn);
	} else {
#if	FULL_EMACS
	    SetResultString (buf, NOFREE);
#else
	    Sprintf (Msg_buf, Msg_expandfile, buf)
		message (FALSE, Msg_buf);
#endif
	}
    }
    return (0);
}

visible
SymsOfFileCmds ()
{
    DefIntVar ("unlink-checkpoint-files",	&UnlinkCheckpointFiles);

#if	FULL_EMACS
    DefOperator ("file-exists",		WFileExists);
    DefOperator ("file-modtime",	WFileModtime);
    DefOperator ("file-size",		WFileSize);
    DefOperator ("file-is-directory",	WFileIsDirectory);
    DefOperator ("mod-exist",		WModExist);		/* SJF */
    DefOperator ("delete-file",		WDeleteFile);
#endif	/* FULL_EMACS */
    DefOperator ("append-to-file",	WAppendToFile);
    DefOperator ("change-current-filename", WChangeCurrentFilename);
    DefOperator ("checkpoint",		WCheckpoint);
    DefOperator ("create-directory",	WCreateDirectory);
    DefOperator ("delete-directory",	WDeleteDirectory);
    DefOperator ("insert-file",		WInsertFile);
    DefOperator ("read-file",		WReadFile);
    DefOperator ("visit-file",		WVisitFile);
    DefOperator ("write-current-file",	WWriteCurrentFile);
    DefOperator ("write-file-exit",	WWriteFileExit);
    DefOperator ("write-modified-files", WWriteModifiedFiles);
    DefOperator ("write-named-file",	WWriteNamedFile);

    DefOperator ("change-directory",	WChangeDirectory);
    DefOperator ("path-of",		WPathOf);	/* SJF */
    DefOperator ("working-directory",	WWorkingDirectory);

    DefOperator ("expand-file-name",	WExpandFileName);
}
