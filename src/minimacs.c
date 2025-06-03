/* minimacs.c	things relevant only in minimacs
 *
 *		Copyright(c) 1985	Unipress Software, Inc.
 *
 * This file is to define routines that are ONLY used in minimacs
 * and have no counterpart in FULL_EMACS.
 *
 * Functions defined in minimacs.c
 */

#if	MINIMACS
#include "portfile.h"
/*
 * Minimacs stuff.
 *
 * LoadMiniPro()	load the .emacs-pro file from the home directory
 * load_mini_pro(fname)	read in the given file as a minimac profile
 * doexec(str)		execute the given string as a sequence of commands
 * chkterm(str)		see if the current terminal is a given type
 */

/* LoadMiniPro()
 *
 * load the .emacs-pro file from the home directory
 */
hidden WiredFunction
WLoadMiniPro ()
{
    char            fname[PATHLEN + 1];

    Sprintf (fname, "%s%c.emacs-pro", HomeDir, PATH_SEPARATOR);
    if (load_mini_pro (fname) == 0)
	error2 (Err_noload, ".emacs-pro");
    return (0);
}



#if 0
/*
 * given a filename, load it as a sequence of keystrokes.
 * We have to take special care when reading in files,
 * because if they are treated *exactly* as keystrokes,
 * we will get extra newlines in the file.  The first
 * step is to convert the newlines to returns.  This
 * simulates keyboard input.  The bind-to-key
 * function uses getkey, so once the desired binding
 * is read in, the return is left over.  Unfortunately,
 * there are quite a few functions like this. There are two
 * solutions to this problem:
 *
 *   1) don't let the user put newlines after bind-to-keys
 *      so this doesn't crop up.  This requires the user to
 *      be aware of how Emacs prompts for a particular command.
 *   2) make this function aware of it and strip off trailing
 *      newlines.
 *
 * (2) has been elected for the time being, mostly because
 * I didn't think of (1) until after this function had been
 * written.  Besides,  .emacs-pro looks bad enough without
 * having to run many lines together.  This function will
 * look at the start of each line, and if it starts with
 * ESC-Xbind-to-key, it will remove the trailing return
 * from the line.  This should be extended into a table
 * of all functions that use getkey for input.  Considering
 * that nobody does anything but sets and binds in this
 * file, the current setup will do for a while until somebody
 * screams.
 *
 * If any problems are found while reading the file, Emacs
 * will beep and continue.  [friedl at kentvax]
 */
visible int
load_mini_pro (fname)
char           *fname;
{
    register int    strip_trailing;
    char            inline[100];
    register char  *ptr;
    FILE           *fp, *fopen ();

    if (fp = fopen (fname, "r"), fp == NULL)
	return (0);
    while (fgets (inline, sizeof (inline), fp)) {
	strip_trailing = FALSE;
	 /* METAFOO */ if (strncmp (inline, "\033xbind-to-key ", 14) == 0)
	    strip_trailing = TRUE;
	ptr = inline;
	while (*ptr)		/* find the end of the string */
	    ptr++;
	*--ptr = '\r';		/* change trailing '\n' to a '\r'  */
	if (strip_trailing)	/* delete it? */
	    *ptr = '\0';
	(void) ExecStr (inline, strlen (inline));
	if (Emacs_Err) {	/* if there is an error in the file *//* beep
				   and continue */
	    Emacs_Err = FALSE;
	    (void) WBeep ();
	}
    }
    (void) fclose (fp);
    return (1);
}

#endif	/* 0 */



#define	isblnk(ch)	(ch == ' ' || ch == '\t')
int             ignore;

