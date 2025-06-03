/* D.unix/filename.c	Unix-dependent routines to handle file names
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module contains Unix-dependent filename manipulation primitives.
 * It may actually be used on any system whose filesystem resembles that of
 * Unix (a rooted hierarchy) and which has similar filename syntax.
 * The UNIX-dependent code for expanding environment variables and
 * things like ~ lies between #if SYS_UNIX/#endif.  It may be possible to
 * use this module directly on PCDOS with few changes; see portfile.h for
 * the definition of PATH_SEPARATOR, file_is_root, etc.
 *
 * This module defines the following functions that are used elsewhere in
 * the internals of Emacs:
 *
 *  abspath		given a filename, returns its absolute form in the
 *			given string buffer
 * 
 *  SaveAbs		converts filename to absolute form and saves it in
 *			static memory.
 * 
 *  RelativeFN		returns a pointer to a filename converted to be
 *			relative to the session's current working directory.
 * 
 *  SplitPath		splits a pathname into directory and filename
 *			components.
 * 
 *  NormalizeDir	constructs a full pathname containing given directory.
 *
 *  SetWorkingDirectory	sets the Emacs session's working directory so that
 *			relative file names will thereafter be considered
 *			to be relative to that directory.
 *
 *  GetWorkingDirectory returns pointer to name of session's working directory
 *
 *  findfile		opens a file in some directory in given path
 * 
 *  findlibfile		opens a file in some directory in EPATH
 *
 *  ConcoctName		creates backup or checkpoint file name from "base"
 *			name
 * 
 *  BufferFromFile	returns name of buffer into which a given file will be
 *			read by default.  Used by visit-file.
 * 
 *  FileMatchesPattern	TRUE if given filename matches given pattern
 *
 *
 *  IsDesirableFile	returns TRUE if the given file name is to be
 *			displayed in lists of file names offered to the user.
 * 
 *  SymsOfFName		defines user-accessible symbols for this module
 * 
 *  InitFName		setup current working directory
 *
 * 
 * Functions used by filename.c:
 *  getwd	return working directory.  In system library,  or getwd.c.
 *
 * The following is presently not used (and may not ever be).
 *  fopenp		open a file found in a path
 *
 */

/* If DONTSHOWTURDS is TRUE, compiles some ugly code that checks to see if the
 * file names end in .CKP or .BAK and if so, does not consider them for
 * purposes of completion.  You can turn it on if you really want to...
 */
#define DONTSHOWTURDS	FALSE


#include <ctype.h>		/* for isalnum */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "stringdefs.h"
#include "SysDir.h"
#include "portfile.h"

#include "exob.h"		/* for DefOperator */

extern char *getwd();


SysIntVar HardPathnames;	/* If set, all pathnames are resolved to
				 * contain no symbolic link components.
				 */

#if FULL_EMACS
hidden  char	librarySearchPath[PATHLEN + 1];
				/* The search path for MLisp files.
				 * Initialized to getenv("EPATH") or to
				 * Dfl_EPATH if EPATH isn't set in the
				 * environment.
				 */
#endif /* FULL_EMACS */

hidden char     workingDirectory[PATHLEN + 1];
				/* SetWorkingDirectory stores the current
				 * working directory here,
				 * GetWorkingDirectory gets it from here.
				 * This is initially set by InitFName.
				 */


hidden char	BkpNameTemplate[PATHLEN+1];
hidden char	CkpNameTemplate[PATHLEN+1];

