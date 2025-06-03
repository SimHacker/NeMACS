/* DspTrm.c	display terminal control
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *
 * This module, along with display.c, implements the virtual display
 * abstraction (Dsp) presented to dispemacs.c.  display.c draws on the
 * physical screen (as presented to it by the Trm abstraction in
 * D.term/Trm.c).  dispctl.c performs management tasks such as starting,
 * suspending, and resuming operation of the Dsp "device", and handles control
 * functions, such as beep.
 * 
 * dispctl.c is thus conceptually alongside of display.c, below dispbuf.c, and
 * above Trm*.c.
 *
 * The hierarchy of display modules is as follows.  Modules on the same line
 * are considered to be on the same conceptual level in the heirarchy.
 * Modules invoke the services of those shown below them and on their own
 * level.  The informal names of the interfaces between "layers" here are
 * shown in parentheses.  Here, stdout and stdin refer to the operating system
 * (or its equivalent) rendition of the physical keyboard and display devices
 * (which are usually the same device at this level).
 * 
 *
 *		dispbuf.c	    keyboard.c
 *		    (Dsp)		(Keyboard)
 *		display.c    dispctl.c  SysKbd.c event.c
 *		    (Tty)		(Trm)
 *		SysTty.c	    Trm*.c
 *			    (stdout)	    (stdin)
 *
 *			-- physical device --
 *
 *
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGSTDERR	TRUE	    /* uncomment to enable debug logging */
#include "debuglog.h"

#include "emalloc.h"

#include "Trm.h"

#include "exob.h"
#include "keyboard.h"		/* NoArg */

#include "Chan.h"		/* StreamPair */

/* +++ CONFIG +++ */

/* The screen size forced by LINES/COLUMNS or -L/-C, or set by the driver will
 * be adjusted to lie between these boundary values.
 */
#define MAXTTLINES	MaxDspLines - 1
#define MINTTLINES	1
#define MAXTTCOLS	MaxDspColumns - 1
#define MINTTCOLS	1

/* --- CONFIG --- */


visible boolean	DisableAllDisplay;

/***************************************************************************\
* 									    *
*   	    	    	    Miscellaneous functions    	    	    	    *
* 									    *
\***************************************************************************/

/* redraw-display sets DFscreenGarbaged so that the next DoDsp will update the
 * display from scratch.  In the most common case, this is done by the DoDsp
 * in the keyboard command dispatch loop.
 */
hidden WiredFunction
WRedrawDisplay ()
{
    DFscreenGarbaged = TRUE;
    return (0);
}

/* WaitPadChars may be installed as the default WaitDS function if the system
 * has no better way to wait.  (Generally, SelectWait will be used instead
 * when possible; it uses the select(2) system call.)  A terminal driver may
 * install its own wait function by setting the WaitDS vector to point at it.
 */
visible
WaitPadChars (deciseconds, StopOnPendingInput)
unsigned int deciseconds;
boolean StopOnPendingInput;
{
    register int CharsPerInputCheck;
    register int num_chars;

    if (!curTrm)	/* if session is detached */
	return;

    CharsPerInputCheck = TTYbaudRate / 100;	/* chars/decisecond */
    num_chars = deciseconds * CharsPerInputCheck;
    TTINSmode (FALSE);
    while (num_chars > 0) {
	if ((num_chars % CharsPerInputCheck) == 0) {
	    TTFlushOutputSlowly ();
	    if (StopOnPendingInput
			&& ChanCheckCmdPending ((Channel *) curTrm))
		break;
	}
	num_chars--;
	TTputc (TTpadc);	/* cannot call TTwritechars since that updates
				 * the current cursor position
				 */
    }
}

/* send-string-to-terminal sends the given string to the terminal device
 * through its "raw" stream, which is distinct from the terminal's channel
 * (see string-to-process, region-to-process, etc.).  If the output is
 * buffered, it may be necessary to call flush-terminal-output to send the
 * character accumulated in the buffer to the terminal device.  Note that
 * send-string-to-terminal is redundant thanks to terminal channels, so its
 * days may be numbered.
 */
