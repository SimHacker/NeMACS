#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <sys/file.h>
#include <sys/time.h>
#include <signal.h>
#include <errno.h>
#include <stdio.h>

/*
 * All command macros, and structures are defined
 * in the following.
 */
#include "daemon.h"

#if OVERFLOWPROTECT
static TABENT *EmacsTable ; /* [ MAXDETSES ]; */
#else
static TABENT EmacsTable[ MAXDETSES];
#endif
static int    EmacsTableSize;
static int    debug = 0;
       FILE  *infofp;
static int    MaximumDetachedSessions = MAXDETSES;


/*
 * GetEnt - return a "first similiar" session to
 * the entry passed in. This will return the first tabent
 * that matches all of the non-null fields *after* the
 * passed in number.
 */
TABENT *
GetEnt (mstruct)
TABENT	  * mstruct;
{
    register i;
    int	     flag;

    for (i = mstruct->u_data[0]; i < MaximumDetachedSessions; i++) {
	flag = TRUE; /* found it */

	if ( strlen(mstruct->u_name) ) /* not 0 */
	    flag &= !strcmp(mstruct->u_name, EmacsTable[i].u_name);

	if ( strlen(mstruct->u_host) )
	    flag &= !strcmp(mstruct->u_host, EmacsTable[i].u_host);

	if ( strlen(mstruct->u_ttyn) )
	    flag &= !strcmp(mstruct->u_ttyn, EmacsTable[i].u_ttyn);

	if ( mstruct->u_eipd[0] != 0)
	    flag &= (mstruct->u_eipd[0] == EmacsTable[i].u_eipd[0]);

	if ( flag ) {
	    EmacsTable[i].u_data[0] = i;
	    return ( (TABENT *)&(EmacsTable[i]) );
	}
    }
    return ( (TABENT *) NULL);  /* utter failure */
}

/*
 * PutEnt - put a new entry at the first empty slot
 * found in the EmacsTable.
 */
TABENT *
PutEnt (newent)
TABENT * newent;
{
    register i;
    TABENT   zerot;
    static   int resized = 0;
    char     tbuf[50];

#if OVERFLOWPROTECT
    if (EmacsTableSize == MaximumDetachedSessions) {
	int oresized = (resized)?(resized):(1);
	TABENT *tmp;

	logerr (DBG2, ADVISORY, "[ERROR: EmacsTable FULL. Resizing]");
	logerr (DBG2, ADVISORY, "[Please recompile and make table larger]");

	if (resized > 0) {
	    resized ++;
	    tmp = (TABENT *)realloc (EmacsTable,
			   MAXDETSES * sizeof(TABENT) * resized);
	} else {
	    resized = 2;
	    tmp = (TABENT *)malloc ( MAXDETSES * sizeof(TABENT) * resized );
	}
	sprintf(tbuf,"[Resized to %d * MAXDETSES * sizeof(TABENT)]\n",
			resized);
	logerr (DBG2, ADVISORY, tbuf);
	
	if (!tmp) {
	    logerr (DBG0, ADVISORY, "[!! Resize FAILED. Dropping user]");
	    return (TABENT *)NULL;
	}

	bcopy (EmacsTable, tmp, oresized * MAXDETSES * sizeof(TABENT));
	EmacsTable = tmp;
	MaximumDetachedSessions = resized * MAXDETSES;
    }
#else
    if (EmacsTableSize == MaximumDetachedSessions) {
	sprintf(tbuf, "[!!OVERFLOW!! Dropping \"%s\"]", newent->u_name);
	logerr (DBG0, ADVISORY, tbuf);
	return (TABENT *)NULL;
    }
#endif
    
    bzero (&zerot, sizeof (TABENT));  /* null entry for comparing */
    i = 0;

    /* Find next completely NULL table entry */
    while ( bcmp (&zerot, &(EmacsTable[i]), sizeof (TABENT))
	    && i < MaximumDetachedSessions )
		i++;

    bcopy ( newent, &(EmacsTable[i]), sizeof (TABENT));

    if (debug) {
	sprintf(tbuf,"New Entry @ index $d -> TableSize = %d",
		    i, EmacsTableSize + 1);
	logerr (DBG1, ADVISORY, tbuf);
    }

    EmacsTableSize ++;
}