/* abspath converts a pathname to an absolute one.  If it is absolute
 * already, it is returned in the buffer unchanged.  Otherwise, leading
 * "./"s will be removed, the name of the current working directory will be
 * prepended, and "../"s will be resolved.
 *
 * In a moment of weakness, I have implemented the cshell ~ filename
 * convention.  ~/foobar will have the ~ replaced by the home directory of
 * the current user.  ~user/foobar will have the ~user replaced by the
 * home directory of the named user.  This should really be in the kernel
 * (or be replaced by a better kernel mechanism).  Doing file name
 * expansion like this in a user-level program leads to some very
 * distasteful non-uniformities.
 *
 * Another fit of dementia has led me to implement the expansion of shell
 * environment variables.  $HOME/mbox is the same as ~/mbox.  If the
 * environment variable a = "foo" and b = "bar" then:
 *	$a	=>	foo
 *	$a$b	=>	foobar
 *	$a.c	=>	foo.c
 *	xxx$a	=>	xxxfoo
 *	${a}!	=>	foo!
 *
 * To handle the bizarre remote file name syntax that has been hacked into
 * the systems here at CMU, if a file name begins with '[' abspath won't
 * change it.  This should go away when the rationalized remote file comes
 * into existence.
 *			    James Gosling @ CMU
 *
 *
 * Input name in nm, absolute pathname output to buf.  returns FAIL if the
 * pathname cannot be successfully converted (only happens if the
 * current directory cannot be found)
 */
visible int
abspath (nm, buf)
register char  *nm, *buf;
{
    register char  *s, *d;
    char            lnm[PATHLEN + 1];
    register int    llen;

    /* Copy nm over into lnm, expanding environment variables as we go. */
    s = nm;
    d = lnm;
    llen = 0;
    while ((*d++ = *s) && llen < PATHLEN)
#if	FULL_EMACS
    {
#if SYS_UNIX || SYS_MSDOS
	extern char    *getenv ();

	if (*s++ == '$') {
	    register char  *value, *start = d;
	    register int    braces = *s == '{';

	    while (*d++ = *s) {
		if (braces ? *s == '}' : !isalnum (*s))
		    break;
		else
		    s++;
	    }
	    *--d = '\0';
	    value = start;
	    if (braces)
		value++;		/* skip open brace */
	    value = getenv (value);
	    if (value) {
		for (d = start - 1; *d++ = *value++;)
		    continue;
		d--;
		if (braces && *s)
		    s++;
	    }
	}
#endif /* SYS_UNIX || MSDOS */
	llen = d - lnm;
    }
    lnm[PATHLEN] = '\0';
#else	/* FULL_EMACS */
	s++;
#endif	/* FULL_EMACS */
    nm = lnm;
    /* Set s to the prefix to be tacked onto nm -- the current working
     * directory, the value of ~..., or null, if the reference is (to be
     * treated as) absolute.  While we're at it, adjust nm to move it over the
     * characters that have been expanded into s.
     */
    s = workingDirectory;

    if (nm[0] == '~') {					/* prefix ~ */
	register char  *nnm;
	extern char *ForcedUserName;

	nm++;						/* skip '~' */
	for (s = nm; *s && *s != PATH_SEPARATOR; s++)
	    continue;
#if SYS_XNX86
	nnm = s; if (*s) nnm++;
#else
	nnm = *s ? s + 1 : s;
#endif
	*s = '\0';

	s = home_dir (ForcedUserName ? ForcedUserName : nm);
	if (*s)
	    nm = nnm;
	else
	    error2 (Err_notreguser, nm);
    }

    d = buf;
    llen = 0;
    while ((*d++ = *s++) && llen++ < PATHLEN)	       /* install prefix */
	continue;
    *(d - 1) = PATH_SEPARATOR;
    s = nm;			  /* point to beginning of name as given */
    if (*s == PATH_SEPARATOR || *s == '[') {	 /* don't touch the file */
	d = buf;
	llen = 0;		    /* undo the prefix we just installed */
    }
    while ((*d++ = *s++) && llen++ < PATHLEN)	/* install name as given */
	continue;
    *(d - 1) = PATH_SEPARATOR;
    *d = '\0';
    /* Canonicalize the path. */
    d = buf;
    s = buf;
    llen = 0;
    while (*s && llen < PATHLEN) {
	if ((*d++ = *s++) == PATH_SEPARATOR && d > buf + 1) {
	    register char  *t = d - 2;

	    switch (*t) {
	    case PATH_SEPARATOR:	/* found // in the name */
#if !MACH_APOLLO			/* but that's legal on apollo */
		d--;
#endif
		break;
	    case '.':
		switch (*--t) {
		case PATH_SEPARATOR:	/* found /./ in the name */
		    d -= 2;
		    break;
		case '.':
		    if (*--t == PATH_SEPARATOR) {	/* found /../ */
			while (t > buf && *--t != PATH_SEPARATOR)
			    continue;
			d = t + 1;
		    }
		    break;
		}
		break;
	    }
	}
	llen = d - buf;
    }
    buf[PATHLEN] = '\0';
#if SYS_UNIX
    if (HardPathnames) {
	/*
	 * Take the path and resolve away all symbolic link components.
	 * Our strategy is to find a maximal existent directory prefix
	 * and then use getwd to resolve it.
	 */
	struct stat sb;

	/*
	 * Force the path to end with two nulls, to simplify entry into the
	 * loop below.  (The first will be replaced with a '/' at the end of
	 * the first iteration.)
	 */
	if (*(d - 1) == PATH_SEPARATOR && d > buf + 1)
	    d--;
	*d = '\0';
	*(d + 1) = '\0';

	for ( ;; ) {
	    if (  (! stat (buf, &sb) && (sb.st_mode & S_IFMT) == S_IFDIR)
	       || d == buf
	       )
		break;
	    /* Reconnect the two parts of the path: */
	    *d = PATH_SEPARATOR;
	    /* Back up to previous component: */
	    while (d > buf && *--d != PATH_SEPARATOR)
		continue;
	    if (d == buf)
		break;
	    *d = '\0';
	}

	if (d > buf) {
	    /*
	     * Buf now names an existent directory, and d+1 names a suffix
	     * that we'll have to glue back on later.
	     */
	    Strcpy (lnm, d + 1);
	    (void) chdir (buf);
	    (void) getwd (buf);
	    (void) chdir (workingDirectory);
	    /* Put things back together again: */
	    if (buf[strlen (buf) - 1] != PATH_SEPARATOR)
		Strcat (buf, "/");
	    Strcat (buf, lnm);
	}

	d = buf + strlen (buf);
    }
#endif

    /* Remove trailing '/', unless the name is a single '/'
     */
    if (*(d - 1) == PATH_SEPARATOR && d > buf + 1)
	d--;
    *d = '\0';
    return (0);
}


