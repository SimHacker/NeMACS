/* version.c	version identifier definition
 *
 *		Copyright(c) 1985,1986	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 *  VersionNum	    Returns alphanumeric version number
 *  FullVersion	    Returns full version string
 *  startup_msg	    prints on stderr the Emacs startup message
 */
#include <ctype.h>	/* for capitalizing progname! */
#include "config.h"	/* not used now, but probably will be sometime */
#include "defs.h"

/* For local version number, uncomment the line defining LOCALMODS
 * and set localdate and localvers as you wish.
 */
/*#define LOCALMODS	/* uncomment this line for local version number */

#ifdef LOCALMODS
static char localdate[]	= "dd-mmm-yy";	/* dd-mmm-yy, no punctuation */
static char localvers[] = "00";		/* number, no punctuation */
#endif

static char comments[]	= "";
static char centlvers[]	= "V2.20";
static char centldate[]	= "11-Sep-89";		/* central release date */
static char sysname[]	= "Unix";
#ifndef lint
static char machine[]   = "";			/* currently unused */
#endif

visible char progname[20];	/* the name this session was invoked with */

char copyright[] = "Copyright(c) 1986,1989  UniPress Software, Inc.";

#ifdef LOCALMODS
#define	    FVFORMAT	"%s %s %s (%s) %s (%s)"
#define	    FVLIST	sysname, progname, VersionNum(), centldate, comments, \
			localdate
#define	    NVFORMAT	"%s.%s"
#define	    NVLIST	centlvers, localvers
#else
#define	    FVFORMAT	"%s %s %s (%s) %s"
#define	    FVLIST	sysname, progname, VersionNum(), centldate, comments
#define	    NVFORMAT	"%s"
#define	    NVLIST	centlvers
#endif


/* VersionNum	returns a pointer to a standard Emacs version number string
 */
char *
VersionNum()
{
    static char vnum[25];

    Sprintf (vnum, NVFORMAT, NVLIST);
    return (vnum);
}


/* FullVersion  returns pointer to standard full emacs version string
 */
char *
FullVersion ()
{
    static char fvstring[160];

    Sprintf (fvstring, FVFORMAT, FVLIST);
    return (fvstring);

}

/* startup_msg	prints the startup banner and sets the session program name
 */
visible
startup_msg (name)
register char *name;	/* the name this session was invoked with (argv[0]) */
{
    extern char *file_leaf_name ();	/* system-specific file.c */

    Strncpy (progname, file_leaf_name (name), sizeof(progname)-1);
    name = progname;
    if (islower(*name))
	*name = toupper (*name);

    {
	char startmsg[250];

	Sprintf (startmsg, "%s\n%s\n", FullVersion(), copyright);
	ReportException (startmsg);
    }
}
