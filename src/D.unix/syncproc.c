/* syncproc.c	    System-dependent parts of synchronous process control
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#define KBDTTYPAUSE FALSE	/* TRUE to allow pause only if TTkbdIsTty */

#include "Chan.h"		/* only to define ASYNCPROCESSES so that */
				/* SysSignal.h can tell whether to turn off */
				/* SYNCSIGCHLD */
#include "Trm.h"		/* only for curTrm */
#include "SysSignal.h"
#include "SysError.h"
#include "stringdefs.h"		/* for rindex */

#include "buffer.h"

#include "exob.h"
#include "states.h"


#define	    Dfl_ShlCmdBuffer	"Command-execution"
#define	    KILL_BUFFER_NAME	"Kill buffer"

/* Decide if SIGCHLD should be used to detect end of synchronous processes.
 * SIGCHLD handler gets loaded from sigchild.o in the system-dependent library
 */
/* HOLDSIGCHLD	    holds SIGCHLD, saves signal handler
 * RELSESIGCHLD	    forces potentially altered signal handlers back to
 *		    their old states and releases SIGCHLD.
 */
#undef HOLDSIGCHLD	    /* override definitions */
#undef RELSESIGCHLD
#if SYNCSIGCHLD
#   define HOLDSIGCHLD()    {	sigsave ParentSIGCHLD; \
				SaveSignalHandler (SIGCHLD, ParentSIGCHLD);\
				sighold(SIGCHLD);

#   define RELSESIGCHLD()	RestoreSignalHandler (SIGCHLD, ParentSIGCHLD);\
				sigrelse(SIGCHLD);\
			    }

#   define WAITCHLD(pid)    while (pid) SIGPAUSE(SIGCHLD)

#else /* SYNCSIGCHLD */

#   define HOLDSIGCHLD()
#   define RELSESIGCHLD()
#   define WAITCHLD(pid) \
		{ \
		    int status, wt; \
		    while ((wt = wait(&status)) != pid && wt != -1) \
			continue; \
		}
#endif /* SYNCSIGCHLD */


visible int     subproc_id;	/* The process id of a synchronous subprocess
				   started by ExecBfp. sigchild.c$child_sig
				   will zero it so we will know it has
				   finished */



/***********************************************************************
 * Execute-into-buffer functions
 ***********************************************************************
 *
 * ExecBfp	    execute program collecting output in a buffer
 * ReadPipe	    used by ExecBfp
 */

/* ExecBfp executes a synchronous subprocess, collecting the output into
 * the named buffer.  ExecBfp is called with the command as an array of
 * string pointers, one per word.
 */

visible
ExecBfp (buffer, display, input, erase, command)
char           *buffer;
boolean         display;
char           *input;
boolean         erase;
char          **command;
{
    BUFFER         *old = bf_cur;
    int             fd[2];

    (void) SetBfn (buffer ? buffer : Dfl_ShlCmdBuffer);
    if (interactive)
	WindowOn (bf_cur, TRUE);
    if (erase)
	EraseBf (bf_cur);
    (void) pipe (fd);

    HOLDSIGCHLD ();
    if ((subproc_id = vfork ()) == 0) {
	/* child code */
	(void) close (0);
	(void) close (1);
	(void) close (2);
	if (open (input, 0) != SUCCEED) {
	    (void) write (fd[1], "Couldn't open input file\n", 25);
	    _exit (FAIL);
	}
	(void) dup (fd[1]);
	(void) dup (fd[1]);
	(void) close (fd[1]);
	(void) close (fd[0]);
	SIGALLOWALL ();		/* child gets all signals unblocked */
	execvp (*command, command);
	(void) write (1, "Couldn't execute the program!\n", 30);
	_exit (-1);
    }				/* end of child code */
    (void) close (fd[1]);

    RELSESIGCHLD ();

    STATE_AND_DISPLAY (STATE_PROCESSWAIT);
    (void) ReadPipe (fd[0], display);
    (void) close (fd[0]);

    WAITCHLD (subproc_id);
    STATE_AND_DISPLAY (STATE_NORMAL);
    if (interactive)
	WindowOn (old, FALSE);
}


#define RPBUFSIZE   1000

/* ReadPipe copies input from indicated file descriptor into the current
 * buffer and returns the number of characters read.  This routine is used
 * by ExecBfp.
 */