#if	FULL_EMACS
/* SetWorkingDirectory sets the Emacs session's working directory.
 */
visible
SetWorkingDirectory (dirname)
register char  *dirname;
{
    register char  *p;
    register int    ret, len;
    char            path1[PATHLEN + 1], path2[PATHLEN + 1];

    for (p = path1, len = PATHLEN-1; len-- && (*p++ = *dirname++); )
	continue;
    *(p - 1) = PATH_SEPARATOR;	/* append a PATH_SEPARATOR so "cd ~" works */
    *p = '\0';
    if ((ret = abspath (path1, path2)) == 0 && (ret = chdir (path2)) == 0)
	Strcpy (workingDirectory, path2);
    return (ret);
}

/* GetWorkingDirectory returns a pointer to the name of the session's
 * working directory.
 */
visible char *
GetWorkingDirectory ()
{
    return (workingDirectory);
}

#endif	/* FULL_EMACS */

/* SaveAbs returns a pointer to a copy of a file name that has been converted
 * to absolute form.  This routine cannot return failure.  Exits Emacs via
 * quit if abspath returns FAIL.  (this should not be; it should return
 * failure and let its caller worry about doing the right thing.)
 */
visible char   *
SaveAbs (fn)
char           *fn;
{
    static char     buf[PATHLEN + 1];

    if (STRNULL (fn))
	return (NULL);
    if (abspath (fn, buf) == FAIL)
	quit (FAIL, Quit_curdirfail);
    return (buf);
}

/* RelativeFN returns a pointer to a file name converted to be relative to the
 * current directory.  It just returns the file name back if it does not have
 * workingDirectory as a prefix.  It does not assume that the given name is an
 * absolute pathname.  It does assume that workingDirectory is absolute, and
 * may or may not end in '/' (i.e., PATH_SEPARATOR).
 */
