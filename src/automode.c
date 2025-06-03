/* automode.c	auto-execute primitives
 *
 *		Copyright(c) 1981,1980	James Gosling
 *		Copyright(c) 1984,1986	Unipress Software, Inc.
 *
 * This module associates actions, known as "auto-modes", with classes of
 * files based on their file names.  It allows you to specify a function
 * (actually, a set of functions) that will be automatically executed by
 * visit-file the first time it reads a file, and by switch-to-buffer and
 * pop-to-buffer when they create a new buffer.
 *
 *  DoAuto		execute the action associated with the given
 *			filename, if any.  Called by visit-file.
 *
 *  ModeFromFile	returns the name of the action of the given class
 *			that is associated with the given file name, or
 *			NULL if none.
 *
 *  InstallAction	installs the given action in the given class of
 *			auto-mode
 *
 *  SymsOfAutoMode	define user-accessible symbols
 *
 * The following user-accessible functions are defined here:
 *
 *  MajorModeFromFile	return the major-mode associated with the given
 *			filename, if any.  This is actually the first
 *			function assigned to that class of name by
 *			auto-execute, which is assumed to be the major-mode
 *			setup function.
 *
 *  AutoMajorMode	install a function to be executed first, before any
 *			other actions, when visiting a file that matches the
 *			given pattern.
 *
 *  AutoExecute		associate a function with the class of filenames
 *			that match the given pattern.
 *
 *  ListAutoModes	display a list of installed auto-mode actions.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "DspTextFrame.h"	/* only for EOLchar */

#if	FULL_EMACS
#include "buffer.h"		/* define struct buffer for DoAuto */

#include "exob.h"		/* for DefOperator, struct boundname */
#include "mlgen.h"		/* for SuspendGeneration */
#include "keyboard.h"		/* for HaveArg */

extern boolean FileMatchesPattern ();	    /* in filename.c */

/***************************************************************************\
* 									    *
* 		    Internal auto-mode list maintenance			    *
* 									    *
\***************************************************************************/


/* lists of action/pattern pairs
 *   
 * The AUTOMODE structure associates actions (eg, major-mode) with the set
 * of filenames that match a pattern.
 *
 * Each class of auto-mode has its own list of AUTOMODE structures.
 * The array AutoModes is the master list of the auto-mode lists for all
 * classes.  Thus, each class may be searched separately, as is done by
 * ModeFromFile, or they may be all searched in turn, as is done by DoAuto.
 * ClassNames gives the printable name of each class of auto-mode, for
 * functions like list-auto-modes.
 */
typedef struct AutoMode {
    struct AutoMode    *a_next;	    /* the next thing to try */
    char	       *a_pattern;  /* the pattern that the name must match */
    int			a_len;	    /* the len of the pattern string */
    struct exob	       *a_what;	    /* what to do if we find it */
} AUTOMODE;

/* enumeration identifying the classes of auto-mode action
 */
#define ModeSubsystem	0
#define ModeMajorMode	1
#define ModeMinorMode	2
#define ModeOtherMode	3

hidden AUTOMODE *AutoModes[4];
hidden char *ClassNames[] = {
    "subsystems", "major-modes", "minor-modes", "other-modes"
};

/* ModeIsReplaceable is TRUE if the given class of auto-mode should be
 * allowed to have only one action for a given pattern in its list.
 */
#define ModeIsReplaceable(class)   (((class) == ModeMajorMode) \
					|| ((class) == ModeSubsystem))

/***************** auto-mode list maintenance functions  ********************/

/* DoAuto  perform the auto-mode actions (if any) in all classes of
 * auto-mode for the specified filename.
 */
visible
DoAuto (filename)
char           *filename;
{
    register int	len;

    if (filename == NULL)
	return;
    len = strlen (filename);

    {
	register AUTOMODE  *p;
	int		    i, saverr = Emacs_Err;

	SuspendGeneration();
	Emacs_Err = FALSE;
	for (i = 0; i < sizeof(AutoModes)/sizeof(AUTOMODE *); i++) {
	    for (p = AutoModes[i]; p; p = p->a_next) {
		if (FileMatchesPattern (filename, len, p->a_pattern, p->a_len)) {
#if 1
		    (void) ExecuteHook (&p->a_what, (bufpos) 1, HaveArg);
#else
		    (void) ExecuteBound (p->a_what);
#endif
		    saverr |= Emacs_Err;
		    Emacs_Err = FALSE;
		}
	    }
	}
	Emacs_Err |= saverr;
	ResumeGeneration ();
    }
}

/* ModeFromFile returns the name of the action in the given class of
 * auto-mode that would be taken for the given name.
 */

hidden char *
ModeFromFile (filename, class)
char *filename;
int class;
{
    register AUTOMODE  *p;
    register int	len;
    char	       *rv = NULL;

    len = strlen (filename);

    for (p = AutoModes[class]; p; p = p->a_next) {
	if (FileMatchesPattern (filename, len, p->a_pattern, p->a_len)) {
	    rv = p->a_what->b_name;
	    break;
	}
    }
    return (rv);
}

