/* mpxchan.c	asynchronous process communication using mpx files
 *
 * THIS FILE IS UNSUPPORTED AND WILL NOT WORK.  It is included only as a guide
 * for anyone who really wants to implement a channel driver for mpx files.
 * 
 * HISTORY
 *
 * Original code (c) 1981 Carl Ebeling
 *
 * A tremendous number of changes by Chris Torek of Umcp-Cs
 *
 * Still more changes by Spencer Thomas of Utah-Cs
 *
 */


#include "config.h"
#include "defs.h"
#include "messages.h"
#include "Chan.h"

#if	MPXcode && ASYNCPROCESSES	/* the entire file!!! */

#include <wait.h>
#include <sys/types.h>

#include "SysError.h"
#include "SysSignal.h"
#include "SysTty.h"
#include "event.h"	    /* for TTinStream */

#include "buffer.h"

#include "exob.h"


typedef unsigned short index_t;	    /* should match <sys/mx.h> */


extern SysIntVar    PopUpEIPC;		    /* all these from proc.c */
extern SysIntVar    EnableEIPC;
extern struct exob   *EIPCFilter;		    /* proc.c */
extern struct exob   *EIPCSentinel;

static          kbd_fd;		/* keyboard file descriptor, from extract() */

/* ioans_rec is a structure used to return the IOANS message to a sender 
   process. The structure is initialized in InitChan() by gtty on the 
   terminal. */

static struct w_msg {
    short           code;
    struct sgttyb   sgtty_ans;
}               ioans_rec;

static struct wh ioans;			/* The record actually used to send
					   IOANS_REC */
static struct sgttyb standard_ans;	/* A vanilla terminal */
static int      other_ans;		/* For other ioctl answer value(s) */
static short    short_ans;		/* For answers that need a short */
static struct tchars special_ans;	/* More vanilla */
static int      lget_ans;		/* For TIOCLGET */
static struct ltchars ltc_ans;		/* ltchars answer val */

#define	    MAXMPXNAMELEN  50
static char     mpx_filename[MAXMPXNAMELEN];	/* Name of Multiplexed file */

static int      mpx_fd;			/* Multiplexed file */
static char     stdin_buf[BUFSIZ];	/* used to buffer stdin chars */

/* mpx_msg is the structure of a mpx control message read from the mpx file
 */
typedef struct mpx_msg {
    short           mpx_code, mpx_arg;
    struct sgttyb   mpx_ioctl;
};


/* Set ioans_rec.sgtty_ans */
#define setans(src,size)    (Bcopy(src, (char *)&ioans_rec.sgtty_ans, size))


/* Standard input is buffered using a channel described by stdin_chan.
 */
Channel	stdin_chan;

#define mpxin	(&stdin_chan)


/* SysCreateProcess start up a subprocess with its standard input and output
 * connected to a channel on the mpx file.  Also set its process group so we
 * can kill it and set up its process block.
 */
visible int
SysCreateProcess (p, command)
register Channel *p;
register char  *command;
{
    register index_t channel;
    register int    newfd;
    register int    pid;

    if ((channel = chan (mpx_fd)) == (index_t) -1) {

	Sprintf (Err_buf, Err[Err_cantconnsub],
	       (errno > 0 && errno <= sys_nerr) ? sys_errlist[errno] : "?");
	error (Err_see_errbuf);
	return (-1);
    }
    newfd = extract (channel, mpx_fd);

    sighold (SIGCHLD);
    (void) ioctl (newfd, FIOCLEX, (char *) NULL);
    if ((pid = vfork ()) < 0) {
	error (Err_forkfailed);
	detach (channel, mpx_fd);
	(void) close (newfd);
	return (-1);
    }
    if (pid == 0) {
	extern char    *NonIntShellName (), *NonIntShellOpts ();
	register char  *sh = NonIntShellName ();

	DEBUG3 ("Creating pid %d on index %d\n", getpid (), channel);
	sigrelse (SIGCHLD);
	(void) setpgrp (0, getpid ());
	sigsys (SIGINT, SIG_DFL);
	sigsys (SIGQUIT, SIG_DFL);
	(void) dup2 (newfd, 0);
	(void) dup2 (newfd, 1);
	(void) dup2 (newfd, 2);
	execlp (sh, sh, NonIntShellOpts (), command, (char *) NULL);
	(void) write (1, "Couldn't exec shell\"", 21);
	(void) write (1, sh, strlen (sh));
	(void) write (1, "\"\n", 2);
	_exit (1);
	/*NOTREACHED*/
    }
    (void) close (newfd);

    p->ch_pid		= pid;
    p->ch_gid		= pid;
    p->ch_inStream	= channel;
    p->ch_outStream	= channel;
    p->ch_ChanIndex	= channel;

    return (0);
}