visible char   *
RelativeFN (ofn)
char           *ofn;
{
    register char  *fn = ofn;
    register char  *wd = workingDirectory;

    if (ofn) {
	/* skip past common prefix of workingDirectory and given file */
	while (*wd == *fn && *wd) {
	    wd++;
	    fn++;
	}
	if (*wd == '\0')    /* if workingDirectory is prefix of given name */
	    if (*fn == PATH_SEPARATOR)	/* in case workingDirectory ends
					 * before '/'
					 */
		return (fn + 1);
	    else
		/* since workingDirectory[0]=='/', fn != ofn, 
		 * so *(fn-1) >= ofn.  This
		 * avoids returning "/usr/etc/corge" as "ge" relative to
		 * "/usr/etc/cor" (in case workingDirectory does not end
		 * in '/').
		 */
		if (*fn == '\0' || *(fn-1) == PATH_SEPARATOR)
		    return (fn);
    }
    return (ofn);
}

/* SplitPath splits a pathname into directory and filename components.
 * It copies the components from the path string into dir and file.
 * The path string itself is not modified.
 */
visible
SplitPath (path, dir, file)
register char  *path, *dir, *file;
{
    register int    sz;
    register char  *p, *d;

    d = NULL;
    for (p = path; *p;)
	if (*p++ == PATH_SEPARATOR)
	    d = p;
    if (d) {
	sz = d - path - 1;
	if (sz == 0)
	    sz = 1;
	Strncpy (dir, path, sz);
	dir[sz] = 0;
	if (*d)
	    Strcpy (file, d);
	else file[0] = 0;
    } else {			    /* No directory part */
#if !SYS_MAC
	*path++ = '.';
	*path = '\0';
#else
	dir[0] = 0;				/* Return empty */
#endif
	Strcpy (file, path);
    }
}

/* NormalizeDir constructs a full pathname containing given directory
 * into the string pointed at by result.
 */
visible
NormalizeDir (result, dir)
char *result, *dir;
{
    Sprintf (result, "%s%c", dir, PATH_SEPARATOR);
}


/* IsDesirableFile returns TRUE if the given file name is to be displayed in
 * lists of file names offered to the user.  It returns FALSE for the
 * following classes of file names:
 *	.  or ..	(on Unix)
 *	.CKP or .BAK	backup and checkpoint files
 *	.o or .mo	Unix object and MLisp object files
 *
 * What file types (e.g. 'TEXT') do we want to look for? -- JRC 10/19/87
 *
 */
visible boolean
IsDesirableFile (name, len)
char *name;
int len;
{
    register char *c = name;

    if (*c++ == '.' && (!*c || (*c++ == '.' && !*c)))
	return (FALSE);

    c = name + len - 1;
    switch (*c) {
	case 'o':				/* Skip .o and .mo files */
	    if (*--c == '.')
		return (FALSE);
	    else if (*c == 'm' && *--c == '.')
		return (FALSE);

#if DONTSHOWTURDS
	case 'P':				/* Skip .CKP files */
	    if (!PpndExtension && *--c == 'K' && *--c == 'C' && *--c == '.')
		return (FALSE);

	case 'K':				/* Skip .BAK files */
	    if (!PpndExtension && *--c == 'A' && *--c == 'B' && *--c == '.')
		return (FALSE);
#endif
    }
    return (TRUE);
}


/***************************************************************************\
* 									    *
* 		    Backup and Checkpoint file names			    *
* 									    *
\***************************************************************************/

/* This section deals with the names assigned to backup and checkpoint
 * files.  The following are its entry points, which are called from
 * fileio.c.
 *
 * CkpFileName	    given a file or buffer name, returns the name that should
 *		    be given to its checkpoint file.
 * BkpFileName	    given a file name, returns the name that should be given
 *		    to its backup file.
 */

/***********  variables passed between ConcoctName and ExpandField  *******/

