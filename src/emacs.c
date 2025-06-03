/* emacs.c	session start and exit, command line interface
 *
 *		Copyright(c) 1988,1989	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This code originally developed by
 *
 *		James Gosling @ Carnegie-Mellon University
 *				October, 1980
 *
 */

/* +++ CONFIG +++ */
#define VISITFILESREVERSE   TRUE
				/* TRUE to visit files in the reverse order
				 * from that in which they were given on the
				 * command line
				 */

/*#define MALLOC_DEBUG_LEVEL	2   /* uncomment for malloc debugging */
				    /* Define MALLOCO in Makefile, too! */
/* --- CONFIG --- */

#include <stdio.h>		/* for stdout, used only if DUMPABLE */
#include <ctype.h>		/* for isdigit */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "SysError.h"

#include "buffer.h"

#include "exob.h"	    /* for DefOperator */

#include "keyboard.h"	    /* for DS_Command (arg to ProcessKeys) */
#include "Trm.h"	    
			    /* curTrm TTsupfile DisableAllDisplay
			     * controllingTty
			     */

#include "emacsdump.h"	    /* for DUMPABLE */
#include "states.h"

#if	FULL_EMACS
#   include "Chan.h"	    /* for sflag, ASYNCPROCESSES, EIPC */
#   ifdef CEOF
#	undef CEOF	    /* some systems define this in ttychars.h */
#   endif
#endif




EMACS_STATE     GlobalState;	    /* The execution state of Emacs */
SysIntVar   SilentlyKillProcesses;  /* kill subprocs upon exiting if true */

SysIntVar	PreparingToDump;    /* TRUE if we are preparing this Emacs
				       session so we can dump it. */

SysIntVar       IgnoreHangup;	/* ignore HANGUP signals if true */

visible int WarmStart;		/* Initialized to zero by the loader in the
				   cold started (fresh) image, set nonzero
				   after Emacs is initialized so it will be
				   nonzero in a warm-started (dumped)
				   image. */

/***********************************************************************\
* 								        *
*     Code for dealing with MLisp access to the Unix command line	*
* 								        *
\***********************************************************************/


#if	FULL_EMACS
visible int      Gargc;			/* These are visible only because
					 * the X11 driver demands to know the
					 * command line arguments.  Nothing
					 * else outside this module uses them.
					 */
visible char   **Gargv;
hidden int      TouchedCommandArgs;	/* True iff the user has touched the
					 * Unix command line arguments from
					 * within an init file, this stops
					 * Emacs from doing the VisitFiles
					 */

hidden WiredFunction
WInvisArgc ()
{
    SetResultInteger (Gargc);
    return (0);
}

/* return the value of argc */
hidden WiredFunction
WArgc ()
{
    SetResultInteger (Gargc);
    TouchedCommandArgs++;
    return (0);
}

hidden WiredFunction
WInvisArgv ()
{
    return (DoArgv ("invisible-"));
}

hidden WiredFunction
WArgv ()
{
    TouchedCommandArgs++;
    return (DoArgv (""));
}

/* return the value of argv[n] */
hidden int
DoArgv (i)
char           *i;
{
    char            prompt[MAXDSPLINELEN];
    register bufpos n;

    Sprintf (prompt, ": %sargv index: ", i);
    n = getnum (prompt);
    if (!Emacs_Err)
	if (n < 0 || n >= Gargc)
	    error4 (Err_argv, i, n, Gargc);
	else {
	    SetResultString (Gargv[n], NOFREE);
	}
    return (0);
}

#endif	/* FULL_EMACS */

/***************************************************************************\
* 									    *
* 			Command line switch processing			    *
* 									    *
\***************************************************************************/