/*
 * RemoveEnt - remove an existing entry by trashing
 * it with 0's
 */
void
RemoveEnt ( trptr )
TABENT * trptr;
{
    bzero (trptr, sizeof(TABENT));

    EmacsTableSize --;
}

/*
 * SendEnt - (val, ent, chan) send entry "ent" over
 * channel "chan". This is entry # "val"
 */
void
SendEnt (ent, chan)
TABENT *ent;
int chan;
{
    TABENT nullent;

    bzero (&nullent, sizeof(TABENT));

    if (ent == (TABENT *)NULL) ent = &nullent;
    
rewrite:
    if (sizeof(TABENT) != write(chan, ent,  sizeof(TABENT))) {
	if ( errno == EINTR )
	    goto rewrite;
	logerr (DBG3, ADVISORY, "write failure to client #2");
    }
}

/*
 * logerr - log an error appropriately for the
 * flag.
 */
void
logerr (lvl, flag, mssg)
int	lvl;
int	flag;
char   *mssg;
{
    if (lvl <= debug) {
	fprintf (infofp,
	    "%s: %s\n",
	    ((flag==ADVISORY)?("Mssg"):("Error")),
	    mssg);
	fflush(infofp);
    }

    if (flag == FATALERROR) {
	fclose (infofp);
	exit (1);
    }
}

/*
 * IgnoreSignal - this routine used for the signals
 */
int *
IgnoreSignal(sig, code, scp)
int sig, code;
struct sigcontext * scp;
{
    char tbuf[50];

    sprintf (tbuf, "\nSignal %d (%s/code=%d) caught. "
		,sig
		,signam[sig]
		,code);
    logerr (DBG0, ADVISORY, tbuf);
    sprintf (tbuf, " SP@0x%x PC@0x%x PSL@0x%x",
		    scp->sc_sp,
		    scp->sc_pc,
		    scp->sc_ps);
    logerr (DBG0, ADVISORY, tbuf);
}

/*
 * PrintEnt -- print an entry to the "debugging" fp
 */
void
PrintEnt (rv)
TABENT *rv;
{

    if (!rv) {
	logerr (DBG1, ADVISORY ,"(Null TABENT)");
	return;
    }
    logerr (DBG1, ADVISORY, "TabEnt:");
    logerr (DBG1, ADVISORY, "u_name:\t%s", rv->u_name);
    logerr (DBG1, ADVISORY, "u_host:\t%s", rv->u_host);
    logerr (DBG1, ADVISORY, "u_ttyn:\t%s", rv->u_ttyn);
    logerr (DBG1, ADVISORY, "u_eipd:\t%d", rv->u_eipd[0]);
}

/*
 * dumptable -- mostly for debugging purposes,
 * but it's kinda neat anyway though. It will
 * dump the EmacsTable out to the infofp file
 * pointer.
 */
void
dumptable ()
{
    register        i;
    TABENT          zerob;
    char	    tmp[25];

    bzero(&zerob, sizeof(TABENT));

    sprintf(tmp, "\nEmacsTable (%d entries)", EmacsTableSize);
    logerr (DBG0, ADVISORY, tmp);
    for (i = 0; i < MaximumDetachedSessions; i++) {
	if (bcmp(&zerob, &(EmacsTable[i]), sizeof(TABENT))) {
	    sprintf(tmp, "@%d", i);
	    logerr (DBG0, ADVISORY, tmp);
	    sprintf(tmp, "u_name:\t%s", EmacsTable[i].u_name);
	    logerr (DBG0, ADVISORY, tmp);
	    sprintf(tmp, "u_host:\t%s", EmacsTable[i].u_host);
	    logerr (DBG0, ADVISORY, tmp);
	    sprintf(tmp, "u_ttyn:\t%s", EmacsTable[i].u_ttyn);
	    logerr (DBG0, ADVISORY, tmp);
	    sprintf(tmp, "u_eipd:\t%d", EmacsTable[i].u_eipd[0]);
	    logerr (DBG0, ADVISORY, tmp);
	}
    }
}

