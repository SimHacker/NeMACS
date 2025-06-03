/* D.unix/system.c	system dependent functions
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module contains miscellaneous highly system-dependent functions,
 * including many user-accessible functions.  It also has things that have
 * no analogs on other systems.
 *
 * HISTORY
 * {1}	 9-Dec-85  Eric S. Raymond (eric) at silver
 * 	Moved ModeTime to here in order to remove the UNIX dependency
 * 	from display.c. From now on, functions that are hard-core UNIX
 *	dependents should live here. There will be other system.c versions
 *	for other operating systems.
 */
/* +++ CONFIG +++ */
#define USERSFULLNAME	pw->pw_gecos
				 /* USERSFULLNAME should be an expression
				    that will evaluate to the name of the
				    originator of a mail message.  "pw" is
				    set to point to a passwd struct for the
				    current user.  (At CMU we put a user's
				    full name in the pw_gecos field, so we
				    use that as the name for the originator
				    -- our mail system understands such
				    full names as message destinations.
				    Other folks might want to use
				    pw->pw_name.)  This is also used to
				    evaluate users-full-name */
/* --- CONFIG --- */


#include <stdio.h>		/* stderr for ReportException */
#include <pwd.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "SysTypes.h"
#include "SysDir.h"		/* MAXNAMLEN */
#include "stringdefs.h"		/* index */
#include "SysTime.h"		/* struct tm (ctime) stuff */
#include "exob.h"		/* DefOperator */

/* describe how to ask for the system name
 */
#define HASUNAME	(SYS_III || SYS_V)  /* if system has uname(2) */
#define HASGETHOSTNAME	SYS_4_2		    /* if system has gethostname */
#define	GETHOSTPTR	FALSE
				    /* GETHOSTPTR == TRUE if gethostname
				       expects the size to be (int *)
				       rather than int (old HP9000, some
				       unisoft).  I think this was a 4.1c
				       hack. */


#define UNAMELEN    12		/* length of username */
#define GECOSLEN    40		/* length of misc. info from passwd file */
#define SYSNAMELEN  40		/* length of system name */

#if	FULL_EMACS
static boolean  LoginKnown;
static char     LoginId[UNAMELEN + 1];	/* login ID of current user */
static char     FullName[GECOSLEN + 1];	/* full name of current user */
static char     ConvertedSystemName[SYSNAMELEN + 1];	/* name of system */


/* set up SystemName to refer to the system name, and InitSysName to some
 * statement that will place the system name in it
 */
#if HASGETHOSTNAME
char            SystemName[SYSNAMELEN + 1];

#   if GETHOSTPTR
#	define InitSysName()	if (NLINT) { int l = SYSNAMELEN;\
				    (void) gethostname(SystemName,&l); }else
#   else
#	define InitSysName()	(void) gethostname (SystemName, SYSNAMELEN);
#   endif
#endif

#if HASUNAME
#include <sys/utsname.h>
hidden struct utsname un;

#define SystemName	un.nodename
#define InitSysName()	uname(&un)
#endif

#ifndef InitSysName		/* if none of the above worked */
extern char    *SystemName;	/* use the definition in config.c */
#define InitSysName()		/* don't have to do anything to set it up */
#endif

#endif	/* FULL_EMACS */

extern char    *ctime ();
extern char    *getlogin ();
extern time_t   time ();

hidden char    *
FromLogin (what)
char           *what;
{
    if (!LoginKnown) {
	struct passwd  *pw, *getpwnam (), *getpwuid ();
	char           *login = getlogin ();

	pw = STRNULL(login) ? NULL: getpwnam (login);
	if (!pw)	/* getpwnam will return NULL if bogus utmp entry */
	    pw = getpwuid (getuid ());
	LoginKnown = TRUE;
	Strncpy (LoginId, pw->pw_name, sizeof (LoginId));
	Strncpy (FullName, USERSFULLNAME, sizeof (FullName));
    }
    return (what);
}

IntFunc (WCurrentNumericTime, (time_t) time ((time_t *) NULL));
IntFunc (WEmacsProcessId, getpid());
StrFunc (WReturnSystemName, ConvertedSystemName);
StrFunc (WUsersFullName, FromLogin (FullName));
StrFunc (WUsersLoginName, FromLogin (LoginId));

IntFunc (WUsersID, getuid ());