/*  Emacs understands the following command line switches:
 *
 *	-Cnnn		specify columns on screen
 *	-d		dump this Emacs session
 *	-D<device-name>	causes Emacs to use the specified terminal device
 *	-e<funcname>	causes Emacs to execute the named function when it
 *			starts up.
 *      -f		fast start.  Inhibits loading of all default startup
 *		        files.  Files explicitly specified with -l switch
 *			are still loaded.
 *	-h[<1|0>]	Turns ForcedHalfBaked on or off.
 *			Omitting the number turns it on.
 *	-k<state>	set internal KANJI state to indicated value
 *	-l<filename>	causes Emacs to load the named file when it starts up
 *			(this is done before the processing for -e), even if
 *			the -f switch is also given.
 *	-Lnnn		specify lines on screen [KSU]
 *	-R		all files are readonly [KSU]
 *	-s		disables the EIPC facility
 *	-t<ttyname>	causes Emacs to do its IO to the named tty
 *			<ttyname> is given without "/dev" prefix.  This
 *			option is only defined under UNIX.
 *	-T<ttyname>	causes Emacs to believe that <ttyname> is the name of
 * 			its terminal; does not actually use that terminal if
 * 			it is not really the current one.
 *	-u<username>	causes Emacs to read .emacs_pro from the specified
 *			user's home directory instead of from the invoker's
 *			home directory.
 *	-x[<1|0>]	Turns ForcedXonFlow and ForcedHalfBaked on or off.
 *			Omitting the number turns them on.
 *	+nnn		start editing at line nnn [KSU]
 *	+/pattern	look for string (RE if full Emacs) [KSU]
 *
 * Implicit outputs:
 *	tty		Name of given terminal from -t switch
 *	DefaultReadOnly	Set to TRUE if -R switch given
 *	lflag		name of .ml file to load (-l switch)
 *	eflag		name of MLisp function to execute (-e switch)
 *	sflag		set to FALSE if -s switch given
 *	fastflag	set to TRUE if -f switch given.
 *	sstring		string to search for (+/ switch)
 *	StartLine	set to line number given by +nnn switch
 *
 *	ForcedLines	set to length given by -L switch, or LINES
 *	ForcedColumns	set to width given by -C switch, or COLUMNS
 *	ForcedTermTypeName  set to name given by -T switch
 *	ForcedTermDeviceName   set to name given by -D switch
 *	ForcedUserName	set to name given by -u switch
 *	ForcedTtyDeviceName set to name given by -t switch
 *	ForcedHalfBaked	set to TRUE if -h or -x switch given
 *	ForcedXonFlow	set to TRUE if -x switch given
 *	ForcedUseBitmap	set to 1 to force the use of bitmap even if
 *			display is a tty, 0 to force non-use of bitmap,
 *			-1 to allow driver to decide
 *
 * Messages:
 *	"Using %s"
 *			gives name of terminal used for -t switch
 *	"Illegal -L screen length"
 *			Length given to -L switch is less than 1.
 *			Will cause Emacs to quit.
 *	"Unknown switch %s"
 *			switch given by %s is not defined.  Will
 *			cause Emacs to quit.
 */

/* getmainarg() returns the next argument from argv/argc.  The first
 * definition below will work with options that may have arguments in
 * the next word as well as immediately following the option letter.
 * This is nice, but it messes up the visit file loop, which takes all
 * words not beginning with '+' or '-' to be file names.
 * The second definition of getmainarg() only allows switch arguments
 * to follow immediately after the switch in the same word.
 */
#if 0
#   define getmainarg(argc, argv)   ( (*argv)[2] ? &(*argv)[2] \
						 : (argc--, *(++argv))  )
#else
#   define getmainarg(argc, argv)   ( &(*argv)[2] )
#endif

/* Command line switch values */

char           *lflag;	    /* The value from the -l switch to load an mlisp
			     * file after the default startup files.
			     */

char           *eflag;	    /* Value from the -e switch to execute a function
			     * after doing the -l load
			     */

int             fastflag;   /* Set TRUE if -f command line flag present, which
			     * inhibits loading of default startup files.
			     * Files given by -l flag are still loaded.
			     */

char           *sstring;    /* string to search for */

int             StartLine;  /* starting line number (friedl) */


/* The variables with the prefix "Forced" are generally initialized to some
 * value determined by the runtime environment (ExamineEnvironment).  They may
 * later be overridden by command-line switch arguments (ReadCmdLineArgs).
 * These values are used to set the characteristics of various objects created
 * within the session, such as the controlling tty or display device type.
 */
char	       *ForcedTermTypeName;	/* terminal type forced by the -t
					 * command line switch or by the TERM
					 * enironment variable (UNIX).
					 */
char	       *ForcedTermDeviceName;	/* Name of display device to be used
					 * for this session, or NULL if there
					 * is no forced display.
					 */
char	       *ForcedFontName;		/* Name of default session font.
					 */
char	       *ForcedUserName;		/* Name of the user whose profile
					 * will be executed.
					 */
int		ForcedLines;		/* Number of rows on screen as set by
					 * -L switch.  If 0, the driver may
					 * decide on the screen size itself.
					 */