/*
 * load_mini_pro(fname)
 *
 * read in the given file as a mini-Emacs profile file.
 * It contains various lines for comments, bindings,
 * sets, conditional terminal lines, and other lines.
 * All leading/trailing whitespace is removed from
 * all lines as soon as they are read in.  Given that,
 * lines starting with # are comments, starting with
 * ? are conditional terminal lines, lines with }
 * end blocks, and other lines are executed as-is.
 * The format for a conditional terminal directive is:
 *
 *	? termname keystrokes...
 *
 *	? termname {
 *		keystrokes
 *		keystrokes
 *	}
 *
 *
 * The current terminal type is compared with the given name,
 * and if they match, the specified commands are loaded.
 * If the terminal name ends with a *, then it will be
 * compared only for as many significant characters appear.
 * That means that "vt1*" matches vt100, vt100w, and vt132 (and
 * others).  Otherwise only an exact match works.  The ? construct
 * may not really be nested, and a } that isn't matched is ignored.
 * Data appearing after the } is always ignored.
 *
 * It is a mild error for the terminal name or commands
 * to be missing.  The only indication of a problem is
 * a terminal beep.
 */
visible int
load_mini_pro (fname)
register char  *fname;
{
    register char  *p;
    register FILE  *fp;
    char            inline[100];

    if (fp = fopen (fname, "r"), fp == NULL)
	return (0);
    ignore = FALSE;
    while (fgets (inline, sizeof (inline), fp)) {
	p = inline;
	while (*p)		/* skip to the end */
	    p++;
	while (--p, isspace (*p) && p >= inline)	/* strip trailing */
	    *p = '\0';
	p = inline;
	while (isblnk (*p))	/* strip leading */
	    p++;
	if (*p == '#')		/* comment - skip */
	    continue;
	if (*p == '}') {	/* end of block */
	    ignore = FALSE;
	    continue;
	}
	if (ignore)		/* in a FALSE block */
	    continue;
	if (*p == '?') {	/* term type? */
	    chkterm (p + 1);
	    continue;
	}
	doexec (p);
    }
    (void) fclose (fp);
    return (1);
}


/*
 * doexec(str)
 *
 * execute the given string as a sequence of commands.
 * Special care is made to make sure that the return is
 * not appended erroneously to a bind-to-key.  Any function
 * that uses getkey should check for this, but for the
 * time being this will do fine.  If there are any errors,
 * doexec will beep, turn off the error, and continue.
 */
hidden
doexec (str)
char           *str;
{
    register int    append_cr;
    register char  *p;

    append_cr = strncmp (str, "\033xbind-to-key ", 14) != 0;
    p = str;
    while (*p)			/* skip to end of line */
	p++;
    if (append_cr) {		/* put a cr on the end? */
	*p++ = '\r';
	*p = '\0';
    }
    (void) ExecStr (str, strlen (str));
    if (Emacs_Err) {		/* error while executing? */
	Emacs_Err = FALSE;
	(void) WBeep ();
    }
}


/*
 * chkterm(str)
 *
 * given a terminal name string, see if it is the current
 * terminal and set the ignore flag to the appropriate value.
 * The syntax is:
 *
 *	? termname command
 *	? termname {
 *
 * where termname may have a * at the end to indicate that
 * the given word is the head of some longer terminal name.
 * The * is useful when specifying one of several possible
 * (say) vt100 termcap entries.  If there is a missing
 * terminal name or command or {, it beeps and returns.
 * Any amount of spaces or tabs may appear between the
 * elements (as long as there is at least one character
 * of whitespace after the termname). [friedl at kentvax].
 */
hidden
chkterm (str)
register char  *str;
{
    register int    tlen;
    register char  *t;
    char            tname[MAXTTYNAMELEN + 1];

    t = tname;
    while (isblnk (*str))	/* skip whitespace */
	str++;
    while (*str && !isblnk (*str))	/* copy terminal name */
	*t++ = *str++;
    *t = '\0';
    if (tname[0] == '\0') {	/* no terminal name? */
	TTputc ('\7');
	return;
    }
    if (*--t == '*') {		/* pseudo-regex? */
	*t = '\0';		/* kill the * at the end */
	tlen = (t - tname);	/* how much to compare */
	ignore = strncmp (tname, TTtermTypeName, tlen) != 0;
    } else
	ignore = strcmp (tname, TTtermTypeName) != 0;
/*
 * now we known one way or the other whether it matches or not.
 * Now skip whitespace and see if there is a block.
 */

    while (isspace (*str))	/* skip whitespace */
	str++;
    if (*str == '{')		/* it's a block! */
	return;
    if (*str == '\0') {		/* empty command? */
	TTputc ('\7');
	ignore = FALSE;		/* not really ignoring */
	return;
    }
/*
 * by now it must be a single command.  Only execute
 * it if the terminal type matches
 */
    if (ignore == FALSE)
	doexec (str);
    ignore = FALSE;
}