/* ChanFromName looks through channel blocks to find the matching the channel
 * index.  There should probably be a short vector crossreferencing channel to
 * process so these look-ups are not quite so stupid (ce)
 */
hidden Channel *
ChanFromName (index)
register index_t index;
{
    register Channel *p;

    if (index == mpxin->ch_inStream)
	return (mpxin);
    for (p = channelList; p != NULL; p = p->next_channel)
	if (index == p->ch_inStream)
	    return (&p);
    return (NULL);
}


/* index_to_channel
   finds the corresponding process for a pointer to a channel block. */

hidden Channel *
index_to_channel (index)
register index_t index;
{
    register Channel *p;

    if (index == mpxin->ch_inStream)
	return (NULL);
    for (p = channelList; p != NULL; p = p->next_channel) {
	if (!IsChanActive (p))
	    continue;
	if (p->ch_inStream == index)
	    break;
    }
    return (p);
}



/* fill_chan
 *
 * This corresponds to the filbuf routine used by getchar.  This handles all 
 * the input from the mpx file.  Input coming from the terminal is sent back
 * to getchar() in the same manner as filbuf.  Control messages are sent to
 * Take_msg for interpretation.  Normal input from other channels is routed
 * to the correct buffer.
 */

static int      mpx_count;	/* number of unprocessed characters in buffer */
static struct rh *MXP;		/* pointer into buffer of records */

/* under MPXcode, mpx->ch_inputCount sometimes becomes negative. */

/*ARGSUSED*/
visible int
fill_chan (CheckKbd, alrmtime)
boolean CheckKbd;
int alrmtime;
{
    register struct mpx_msg *msg;
    register int    record_size, msg_length;
    register Channel *chan;

readloop:

/* Temporary hack until unblocking is fixed up: retry pending output whenever
   anything is read. */
    {
	register Channel *p;

#define pcount	p->ch_outputCount
#define	pccount	p->ch_outputControl

	for (p = channelList; p != NULL; p = p->next_channel)
	    if (IsChanActive (p) && (pcount || pccount))
		send_chan (p);
#undef pcount
#undef pccount
    }
    if (mpx_count == 0) {
	if (alrmtime > 0) {
	    alarm ((unsigned) alrmtime);
	    (void) sigset (SIGALRM, EchoThem);
	}
	mpx_count = read (mpx_fd, KBDinputBuffer, BUFSIZ);
	alarm (0);
	if (mpx_count <= 0)
	    return (EOF);
	MXP = (struct rh *) KBDinputBuffer;
    }
    while (mpx_count > 0) {
	register int    count;
	register char  *text;

	/* Figure out the total size of the record, then if it's a special
	   mpx file message, do whatever special stuff is required. */
	record_size = (MXP->count + MXP->ccount + 7) & 0xFFFE;
	if (MXP->count == 0) {	/* process a mpx channel record msg */
	    msg = (struct mpx_msg *) (MXP + 1);
	    while (MXP->ccount > 0) {
		msg_length = Take_msg (msg, MXP->index);
		msg = (struct mpx_msg *) ((int) msg + msg_length);
		MXP->ccount -= msg_length;
	    }
	    mpx_count -= record_size;
	    MXP = (struct rh *) ((int) MXP + record_size);
	    continue;
	}
	/* Not a special message; must be text for us.  Find the channel to
	   which it belongs, then take the appropriate actions. */
	if ((chan = ChanFromName (MXP->index)) == NULL) {
	    error (Err_illchanidx);
	    return (EOF);	/* DANGER - THIS EXITS */
	}
	count = MXP->count;
	text = (char *) (MXP + 1);
	if (chan == mpxin) {	/* needs special treatment */
	    if (chan->ch_inputCount <= 0) {
		chan->ch_inputPointer = stdin_buf;
		Bcopy (text, stdin_buf, count);
		chan->ch_inputCount = count;
	    } else {
		register int    used;

		used = chan->ch_inputCount +
				(chan->ch_inputPointer - stdin_buf);
		if (count + used >= BUFSIZ)
		    count = BUFSIZ - used;
		if (count) {
		    Bcopy (text, chan->ch_inputPointer + chan->ch_inputCount,
			    count);
		    chan->ch_inputCount += count;
		}
	    }
	} else {
	    chan->ch_inputPointer = text;
	    chan->ch_inputCount = count;
	}
	mpx_count -= record_size;
	MXP = (struct rh *) ((int) MXP + record_size);

	/* input from TTY comes through the distinguished channel block */
	if (chan == mpxin) {
	    if (child_changed) {/* need to do this here, too */
		change_msgs ();
		child_changed = 0;
	    }
	    mpxin->ch_inputCount--;
	    return (*mpxin->ch_inputPointer++ & 0377);
	}
	ChanStuffBuffer (chan);
    }
    CheckChangeMsgs (TRUE);
    if (chan || mpx_count != 0)
	goto readloop;
    return (0);
}