int		ForcedColumns;		/* Number of columns on screen as set
					 * by -C switch.  If 0, the driver may
					 * decide on the screen size itself.
					 */
int		ForcedUseBitmap;	/* set to 1 to force the use of bitmap
					 * even if display is a tty, 0 to
					 * force non-use of bitmap, -1 to
					 * allow driver to decide
					 */
char	       *ForcedTtyDeviceName;	/* Tty device to use as controlling
					 * tty for this session.  Set by the
					 * TTY environment variable (UNIX), or
					 * by the -T command line switch.
					 * This is the device from which the
					 * tty modes will be taken, and which
					 * will have its tty modes set and
					 * reset if the driver says it wants
					 * to use it as the command input
					 * device or display device.
					 */
boolean		ForcedHalfBaked;	/* TRUE if -h flag given on command
					 * line.
					 */
boolean		ForcedXonFlow;		/* TRUE if -x flag given on command
					 * line.
					 */

visible
ReadCmdLineArgs (argc, argv)
int argc;
char *argv[];
{
    /* Make the command line arguments accessible to the MLisp argc and argv
     * functions.
     */

    Gargc = argc;
    Gargv = argv;

    /* Set default values for command line switches. */

    lflag	    = "";
    eflag	    = "";
    fastflag	    = FALSE;
    StartLine	    = -1;	/* no line number yet */
    sstring	    = NULL;	/* no string to search for */
    DefaultReadOnly = FALSE;

#if EIPC
    /* There is a bug in the socket eipc code that keeps it from working
     * properly in a dumped image.  Disable EIPC if in a dumped image.
     */
#   if 1
    sflag	    = !WarmStart;
#   else
    sflag	    = TRUE;	/* Enable the EIPC facility by default */
#   endif
#endif


    while (argv++, --argc) {	/* for each command line arg */

	if ((*argv)[0] == '-') {	/* '-' switch code */
	    switch ((*argv)[1]) {
	    case 'C':		/* -Cnn specify screen columns */
		ForcedColumns = atoi (getmainarg (argc, argv));
		break;

	    case 'd':
		PreparingToDump = TRUE;
		break;

	    case 'D':
		ForcedTermDeviceName = getmainarg (argc, argv);
		break;

	    case 'e':		/* exec an .ml func */
		eflag = getmainarg (argc, argv);
		break;

	    case 'f':		/* inhibit default startup files */
		fastflag = TRUE;
		break;

	    case 'h':
		{
		    char           *s = getmainarg (argc, argv);

		    ForcedHalfBaked = (*s != '0');
		}
		break;

#if KANJI
	    case 'k':
		{
		    int	code = atoi (getmainarg (argc, argv));
		    if (code >= 0 && code <= MaxKState)
			KanjiStatus = code;
		}
		break;
#endif	    
	    case 'l':		/* load a .ml file */
		lflag = getmainarg (argc, argv);
		break;

	    case 'L':		/* -Lnn specify screen lines [SJF] */
		ForcedLines = atoi (getmainarg (argc, argv));
		break;

	    case 'R':
		DefaultReadOnly = TRUE;	/* KSU */
		break;

	    case 's':
#if EIPC
		sflag = FALSE;	/* disable EIPC facility */
#endif
		break;

	    case 't':
		ForcedTtyDeviceName = getmainarg (argc, argv);
		break;

	    case 'T':
		ForcedTermTypeName = getmainarg (argc, argv);
		break;

	    case 'u':
		ForcedUserName = getmainarg (argc, argv);
		break;

	    case 'x':
		{
		    char           *s = getmainarg (argc, argv);

		    ForcedHalfBaked = ForcedXonFlow = (*s != '0');
		}
		break;

	    default:
		goto badswitch;
	    }			/* switch */
	}
	 /* end of '-' switch code */ 
	else if ((*argv)[0] == '+') {	/* '+' switch code */
	    switch ((*argv)[1]) {
	    case '/':
		sstring = (*argv) + 2;
		break;
	    default:
		if (isdigit ((*argv)[1])) {	/* {16} */
		    StartLine = atoi (*argv + 1);
		    if (StartLine <= 0)
			StartLine = -1;
		} else
	badswitch:
		{
		    Sprintf (Err_buf, Quit_badswitch, (*argv));
		    quit (FAIL, Err_buf);
		}
	    }			/* switch */
	}			/* end of '+' switch code */
	/* If we got here, arg was a file; don't do anything about it now.
	   It will be handled later on, in the visit file loop. */
    }				/* for each command line argument */
}