/* MiniMacs version of inquiry functions, etc. */
/* MiniMacs version of buffer size (used to be in lispfuncs.c) */
hidden WiredFunction
WBufSize ()
{
    Sprintf (Msg_buf, Msg_buffersize, (long) BufVisChars);
    message (FALSE, Msg_buf);
    return (0);
}


/* DumpMode dump the mode line for window w on line l (mini-version) */
hidden
DumpMode (w, l)
register struct window *w;
int             l;
{
    register char  *psn = DisplayFilePercentage ? ModePercent () : "";

/*register bufpos	tl  = s1_cache + s2_cache;*/
/*register bufpos	d   = w == curWin ? dot : ToMark(w->w_dot);*/
    char            lbuf[MAXDSPLINELEN + 1];

    IsMode[l] = TRUE;
    if (ShowFilenameInModeLine)
	Sprintf (lbuf, " Buffer: %s%c File: %s   %s",
			bf_cur->b_name, bf_cur->b_modified ? '*' : ' ',
			BufferFileName (bf_cur) ? bf_cur->b_fname : "[None]",
			psn);
    else
	Sprintf (lbuf, "     Buffer: %s%c    %s",
			bf_cur->b_name, bf_cur->b_modified ? '*' : ' ',
			psn);
    DumpStr (lbuf, MAXDSPLINELEN, l, TRUE);
}


visible
InitMinimacs ()
{
    DefOperator ("load-mini-pro",	WLoadMiniPro);
    DefOperator ("buffer-size",		WBufSize);
}

/* For mini Emacs, the file .emacs-pro is loaded from the user's home
 * directory, followed by the system file if it isn't there.  Then, the
 * file .emacs-init is read in.  Note:  these files are *not* MLisp, but
 * sequences of keystrokes to execute literally.  See keyboard.c for
 * specifics.  (This mess originally brought to you by friedl at kentvax.)
 *
 */
#   define EMACS_PRO "%s/.emacs-pro"
#   define EMACS_INIT ".emacs-init"

LoadStartupFiles ()
{
    char            pathbuf[PATHLEN + 1];	/* buffer for filename */
    extern char    *Dfl_MiniProfile;

    Sprintf (pathbuf, EMACS_PRO, HomeDir);
    if (load_mini_pro (pathbuf) == 0)	/* can't find it */
	(void) load_mini_pro (Dfl_MiniProfile);
    (void) load_mini_pro (EMACS_INIT);
}

hidden int
EmacsVersion ()
{
    Sprintf (Msg_buf, Msg_version, version);
    message (FALSE, Msg_buf);
    return (0);
}
#endif	/* MINIMACS */

#if	MINIMACS
/* GetFileName
 *
 * Get the name of some existing file.  This was originally
 * in filecomp.c, but it is the only thing used with
 * mini-emacs, so it goes here.  filecomp.c still contains
 * the full version.
 */
visible char   *
GetFileName (prompt, dflinput, mustexist)
char           *prompt;
char	       *dflinput;
boolean		mustexist;
{
    return (BrGetstr (1, "", prompt));
}

#endif	/* MINIMACS */
#if	MINIMACS
/*
 * This function is a hack that allows mini Emacs to bind functions
 * to keystrokes longer than 2 characters.  It does it by using
 * getstr rather than getkey to get the key sequences, and
 * it loads MLvalue with the appropriate values.  This is really
 * a hack but it appears to work.  Be sure to quote things before
 * you type the keys, expecially ESCape and return.  [friedl at
 * kentvax].
 */