hidden WiredFunction
WSendStringToTerminal ()
{
    bufpos	 len;
    char        *s;
    
    if (!curTrm)	/* if session is detached */
	return (0);

    if (!IsTrmStarted (curTrm))
	ChanStart ((Channel *) curTrm);

    if (s = GetCStr (&len, ": send-string-to-terminal "))
	TTwritecstr (s, len);

    VoidResult ();
    return (0);
}

/* flush-terminal-output sends to the terminal device the characters queued by
 * recent calls to send-string-to-terminal.
 */
hidden WiredFunction
WFlushTerminalOutput ()
{
    if (curTrm && IsTrmStarted (curTrm))
	TTFlushOutput ();
    return (0);
}

/* beep creates an environmental disturbance intended to attract the user's
 * attention.  It flashes the screen if visible-bell is positive, or sounds
 * an audible feep if visible-bell is zero.  If visible-bell is negative,
 * then no disturbance is created at all.
 */
visible WiredFunction
WBeep ()
{
    if (!IsTrmStarted (curTrm))
	return (0);

    if (TTvisibleBell > 0) {
	TTflash ();
    } else if (TTvisibleBell == 0) {
	TTbeep ();
    }
    TTFlushOutput ();
    return (0);
}


hidden WiredFunction
WTone ()
{
    boolean on = (boolean) getnum (": tone (on/off) ");

    if (!Emacs_Err && curTrm)
	TTtone (on);
    return (0);
}

StrFunc (WGetTerminalType,	curTrm ? TTtermTypeName		: "detached");
StrFunc (WTrmDriverName,	curTrm ? TTdriverName		: "detached");
StrFunc (WGetTermDeviceName,	curTrm ? TTtermDeviceName	: "detached");
IntFunc (WSingleFrameTerminal,	curTrm ? TTsingleFrame		: 1);


/***************************************************************************\
* 									    *
* 			 Creating a new Trm				    *
* 									    *
\***************************************************************************/


/* InstallTrmDriver installs the proper driver for the terminal whose name is
 * given by TTtermDeviceName and whose type is given by TTtermTypeName.  This
 * is called only by NewTrm.  Returns SUCCEED if a suitable driver was found;
 * if no driver was found, raises an error explaining why and returns FAIL.
 * 
 * 
 * This tries to get the screen size into TTLines and TTColumns, which are
 * initially zero.  We first try to set the screen size to that of the
 * controlling terminal, and allow the terminal driver to override that later
 * (either at setup (TrmXxx) or when the frame layout is done (UpdateFrame).
 *
 * For instance, on 4.3bsd Unix SysTty uses TIOCWINSZ, which propagates screen
 * sizes over rlogin connections, etc.  The terminal driver setup function
 * (invoked by ChooseDriver) may elect to change the size, or it may leave the
 * default setting.  The driver is the final authority on the size (except
 * that it will be adjusted downward if the driver sets it too large).  The
 * driver should check to see if the sizes are zero rather than blindly
 * overwriting the default values.  If the driver leaves the dimensions set to
 * zero, we set them to default values.  Finally, we check them against the
 * maximum screen dimensions that the virtual screen package (display.c) can
 * handle, trimming them down to that size if necessary.
 *
 * If the size still hasn't been set, we call the special entry point in the
 * termcap driver to read the global fields from the termcap entry, which will
 * read the size of the screen into TTLines and TTColumns.  Don't quit if it
 * fails.  Note that if TtyScreenSize set only one of the dimensions, that
 * value will be overridden by the termcap entry.
 */