hidden int
ReadPipe (fd, display)
int fd;
boolean display;
{
    register bufpos red = 0;
    register bufpos n;
    char            buf[RPBUFSIZE];

    if (display) {
	message (FALSE, Msg_procstart);
	DoDsp (TRUE);
    }
    while ((n = read (fd, buf, RPBUFSIZE)) != 0) {
	if (n < 0) {
	    /*InsStr (SysErrorString);*/
	    break;
	}
	(void) InsCStr (buf, (bufpos) n);
	red += n;
	if (display) {
	    message (FALSE, Msg_proccont);
	    DoDsp (TRUE);
	}
    }
    if (display)
	message (FALSE, Msg_procend);
    return (red);
}

#if	FULL_EMACS
/* FilterThroughp pass the region starting at dot and extending for n
 * characters through the command.  The old contents of the region is left in
 * the kill buffer.
 */
FilterThroughp (n, command)
bufpos          n;
char          **command;
{
    char           *mktemp ();
    char            tempfile[PATHLEN + 1];
    register BUFFER *old = bf_cur;
    register BUFFER *kill = DelToBuf (n, 0, TRUE, KILL_BUFFER_NAME);

    if (kill)
	kill->b_mode.md_NeedsCheckpointing = FALSE;
    Strcpy (tempfile, "/tmp/emacsXXXXXX");
    (void) mktemp (tempfile);
    (void) SetBfn (KILL_BUFFER_NAME);
    (void) WriteFile (tempfile, 0);
    (void) chmod (tempfile, 0600);
    SetBfp (old);
    ExecBfp (bf_cur->b_name, FALSE, tempfile, FALSE, command);
    (void) unlink (tempfile);
}

#endif /* FULL_EMACS */



/********************************************************************
 * The filter-through-region commands.
 ********************************************************************
 *
 * filter-region
 * fast-filter-region
 */

#if FULL_EMACS

/* filter-region
 *
 */
hidden WiredFunction
WFilterRegion ()
{
    if (bf_cur->b_mark == NULLMARKER)
	error (Err_nomark);
    else {
	char           *com[4], cmdsave[MAXSHCOMLEN+1];
	char	       *s;
	extern char    *NonIntShellName (), *NonIntShellOpts ();

	if (s = getstr (FALSE, ": filter-region (through command) ")) {
	    Strncpy (cmdsave, s, MAXSHCOMLEN);
	    cmdsave[MAXSHCOMLEN] = '\0';

	    com[0] = NonIntShellName ();
	    com[1] = NonIntShellOpts ();
	    com[2] = cmdsave;
	    com[3] = NULL;
	    FilterThroughp ((bufpos) (ToMark (bf_cur->b_mark) - dot), com);
	}
    }
    return (0);
}


/* fast-filter-region
 *
 */
hidden WiredFunction
WFastFilterRegion ()
{
    register char  *s;

    if (bf_cur->b_mark == NULLMARKER) {
	error (Err_nomark);
	return (0);
    }
    if (s = getstr (FALSE, ": fast-filter-region (through command) ")) {
	char            saveit[MAXSHCOMLEN + 1];
	char           *args[MAXCOMWORDS + 1];
	register char **p = args;

	Strncpy (saveit, s, MAXSHCOMLEN);
	s = saveit;
	*p++ = s;
	while (*s)
	    if (isspace (*s++)) {
		s[-1] = '\0';
		while (isspace (*s))
		    s++;
		if (*s == '\0')
		    break;
		*p++ = s;
	    }
	*p++ = 0;
	FilterThroughp ((bufpos) (ToMark (bf_cur->b_mark) - dot), args);
    }
    return (0);
}

#endif	/* FULL_EMACS */





/***********************************************************************
 * Escapes to the shell
 ***********************************************************************
 *
 * WReturnToShell	does PauseEmacs if supported, otherwise WPushToShell
 * WPushToShell
 * WPauseEmacs
 */

/* push-to-shell starts a shell as a subprocess and waits for it to terminate.
 */
