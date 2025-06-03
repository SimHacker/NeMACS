/* filecomp.c	file name completion routines
 *
 *		Copyright(c) 1987,1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Functions defined in this module that are used by other modules:
 *
 *  BuildFileList	builds the word list containing the names of the
 *			files in the directory implied by the typed-in
 *			file name.
 * 
 *  IsExistingLeaf	returns TRUE if the file is the name of an existing
 *			non-directory file.  Constructs full filename in the
 *			given buffer.
 *
 * Functions local to this module:
 *
 *  ReadDir	    Read in the given directory.
 *
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "stringdefs.h"		    /* rindex */

#include "SysDir.h"
#include "portfile.h"


hidden char	Directory[PATHLEN + 1];
			    /* Holds name of directory currently under
			     * consideration.  This is used internally by the
			     * file name list functions.
			     */

#if SYS_MAC
#   define AbsPath(name, result)    if (NLINT) { \
					char tempstr[256]; \
					(void) abspath (name, tempstr); \
					Strcpy (result, tempstr); } else
#else
#   define AbsPath(name, result)    (void) abspath (name, result)
#endif


/****************************************************************************\
*									     *
*			    Directory File List				     *
*									     *
\****************************************************************************/

/* ReadDir builds the word list containing the names of the files in the
 * directory whose name is given.
 * Returns FAIL if the given string does not name a directory, or SUCCEED
 * otherwise.
 */
hidden success
ReadDir (dirname)
char           *dirname;
{
    static char     DirPath[PATHLEN + 1];   /* Pathname of the directory that
					     * is now in the directory entry
					     * table
					     */
    static time_t   DirModTime;		/* mod time of in-core directory */

    file_clear_cache ();		/* invalidate the file_xxx cache */

    if (DirModTime != 0				    &&
	    file_exists (DirPath)		    &&
	    DirModTime == file_modtime (DirPath)    &&
	    strcmp (dirname, DirPath) == SAME)
	return (SUCCEED);

#if SYS_MAC
    if (strcmp (dirname, DirPath))	/* We've changed directories */
	SetWorkingDirectory (dirname);
    {
	char tempDir[256];

	Strcpy (tempDir, dirname);
	dirname = tempDir;
    }
#endif

    DirPath[0] = '\0';
    {
	DirInfo		   *dirp;
	register DItemInfo *itemp;

	if ((dirp = OpenDir (dirname)) == (DirInfo *) NULL)
	    return (FAIL);	/* not a directory */

	OpenWordList ();

	while (itemp = GetDirItem (dirp)) {
	    int	    itemLen;
	    char    *itemName;

	    GetItemName (itemName, &itemLen, itemp);
	    if (IsDesirableFile (itemName, itemLen))
		if (EnterWord (itemName, itemLen) < 0)
		    return (FAIL);	/* out of memory */
	}
	CloseWordList ();
	CloseDir (dirp);
    }
    Strcpy (DirPath, dirname);
    return (SUCCEED);
}


/* BuildFileList builds the word list containing the names of the files in the
 * directory implied by the typed-in file name.  It sets result to the
 * absolute path name of the typed-in file, and sets file to the leaf name of
 * that file.  It sets the static Directory (used only internally by the
 * filename-reading functions in this section) to the directory of that
 * typed-in file.
 * 
 * WantsHelp has an effect only if the name given by typein is a directory.
 * If it is TRUE, the entire name is copied into Directory and file is left
 * empty; otherwise, Directory is set to typed-in directory's parent, and file
 * is set to the "leaf" name of the typed-in directory.  (This is repulsive,
 * but that's the way the original GetFileName worked and I don't feel like
 * changing it right now...)
 */
visible success
BuildFileList (result, file, typein, WantsHelp)
char *result, *file, *typein;
boolean WantsHelp;
{
    char           *ls;

    /* A gross hack to keep abspath from removing the trailing path separator.
     * Believe it or not, this is what the original GetFileName code did,
     * though it was very hard to untangle it enough to realize it.  A better
     * way would be simply to modify abspath so it leaves the trailing path
     * separator, but I don't want to do that right away since it might break
     * something elsewhere...
     */
    if (WantsHelp) {
	register int len = strlen (typein);

	typein[len++] = '?';
	typein[len] = '\0';
	AbsPath (typein, result);
	result[strlen (result)-1] = '\0';
    } else
	AbsPath (typein, result);

    SplitPath (result, Directory, file);

    if (ReadDir (Directory) != FAIL)
	return (SUCCEED);

    /* Directory is not a valid directory, so we must strip off components
     * from the end of the string.  This takes care of the case when a bad dir
     * has been typed in.
     *
     * Start at the beginning of the dir string and mark the location of the
     * PATH_SEPARATOR and continue to the end of the string.  We will wind up
     * with the location of the last slash in the string.  Then truncate the
     * string so that we can't see the last component and try reading it as a
     * directory again
     */
    do {
	if (Emacs_Err)		/* if malloc failed in ReadDir */
	    return (NULL);
	ls = rindex (Directory, PATH_SEPARATOR);
	if (ls)
	    *ls = '\0';
    } while (ReadDir (Directory) == FAIL && ls);

    NormalizeDir (result, Directory);
    SplitPath (result, Directory, file);
    return (FAIL);
}



/* IsExistingLeaf accepts a file leaf name.  It copies into result
 * the full name of the file, using the directory named by Directory and the
 * given leaf name.
 * 
 * Returns TRUE if the given leaf name is empty, or if the result is a leaf
 * name (not a directory).  Returns FALSE if the file does not exist or is a
 * directory.
 */
visible boolean
IsExistingLeaf (result, file)
char *result, *file;
{
#if !SYS_MAC
    if (file[0] && Directory[1])
	Sprintf (result, "%s%c%s", Directory, PATH_SEPARATOR, file);
    else
	Sprintf (result, "%s%s", Directory, file);
#endif

    file_clear_cache ();
    if (!file_exists (result))
	return (FALSE);
    if (!file[0] || !file_isdir (result))
	return (TRUE);

#if !SYS_MAC
    if (file_is_root (Directory))
	Sprintf (result, "%s%s%c", ROOT_DIRECTORY, file, PATH_SEPARATOR);
    else
#endif
	Sprintf (result, "%s%c%s%c",
			Directory, PATH_SEPARATOR, file, PATH_SEPARATOR);
    return (FALSE);
}