hidden success
InstallTrmDriver ()
{
    extern int ForcedLines, ForcedColumns;

#if TRMCLASSPTR
    {
	TrmClass *tc;
	DoMalloc (tc, (TrmClass *), sizeof (TrmClass), return (FAIL),
		  "InstallTrmDriver");
	curTrm->t_class = tc;
    }
#endif

    ClearTrmClass ();	/* set methods to defaults (eg NoOperation) */

    if (curTty) {
	/* Ask system how big the screen of the controlling terminal is.  If
	 * it can't tell us, it will not touch TTLines and TTColumns, so
	 * they'll remain zero.
	 */
	TtyScreenSize (&TTLines, &TTColumns);	    /* use curTty */
    }

    if (!TTLines || !TTColumns)
	(void) ReadTermEntry (TTtermTypeName, TRUE);


    /* choose driver and invoke its setup function */
    if (ChooseDriver () != SUCCEED)
	return (FAIL);

    /* default the screen size if driver didn't set it.  Set it to forced
     * values, if any, and adjust it to lie between min and max values if
     * necessary.
     */
    if (!TTLines)	TTLines    = 24;
    if (!TTColumns)	TTColumns  = 80;

    /* ForcedLines and ForcedColumns, if set, force Emacs to assume a given
     * screen size.  They are initially set from the environment variables
     * LINES and COLUMNS, respectively, if they are defined.  They may then
     * set by the -L and -C command line options.  If LINES/COLUMNS are
     * undefined and no -L/-C is given, these remain set to zero, and the
     * screen size is set as given in the termcap entry or by the terminal
     * driver.
     */
    if (ForcedLines)
	TTLines = ForcedLines;
    if (ForcedColumns)
	TTColumns = ForcedColumns;

    if (TTLines > MAXTTLINES)
	TTLines = MAXTTLINES;
    if (TTLines < MINTTLINES)
	TTLines = MINTTLINES;

    if (TTColumns > MAXTTCOLS)
	TTColumns = MAXTTCOLS;
    if (TTColumns < MINTTCOLS)
	TTColumns = MINTTCOLS;

    /* default other things that the driver(s) didn't set */

    if (!TTsupfile)		/* terminal setup MLisp file */
	TTsupfile = TTtermTypeName;

    return (SUCCEED);
}

visible TrmIndex    numTrms;
visible Trm	   *Trms[MAXTERMS];

visible TrmIndex    curTrmIndex;
visible Trm	   *curTrm;


/* NewTrm creates a terminal object.  This decides the type of terminal being
 * used, chooses the appropriate terminal driver, and sets up the tty modes if
 * the terminal is being accessed through a sytem tty device.
 * ForcedTermTypeName or ForcedTermDeviceName may have previously been set in
 * ExamineEnvironment or by a run-time argument to the Emacs display
 * (e.g., a command line argument).
 * If a bitmap driver has been selected, then it has presumably chosen the
 * proper display based on TermDeviceName, and has left TermDeviceName set to
 * the name of the display actually used.  Otherwise, we assume that we
 * are to use the tty as the display.  If we have not been given an
 * explicit display to use, we simply use the controlling tty, as always.
 * If we were given a tty display name in TermDeviceName, we try to switch to
 * that tty.
 */