hidden int chars;	    /* # chars expanded since last PATH_SEPARATOR */
hidden int LeftInTemplate;  /* # chars left in template */
hidden char *expnext;	    /* next char in expansion goes here */


/* ExpandChar places the given character into the expanded string,
 * advancing the pointer expnext.  It advances the counter chars,
 * zeroing it upon copying a PATH_SEPARATOR.
 */
#define ExpandChar(c)	if ((*expnext++ = (c)) == PATH_SEPARATOR) \
			    chars = 0; \
			else chars++;

/* ExpandField is used by ConcoctName.  It copies the given source string into
 * the destination, stopping when it would overflow the maximum leafname
 * length (e.g., 14 on some Unix systems).
 */
hidden
ExpandField (s)
register char *s;
{
    /* make sure there's room for the rest of the non-format part of the
     * pattern
     */
    while (*s && chars + LeftInTemplate < MAXNAMLEN) {
	ExpandChar (*s++);
    }
}

/* ConcoctName generates a new file name by expanding the given template
 * using parts of the given filename.  It is vaguely like sprintf, except
 * that it restricts the length of the last component of a filename to be
 * no more than MAXNAMLEN characters.
 *
 * The pattern itself should not contain anything that could expand to a
 * component name longer than MAXNAMLEN characters.
 */
hidden char   *
ConcoctName (fn, template)
char           *fn, *template;
{
    static char     name[PATHLEN + 1];
    register char  *p, *s, *leaf;

    if (STRNULL (template))
	return (NULL);
    leaf = file_leaf_name (fn);

    expnext = name;			/* put expanded chars here */
    chars = 0;				/* haven't seen PATH_SEPARATOR yet */
    LeftInTemplate = strlen (template);	/* still have all chars to go */
    for (p = template;  *p;  p++) {	/* but don't count format specifiers */
	if (*p == '%') {
	    LeftInTemplate -= 2;	/* uncounts '%c' */
	    p++;
	}
    }

    for (p = template;  *p;  p++) {
	/* now LeftInTemplate is number of non-format chars left to scan in
	 * the template string.  chars is the number of chars scanned since
	 * the last PATH_SEPARATOR.
	 */
	if (*p == '%') {
	    switch (*++p) {
	    case 'f':				/* full pathname */
		ExpandField (fn);
		break;
	    case 'l':				/* leaf name */
		ExpandField (leaf);
		break;
	    case 'd':
		{
		    /* NOTE:  We assume that file_leaf_name returns a
		     * pointer within the string it was itself given, so
		     * that subtracting them yields the size of the leading
		     * (directory) part of the name.
		     */
		    static char	    dir[PATHLEN+1];
		    register int    len = leaf - fn;	/* chars in dir part */

		    Strncpy (dir, fn, len);		/* copy it into here */
		    dir [len] = '\0';			/* zero-terminate it */

		    ExpandField (dir);
		}
		break;
	    case 'b':				/* base name */
		{
		    static char	    base[MAXNAMLEN+1];

		    if (s = rindex (leaf, '.')) {
			register int n = s - leaf;

			Strncpy (base, leaf, n);
			base [n] = '\0';	    /* zero-terminate it */
			ExpandField (base);
		    }
		}
		break;
	    case 'e':				/* extension */
		if (s = rindex (leaf, '.'))
		    ExpandField (++s);
		break;
	    case '%':				/* % character */
		ExpandField ("%");
		break;
	    }
	} else {
	    ExpandChar (*p);
	    LeftInTemplate--;
	}
    }
    *expnext = '\0';		/* make sure it's zero terminated */
    return (name);
}

/********************  externally used functions  ************************/

visible char *
BkpFileName (basename)
char *basename;
{
    return (ConcoctName (basename, BkpNameTemplate));
}

visible char *
CkpFileName (basename)
char *basename;
{
    return (ConcoctName (basename, CkpNameTemplate));
}

/* FileMatchesPattern returns TRUE if the given name matches the given
 * pattern.  The pattern may contain the following special characters:
 *
 *	*	matches any number (including zero) of any character
 *	%c	where c is any character matches any number (including
 *		zero) of any character
 */