/* Take_msg	take a channel message and do the right thing with it:
 *	IOCTL -> return appropriate IOANS
 *	EOT   -> ignore (spurious & bogus EOT's seem to thrive !!)
 *	CLOSE -> close the channel
 *	anything else -> print msg and ignore
 */

hidden int
Take_msg (msg, index)
register struct mpx_msg *msg;
register index_t index;
{
    extern          mpx_fd;
    register Channel *p;

    switch (msg->mpx_code & 0377) {
    case M_IOCTL:
	ioans.index = index;
	ioans_rec.sgtty_ans =
	    msg->mpx_ioctl;	/* init answer, in case we send back less
				   than sizeof(struct sgttyb) */
	switch (msg->mpx_arg) {
	default:		/* ignore most ioctls */
	    break;
	case TIOCGETD:		/* Get line discipline, give NTTYDISC */
	    other_ans = NTTYDISC;
	    setans (&other_ans, sizeof (int));
	    break;
	case TIOCGETP:		/* Give vanilla terminal description */
	    ioans_rec.sgtty_ans = standard_ans;
	    break;
	case TIOCSTI:		/* Simulate Terminal Input */
	    /* this one should eventually be fixed, for ucbmail */
	    break;
	case TIOCGPGRP:	/* Get process group */
	    p = index_to_channel (index);
	    if (p) {
		DEBUG2 ("GPGRP returning %d\n", p->ch_gid);
		short_ans = p->ch_gid;
	    } else
		short_ans = -1;
	    setans (&short_ans, sizeof (short));
	    break;
	case TIOCSPGRP:	/* Set process group */
#if	DBG_ASYNC
	    if (index == mpxin->ch_inStream) {
		DEBUG ("somethin' funny here\n");
		return 4 + sizeof (struct sgttyb);
	    }
#endif
	    p = index_to_channel (index);
	    if (p) {
		short           t;

		sighold (SIGCHLD);
		t = *((short *) (&msg->mpx_ioctl));	/* kludge! */
		if (getpgrp (t) < 0) {	/* kludge some more */
/* Believe it or not, the above test is necessary or the cshell gets very
   confused on interrupts. */
		    DEBUG3 ("SPGRP on chan %d, to %d FAILED\n", index, t);
		    short_ans = -1;
		} else {
		    p->ch_gid = t;
		    DEBUG3 ("SPGRP on chan %d, to %d\n", index, t);
		    short_ans = t;
		}
		sigrelse (SIGCHLD);
	    } else
		short_ans = -1;
	    setans (&short_ans, sizeof (short));
	    break;
	case TIOCGETC:		/* Get special chars */
	    setans (&special_ans, sizeof (struct tchars));
	    break;
	case TIOCLGET:		/* Get local mode word */
	    setans (&lget_ans, sizeof (int));
	    break;
	case TIOCGLTC:		/* Get ltchars */
	    setans (&ltc_ans, sizeof (struct ltchars));
	    break;
	}
	if (write (mpx_fd, &ioans, sizeof (ioans)) != sizeof (ioans))
	    error (Err_mchan2);
	return (4 + sizeof (struct sgttyb));

	/* We get a WATCH message when someone opens our multiplexed file. If
	   we do an attach then they can connect. */
    case M_WATCH:
	DEBUG2 ("Watch: %d\n", index);
	if (sflag && EnableEIPC &&
	    BuildEIPCbuf (msg->mpx_arg, index) == 0)
	    attach (index, mpx_fd);	/* Let him open */
	else
	    detach (index, mpx_fd);	/* Don't allow open */
	return (4);

    case M_UBLK:
	if ((p = index_to_channel (index)) == NULL) {
	    DEBUG5 ("%d: Msg code:%d, arg:%d, index:%d\n",
		  err_id, msg->mpx_code, msg->mpx_arg, index);
	    return (4);
	}
/*	message ("Unblocking"); */
	send_chan (&p);
	return (4);

    case M_EOT:
	/* if (index != mpxin->ch_inStream) (void) fprintf(err_file, "%d: Msg
	   code:%d, arg:%d, index:%d\n", err_id, msg->mpx_code, msg->mpx_arg,
	   index); */
	return (4);		/* ignore ! */
    case M_CLOSE:
	DEBUG2 ("Close: %d\n", index);
	detach (index, mpx_fd);	/* reuse channel */
	{
	    register Channel *p = index_to_channel (index);

	    if (p) {
		p->ch_flag = EXITED | CHANGED;
		p->ch_reason = 0;
		child_changed = TRUE;
	    }
	}
	return (4);
    case M_SIG:
	DEBUG2 ("SIG: %d\n", index);
	return (4);
    case M_BLK:
	DEBUG2 ("Blocking: %d\n", index);
	return (4);
    case M_OPEN:
	DEBUG2 ("Opening: %d\n", index);
	return (4);
    default:
	DEBUG5 ("%d: Msg code:%d, arg:%d, index:%d\n",
	      err_id, msg->mpx_code, msg->mpx_arg, index);

	return (4);
    }
}