visible Trm *
NewTrm ()
{
    extern char *ForcedTermTypeName, *ForcedTermDeviceName;
    extern int ForcedUseBitmap;
    extern int fastflag;
    extern boolean WarmStart;
    register Trm *trm;
    TrmIndex oldti = curTrmIndex;   /* to restore in case of failure */

    /* First, we create an terminal instance (a Trm) and give it some default
     * settings.  Then we choose a terminal class (implemented by a terminal
     * driver) based on our terminal type.
     */
    DoMalloc (trm, (Trm *), sizeof (Trm), return (NULL), "NewTrm");

    curTrm = trm;

    ClearTrmInstance ();	/* Clear the instance variables for this
				 * terminal, so that the terminal driver can
				 * fill it in later.
				 */

    /* Find an unused slot in the terminal table and take it over, or raise an
     * error and return if there are no slots left.
     */
    {
	register TrmIndex ti;

	for (ti = 0; ti < MAXTERMS; ti++)
	    if (!Trms[ti])
		break;
	if (ti == MAXTERMS) {
	    errorstr ("Too many terminals (max MAXTERMS)");
	    return (NULL);	    
	}
	trm->t_trmIndex	= curTrmIndex	= ti;
	numTrms++;
	Trms[curTrmIndex]   = trm;
    }

    trm->t_termTypeName[0] = '\0';
    if (ForcedTermTypeName)
	Strncpy (trm->t_termTypeName, ForcedTermTypeName, MAXTTYNAMELEN);

    trm->t_termDeviceName[0] = '\0';
    if (ForcedTermDeviceName)
	Strncpy (trm->t_termDeviceName, ForcedTermDeviceName, MAXDSPLINELEN);

    trm->t_ttyDevice = NewTty (trm->t_termDeviceName);

    /* Create a stream pair on the tty device of this Trm and offer them as
     * the initial streams for the Trm's Kbd and Dsp.  The Trm driver may
     * later substitute its own streams in the Trm.
     */
    if (trm->t_ttyDevice) {
	trm->t_streamPair = trm->t_ttyDevice->td_streamPair;
	trm->t_kbdIsTty = TRUE;
    } else {
	trm->t_inStream = trm->t_outStream = -1;
	trm->t_kbdIsTty = FALSE;
    }

    trm->t_cmdDispatcher = NewCmdDispatcher ();

    trm->t_dspIsBitmap = ForcedUseBitmap;   /* if env.  forced a value, use
					     * it.  This will be -1 if no
					     * forced value was specified in
					     * the environment, allowing the
					     * terminal driver to decide for
					     * itself whether to use a bitmap
					     * display or not.
					     */
    trm->t_termStarted		= FALSE;    /* Force StartTrm to be called
					     * upon refresh
					     */
    trm->t_termAborted		= FALSE;

    /* user-settable option variables
     */
    trm->t_outputThreshhold	= 20;
#if KANJI
    /* TTHasMeta will initially be set by the terminal driver if the
     * terminal's keyboard has a meta modifier key that turns on bit 7 of
     * the character.  Under KANJI, we don't want meta characters to be
     * translated to the ESC-prefixed character.
     */
    trm->t_HasMeta		= FALSE;
#endif

    /* Choose a terminal driver suitable for this terminal type, install the
     * driver's class methods, and initialize the Trm instance that is now in
     * curTrm.
     *
     * The driver CreateTrm method opens the input and output streams for the
     * terminal channel.  It may use the ttyDevice if it wants; if so, it
     * should leave dspIsBitmap set to FALSE.  If it doesn't use the tty, it
     * should set dspIsBitmap to TRUE.
     */
    if (InstallTrmDriver () != SUCCEED
		|| (*trm->t_CreateTrm) (curTrmIndex) < 0) {
	curTrmIndex = oldti;	    /* revert to previous current trm */
	curTrm = Trms[oldti];
	numTrms--;		    /* undo our partial installation */
	Trms[curTrmIndex] = NULL;
	DoFree (trm, "NewTrm");
	return (NULL);
    }

    

    /* if the driver isn't using the tty for anything and we have one
     * allocated, junk it and switch to the controlling tty (below).
     */
    if (trm->t_dspIsBitmap > 0 && trm->t_ttyDevice) {
	DestroyTty (trm->t_ttyDevice);
	trm->t_ttyDevice = NULL;
    }
    /* If we aren't using a tty for this terminal, then make the controlling
     * tty be the current tty so that things that refer to the tty (e.g.
     * baud-rate) have something to use.
     */
    if (!trm->t_ttyDevice)
	SwitchTty (controllingTty);

    /* Create the first font on the terminal.  If this is the first terminal,
     * this will take over the zombie font created by InitFont.  Then create
     * the first frame on the terminal; it will use the first font we just
     * created as its default.
     */
    Bzero (trm->t_fonts, MAXFONTS * sizeof (trm->t_fonts[0]));
    trm->t_numFonts	    = 0;
    (void) NewFont (NULLCHARP, curTrmIndex);	/* create font 0 */

    {
	register TrmFrameIndex tfi;

	for (tfi = 0; tfi < MAXFRAMES; tfi++)
	    trm->t_frames[tfi] = -1;
    }
    trm->t_numFrames	    = 0;			/* no frames yet */
    trm->t_curFrameIndex    = NewTextFrame (curTrmIndex); /* create frame 0 */

    SetupTrmChan ((Channel *) trm); /* Initialize channel parts of the Trm,
				     * but don't start the channel; leave that
				     * for ChanStart, which will be invoked
				     * after TrmResume has set the stream id's
				     * in the Trm's channel.
				     */
#if 0
    if (WarmStart) {	/* if we're not being called from session startup */

	/* Invoke the driver's DefSyms function to define the driver's
	 * extension-language symbols (if it hasn't already been called
	 * before).  This must be done after Trm.c$InitTrm has been called to
	 * initialize this vector.  The TTDefSyms function in the driver may
	 * be called more than once (if we attach to the session with the same
	 * terminal type), so it must take care to define its symbols on only
	 * the first time.
	 */
	UnCapVarTable ();
	UnCapMacroTable ();

	TTDefSyms ();

	CapMacroTable ();
	CapVarTable ();

	/* Now load the init file that the driver set up.  This might also be
	 * done from the terminal channel startup hook.
	 */
	if (!fastflag && TTsupfile) {
	    (void) ExecuteMLispFile (TTsupfile, TRUE, FALSE);
	    if (Emacs_Err)
		ReportMLispError (TTsupfile);
	}
    }
#endif
    return (curTrm);
}