visible boolean
FileMatchesPattern (name, namelen, pat, patlen)
char *name, *pat;
int namelen, patlen;
{
    if (namelen + 1 < patlen)
	return (FALSE);
    if (*pat == '*' || (*pat == '%' && *pat++))
	return (strcmp (pat + 1, name + namelen - patlen + 1) == SAME);
    else
	return (strncmp (pat, name, patlen - 1) == SAME);
}

/* BufferFromFile return the name of the buffer that would be created by
 * default for the file whose full pathname is given.  See fileio.c to see
 * exactly how this is used.  This function embodies the system-dependent
 * aspect of the mapping.
 */
visible char *
BufferFromFile (fn)
register char *fn;
{
    register char  *p = fn;

    while (*p)
	if (*p++ == PATH_SEPARATOR && *p)
	    fn = p;
    return (fn);
}

/***************************************************************************\
* 									    *
* 		 Searching for a file in a path of directories		    *
* 									    *
\***************************************************************************/


#if 0
/*
 * fopenp opens the file fn with the given IO mode using the given
 * search path.  The actual file name is returned in fnb.  The search
 * path is interpreted in the same way as the PATH environment variable
 * is interpreted by exec?p().  This routine normally comes from the CMU
 * C library, but since Emacs is being distributed I have to roll-my-own.
 */
visible FILE *
fopenp (path, fn, fnb, mode)
register char  *path;
char           *fn, *fnb, *mode;
{
    register FILE  *fd;
    char            AbsForm[PATHLEN + 1];
    register char  *dst, *src;

    if (path == 0)
	path = "";
    if (*fn == '~') {
	(void) abspath (fn, AbsForm);
	fn = AbsForm;
    }
    if (*fn == PATH_SEPARATOR) {
	if ((fd = fopen (fn, mode)) != NULL) {
	    Strcpy (fnb, fn);
	    return (fd);
	}
	return (NULL);
    }
    do {
	dst = fnb;
	while (*path && *path != ':')
	    *dst++ = *path++;
	if (dst != fnb)
	    *dst++ = PATH_SEPARATOR;
	for (src = fn; *dst++ = *src++;)
	    continue;
	if ((fd = fopen (fnb, mode)) != NULL)
	    return (fd);
    } while (*path++)
    continue;
    return (NULL);
}

#endif


#if	FULL_EMACS
/* findfile looks for the given relative file name down the given path.  If
 * given an absolute path name, returns that name if it exists.  Accepts
 * absolute or relative file name, which may contain '~' and '$' (see
 * abspath).  If successful, fills fullname with the absolute pathname and
 * returns a pointer to it.  fullname must be at least PATHLEN+1 characters
 * long.  Returns NULL if the file could not be found.
 */

/* DotOrDotDot is TRUE if the given name begins with "./" or "../" */
#define DotOrDotDot(fn) \
    ((fn)[0] == '.' && ((fn)[1] == '/' || ((fn)[1] == '.' && (fn)[2] == '/')))