/* send_chan send any pending output as indicated in the process block to the
 * appropriate channel.
 */
visible
send_chan (chan)
register Channel *chan;
{
    register struct wh *output;

    output = &chan->ch_outrec;
    if (output->count == 0 && output->ccount == 0) {
	/* error (Err_noprocout); */
	return;			/* No output to be done */
    }
    if (write (mpx_fd, output, sizeof *output) != sizeof *output)
	 /* message ("Blocking") */ ;
    else {
	output->count = 0;
	output->ccount = 0;
    }
    return;
}


/* ChanKillAll kills off all active processes:  done only to exit when user
 * really insists
 */
visible
ChanKillAll ()
{
    register Channel *p;

    for (p = channelList; p != NULL; p = p->next_channel) {
	if (IsChanActive (p)) {
	    if (p->ch_gid != -1)
		(void) killpg (p->ch_gid, SIGKILL);
	    if (p->ch_pid != -1)
		(void) killpg (p->ch_pid, SIGKILL);
	}
    }
    detach (mpxin->ch_inStream, mpx_fd);
}



/* BuildEIPCbuf creates the EIPC channel buffer and calls ChanStartEIPC
 * (proc.c) to set it up as a fake async process.  It is invoked by Take_msg
 * in response to a foreign process opening an EIPC connection (through our
 * mpx file).
 */
hidden int
BuildEIPCbuf (uid, index)
register index_t index;
{
    static char     mpxname[40];

    Sprintf (mpxname, "localhost/%d", uid);
    return ( ChanStartEIPC (mpxname, index) );
}


/* sig_channel sends an signal to the specified process group.  Goes to
   leader (process which started whole mess) iff "leader". */
visible int
sig_channel (signal, leader)
register int    leader;
{
    register Channel *process;

    if ((process = PromptExistingChan (":_channel ")) == NULL) {
	error (Err_notaprocess);
	return (0);
    }
/* We must update the process flag explicitly in the case of continuing a 
   process since no signal will come back */

    if (signal == SIGCONT) {
	sighold (SIGCHLD);
	process->ch_flag = (process->p_flag & ~STOPPED) | RUNNING | CHANGED;
	child_changed++;
	sigrelse (SIGCHLD);
    }
    DEBUG5 ("Sending signal %d to proc (%d, %d), leader=%d\n",
	  signal, process->ch_pid, process->ch_gid, leader);
    leader = leader ? process->ch_pid : process->ch_gid;
    if (leader != -1)
	(void) killpg (leader, signal);
    return (0);
}


visible int
EOTProcess ()
{
    register Channel *process;
    struct {
	short           code, arg;
    }               EOT_msg;
    register struct wh *output;

    if ((process = PromptExistingChan (":_channel ")) == NULL) {
	error (Err_notaprocess);
	return (0);
    }
    output = &process->ch_outrec;
    if (output->count || output->ccount)
	error (Err_mchan6);

    output->index = process->ch_inStream;
    output->count = 0;
    output->ccount = sizeof (EOT_msg);
    output->data = (char *) &EOT_msg;
    EOT_msg.code = M_EOT;
    send_chan (&process);
    return (0);
}


visible char *
SysDescSysProc (leader)
{
    register int    pid;
    register Channel *process;
    register char  *p_name = getstr (FALSE, "Process name: ");

    if ((process = ChanFromName (p_name)) == NULL)
	pid = 0;
    else
	pid = leader ? process->ch_pid : process->ch_gid;
    SetResultInteger (pid);
    return (0);
}


/***********  Initialization, pause, resumption and shutdown  ************/