#if	FULL_EMACS
hidden WiredFunction
WGetenv ()
{
    extern char    *getenv ();
    char           *vname = getstr (TRUE, ": getenv ");
    register char  *env;

    if (!STRNULL (vname)) {
	if ((env = getenv (vname)) == NULL) {
	    error2 (Err_noenvvariable, vname);
	} else {
	    SetResultString (env, NOFREE);
	}
    }
    return (0);
}

hidden WiredFunction
WPutenv ()
{
#if HAS_PUTENV
    extern char    *getenv ();
    char           *str = getstr (TRUE, ": putenv "),
                    pair_buf[MAXDSPLINELEN + 1],
                    msg_buf[MAXDSPLINELEN + 1];

    if (!STRNULL (str)) {
	msg_buf[0] = pair_buf[0] = '\0';
	/* Save string from getstr; it's in static space & gets overwritten */
	Sprintf (pair_buf, "%.60s=", str);
	Sprintf (msg_buf, ": putenv %s", pair_buf); /* this has '=' */
	if ((str = getstr (FALSE, msg_buf)) == NULL)
	    return (0);
	Strncat (pair_buf, str, MAXDSPLINELEN);
	pair_buf[MAXDSPLINELEN] = '\0';	/* Make sure it's null-terminated. */
	(void) putenv (savestr (pair_buf));
    }
#endif  /* HAS_PUTENV */
    return (0);
}


/* ExamineEnvironment initializes things from the user environment variables
 * and by otherwise asking the system about them.  It is called by main when
 * Emacs starts up.  Some of these values, e.g.  ForcedLines, are really
 * defaults that may thereafter be overridden by command line arguments in
 * ReadCmdLineArgs.
 */
visible
ExamineEnvironment ()
{
    extern char *getenv ();
    extern char *ForcedTermTypeName, *ForcedTtyDeviceName;
    extern char *ForcedTermDeviceName;
    extern char *ForcedFontName;
    extern char *ForcedUserName;
    extern boolean ForcedHalfBaked, ForcedXonFlow;
    extern int ForcedLines, ForcedColumns;
    extern int ForcedUseBitmap;
    register char *s;

    ForcedFontName = getenv ("EMACS_FONT");
    if (!ForcedFontName)
	ForcedFontName = getenv ("EFONT");
    
    /* don't use bitmap if $EMACS_BITMAP is "NO", "FALSE", or "0"
     * use it if "YES", "TRUE", or "1"
     */
    s = getenv ("EMACS_BITMAP");
    ForcedUseBitmap = DONTCARE;	    /* indicates driver should decide */
    if (s && *s) {
	if (index ("NF0", *s))
	    ForcedUseBitmap = FALSE;	/* don't use it at all */
	else if (index ("YT1", *s))
	    ForcedUseBitmap = TRUE;	/* use it no matter what */
    }

    ForcedTermTypeName	    = getenv ("TERM");
    ForcedTermDeviceName    = getenv ("EMACS_DEVICE");
    ForcedTtyDeviceName	    = getenv ("TTY");

    /* Setting ForcedUserName to NULL here causes home_dir (used for ~ in file
     * names) to use the value of HOME or LOGDIR.  Setting it to the value
     * of USER causes home_dir to look up that name in the passwd file,
     * which can get expensive.
     */
    ForcedUserName	    = NULL; /* getenv ("USER");*/

    ForcedHalfBaked = 0;
    ForcedXonFlow   = 0;

    /* Force screen size if environment variables LINES and COLUMNS are set.
     * These may later be overridden by the -L and -C command line switches.
     * If we leave them zero, the screen size will be set from termcap or by
     * the terminal driver.
     */
    {
	register char  *ns;

	ForcedLines = 0;	/* assume user didn't specify screen size */
	ForcedColumns = 0;
	if (ns = getenv ("LINES"))
	    ForcedLines = atoi (ns);
	if (ns = getenv ("COLUMNS"))
	    ForcedColumns = atoi (ns);
    }
}

hidden WiredFunction
WGetRealTerminalType ()
{				/* {6} */
    extern char    *getenv ();
    register char  *t = getenv ("ETERM");

    if (STRNULL (t) || t == (char *) FAIL)
	t = getenv ("TERM");
    SetResultString (t, NOFREE);
}

#endif /* FULL_EMACS */