hidden WiredFunction
WPushToShell ()
{
    extern char    *IntShellName (), *IntShellOpts ();
    register char  *sh = IntShellName ();

    SIGTYPE         (*prevHUP) ();  /* SIGTYPE defined in SysSignal.h */
    SIGTYPE         (*prevINT) ();
    SIGTYPE         (*prevQUIT) ();

    /* Prepend '[emacs] ' to existing PS1 (if any).  This is a crock, and
     * should be replaced by a more general mechanism.  A better way would be
     * to pass an agreed-upon environment variable, which would only be
     * defined in shells run under Emacs, and let the user check it in their
     * .profile (or equivalent) and do whatever should be done specially.
     * This requires users to change their .profile.  Another way might be to
     * force the shell to read commands from some file, but again this
     * requires the user to create that file.
     */
#   if HAS_PUTENV
    static char    *prompt;	/* checked for NULLness rather than value */
				/* initialized to NULL by ld */
    if (prompt == NULL) {
	extern char *getenv();

	prompt = getenv ("PS1");
	if (prompt == NULL)
	    prompt = getuid () ? "$ " : "# ";
    }
#   endif /* HAS_PUTENV */

    if (!curTrm)	    /* if session is detached */
	return (0);

#if KBDTTYPAUSE
    {
	if (!TTkbdIsTty) {
	    errorstr ("Can't push to shell; keyboard is not a tty.");
	    return (0);
	}
    }
#endif

    SuspendSession (TRUE);	    /* suspend it completely; no proc input */
    SetTtyForShell (sh);
    if ((subproc_id = vfork ()) == 0) {
#	if HAS_PUTENV
	static char    buf[50];
	Sprintf (buf,"PS1=[emacs] %.40s", prompt);
	(void) putenv (buf);
#	endif
	/* we have to use write instead of stdio because stdio isn't
	   guaranteed to work right after a vfork */
 	(void) write (1, Msg_shellstart, strlen(Msg_shellstart));
 	(void) write (1, "\n", 1);
	execlp (sh, sh, IntShellOpts (), (char *) NULL);
	_exit (-1);
    }
    prevHUP = signal (SIGHUP, SIG_IGN);
    prevINT = signal (SIGINT, SIG_IGN);
    prevQUIT = signal (SIGQUIT, SIG_IGN);

    WAITCHLD (subproc_id);

    (void) signal (SIGHUP, prevHUP);
    (void) signal (SIGINT, prevINT);
    (void) signal (SIGQUIT, prevQUIT);

    UnSetTtyForShell (sh);
    ResumeSession ();
    return (0);
}

/* pause-emacs relinquishes control of the terminal to the shell
 */
hidden WiredFunction
WPauseEmacs ()
{
    if (!curTrm)	    /* if session is detached */
	return (0);

#if KBDTTYPAUSE
    {
	if (curTrm && !TTkbdIsTty) {
	    errorstr ("Can't pause session; keyboard is not a tty.");
	    return (0);
	}
    }
#endif

#ifdef SIGTSTP
#if SYS_4_1 || SYS_4_2
    if (!TtyStopWorks ()) {
	error (Err_pslinedisc);
	return (0);
    }
#endif
    SuspendSession (TRUE);	    /* suspend it completely; no proc input */
    (void) kill (0, SIGTSTP);
    ResumeSession ();
#else  /* SIGTSTP */
    error (Err_nopause);
#endif /* SIGTSTP */
    return (0);
}


/* ReturnToShell  Try to pause Emacs if possible, else push to subshell
 */
hidden WiredFunction
WReturnToShell ()
{
#ifdef SIGTSTP
    if (TtyStopWorks ()) {
	(void) WPauseEmacs ();
    } else
#endif
	(void) WPushToShell ();
    return (0);
}


/* StartSyncProcess	execute shell command in synchronous process
 */
hidden WiredFunction
WStartSyncProcess ()
{
    register char  *com;
    register char  *buf;
    char            comstr[MAXSHCOMLEN + 1];

    com = getstr (FALSE, ": start-sync-process (command) ");
    if (STRNULL (com)) {
	error (Err_nocommand);
	return (0);
    }
    Strncpy (comstr, com, MAXSHCOMLEN);
    buf = getstr (FALSE, ":_output to buffer ");
    if (buf == NULL)	    /* note: buf still points at getstr's static! */
	return (0);
    if (!*buf)			/* if defaulted */
	buf = NULL;
    {
	extern char	   *NonIntShellName (), *NonIntShellOpts ();
	char		   *command[4];

	command[0] = NonIntShellName ();
	command[1] = NonIntShellOpts ();
	command[2] = comstr;
	command[3] = NULL;
	ExecBfp (buf, TRUE, "/dev/null", TRUE, command);
    }
    return (0);
}


visible
InitProc ()
{
#if (ASYNCPROCESSES && ASYNCSIGCHLD) || SYNCSIGCHLD
    extern          child_sig ();

    (void) sigset (SIGCHLD, child_sig);
#endif
}

visible
SymsOfProc ()
{
    DefOperator ("pause-emacs",		WPauseEmacs);
#if	FULL_EMACS
    DefOperator ("start-sync-process",	WStartSyncProcess);
    DefOperator ("fast-filter-region",	WFastFilterRegion);
    DefOperator ("filter-region",	WFilterRegion);
    DefOperator ("return-to-shell",	WReturnToShell);
    DefOperator ("push-to-shell",	WPushToShell);
#endif	/* FULL_EMACS */
}