/* SuspendChan prepares the input subsystem for a pause or shutdown.
 */
visible
SuspendChan ()
{
    /*
     * The primary work we have to do is to make sure that the current
     * value of TTinStream will not be re-used as the keyboard input
     * descriptor upon resumption.  This is necessary because the terminal
     * driver may use a different descriptor for this purpose upon
     * resumption.
     */
}

/* ResumeChan (Re)initialize input subsystem at startup time or after a pause.
 * Called from ResumeDsp.
 */
visible
ResumeChan ()
{
    /*
     * Arrange to accept keyboard input.
     */
}

static char     tempname[50];

/* InitChan initializes things on the multiplexed file.  This involves
   connecting the standard input to a channel on the mpx file. */
visible
InitChan ()
{
    /* We will make children think they have a vanilla terminal */
    ioans_rec.code = M_IOANS;
    ioans.ccount = sizeof (ioans_rec);
    ioans.data = (char *) &ioans_rec;
    (void) ioctl (TTinStream, TIOCGETP, (char *) &standard_ans);/* Set up GETP */
    (void) ioctl (TTinStream, TIOCGETC, (char *) &special_ans); /* Set up GETC */
    (void) ioctl (TTinStream, TIOCLGET, (char *) &lget_ans);    /* Set up LGET */
#ifdef TIOCGLTC
    (void) ioctl (TTinStream, TIOCGLTC, (char *) &ltc_ans);     /* Set up GLTC */
#endif

    /* Open the multiplexed file with a file name so that it can be shared
       from the outside */

    if (sflag) {
	Sprintf (mpx_filename, "/tmp/dev_%.*s", sizeof mpx_filename,
			file_leaf_name (TTYdeviceName));
	*mpx_filename = 0;
/* Note: tempname better be long enough! */
	Sprintf (tempname, "/tmp/Emacs-Mpx%d", getpid ());
	unlink (tempname);	/* Remove the file first */
    }
    if ((mpx_fd = mpx (sflag ? tempname : 0, 0666)) < 0)
	quit (1, "Can't open mpx file.\n");
    (void) ioctl (mpx_fd, FIOCLEX, (char *) NULL);
    if (sflag)
	chmod (tempname, 0666);
    (void) ioctl (mpx_fd, MXNBLK, (char *) NULL); /* use non-blocking mode */

    mpxin->ch_inStream = chan (mpx_fd);
    if (mpxin->ch_inStream == (index_t) -1)
	quit (1, "Couldn't get a channel to mpx file\n");
    kbd_fd = extract (mpxin->ch_inStream, mpx_fd);
    if (kbd_fd < 0)
	quit (1, "Couldn't get a file descriptor to mpxin\n");
    (void) ioctl (kbd_fd, FIOCLEX, (char *) NULL);
    mpxin->ch_inputPointer = NULL;
    mpxin->ch_inputCount = 0;
}


visible
KillEIPC ()
{
    if (sflag) {
	if (*mpx_filename)
	    unlink (mpx_filename);
	if (*tempname)
	    unlink (tempname);
    }
}

visible
SuspendEIPC ()
{
    if (sflag) {		/* must save mpx file... */
	*tempname = '/';
	(void) unlink (tempname);
	(void) link (mpx_filename, tempname);
	(void) unlink (mpx_filename);
	*mpx_filename = 0;
    }
    (void) close (kbd_fd);
    detach (mpxin->ch_inStream, mpx_fd);	/* dis-connect() tty */
    mpxin->ch_inStream = chan (mpx_fd);
    if (mpxin->ch_inStream == (index_t) -1)
	quit (1, "Couldn't recreate a channel for mpxin\n");
    kbd_fd = extract (mpxin->ch_inStream, mpx_fd);
    if (kbd_fd < 0)
	quit (1, "Couldn't get a file descriptor to mpxin\n");
    (void) ioctl (kbd_fd, FIOCLEX, (char *) NULL);
    mpxin->ch_inputPointer = NULL;
    mpxin->ch_inputCount = 0;
}

visible
ResumeEIPC ()
{
    if (sflag) {
	*mpx_filename = '/';
	(void) unlink (mpx_filename);
	(void) link (tempname, mpx_filename);
	(void) unlink (tempname);
	*tempname = 0;
    }
    connect (TTinStream, kbd_fd, 0);
}

visible
InitEIPC ()
{
    /* nothing to do */
}

#else	/* MPXcode && ASYNCPROCESSES */

#   ifndef lint
int             MPXdummy;	/* to keep symbol table from being empty */
#   endif

#endif	/* MPXcode && ASYNCPROCESSES */


