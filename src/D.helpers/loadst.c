/* D.helpers/loadst	print current time and load statistics.

SYNOPSIS
  loadst [-n] [-a] [-x] [-t] [-u] [interval]

DESCRIPTION
   This code drives a mode-line clock for Emacs. It also checks your mail
	and can display load average, disk-usage and cumulative cpu-time
	statistics.
   The -n flag prevents a newline from being added to the end of the status
	line.  Normally,  a newline is appended.
   The -u flag causes it to use one's real uid rather than the value of the
	USER shell variable (which may not be defined on non-BSD systems).
	In this case beware of running loadst setuid to root so it can access
	/dev/kmem - it is better to run it setgid to the group of /dev/kmem.
    By default,  loadst prints the word "Mail" if you have new mail, or
    nothing if you do not.  Specifying flags adds other information to the
    display as follows:
	-a	display system load average
	-x	display disk transfer statistics
	-t	print the current time

HISTORY
   15-Sep-85 mg	 -- added flags to control display, SYS_V conditionals
   18-Oct-82 ACT -- converted for "new mail" only -- #ifdef NEWONLY
   04-Nov-82 ACT -- fixed "new mail" to work with MMDF.
   05-May-82 jag -- add disk drive utilization statistics.
   29-Jul-81 jag -- also print info on presence of mail.
   ??-May-81 jag -- created

****************************************************************************/

#include "config.h"	/* to define system type */
#undef bcopy		    /* Unisoft param.h defines this */
#include <sys/param.h>
#undef NULL		    /* some param.h's define this */
#include "defs.h"

#include <stdio.h>
#include <pwd.h>
#include "SysTypes.h"
#include <sys/stat.h>

#include "SysTime.h"	/* must be after <sys/param.h> because of types.h */

/* +++ CONFIG +++ */

#define LOADAVG	    (!SYS_V || (MACH_SGI&&!MACH_MIPS))
					/* LOADAVG generates code to print
					   system load averages */
#define DISKXFER    !(SYS_III || SYS_V || MACH_PYRAMID)
					/* DISKXFER generates code to print
					   disk transfer statistics */

#define NEWONLY		/* display for new mail only */

#if SYS_III || SYS_V
#   define MBOXFMT  "/usr/mail/%s"	/* %s replaced by login name */
#   define UNIX	    "/unix"
#else /* not USG */
#   define MBOXFMT  "/usr/spool/mail/%s"
#   define UNIX	    "/vmunix"
#endif

/* --- CONFIG --- */

#if LOADAVG || DISKXFER
#   if !(SYS_III||SYS_V) || (MACH_SGI&&!MACH_MIPS) || MACH_MASSCOMP
#	include <nlist.h>
#   else
#	include <a.out.h>
#   endif
#endif

#if DISKXFER
#  include <sys/dk.h>
#endif

/* The environment variable that contains the user's login name.  On V7, 4.1,
 * 4.2 and Uniplus, this is generally "USER".  On generic SysIII and SysV, it
 * is usually "LOGNAME".
 */
#if (SYS_III || SYS_V) && !SYS_UNISOFT
#   define USERENVNAME	"LOGNAME"
#else
#   define USERENVNAME	"USER"
#endif

extern struct tm *localtime ();
extern struct passwd *getpwuid();
extern char *getenv();

#if LOADAVG || DISKXFER

    struct nlist    nl[] = {
#if LOADAVG
	{ "_avenrun" },
#endif
#if DISKXFER
#   define	X_CPTIME	1
	{ "_cp_time" },
#   define	X_DKXFER	2
	{ "_dk_xfer" },
#endif
	{ NULL },
    };
#endif

double	etime;

int aflag;			/* -a flag -- print load avg statistics */
int nflag;			/* -n flag -- no newline */
int uflag;			/* -u flag -- use current user ID rather
					      than login user ID */
int tflag;			/* -t flag -- print time */
int xflag;			/* -x flag -- print disk transfer stats */
int repetition;			/* repetition interval */

char *str_mail;			/* temp strings */
char str_avg[10], str_xfer[10], str_time[20];
char mail[200];			/* mail file name */

#define ST_FORMAT   "%s%s%s%s"
#define ST_ARGS	    str_time, str_avg, str_mail, str_xfer