/****************************************************************************\
*									     *
* 			   TrmChan class methods			     *
*									     *
\****************************************************************************/

/* These functions are installed as the methods (message handlers) for
 * channels of the class Trm.
 */

/* TrmClose is invoked by the channel event dispatcher to handle an
 * EC_ChanClose event, generated when the system notices that the channel has
 * gone away or when a ChanEOT is done on the terminal.  It suspends the
 * terminal if it hasn't been already (which suspends all the frames),
 * destroys all the frames on it, and closes the input and output streams.
 */
hidden
TrmClose (trm)
register Trm *trm;
{
    register TrmFrameIndex tfi;

    if (trm->t_termStarted)	    /* if it's not already suspended */
	TrmSuspend (trm);

    /* We temporarily switch the driver to the terminal we are destroying so
     * that it knows which one to destroy the frames on.
     */
    (*trm->t_SwitchTrm) (trm->t_trmIndex);

    for (tfi = 0; tfi < MAXFRAMES; tfi++) {
	FrameIndex fi = trm->t_frames[tfi];

	if (fi >= 0)
	    DestroyFrame (fi);	    /* decrements trm->t_numFrames */
    }

    /* The driver DestroyTrm method flushes the terminal output stream, and
     * closes the input and output streams.
     */
    (*trm->t_DestroyTrm) (trm->t_trmIndex);
    Trms[trm->t_trmIndex] = NULL;
    numTrms--;

    /* Switch the driver back to the current terminal, if there is one.
     */
    if (curTrm && curTrm != trm)		/* ASSERT: trm != NULL */
	(*trm->t_SwitchTrm) (curTrm->t_trmIndex);
}

/* TrmDestroy frees the storage associated with the given Trm.
 * This assumes that TrmSuspend has already been called on this Trm.
 */
hidden
TrmDestroy (trm)
register Trm *trm;
{
    if (trm->t_ttyDevice && trm->t_ttyDevice != controllingTty)
	DestroyTty (trm->t_ttyDevice);

    DestroyCmdDispatcher (trm->t_cmdDispatcher);
    DoFree (trm, "TrmDestroy");
}

/* TrmResume prepares the Trm channel for use by Emacs, setting up the system
 * streams (fd's) for use by the terminal driver.  (It is the terminal driver
 * ResumeTrm function that will shuffle the system streams around if it needs
 * to.)  TrmResume does not set the tty modes; TrmStart later will set the
 * modes.
 */
hidden
TrmResume (trm)
register Trm *trm;
{
    extern struct exob *AttachHook;
    register TrmFrameIndex tfi;
    register TtyDevice *tty = trm->t_ttyDevice;

/*    SwitchTrm (trm);*/
    curTrm = trm;

    if (tty)
	ResumeTty (tty);

    /* if the driver didn't set its own display name, use name of tty
     */
    if (!trm->t_termDeviceName[0])
	Strncpy (trm->t_termDeviceName, tty? tty->td_deviceName : "unknown",
		 MAXDSPLINELEN);

    (*trm->t_ResumeTrm) (trm->t_trmIndex);    /* set up t_{in,out}Stream */

    /* We pass baud and usesTabs to the OldInit function so that old terminal
     * drivers that expect them won't break.
     */
    (*trm->t_OldInit) (tty ? tty->td_baudRate : 0,
		      tty ? tty->td_usesTabs : FALSE);

    ResumeSysKbd ((Channel *) trm); /* init inStream */

    for (tfi = 0; tfi < MAXFRAMES; tfi++) {
	FrameIndex fi = trm->t_frames[tfi];

	if (fi >= 0)
	    ResumeFrame (fi);
    }

    curTrm = NULL;	    /* so SwitchTrm will */
    SwitchTrm (trm);
    (void) ExecuteHook (&AttachHook, (bufpos) 1, NoArg);
}