/* ProcessCmdLineArgs performs the actions dictated by command line arguments
 * that require action.  Those that set values are handled by ReadCmdLineArgs.
 * This loads library given by -l, executes function given by -e, and visits
 * files.  If function given by -e returns anything other than SUCCEED, that
 * value is returned immediately without having visited any files.
 */
int
ProcessCmdLineArgs (argc, argv)
int argc;
char *argv[];
{
    /* The user gave the -l option on the command line.
     */
    if (lflag[0])
	(void) ExecuteMLispFile (lflag, TRUE, FALSE);

    /* The user used the -e option on the command line; execute the function.
     * It will return nonzero if Emacs should exit.
     */
    if (eflag[0]) {
	struct exob *exob = ExobOf (eflag);

	if (exob != NULLEXOB) {
	    register int rv = ExecuteBound (exob);

	    if (rv != SUCCEED)
		return (rv);
	}
    }

    /* the function specified by -e completed successfully */
    if (!TouchedCommandArgs) {
	int             argp;
	int             DoneAnyVisiting = FALSE;

#if VISITFILESREVERSE
	for (argp = argc; --argp >= 1    ; argp)
#else
	for (argp = 1   ; argp < argc ; argp++)
#endif
	{
	    char           *currarg = argv[argp];

	    if ((currarg[0] != '-') && (currarg[0] != '+')) {
		(void) VisitFile (currarg, TRUE, TRUE);
		if (Emacs_Err)
		    ReportError ("Error in visit-file \"%s\"\n", currarg);
		DoneAnyVisiting = TRUE;
		Emacs_Err = FALSE;
	    }
	}
	if (!DoneAnyVisiting)
	    ReadMemoryFile ();
    }
    /* If they specified a line to go to, do it */
    if (StartLine > 0)
	SetDot (ScanLine ((bufpos) 1, StartLine - 1));
    /* if they specified a search string, go for it */
    if (sstring) {
	extern bufpos search();
	register bufpos rv = search (sstring, 1, (bufpos) 1, TRUE);

	if (rv <= 0) {
	    error2 (Err_nostring, sstring);
	} else {
	    SetDot (rv);
	}
    }

    return (SUCCEED);
}


/* A name table is a pair of parallel arrays which hold the names and
 * descriptors, respectively, of each named item in a group.  There is one for
 * "macro" (i.e., executable object) names and one for variable names.
 * AllocXxxTable allocates spaces for the tables and sets them up so that the
 * static name initializer functions can add entries to them.  DefOperator
 * adds a macro name to MacNames/MacBodies, and DefIntVar and DefStrVar add
 * integer and string system variables to VarNames/VarDesc.  After all the
 * DefOperators, DefIntVars, and DefStrVars have been done by the SymsOfXxx
 * functions (DefWiredSymbols), CapXxxTables is called to prepare the name
 * tables for use by the rest of Emacs.  See exobname.c and mlvars.c for more
 * details.
 */

/* DefWiredSymbols defines all the wired symbols that point to
 * statically-allocated structures.  The symbols for the currently active
 * terminal driver (TTDefSyms) are initialized by NewTrm each time the session
 * is attached to a terminal.  Thus, the TTDefSyms function in each driver
 * must keep track itself whether it has already defined its symbols or not.
 * All other symbols (the subsystem symbols, SymsOfSubsystems) are only
 * defined once per dumped session.
 */
visible
DefWiredSymbols ()
{
    if ((AllocMacroTable () || AllocVarTable ()) != SUCCEED) {
	quit (TRUE, "Couldn't get memory for function/variable name tables.");
	/*NOTREACHED*/
    }

    UnCapVarTable ();
    UnCapMacroTable ();

    if (!WarmStart)
	SymsOfSubSystems ();    /* call SymsOfXxx in all subsystem modules */

    if (curTrm)			/* not when detached */
	TTDefSyms ();

    CapMacroTable ();
    CapVarTable ();
}