main (argc, argv)
char  **argv;
{
    register    kmem, i;
    struct stat st;
#ifdef NEWONLY
    time_t mtime;
    int NewMail = 0;
#endif
    while (--argc > 0) {
	argv++;
	if (strcmp (*argv, "-n") == 0)
	    nflag++;
	else if (strcmp (*argv, "-u") == 0)
	    uflag++;
	else if (strcmp(*argv, "-a") == 0)
	    aflag++;
	else if (strcmp(*argv, "-x") == 0)
	    xflag++;
	else if (strcmp(*argv, "-t") == 0)
	    tflag++;
	else
	    if ((repetition = atoi (*argv)) <= 0) {
		Fprintf (stderr, "Bogus argument: %s\n", *argv);
		Fprintf (stderr, "usage: loadst [-n] [-u] [-a] [-x] [-t]\n");
		exit (1);
	    }
    }
    if (aflag || xflag) {
#if LOADAV || DISKXFER
	if ((kmem = open ("/dev/kmem", 0)) < 0) {
	    Fprintf (stderr, "Can't access /dev/kmem\n");
	    exit (1);
	}
	nlist (UNIX, nl);
#endif
    }
    /* allow mortal users to kill us */
    (void) setuid (getuid ());
    /* get name of mail file and its modtime */
    Sprintf (mail, MBOXFMT,
	  uflag ? (getpwuid(getuid())) -> pw_name
		: getenv(USERENVNAME));
#ifdef NEWONLY
    if (stat (mail, &st) >= 0)
	mtime = st.st_mtime;	/* init here, then update each time around */
#endif /* NEWONLY */

    while (1) {
	/* generate mail indication */
	{
#ifdef NEWONLY
	    if (stat (mail, &st) >= 0) {
		if (st.st_mtime < st.st_atime)	/* Mail has been read */
		    NewMail = 0;
		else if (st.st_mtime > mtime) {	/* New mail has arrived */
		    NewMail++;
		    mtime = st.st_mtime;
		}
	    }
	    else
		NewMail = 0;			/* Mail file is gone */
#endif /* NEWONLY */
	    str_mail = ((stat (mail, &st)>=0) && st.st_size
#ifdef NEWONLY
		&& NewMail
#endif /* NEWONLY */
						? " Mail" : "");
	}
	/* generate the time */
	if (tflag) {
	    long    now;
	    register struct tm *nowt;
	    time (&now);
	    nowt = localtime (&now);
            Sprintf (str_time,"%d:%02d%s", 
		nowt -> tm_hour == 0 ? 12
		: nowt ->tm_hour>12 ? nowt->tm_hour-12 : nowt->tm_hour,
		nowt -> tm_min,
		nowt -> tm_hour>=12 ? "pm" : "am");
	}
	if(aflag) {
#if LOADAVG
	    float   avenrun[3];
	    lseek (kmem, (long) nl[0].n_value, 0);
	    (void) read (kmem, avenrun, sizeof (avenrun));
	    Sprintf (str_avg, " %.2f", avenrun[0]);
#endif
	}
#if DISKXFER
	if (xflag) {
	    static struct {
		long	time[CPUSTATES];
		long	xfer[DK_NDRIVE];
	    } s, s1;
	    lseek (kmem, (long)nl[X_CPTIME].n_value, 0);
	    read (kmem, s.time, sizeof s.time);
	    lseek (kmem, (long)nl[X_DKXFER].n_value, 0);
	    (void) read (kmem, s.xfer, sizeof s.xfer);
	    etime = 0;
	    for (i=0; i < DK_NDRIVE; i++) {
		    register t = s.xfer[i];
		    s.xfer[i] -= s1.xfer[i];
		    s1.xfer[i] = t;
	    }
	    for (i=0; i < CPUSTATES; i++) {
		    register t = s.time[i];
		    s.time[i] -= s1.time[i];
		    s1.time[i] = t;
		    etime += s.time[i];
	    }
	    if(etime == 0.)
		    etime = 1.;
	    etime /= 60.;
	    {   register max = s.xfer[0];
		for(i=1; i<DK_NDRIVE; i++)
		    if (s.xfer[i]>max) max = s.xfer[i];
		Sprintf (str_xfer, "[%d]", (int) (max/etime + 0.5));
	    }
	}
#endif /* DISKXFER */
	/* print & check for repeat */
	Printf (ST_FORMAT, ST_ARGS);
	if (!nflag)
	    Putchar ('\n');
	Fflush (stdout);
	if (repetition <= 0)
	    break;
	sleep (repetition);
    }
}