/* ACT */
hidden WiredFunction
WCurrentTimezone ()
{
    register char  *result;

#if SYS_4_2
    register struct tm *tm;
    struct tm      *localtime ();
    static struct timezone tz;
    struct timeval  tv;
    char           *timezone ();

    (void) gettimeofday (&tv, &tz);
    tm = localtime ((time_t *) &tv.tv_sec);
    result = timezone (tz.tz_minuteswest, tm->tm_isdst);
#endif

#if SYS_4_1
    struct timeb    t;
    char           *timezone ();

    ftime (&t);
    result = timezone (t.timezone, t.dstflag);
#endif

#if SYS_III || SYS_V
    register struct tm *tm;
    struct tm      *localtime ();
    time_t  clock;
    extern time_t   time ();
    extern char    *tzname[2];

    clock = time ((time_t *) NULL);
    tm = localtime (&clock);
    tzset ();
    result = tzname[tm->tm_isdst ? 1 : 0];
#endif
    SetResultString (result, NOFREE);
    return (0);
}

hidden WiredFunction
WCurrentTime ()
{
    time_t          now = time ((time_t *) NULL);

#if    FULL_EMACS
    SetResultCString (ctime (&now), 24, NOFREE);
    ResultString[24] = '\0';
#else  /* FULL_EMACS */
    char           *buf = ctime (&now);

    buf[24] = '\0';
    Sprintf (Msg_buf, Msg_currenttime, buf);
    message (FALSE, Msg_buf);
#endif /* FULL_EMACS */
    return (0);
}

/* Format for left filling with zeroes is different between Sys
   III/V and Berklix/V7. (sigh) */

#if SYS_III || SYS_V
#   define  TIMEFORMAT	"%d:%.2d%s"
#else
#   define  TIMEFORMAT	"%d:%02d%s"
#endif

visible char   *
ModeTime ()
{
    register char  *p;
    register int    h;
    static char     lbuf[20];
    struct tm      *tim, *localtime ();
    time_t          clock, time ();

    clock = time ((time_t *) NULL);
    tim = localtime (&clock);
    h = tim->tm_hour;
    if (h >= 12) {
	if (h > 12)
	    h -= 12;
	p = "pm";
    } else {
	if (h == 0)
	    h = 12;
	p = "am";
    }
    Sprintf (lbuf, TIMEFORMAT, h, tim->tm_min, p);
    return (lbuf);
}



/* --------------- Shell name and options --------------- */

hidden char     SNonIntShellName[PATHLEN + 1];
hidden char     SNonIntShellOpts[50];	/* ugh! magic number... */

hidden char     SIntShellName[PATHLEN + 1];
hidden char     SIntShellOpts[50];	/* ugh! magic number... */

/* These functions return the contents of the shell-name variables and
   options.  If the variable is the null string, it will fill it in with a
   default and return that default.  This is to keep the exec's done by
   start-process et al from hanging if the user has (ill-advisedly) set
   the strings null.  It is not meant to be a generally useful feature. */

extern char    *getenv ();

visible char   *
NonIntShellName ()
{
    register char  *sh = SNonIntShellName;

    if (*sh)
	return (sh);
    sh = getenv ("ESHELL");
    if (STRNULL (sh))
	sh = getenv ("SHELL");
    if (STRNULL (sh))
	sh = "/bin/sh";
    Strncpy (SNonIntShellName, sh, PATHLEN);
    return (sh);
}

visible char   *
IntShellName ()
{
    register char  *sh = SIntShellName;

    if (*sh)
	return (sh);
    sh = getenv ("ISHELL");
    if (STRNULL (sh))
	sh = getenv ("ESHELL");
    if (STRNULL (sh))
	sh = getenv ("SHELL");
    if (STRNULL (sh))
	sh = "/bin/sh";
    Strncpy (SIntShellName, sh, PATHLEN);
    return (sh);
}

#if SYS_4_1 || SYS_4_2
visible int
ShellUsesNewLineDisc (s)
char           *s;
{
    static struct exob *LDiscHook;

    if (LDiscHook == NULL)
	LDiscHook = ExobOf ("shell-uses-new-line-discipline");
    if (LDiscHook) {
	int             rv = ExecuteBound (LDiscHook);

	return ((!Emacs_Err && !rv && ResultIsInteger) ? ResultInteger : 0);
    } else {
	char           *sl = s;

	while (*sl)		/* make s point at leaf name */
	    if (*sl++ == '/')
		s = sl;
	return (sindex (s, "csh") != 0);
    }
}
#endif /* SYS_4_1 || SYS_4_2 */