/*
 * zerotable -- stomp on the table with a big foot.
 * zero all the entries.
 */
void
zerotable ()
{
    register	i;

    logerr (DBG0, ADVISORY, "\nEmacsTable:: Zeroing..");
    for (i=0;i<MaximumDetachedSessions;i++)
	bzero ( &(EmacsTable[i]), sizeof(TABENT));
    EmacsTableSize = 0;
    logerr (DBG0, ADVISORY, "Done");
}

/*
 * ackback - we've received an "ACK", so "ack"
 * them back.
 */
void
ackback (sock)
int sock;
{
    TABENT x;

    x.u_comd[0] = ACKXXX;
    write (sock, &x, sizeof(TABENT));
}

/*
 * IncrementDebug - increment the debugging level.
 * called on interrupt level only.
 */
void
DebugIncrement ()
{
    char tmp[25];

    debug ++;
    sprintf(tmp,"++ New DBG level: %d", debug);
    logerr (DBG0, ADVISORY, tmp);
}

/*
 * DecrementDebug - decrement as above.
 */
void
DebugDecrement ()
{
    char tmp[25];

    debug = (debug > 0)?(debug - 1):(0);
    sprintf(tmp,"-- New DBG level: %d\n", debug);
    logerr (DBG0, ADVISORY, tmp);
}

/*
 * Main routine.
 * This will handle some especially gritty things
 * like setting up the interrupt vector (used
 * primarily for debugging) and start listening
 * on a particular socket.
 */