/* LoadStartupFiles tries to load all the startup files.  If the -f switch was
 * given, don't load the default startup files, but do load any that were
 * specified by the -l switch.
 *
 * For full Emacs, the system-wide global profile (GlobalProfile) is always
 * loaded first.  Then ~/.emacs_pro is loaded, from the directory implied by
 * the value of the -u flag (default user's home directory).
 *				   
 * GlobalProfile is first sought as an absolute pathname.  If that fails, then
 * the leafname is sought down the EPATH.  For instance, if
 * /usr/lib/emacs/maclib/Globalpro.ml is not found, then it will try
 * Globalpro.ml in each directory in the EPATH.  No error is raised if these
 * files cannot be found.
 *
 * Because we call ExecuteMLispFile with MissingOK == TRUE, it returns
 * nonzero, but with Emacs_Err FALSE, if the file does not exist.  If
 * Emacs_Err is TRUE, it is due to an error executing the file, rather than
 * the non-existence of the file.
 */
visible
LoadStartupFiles ()
{
    char            pathbuf[PATHLEN + 1];	    /* buffer for filename */
    extern char    *GlobalProfile, *UserProfile;    /* config.c */

    if (!WarmStart) {
	if (ExecuteMLispFile (GlobalProfile, TRUE, FALSE) && !Emacs_Err) {
	    extern char *file_leaf_name ();
	    register char  *s = file_leaf_name (GlobalProfile);

	    /* not in absolute pathname, try seeking leafname down EPATH
	     */
	    if (s != GlobalProfile)
		(void) ExecuteMLispFile (s, TRUE, FALSE);
	}
    }

    /* Do not load terminal-specific file, ~/.emacs_pro, or ./.emacs_init if
     * preparing a session for dumping.  We may want to load this after
     * loading the user's profile, because then the profile may change
     * library-search-path so as to find a custom terminal file rather than
     * the system-wide one.
     */
    if (PreparingToDump)
	return;

    /* If the session isn't detached, process driver-specific MLisp support
     * code.
     */
    if (curTrm && TTsupfile)
	(void) ExecuteMLispFile (TTsupfile, TRUE, FALSE);

    /* Make an absolute filespec for users MLisp profile, taking the -u flag
     * into account, and then execute the profile.  abspath will expand ~
     * with the name given by ForcedUserName, which will have been set by
     * the -u flag if it was given, or which will have been left NULL by
     * system.c$ExamineEnvironment.
     */
    (void) abspath (UserProfile, pathbuf);
    (void) ExecuteMLispFile (pathbuf, TRUE, FALSE);
    ForcedUserName = NULL;
}

/***************************************************************************\
* 									    *
*			    Main program				    *
* 									    *
\***************************************************************************/

#if SYS_MAC
#   define ProgName	"Emacs"
#else
#   define ProgName	argv[0]
#endif

visible
emacs (argc, argv)
int             argc;
char           *argv[];
{
#ifdef MALLOC_DEBUG_LEVEL
    malloc_debug (MALLOC_DEBUG_LEVEL);
#else
    malloc_very_first ();
#endif

#if KANJI
    (void) InitArg (argc, argv);    /* Convert argv to inner code */
#endif
    startup_msg (ProgName);	/* print startup banner, set prog name */

    ExamineEnvironment ();	/* find out the tty device name, terminal
				 * type, home directory, screen size, etc.
				 */

    ReadCmdLineArgs (argc, argv);   /* scan command line arguments for things
				     * that set flags, leaving actions like
				     * file-visiting, library loading, and
				     * function execution for
				     * ProcessCmdLineArgs, called below.
				     */

    InitSession ();		/* call InitXxx in all subsystem modules.
                                 * Must be done before DefWiredSymbols.
                                 */

    DefWiredSymbols ();		/* Define all the wired function and variable
				 * names.
				 */
    if (!WarmStart)
	DefaultKeyBindings ();	/* make the default key bindings.  This must
				 * be called after DefWiredSymbols because it
				 * depends on the function namespace being set
				 * up.
				 */

    DisableAllDisplay = TRUE;	/* inhibit display while loading startup files
				 * and files specified by -l
				 */
    if (!fastflag) 
	LoadStartupFiles ();

    WarmStart = TRUE;		/* Emacs is now initialized */

    Emacs_Err = FALSE;

    if (ProcessCmdLineArgs (argc, argv) == SUCCEED) {
	extern struct exob *ExitEmacsHook;

	do {
	    ProcessKeys (TRUE, DS_Command);
	} while (!ExitEmacsHook && !ConfirmExit ());
	/* ConfirmExit => TRUE if should exit */
    }

    WriteMemoryFile ();

    (void) CheckAbbrevWrite ();	/* write abbrevs if we have to [KSU] */

    quit (SUCCEED, Quit_emacs);
    /*NOTREACHED*/
}