/* TrmStart sets the current terminal device to the appropriate mode for
 * Emacs.  In particular, this sets the modes of the controlling tty (via
 * StartTty) when that is being used as the display device.  TrmStart is
 * called at the last possible moment, so that all the session startup actions
 * (loading MLisp files, setting up I/O channels, etc.)  happen before the tty
 * is set to raw mode, etc.  This finishes the job that TrmResume started.
 * TrmStart is invoked only once per session, just before the first screen
 * update, which is usually done just before Emacs reads the first character
 * from the keyboard.
 */
hidden
TrmStart (trm)
register Trm *trm;
{
    /* We assume that this trm is already the current terminal... */
    /* SwitchTrm (trm); */

    /* If we have already started the display (on a previous call), return
     * without doing anything.
     */
    if (trm->t_termStarted)
	return;

    if (trm->t_ttyDevice)
	(void) StartTty (trm->t_ttyDevice);

    /* If useInsDelLineChar is false, disable insert/delete char and ins/del
     * line, forcing full screen update.  This is faster on terminals that
     * need lots of padding for these operations.
     */
    if (!TTuseInsDelLineChar) {
	trm->t_ICov = trm->t_DCov 
	    = trm->t_ILov = trm->t_DLov = (int) MissingFeature;
    }
    (void) TTSetScrollRegion (0);

    trm->t_termStarted = TRUE;
}

/* TrmSuspend temporarily shuts down the given terminal so that it may later
 * be revived via TrmResume.  If the terminal was the current terminal, a new
 * terminal will be chosen "at random" to become the current terminal.
 */
hidden
TrmSuspend (trm)
register Trm *trm;
{
    extern struct exob *DetachHook;
    register TrmFrameIndex tfi;

    SwitchTrm (trm);

    (void) ExecuteHook (&DetachHook, (bufpos) 1, NoArg);

    for (tfi = 0; tfi < MAXFRAMES; tfi++) {
	FrameIndex fi = trm->t_frames[tfi];

	if (fi >= 0)
	    SuspendFrame (fi);
    }

    if (trm->t_termStarted && !trm->t_termAborted) {
	(*trm->t_FlushOutput) ();
	(*trm->t_SuspendTrm) (trm->t_trmIndex);
	trm->t_termStarted = FALSE;
    }

    SuspendSysKbd ((Channel *) trm);		/* Will flush input. */

    if (trm->t_ttyDevice)
	SuspendTty (trm->t_ttyDevice);

    /* If this was the active terminal (probably so), find a running terminal
     * to replace it.  If none can be found, make no terminal current (i.e.,
     * set curTrm to NULL).
     */
    if (trm == curTrm)
	NextTrm ();
}

/* TrmDescribe returns a string describing this terminal channel.
 */
hidden char *
TrmDescribe (ch, desc)
register Channel *ch;
char *desc;
{
    Sprintf (desc, "%d %s %s",
		((Trm *)ch)->t_trmIndex,
		((Trm *)ch)->t_termDeviceName, ((Trm *)ch)->t_termTypeName);
    return (desc);
}


/* TrmRead reads input from the current Trm (i.e., from the Trm's Kbd) and
 * calls DispatchUserEvent to take the proper action on the event.  This
 * returns EC_Deferred, so it may be installed as the channel's SysChanRead
 * handler.  ProcessEvents waits for an event to become available on any
 * channel and then calls CheckChanEvent.  If an event is available on the
 * terminal channel, then CheckChanEvent calls TrmRead.
 */