hidden int
ExtendedBindToKey ()
{
    register struct exob *b = ProcArg (": extended-bind-to-key name: ");
    register char  *c;
    KEYMAP         *p;
    int             len;
    char            msg_buf[MAXDSPLINELEN];

    if (b == NULL)
	return (0);
    Sprintf (msg_buf, ": extended-bind-to-key name: %s key: ",
		    b->b_name);
    if ((c = getstr (FALSE, msg_buf)) == NULL)
	return (0);
    if ((len = strlen (c)) == 0)
	return (0);
    p = CMDcurGlobalMap;
    FreeResult ();
    SetResultCString (c, len, NOFREE);
    PerformBind (&p, b);
    return (0);
}

#endif	/* MINIMACS */

#if	MINIMACS
/* ProcArg returns a pointer to an Exob that comes from looking
 * up the name of a procedure which is the next argument.  This stripped-
 * down version is so we can eliminate mlargs.c in mini-emacs
 *
 */
visible struct exob *
ProcArg (prompt)
char           *prompt, *a;
{
    int    i;

    /* no default, don't allow spaces, don't allow new */
    i = getword (&MacNames, YesP, prompt, NULLCHARP, NULLCHARP, FALSE);

    return ( (i < 0) ? NULL : MacBodies[i]);
}

/************  small replace and query-replace guts ***************/

#define REP_MOVE	    ' '
#define REP_ALL		    '!'
#define REP_REVERT_STOP	    '.'
#define REP_STAY	    ','
#define	NOREP_MOVE	    'n'	/* or DEL */
#define NOREP_STAY_STOP	    '='
#define NOREP_REVERT_STOP   'q'	/* or ^G */
#define NOREP_REVERT_STOP2  ESC
#define NOREP_RECURSE	    'r' /* or ^R */
#define NOREP_HELP	    '?' /* or anything else */

/* PerformReplace performs either a query replace or a normal replace.
 */
hidden int
PerformReplace (query, RE)
boolean query, RE;
{
    char           *TempNew;
    bufpos          np;
    boolean	    comma;
    register char   c;
    bufpos          olddot = dot;

    {
	register char  *old;

	old = getstr (FALSE, RE ? "Old pattern: " : "Old string: ");
	if (old == NULL || (search_compile (old, RE), Emacs_Err)
		|| (TempNew = getstr (FALSE, "New string: ")) == NULL)
	    return (0);
    }
    Strncpy (ReplacementString, TempNew, MAXREPLACESIZE);
    ReplacementString[MAXREPLACESIZE] = 0;
    NumReplaced = 0;
    InsideReplaceString = TRUE;

    if (query)
	message (FALSE, Msg_query);

    do {
	np = search ("", 1, dot, RE);
	if (np <= 0)
	    break;
	SetDot (np);
	comma = FALSE;
	do {
	    c = query ? GetChar () : ' ';
	    if (c == KBDmetaPrefixChar)
		goto METAhit;
	    switch (c) {
	    case ' ':
	    case '!':
	    case '.':
	    case ',':
		if (!comma) {
		    ReplaceOnce (RE);
		    NumReplaced++;
		}
		if (c == '!')
		    query = 0;
		if (c == '.')
		    c = Ctl ('G');
		break;
	    case '=':		/* friedl at kentvax */
		olddot = dot;	/* stay right where we are */
	METAhit:		/* case META key: */
		c = Ctl ('G');
	    case 'n':		/* Chris Torek/SJF */
	    case '\177':
		/* if the search found a zero-length string, move forward one */
		if (SearchTargetFirst == SearchTargetFollowing)
		    DotRight (1);
		break;
	    case Ctl ('R'):
	    case 'r':
		QRrecurse ();
		break;
	    case 'q':
	    case Ctl ('G'):
		break;
	    default:
		(void) UseTypeoutWindow ("*help*", QRhelp);
		c = '?';
		break;
	    }
	    if (c == ',')
		comma = TRUE;
	} while (c == '?' || c == ',');
    } while (c != Ctl ('G') && c != 'q');

    if (NumReplaced) {
	Sprintf (Msg_buf, Msg_numreplaces, NumReplaced);
	message (FALSE, Msg_buf);
    } else
	error (Err_noreplaces);
    SetDot (olddot);
    VoidResult ();
    InsideReplaceString = FALSE;
    return (0);
}

#endif	/* MINIMACS */