/*****************************************************************************\
* 									      *
* 			Init, Suspend, Resume, Quit			      *
* 									      *
\*****************************************************************************/

/* Modules may have the following entry points (Xxx denotes name of module):
 *
 *	InitXxx	    called exactly once per session, at startup.  Many modules
 *		    invoke their own ResumeXxx function here.
 *
 *	SuspendXxx  called just before suspending a session.  This should
 *		    temporarily shut down the module so that it may be revived
 *		    via ResumeXxx.
 *
 *	ResumeXxx   called just after a suspended session is revived.  This
 *		    should pick the module up as it where it left off when
 *		    SuspendXxx was called.
 *
 *	QuitXxx	    Permanently shuts down the module, called just before the
 *		    session exits for good.
 * 
 *	SymsOfXxx   Called exactly once per dumped session.  This should do
 *		    things that should only be done once in each image.
 * 
 * Additionally, some modules have a "StartXxx" entry point which is called
 * exactly once during the session, but only just before the first time the
 * module is actually needed.  For instance, TrmStart is invoked just before
 * the first screen update, when the first input character is to be typed at
 * the session.  It is *not* called blindly at startup; it is deferred until
 * the screen actually needs to be drawn.  Similarly, StartTty (invoked by
 * TrmStart) is invoked just before the first screen update to set the
 * terminal modes properly.
 *
 * These entry points (collectively known as "setup" functions) must in
 * general be invoked in a particular order relative to the others.  For
 * instance, InitWin must be called after InitTrm, because InitWin
 * needs to know the screen size, which is computed by InitTrm.
 */


hidden	boolean chansDisabled;

/* ResumeSession restarts a session that has previously been suspended by
 * SuspendSession, or starts one that is just being born.  This invokes the
 * terminal's Resume function, which arranges that TrmStart will be called to
 * initialize the display the first time the screen is updated.
 */
ResumeSession ()
{
    STATE (STATE_NORMAL);	/* setup the state indicator */
    ChanResumeAll (/*chansDisabled ? CH_ALLTYPES : ~(CH_SYSPROC|CH_EIPC)*/);
}

/* SuspendSession temporarily shuts down the session so that it may be resumed
 * by ResumeSession.  It is invoked just before pausing or detaching the
 * session.  It disables input events on the keyboard.  If completely is TRUE,
 * it also disables process channel (async child and EIPC events), appropriate
 * for a full pause.  If completely is FALSE, then it leaves system process
 * and EIPC channel events enabled, so that the detached session may still
 * respond to them.
 * 
 *  called by quit          of emacs.c
 *  called by WDetach	    of dispctl.c
 *  called by PushToShell   of subproc.c
 *  called by PauseEmacs    of subproc.c
 */
SuspendSession (completely)
boolean completely;
{
    completely = FALSE;
    ChanSuspendAll (completely ? CH_ALLTYPES : ~(CH_SYSPROC|CH_EIPC));
    if (controllingTty)
	SuspendTty (controllingTty);
    chansDisabled = completely;
}

/* QuitSession permanently shuts down the session.  It is called by quit
 * (the normal exit route and the fatal signal handler
 * (signal.c$fatal_handler).
 */
visible
QuitSession ()
{
    SuspendSession (TRUE);
    /* Kill all non-sysproc channels.  sysproc channels are handled by
     * ConfirmExit according to the setting of SilentlyKillProcesses.
     */
    ChanKillAll (~CH_SYSPROC);
    if (controllingTty)
	DestroyTty (controllingTty);
}


/***********************************************************************/

/* ConfirmExit is called by main work loop to confirm exit.  Asks questions
 * and does the right thing.  Returns TRUE if Emacs should exit, FALSE if it
 * should not.
 */
hidden int
ConfirmExit ()
{
    int             rv = TRUE, modbufcount;
    char            lbuf[MAXDSPLINELEN + 1];

    if (modbufcount = ModExist ()) {
	char           *p = modbufcount == 1 ? "" : "s";
	char           *q = modbufcount != 1 ? "" : "s";

	Sprintf (lbuf, Msg_modexistprompt, modbufcount, p, q);
	if (!yes (FALSE, lbuf))
	    return (FALSE);
    }
#if	ASYNCPROCESSES
    {
	int             i = TRUE;

	if (!SilentlyKillProcesses && ChanCount (CH_SYSPROC))
	    i = yes (TRUE, Msg_killprocprompt);
	rv &= !Emacs_Err;
	if (!Emacs_Err && i)
	    ChanKillAll (CH_SYSPROC);
    }
#endif
    return (rv);
}


