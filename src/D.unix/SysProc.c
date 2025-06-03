/* D.unix/SysProc.c	Unix asynchronous process handling
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGLOG	TRUE	/* uncomment to enable debug logging */
#include "debuglog.h"
#if DEBUGLOG
extern char *KillNames[];
#include "buffer.h"
#endif


#include "Chan.h"

#if	ASYNCPROCESSES		/* the entire file!!! */
#include "SysError.h"
#include "SysTypes.h"
#include "portfile.h"

#include "SysSignal.h"

#include "event.h"		/* for EventCode et al */

visible SysProcClass curSysProcClass;

/*******************************************************************\
*								    *
*		    Sending signals to system processes		    *
*								    *
\*******************************************************************/

/* DoKill is to work around an obscure bug (which *seems* to be in the kernel
 * but who can tell for sure??)
 */
#if HAS_KILLPG
#   define DoKill(pid,sig)	if (killpg (pid, sig)) (void) kill (pid, sig)
#else
#   define DoKill(pid,sig)	(void) kill (pid, sig)
#endif

#if SYS_V
#   define DoKillPG(pid,sig)	(void) kill (-(pid), sig)
#else
#   define DoKillPG(pid,sig)	DoKill(pid, sig)
#endif

/* SysProcKill terminates the Unix process associated with the given
 * channel, and all of the processes in its process group.
 */
hidden
SysProcKill (ch)
Channel *ch;
{
    if (ch->ch_gid != -1) {
	DoKillPG (ch->ch_gid, SIGKILL);
	DEBUG3 ("sent SIGKILL to pgrp of %s (%d)\n", ChanName (ch), ch->ch_gid);
    }
    if (ch->ch_pid != -1)
#if !SYS_V
	if (ch->ch_pid != ch->ch_gid)
#endif
	{
	    DoKill (ch->ch_pid, SIGKILL);
	    DEBUG3 ("sent SIGKILL to proc of %s (%d)\n", ChanName (ch), ch->ch_pid);
	}
}


/* SysProcSig sends an signal to the specified process group.  Goes to
 * leader (process which started whole mess) iff "leader".  Returns the event
 * code that should be raised on the channel, or EC_Null if no event should be
 * raised.  If EC_Null is returned, an event may be raised later when a change
 * in the channel's state is reported that resulted from the signal.  This
 * happens when a SIGCHLD is delivered to Emacs after it has sent a SIGTERM,
 * for instance.
 */
hidden EventCode
SysProcSig (ch, sig, leader)
register Channel *ch;
register int	sig;
register int    leader;
{
    DEBUG6 ("Trying %s to %s %s (pid %d, gid %d)\n",
	    KillNames[sig], ChanName (ch), leader ? "leader" : "",
	    ch->ch_pid, ch->ch_gid);
    leader = leader ? ch->ch_gid : ch->ch_pid;
    if (leader != -1) {
	DoKillPG (leader, sig);
	DEBUG4 ("  sent %s to %s (%d)\n", KillNames[sig], ChanName (ch), leader);
    }
    return (sig == SIGCONT ? EC_ChanResume : EC_Deferred);
}


/* SysProcDesc returns a string identifying the system process associated
 * with the given channel.
 */
hidden char *
SysProcDesc (ch, buf, leader)
Channel *ch;
char *buf;
boolean leader;
{
    Sprintf (buf, "%d '%s'", leader ? ch->ch_pid : ch->ch_gid,
		ch->ch_action);
    return (buf);
}

/* At some point, the class of sysproc, stream, and EIPC channels will be
 * selectable at run time...
 */
#if PTYcode
#   define SysProcStart	PtyStartSysProc
#endif
#if PIPEcode
#   define SysProcStart	PipeStartSysProc
#endif


InitSysProc ()
{
    extern SysProcStart ();

    SetSysProcClass (sp_StartSysProc,	SysProcStart);
    SetSysProcClass (sp_SigSysProc,	SysProcSig);
    SetSysProcClass (sp_KillSysProc,	SysProcKill);
    SetSysProcClass (sp_DescSysProc,	SysProcDesc);
}

#endif	/* ASYNCPROCESSES */