hidden
InstallAction (prompt, class)
char	*prompt;
int	 class;		    /* type of auto-mode this is */
{
    register AUTOMODE *p, *op;
    register struct exob *exob = ProcArg (prompt);
    register int    len;
    char           *pattern;

    if (exob == NULLEXOB)
	return;
    {
	char            msg_buf[MAXDSPLINELEN];

	Sprintf (msg_buf, "%s%s (when name matches) ",
			prompt, exob->b_name);
	pattern = getstr (FALSE, msg_buf);
    }
    if (STRNULL (pattern))
	return;
    len = strlen (pattern);
    if ((*pattern == '*') == (len > 1 && pattern[len - 1] == '*')) {
	error2 (Err_badpattern, pattern);
	return;
    }
    for (op = AutoModes[class]; op; op = op->a_next) {
	if (strcmp (pattern, op->a_pattern) == SAME)
	    break;
    }
    /* Now op points to the first instance of the pattern in the list, or
       is NULL if there is none. */
    if (op && ModeIsReplaceable(class)) {
	/* Replace the existing action. */
	op->a_what = exob;
	return;
    }

    /* There isn't one already, or we're supposed to create a new one. */
    DoMalloc (p, (AUTOMODE *), sizeof (AUTOMODE), return, "InstallAction");
    p->a_pattern    = savestr (pattern);
    p->a_len	    = len;
    p->a_what	    = exob;

    if (op) {
	/* there is an entry for this pattern already.  Install the new one
	   just after it. */
	p->a_next   = op->a_next;
	op->a_next = p;
    } else {
	/* the list is empty or has none for this pattern already.  Install
	   new action first in list. */
	p->a_next   = AutoModes[class];
	AutoModes[class]    = p;
    }
    return;
}


/***************************************************************************\
* 									    *
* 			 User-accessible functions			    *
* 									    *
\***************************************************************************/


/******************   inquiring installed auto-modes  ***********************/

/* MLisp-accessible function to return the major-mode to be used for a FILE
 * with the given name.  This is taken to be the name of the first function
 * assigned as an auto-execute action by auto-execute.  If no action has
 * been assigned, returns the default major mode "normal-mode".
 */
hidden WiredFunction
WMajorModeFromFile ()
{
    register char      *rv;
    register char      *filename;

    filename = getstr (FALSE, ": major-mode-from-file-name ");
    if (filename == NULL)
	return (0);

    rv = ModeFromFile (filename, ModeMajorMode);
    if (rv == NULL)
	rv = "normal-mode";

    SetResultString (rv, NOFREE);
    return (0);
}

/* There are no functions yet for inquiring the auto-subsystems,
 * auto-minor-modes, or auto-other-modes, pending their proving really useful.
 */


/**********************  installing new auto-modes  *************************/

/* AutoExecute and AutoMajorMode are MLisp-accessible function to assign an
 * action (i.e., function) in each class to the set of file names that
 * match the given pattern.  visit-file executes the function when it first
 * reads a file whose name matches the pattern; switch-to-buffer and
 * pop-to-buffer execute the action based on the buffer name when they
 * create a new buffer.
 */
hidden WiredFunction
WAutoOtherMode ()
{
    InstallAction (": auto-other-mode ", ModeOtherMode);
    return (0);
}

hidden WiredFunction
WAutoMajorMode ()
{
    InstallAction (": auto-major-mode ", ModeMajorMode);
    return (0);
}

hidden WiredFunction
WAutoSubSystem ()
{
    InstallAction (": auto-subsystem ", ModeSubsystem);
    return (0);
}

hidden WiredFunction
WAutoMinorMode ()
{
    InstallAction (": auto-minor-mode", ModeMinorMode);
    return (0);
}

/***************  listing automode actions  ***************************/
hidden
DoLstAutoMode ()
{
    register AUTOMODE *p;
    int i;

    mode_cache.md_TabSize = 16;

    for (i = 0; i < sizeof(AutoModes)/sizeof(AUTOMODE *); i++) {
	p = AutoModes[i];
	if (p == NULL)
	    continue;
	InsStr (ClassNames[i]);
	(void) WSelfInsert (EOLchar);
	for (; p; p = p->a_next) {
	    InsCStr ("    ", (bufpos) 4);
	    InsCStr (p->a_pattern, (bufpos) p->a_len);
	    InsCStr ("\t", (bufpos) 1);
	    InsStr (p->a_what->b_name);
	    (void) WSelfInsert (EOLchar);
	}
	(void) WSelfInsert (EOLchar);
    }
    return (0);
}

hidden
WListAutoModes ()
{
    return ( UseTypeoutWindow ("*auto-modes*", DoLstAutoMode) );
}


/***************  automode module initialization  *********************/

visible
SymsOfAutoMode ()
{
    DefOperator ("auto-subsystem",	WAutoSubSystem);
    DefOperator ("auto-major-mode",	WAutoMajorMode);
    DefOperator ("auto-minor-mode",	WAutoMinorMode);
    DefOperator ("auto-other-mode",	WAutoOtherMode);
    DefOperator ("major-mode-from-file-name", WMajorModeFromFile);
    DefOperator ("&list-automode-actions", WListAutoModes);
}

#endif	/* FULL_EMACS */
