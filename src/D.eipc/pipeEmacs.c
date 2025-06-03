/* pipeEmacs.c	Emacs side of EIPC using named pipes (FIFOs)
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 * This module implements the listener-half of the raw EIPC mechanism that
 * uses named pipes (FIFOS) on System V.
 * 
 * NOTE:  This is unfinished in X2.20.  It has been roughly reorganized, but
 * still needs to be taught about the new channel mechanism.  It should
 * present the same interface to the channel mechanism as does bsdEmacs.c.  In
 * particular,
 * 
 *	- there may now be more than one EIPC listener channel.
 * 
 *	- The listener Read method is invoked when select indicates available
 *	  input on the pipe.
 * 
 *	- This will probably have to be tied intimately to pipechan.c
 *	  because it uses the procin and procout arrays directly.  The
 *	  listener channel interface could stand to be reworked...
 *
 * This used to work roughly as follows:
 * 
 *	Upon startup, Emacs creates two named pipes named
 *	"/tmp/<tty>_{in,out}" which were accessible by client programs.
 *
 *	When a client opens the pipe and writes something to it, Emacs
 *	opens a new channel on the pipes and deletes the external links to
 *	the pipes so that nobody else can open them.  Thus, the pipes that
 *	formerly were the listener have become the data streams for the
 *	channel.  Then it creates new listener fifos with the same names as
 *	before, so that another client can open them on the same "address".
 *	
 */
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "Chan.h"
#include "eipc.h"

#if	EIPC && PIPEconnect		/* the entire file!!! */
#include "SysError.h"
#include "SysTypes.h"
#include "portfile.h"

#include "SysSignal.h"


#define	    MAXPIPENAMELEN  50
#define	    MAXCHAN	    7

extern int	procout[MAXCHAN];
extern int	procin[MAXCHAN];

hidden char     pipe_in_file[MAXPIPENAMELEN];	/* Name of pipe input file */
hidden char     pipe_out_file[MAXPIPENAMELEN];	/* Name of pipe output file */
hidden char     hidden_file[MAXPIPENAMELEN];	/* Name of the hidden file */
hidden int      out_pipe;			/* Named pipe file des */


hidden
make_named_pipes (tname)
char *tname;
{
    Sprintf (pipe_in_file, "/tmp/%.*s_in", MAXPIPENAMELEN, tname);
    Sprintf (pipe_out_file, "/tmp/%.*s_out", MAXPIPENAMELEN, tname);

    (void) unlink (pipe_in_file);
    (void) unlink (pipe_out_file);
    if (mknod (pipe_in_file, 0010666, 0) != SUCCEED)
	message ("Can't create input EIPC pipe.");
    if (mknod (pipe_out_file, 0010666, 0) != SUCCEED)
	message ("Can't create output EIPC pipe.");
}


/* AcceptEIPCConnection is invoked when input becomes available on our input
 * pipe (as reported by select or by polling the pipe [System V]).  Looks to
 * see if someone has said something to our named pipe.  If so, start a
 * channel on it handle it.
 */
hidden
AcceptEIPCConnection ()
{
    if (!EnableEIPC || !sflag)
	return;
    out_pipe = open (pipe_out_file, O_WRONLY | O_NDELAY);
    if (out_pipe >= 0) {
	    register int    index = PipeOpen ();
	    StreamPair sp;

	    HOLDSIGCHLD ();
	    (void) unlink (pipe_out_file);
	    if ((procout[index] = open (pipe_in_file, O_RDONLY | O_NDELAY)) < 0) {
		errorstr ("Error opening EIPC input pipe");
		return (FAIL);
	    }
	    unlink (pipe_in_file);
	    procin[index] = out_pipe;
	    make_named_pipes ();
	    RELSESIGCHLD ();

	    sp.sp_inStream = procout[index];
	    sp.sp_outStream = procin[index];
	    sp.sp_ChanIndex = index;

#	    define PIPENAME "/0"
	    return ( ChanStartEIPC (PIPENAME, &sp) );
    }
}