visible char   *
findfile (path, fn, fullname)
char	       *path;	    /* path (list of directories) to search */
char           *fn;	    /* given name, absolute or relative */
char           *fullname;   /* receives absolute pathname of match */
{
    register char  *p, *pathptr;

    if (fn == NULL)
	return (NULL);

    /* if given home-dir or environment var, or if the name begins with "./"
     * or "../", then force the given name to its absolute form.  Otherwise,
     * we go on and look down the path.  Note that this means that names given
     * with leading environment variables will not be searched down the path.
     */
    if (*fn == '~' || *fn == '$' || DotOrDotDot (fn))
	(void) abspath (fn, fullname);
    else
	Strcpy (fullname, fn);

    /* fullname may now be absolute, either because fn was given as such or
     * because we just resolved '~' and '$'.
     */
    if (*fullname == PATH_SEPARATOR) {    /* if name is now absolute */
	file_clear_cache ();
	if (file_exists (fullname)) {
	    return (fullname);
	} else
	    return (NULL);
    }

    /* We weren't given an absolute name.  For each directory in path, try
     * looking for the given file in that directory.
     */
    pathptr = path;
    do {
	/* fill fullname with absolute pathname of directory from path. */
	{
	    char            buf[PATHLEN + 1];

	    /* copy the next directory name from the path into buf.  pathptr
	     * now points to char after ':' (or the beginning of the path, if
	     * this is the first time) or to a '\0'.
	     */
	    p = buf;
	    while (*pathptr && *pathptr != ':')
		*p++ = *pathptr++;
	    *p = '\0';
	    (void) abspath (buf, fullname);
	}
	/* tack a directory separator onto it, if abspath has not
	 * already left a trailing '/'.
	 */
	for (p = fullname; *p; p++)
	    continue;
	if (p[-1] != PATH_SEPARATOR) {
	    *p++ = PATH_SEPARATOR;
	    *p = '\0';
	}
	Strcat (p, fn);	/* tack on the given name */

	/* Now fullname has a full pathname for the given file, i.e.  the
	 * dirname from the path and the given filename (fn), and pathptr
	 * points to the ':' or the terminating null.  If the file exists,
	 * return it, otherwise go on and try the next directory.
	 */
	file_clear_cache ();
	if (file_exists (fullname))
	    return (fullname);
    } while (*pathptr++);

    /* None of the directories in the path contained the file. */
    return (NULL);
}

/* findlibfile finds a library file by invoking findfile on the special path
 * EPATH.
 */
visible char *
findlibfile (fn, fullname)
char *fn, *fullname;
{
    return (findfile (librarySearchPath, fn, fullname));
}
#endif	/* FULL_EMACS */

/***************************************************************************\
*                                                                           *
* 			      Wired functions                               *
*                                                                           *
\***************************************************************************/


#if	FULL_EMACS
hidden WiredFunction
WMapFileName ()
{
    char source[PATHLEN+1], pattern[PATHLEN+1];
    register char *srv;

    srv = getstr (FALSE, ": map-file-name ");
    if (!srv)
	return (0);
    Strncpy (source, srv, PATHLEN);
    srv = getstr (FALSE, ":_using pattern ");
    if (!srv)
	return (0);
    Strncpy (pattern, srv, PATHLEN);
    srv = savestr (ConcoctName (source, pattern));
    SetResultString (srv, FREE);
    return (0);
}

#endif	/* FULL_EMACS */

/***************************************************************************\
*                                                                           *
* 			   Module initialization                            *
*                                                                           *
\***************************************************************************/

visible
InitFName ()
{
    extern char *DflBkpTemplate, *DflCkpTemplate;	/* config.c */
    char *s;

    Strcpy (BkpNameTemplate, DflBkpTemplate);
    Strcpy (CkpNameTemplate, DflCkpTemplate);

    if (getwd (workingDirectory) == NULL)
	quit (FAIL, Quit_curdirfail);

#if	FULL_EMACS
#if SYS_UNIX || SYS_MSDOS
    {
	extern char	*Dfl_EPATH;
	register char	*ep;

	/* Initialize librarySearchPath to the value of the EPATH environment
	 * variable if it exists, or to Dfl_EPATH otherwise.
	 */
	if ((ep = getenv ("EPATH")) == NULL)
	    Strncpy (librarySearchPath, Dfl_EPATH,sizeof (librarySearchPath));
	else
	    Strncpy (librarySearchPath, ep, sizeof (librarySearchPath));
	librarySearchPath[sizeof (librarySearchPath) - 1] = '\0';
    }
#endif
#endif	/* FULL_EMACS */
}

visible
SymsOfFName ()
{
#if	FULL_EMACS
    DefStrVar ("library-search-path",		librarySearchPath);
    DefIntVar ("hard-pathnames",		&HardPathnames);
    DefStrVar ("checkpoint-name-template",	CkpNameTemplate);
    DefStrVar ("backup-name-template",		BkpNameTemplate);

    DefOperator ("map-file-name",		WMapFileName);
#endif

}