hidden int
TrmRead (ch)
Channel *ch;
{
    InputEvent	    ev;

    SwitchTrm ((Trm *) ch);

    SetEventFrame (&ev, curFrameIndex);

    GetKbdEvent (ch, &ev);	    /* from pushback, kbd macro, or user */

    CMDresult = DispatchUserInput (&ev);

    return (EC_Deferred);
}

visible
TrmChanClass (ch)
register Channel *ch;
{
    SetChanClass (ch, ch_Suspend,	TrmSuspend);
    SetChanClass (ch, ch_Resume,	TrmResume);
    SetChanClass (ch, ch_Start,		TrmStart);    
    SetChanClass (ch, ch_Read,		TrmRead);
    SetChanClass (ch, ch_Close,		TrmClose);
    SetChanClass (ch, ch_Destroy,	TrmDestroy);
    SetChanClass (ch, ch_Describe,	TrmDescribe);

    SetChanClass (ch, ch_OpenActive,	NoOperation);
    SetChanClass (ch, ch_OpenPassive,	NoOperation);
    SetChanClass (ch, ch_Write,		NoOperation);
    SetChanClass (ch, ch_CheckProc,	NoOperation);
    SetChanClass (ch, ch_GetEvent,	NoOperation);
    SetChanClass (ch, ch_CommandEventPending, NoOperation);
    SetChanClass (ch, ch_BufEventPending, NoOperation);
    SetChanClass (ch, ch_SetInputMode,	NoOperation);
}

/***************************************************************************\
*									    *
* 			  Miscellaneous functions			    *
*									    *
\***************************************************************************/

/* SwitchTrm makes the given Trm be the current terminal, and makes that Trm's
 * most recently current frame be the current frame.  If given a NULL argument,
 * SwitchTrm makes no terminal current, so that display-related operations,
 * such as DoDsp, and user-input operations, will never be done.
 */
visible
SwitchTrm (trm)
register Trm *trm;
{
    if (trm == curTrm)
	return;

    if (trm == (Trm *) NULL) {
	curTrm = (Trm *) NULL;
	curTrmIndex = -1;
	SwitchFrame (0);	    /* default termless frame */
	SetFrameFont (0);	    /* default termless font */
	return;
    }

    curTrmIndex	 = trm->t_trmIndex;
    curTrm = trm;

    if (trm->t_ttyDevice)
	SwitchTty (trm->t_ttyDevice);
    (*trm->t_SwitchTrm) (trm->t_trmIndex);

    SwitchFrame (trm->t_curFrameIndex);
    SetFrameFont (curFontIndex);

    curCmdDispatcher = trm->t_cmdDispatcher;
}

/* NextTrm switches to the next active Trm in the list of all Trms.  The
 * terminal chosen must have been Resume'd, but need not yet have been
 * Start'ed; it will be Start'ed when the first display update is done on it.
 * If there is only one terminal, that terminal will be made current.
 * If no running terminal is found, no terminal will be current (curTrm will
 * be NULL).
 */
visible
NextTrm ()
{
    register TrmIndex ti, i;

    i = MAXTERMS;
    ti = curTrmIndex;
    while (i--) {
	if (++ti >= MAXTERMS)
	    ti = 0;
	if (IsChanRunning ((Channel *) Trms[ti]))
	    break;
    }
    /* make no terminal be current if no suitable terminal was found
     */
    SwitchTrm (i > 0 ? Trms[ti] : (Trm *) NULL);
}


/***********************************************************************\
* 								        *
* 		     Trm control Wired functions			*
* 								        *
\***********************************************************************/

visible WiredFunction
WCreateTrm ()
{
    char *s = getstr (FALSE, ": create-terminal (on device) ");
    extern char *ForcedTermTypeName, *ForcedTermDeviceName;
    char device[MAXDSPLINELEN];

    if (!Emacs_Err) {
	Strcpy (device, s);
	ForcedTermDeviceName = device;
	if ((s = getstr (FALSE, ":_terminal type: ")) && *s) {
	    ForcedTermTypeName = s;
	} else {			/* no second arg given */
	    Emacs_Err = FALSE;
	    if (curTrm)
		ForcedTermTypeName = curTrm->t_termTypeName;
	}
    }

    if (!Emacs_Err) {
	register Trm *trm;
	register TrmIndex ti = MAXTERMS;

	while (ti--) {
	    if (trm = Trms[ti]) {
		if (strcmp (trm->t_termDeviceName, device) == SAME)
		    return (0);		/* we're already using this device */
	    }
	}
	trm = NewTrm ();
	if (trm) {
	    /* Resume the terminal now; the first display update on it will do
	     * the ChanStart.
	     */
	    ChanResume ((Channel *) trm);
	    SetResultInteger (trm->t_trmIndex);
	}
    }
    return (0);
}