/* quit leaves Emacs after spitting some expletive on the tty.
 * Exits with exit value code.
 */
visible
quit (code, message)
int             code;
char           *message;
{
    if (message && *message)
	ReportException (message);

    QuitSession ();

    exit (code);
    /*NOTREACHED*/
}


/***********************************************************************\
* 								        *
* 		 Code to create dumped image (see unexec.c)	        *
* 								        *
\***********************************************************************/


/* impure_start is an int defined in impure.o, which is loaded in such an
 * order (see Makefile) that impure_start gets placed after Emacs data but
 * before system library data.  malloc_freeze tells the malloc package that
 * it is to consider that address to be the beginning of intialized data.
 */

#if DUMPABLE

extern char	etext;
extern int	end, edata;
extern int	impure_start;

#if DEBUGLOG
hidden
pbounds ()
{
    DEBUG6 ("\r\netext\t= %x\r\nedata\t= %x\
	    \r\nimpure\t= %x\r\nend\t= %x\r\nsbrk\t= %x\r\n", 
	    &etext, &edata, &impure_start, &end, sbrk(0));
}
#else
#   define pbounds()
#endif

#if 1
#   define DATA_START &etext
#else
#   define DATA_START &impure_start
#endif

/* FreezeForDump cleans up the current session so it may be cleanly resumed
 * when the dumped image is started.
 */
hidden
FreezeForDump ()
{
#   if NEWMALLOC		/* if we're using our own malloc */
    malloc_freeze (DATA_START);	/* let malloc resume in dumped image */
#   endif

    ChanKillAll (CH_ALLTYPES);
    if (controllingTty)
	DestroyTty (controllingTty);
}

hidden
ThawFromDump ()
{
    /* Re-create the controlling tty and root terminal.
     */
    InitTrm ();
}

hidden
dump (syms, aout)
char *syms, *aout;
{
    int rv;

    pbounds ();
    FreezeForDump ();
    rv = unexec (aout, syms, 0, 0, 0);
    {
	char buf[80];
	Printf ("Type [RETURN] to continue: ");
	Fflush (stdout);
	(void) gets (buf);	/* uses stdin */
    }
    ThawFromDump ();
    if (rv != SUCCEED) {
	errorstr ("Dump failed");
    }
}

hidden WiredFunction
WDumpEmacs ()
{
    PreparingToDump = FALSE;	/* so the re-animated dumped image won't think
				 * it is about to be dumped
				 */
    dump ("temacs", "dmacs");
    message (FALSE, "Dumped dmacs");
    return (0);
}
#endif /* DUMPABLE */


/***********************************************************************\
* 								        *
* 			User-accessible functions		        *
* 								        *
\***********************************************************************/


/* Version identifier functions; see version.c.
 */
extern char    *VersionNum (), *FullVersion (), progname[];

StrFunc (WEmacsVersion, VersionNum ());
StrFunc (WFullEmacsVersion, FullVersion ());
StrFunc (WProgramName, progname);


/***********************************************************************\
* 								        *
* 			Initialization functions		        *
* 								        *
\***********************************************************************/


visible
SymsOfMain ()
{
    extern SysIntVar UseAsyncProcesses;

    IgnoreHangup = FALSE;
    SilentlyKillProcesses = FALSE;

    DefIntVar ("ignore-hangup",			&IgnoreHangup);
    DefIntVar ("silently-kill-processes",	&SilentlyKillProcesses);
    DefIntVar ("use-async-processes",		&UseAsyncProcesses);
    DefIntVar ("preparing-to-dump",		&PreparingToDump);

    /* Initialize variables defined in this module */
    DefOperator ("emacs-version",	WEmacsVersion);
    DefOperator ("full-emacs-version",	WFullEmacsVersion);
    DefOperator ("session-program-name", WProgramName);

    DefOperator ("argc",		WArgc);
    DefOperator ("argv",		WArgv);
    DefOperator ("invisible-argv",	WInvisArgv);
    DefOperator ("invisible-argc",	WInvisArgc);

#if DUMPABLE
    DefOperator ("dump-emacs",		WDumpEmacs);
#endif
}