/* EIPCStartListener creates the two named pipes that will be used for
 * pipeconnect.
 */
hidden
EIPCStartListener (sessionName)
char *sessionName;
{
    char fullSessionName[MAXDSPLINELEN];
    SessionAddr sessionAddr;
    StreamPair sp;
    char *listenerName;

    /* sflag is FALSE if the -s flag was given on the command line.
     */
    if (!sflag)
	return;

    EmacsSessionAddress (&sessionAddr, sessionName);
    make_named_pipes (file_leaf_name (sessionAddr.ttyname));
    EmacsSessionName (fullSessionName, &sessionAddr);
/*  SuspendEIPC (NULL);*/
    if (ChanStartListener (listenerName, fullSessionName, &sp) != SUCCEED) {
/*	(void) close (listener);*/
    }
}

/* CloseEIPC is invoked just before the session exits for good.
 */
visible
CloseEIPC ()
{
    if (sflag) {
	if (*pipe_in_file)
	    unlink (pipe_in_file);
	if (*pipe_out_file)
	    unlink (pipe_out_file);
	if (*hidden_file)
	    unlink (hidden_file);
    }
}

/* SuspendEIPC temporarily shuts down the EIPC channel so that it may later be
 * revived by ResumeEIPC, which is called when the session returns to life.
 */
hidden
SuspendEIPC (ch)
Channel *ch;
{
    if (sflag) {
	*hidden_file = '/';
	(void) unlink (hidden_file);
	(void) link (pipe_out_file, hidden_file);
	(void) unlink (pipe_out_file);
	*pipe_out_file = '\0';
    }
}


/* ResumeEIPC is called when a session resumes after having been suspened.  It
 * undoes the effect of SuspendEIPC.
 */
visible
ResumeEIPC (ch)
Channel *ch;
{
    if (sflag) {
	*pipe_out_file = '/';
	(void) unlink (pipe_out_file);
	(void) link (hidden_file, pipe_out_file);
	(void) unlink (hidden_file);
	*hidden_file = '\0';
    }
}

/* ListenerDescribe returns a string describing this listener channel.
 */
hidden char *
ListenerDescribe (ch, desc)
Channel *ch;
char *desc;
{
    strcpy (desc, ch->ch_action);
    return (desc);
}

visible
ListenerChanClass (ch)
register Channel *ch;
{
    SetChanClass (ch, ch_Read,		AcceptEIPCConnection);
    SetChanClass (ch, ch_Describe,	ListenerDescribe);

    SetChanClass (ch, ch_Suspend,	SuspendEIPC);
    SetChanClass (ch, ch_Resume,	ResumeEIPC);
    SetChanClass (ch, ch_Close,		CloseEIPC);
    SetChanClass (ch, ch_OpenActive,	NoOperation);
    SetChanClass (ch, ch_OpenPassive,	NoOperation);
    SetChanClass (ch, ch_Write,		NoOperation);
    SetChanClass (ch, ch_CheckProc,	NoOperation);
    SetChanClass (ch, ch_GetEvent,	NoOperation);
    SetChanClass (ch, ch_CommandEventPending, NoOperation);
    SetChanClass (ch, ch_BufEventPending, NoOperation);
    SetChanClass (ch, ch_SetInputMode,	NoOperation);
}

/* InitEIPC initializes the Emacs half of the EIPC mechanism.  This is called
 * at the beginning of each session.
 */
visible
InitEIPC ()
{
    EIPCStartListener (DefaultListenerName);

    /* Note: hidden_file better be long enough! */
    Sprintf (hidden_file, "/tmp/Emacs-Mpx%d", getpid ());
}


#else /* EIPC && PIPEconnect */
int EIPCchan_dummy;		/* to keep symbol table from being empty */
#endif /* EIPC && PIPEconnect */