visible char   *
NonIntShellOpts ()
{
    register char  *opt = SNonIntShellOpts;

    if (!*opt)
	Strcpy (opt, "-c");
    return (opt);
}

visible char   *
IntShellOpts ()
{
    register char  *opt = SIntShellOpts;

    if (!*opt)
	Strcpy (opt, "-i");
    return (opt);
}


/* ReportException displays a message to the user so that it will be visible
 * even if the display subsystem is corrupted.  This is used to report
 * exception conditions in the display subsystem itself, in the keyboard event
 * dispatcher, and by the quit function.
 */
ReportException (msg)
char *msg;
{
    Fprintf (stderr, msg);
}

hidden char dbdir[PATHLEN + 1];		/* value of database-directory */
hidden char hlprdir[PATHLEN + 1];	/* value of emacs-library-directory */

InitSysDep ()
{
    extern char    *Dfl_DbDir, *Dfl_HlprDir;	/* in config.c */

    InitSysName ();		/* get system name into SystemName */
    {
	char           *p = SystemName;

	if (*p == '\0')
	    p = "Bogus System Name";
	Strncpy (ConvertedSystemName, p,
			sizeof (ConvertedSystemName));
	p = ConvertedSystemName;/* this is what system-name returns */
	while (*p) {
	    if (*p < ' ')
		*p = '\0';
	    else if (*p == ' ')
		*p = '-';
	    p++;
	}
    }

    /* Make special directory names available to MLisp. */

    Strncpy (dbdir, Dfl_DbDir, PATHLEN);
    Strncpy (hlprdir, Dfl_HlprDir, PATHLEN);

    /* set default interactive and non-interactive shell names and options */

    (void) IntShellName ();	/* side effect sets SIntShellName */
    (void) IntShellOpts ();	/* side effect sets SIntShellOpts */
    (void) NonIntShellName ();	/* side effect sets SNonIntShellName */
    (void) NonIntShellOpts ();	/* side effect sets SNonIntShellOpts */

}

#if MACH_APOLLO
SysIntVar   MachApollo = TRUE;
#endif

visible
SymsOfSysDep ()
{
    extern SysIntVar Sys42bsd;
    extern SysIntVar Sys41bsd;
    extern SysIntVar Sysv7;
    extern SysIntVar SysIII;
    extern SysIntVar SysV;
    extern SysIntVar SysVMS;
    extern SysIntVar SysUnisoft;
    extern SysIntVar SysMac;

    /* make system-type variables (in config.c) accessible to MLisp. */

#if MACH_APOLLO			/* this is amazingly ugly */
    DefIntVar ("mach_apollo",			&MachApollo);
#endif

    DefIntVar ("sys_4.2bsd",			&Sys42bsd);
    DefIntVar ("sys_4.1bsd",			&Sys41bsd);
    DefIntVar ("sys_v7",			&Sysv7);
    DefIntVar ("sys_sysiii",			&SysIII);
    DefIntVar ("sys_vms",			&SysVMS);
    DefIntVar ("sys_sysv",			&SysV);
    DefIntVar ("sys_unisoft",			&SysUnisoft);
    DefIntVar ("sys_macintosh",			&SysMac);

    DefStrVar ("database-directory",		dbdir);
    DefStrVar ("emacs-library-directory",	hlprdir);
    DefStrVar ("emacs-helper-bin-dir",		hlprdir);   /* SYNONYM */

    DefStrVar ("non-interactive-shell-name",	SNonIntShellName);
    DefStrVar ("non-interactive-shell-options",	SNonIntShellOpts);
    DefStrVar ("interactive-shell-name",	SIntShellName);
    DefStrVar ("interactive-shell-options",	SIntShellOpts);

    DefOperator ("current-time",	WCurrentTime);
    DefOperator ("current-numeric-time", WCurrentNumericTime);
    DefOperator ("current-timezone",	WCurrentTimezone);
    DefOperator ("emacs-process-id",	WEmacsProcessId);
    DefOperator ("getenv",		WGetenv);
    DefOperator ("real-terminal-type",	WGetRealTerminalType);    /* {6} */
    DefOperator ("putenv",		WPutenv);
    DefOperator ("system-name",		WReturnSystemName);
    DefOperator ("users-full-name",	WUsersFullName);
    DefOperator ("users-id",		WUsersID);
    DefOperator ("users-login-name",	WUsersLoginName);
}