visible WiredFunction
WDeleteTrm ()
{
    int ti = getnum (": delete-terminal ");
    register Trm *trm;

    if (Emacs_Err || ti >= MAXTERMS || (trm = Trms[ti]) == NULL)
	return (0);
    ChanEOT ((Channel *) trm);
/*  ChanDestroy ((Channel *) trm);*/
    return (0);
}

visible WiredFunction
WSwitchToTrm ()
{
    Trm *oldtrm = curTrm;
    int ti = getnum (": switch-to-terminal ");

    if (Emacs_Err || ti >= MAXTERMS || Trms[ti] == NULL)
	return (0);

    SwitchTrm (Trms[ti]);

    if (HasArg (2)) {
	int rv = WProgN ();
	SwitchTrm (oldtrm);
	return (rv);
    }
    return (0);
}

visible WiredFunction
WNextTrm ()
{
    NextTrm ();
    return (0);
}

IntFunc (WCurTrm,	curTrmIndex);
IntFunc (WNumTrms,	numTrms);


/***************************************************************************\
* 									    *
* 			 Suspend, Resume, Setup, Init			    *
* 									    *
\***************************************************************************/


InitTrm ()
{
    extern char *ForcedTermTypeName, *ForcedTermDeviceName;
    InitTty ();		    /* set up default tty obj. on controlling tty */

    /* if the "display name" command line option (-D) is given with a null
     * display name (e.g.  "emacs -D"), or if the EMACS_DEVICE environment
     * variable is set to a null string value (setenv EMACS_DEVICE ''), don't
     * open a terminal.
     */
    if (!ForcedTermDeviceName || *ForcedTermDeviceName) {
	Trm *trm = NewTrm ();		/* create the first Trm */
	if (!trm) {
	    quit (FAIL, Err_buf);
	    /*NOTREACHED*/
	}
	ChanResume ((Channel *) trm);   /* start it running */
    }
#ifdef lint
    WaitPadChars (10, TRUE);
#endif
}

visible
SymsOfTrm ()
{
    SymsOfTty ();		/* initialize tty device (SysTty.c) */
    SymsOfMouse ();


    DefIntVar ("display-is-bitmap",	&TTdspIsBitmap);
    DefIntVar ("in-window-manager",	&TTinWindowMgr);
    DefIntVar ("inverse-video",		&TTinverseVideo);
    DefIntVar ("visible-bell",		&TTvisibleBell);
    DefIntVar ("use-ins/del-line/char",	&TTuseInsDelLineChar);
    DefIntVar ("output-threshold",	&TToutputThreshhold);

    DefOperator ("terminal-driver-name",WTrmDriverName);
    DefOperator ("terminal-type",	WGetTerminalType);
    DefOperator ("terminal-device",	WGetTermDeviceName);
    DefOperator ("single-frame-terminal", WSingleFrameTerminal);

    DefOperator ("create-terminal",	WCreateTrm);
    DefOperator ("delete-terminal",	WDeleteTrm);
    DefOperator ("switch-to-terminal",	WSwitchToTrm);
    DefOperator ("current-terminal",	WCurTrm);
    DefOperator ("number-of-terminals",	WNumTrms);
    DefOperator ("next-terminal",	WNextTrm);

    DefOperator ("redraw-display",	WRedrawDisplay);

    DefOperator ("send-string-to-terminal", WSendStringToTerminal);
    DefOperator ("flush-terminal-output", WFlushTerminalOutput);

    DefOperator ("beep",		WBeep);
    DefOperator ("tone",		WTone);
}