main (argc, argv)
int	argc;
char	*argv[];
{
    int	    sin2len;
    int	    the_socket = 0, conn_socket = 0;
    static struct sockaddr_in sin, sin2; /* DONT change the storage class */
    struct hostent *hp;
    static TABENT redent;
    TABENT *rv;
    char   genbuf[50];  /* for incoming service specification */
#ifdef DEBUG
    int	   comnd;	/* xlation for service specification  */
    FILE   *conn_fp;
    char   tmpbuf[25];
#endif
#if FORK
    int	   mpid;
#endif

#if FORK
    if ((mpid = fork())) {
	exit(0);
    }
    setpgrp (mpid, mpid); /* set to a new process group */
			  /* for safety's sake          */
#endif

#if OVERFLOWPROTECT
    EmacsTable = (TABENT *)malloc (sizeof(TABENT) * MAXDETSES);
#endif

    signal (SIGINT, IgnoreSignal);
    signal (SIGUSR1, DebugIncrement);
    signal (SIGUSR2, DebugDecrement);

    /* Process command line args */
    argc --;
    argv ++; /* skip over prog name */
    while (argc > 0) {
	while (**argv) {
	    switch (**argv) {
		case 'd':
		    debug ++;
		    break;
		case '-':
		    break;
		default:
		    fprintf(stderr,"Uknown flag \"%1s\"\n", *argv);
		    break;
	    }
	    (*argv)++;
	}
	argc --;
	argv ++;
    }
    

    /* Open up the info file. */
    /* This file is really only for debugging purposes */
    infofp = fopen (INFOFILE, "w");
    if (!infofp) {
	fprintf (stderr,"Cannot open info file \"%s\" for output\n",
		    INFOFILE);
	fprintf (stderr,"Using Stderr instead\n");
	infofp = stderr;
    }

resocket:
    if ( (the_socket = socket (AF_INET, SOCK_STREAM, 0)) < 0 ){
	if ( errno == EINTR )
	    goto resocket;
	perror ("Main socket");
	logerr (DBG0, FATALERROR, "main: socket open failure");
    }

    sin.sin_port = EMACSPORT;

rebind:
    if ( bind (the_socket, (struct sockaddr *)&sin,
	    sizeof(struct sockaddr_in)) < 0 ){
	if ( errno == EINTR )
	    goto rebind;
	perror ("Main bind");
	logerr (DBG0, FATALERROR, "main bind error");
    }

relisten:
    if ( listen (the_socket, 5) < 0) {
	if ( errno == EINTR )
	    goto relisten;
	perror ("main listen");
	logerr (DBG0, FATALERROR, "main listen error");
    }

    for (;;) {
	sin2len = sizeof (struct sockaddr_in);

reaccept:
	if ( (conn_socket = accept(the_socket, (struct sockaddr *)&sin2,
		&sin2len)) < 0){
	    if ( errno == EINTR )
		goto reaccept;
	    perror ("main accept");
	    logerr (DBG0, ERROR, "main accept error");
	}

	if (debug) {
	    hp = gethostbyaddr((char *)&(sin2.sin_addr)
			       ,sizeof(struct in_addr)
			       ,sin2.sin_family);
	    if (!hp) {
		logerr (DBG3, ADVISORY, "main gethostbyaddr (debug) error");
	    } else {
		sprintf(genbuf,  "Connected from %s\n",hp->h_name);
		logerr (DBG3, ADVISORY, genbuf);
	    }
	}

	/* Now read the structure from the net socket */
	/* conn_socket. */

#ifdef DEBUG
	conn_fp = fdopen(conn_socket, "r");

	fscanf(conn_fp, "%d%*50s", &comnd);
	logerr (DBG4, ADVISORY, "GenBuf ->\t%d",comnd);
	
	fscanf(conn_fp, "%24s", (redent.u_name));
	logerr (DBG4, ADVISORY,"Uname  ->\t%s",redent.u_name);

	fscanf(conn_fp, "%s", redent.u_host);
	logerr (DBG4, ADVISORY,"Uhost  ->\t%s",redent.u_host);

	fscanf(conn_fp, "%s", (redent.u_ttyn));
	logerr (DBG4, ADVISORY,"Uttyn  ->\t%s",redent.u_ttyn);

	fscanf(conn_fp, "%s", tmpbuf);
	sscanf(tmpbuf, "%d", redent.u_eipd);
	sprintf(tmpbuf, "Ueipd  ->\t%d", redent.u_eipd[0]);
	logerr (DBG4, ADVISORY, tmpbuf);

#else

redata: 
	if ( sizeof(TABENT) != read(conn_socket, &redent, sizeof(TABENT))) {
	    if ( errno == EINTR )
		goto redata;
	    perror ("main read on socket");
	    logerr (ADVISORY, "main read != sizeof TABENT");
	    close (conn_socket);
	    continue;
	}

#endif

    switch (redent.u_comd[0]) {
	case LOOKUP:
	    logerr (DBG4, ADVISORY,"Comnd = \"LookUp\" @ %d\n"
			,redent.u_data[0]);
	    rv = GetEnt (&redent);
	    PrintEnt (rv);
	    SendEnt (rv, conn_socket);
	    break;
	case REMOVE:
	    logerr (DBG4, ADVISORY,"Comnd = \"Remove\"\n");
	    redent.u_data[0] = 0;
	    rv = GetEnt (&redent);
	    if (rv) {
		RemoveEnt (rv);
	    }
	    break;
	case INSERT:
	    logerr (DBG4, ADVISORY,"Comnd = \"Insert\"\n");
	    PutEnt (&redent);
	    break;
	case QUITXX:
	    logerr (DBG4, ADVISORY,"Comnd = \"QuitXX\"\n");
	    close (the_socket);
	    close (conn_socket);
	    fclose (infofp);
	    logerr (DBG4, ADVISORY, "Close comnd rec'd");
	    exit (0);
	case DUMPXX:
	    dumptable();
	    break;
	case ZEROXX:
	    zerotable();
	    break;
	case ACKXXX:
	    ackback(conn_socket);
	    break;
	default:
	    logerr (DBG4, ADVISORY, "uknown command");
	    break;
    }
    
    close(conn_socket);
    }
}
