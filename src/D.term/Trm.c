/* D.term/Trm.c	    select and initialize input and display drivers
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module is responsible for choosing the terminal driver to use based
 * on the the type of terminal the user is using, the window system, if
 * any, under which Emacs is running, and the user's preference, as
 * indicated by the settings of the environment variables.
 *
 * The file config.c defines the table that specifies which terminal drivers
 * are to be linked into the Emacs image.  The driver object files are kept in
 * an archive so that only those actually referenced are linked into the Emacs
 * image.  To add a new driver, e.g.  TrmVORM.c:
 *
 * - place its source file in the D.term directory
 *
 * - in D.term/Makefile, add TrmVORM.o to the TERMS macro and add a
 *   dependency to compile TrmVORM.o at the end to cause it to be compiled
 *   and placed in the libtrm.a archive
 *
 * - in config.c, add extern declaration and add an element to to the
 *   termtable structure to cause the driver to be linked in and to define
 *   the terminal name (i.e., TERM environment variable) associated with
 *   the driver.
 *
 * - cd to the src directory and remake Emacs.  The D.term makefile will
 *   be called to rebuild libtrm.a.
 */

#include <stdio.h>	    /* putchar */
#include "config.h"
#include "defs.h"
#include "messages.h"	    /* Quit_dumbterminal */

#include "Trm.h"	    /* for TT* */

/* +++ CONFIG +++ */

#define DEBUGCHOOSE FALSE
				    /* TRUE to enable verbose reporting of the
				     * choosing of terminal driver based on
				     * terminal type name ($TERM)
				     */

#if DEBUGTRM
#   undef DEBUGCHOOSE
#   define DEBUGCHOOSE TRUE
#endif

/* --- CONFIG --- */

/************************************************************************/

/* Sanity checks and forced values for particular systems
 */
#if SYS_MAC
#   undef	USE_TERMCAP
#   define USE_TERMCAP	FALSE
#endif

/***************************************************************************\
*									    *
* 			 Terminal Driver Selection			    *
*									    *
\***************************************************************************/

/* If a driver setup function returns zero, then the search for a driver
 * stops.  That driver will be used, having left its vectors in the tt
 * structure.  Otherwise, the next driver is tried.  Thus, any driver may
 * elect to pass the buck to another driver by returning nonzero.  By
 * convention, bitmap drivers are written so that their setup function returns
 * nonzero if it decides that its display cannot work in the current
 * environment.  For instance, the Sun bitmap driver returns nonzero if
 * invoked on any machine but a Sun (although the Sun tty-emulator-window
 * driver will still work, so you can run Emacs over a tip connection on a Sun
 * console -- see TrmSun.c).
 *
 * The driver could conceivably fill in certain fields in the tt structure to
 * set defaults or set "hook" functions that it is interested in, and then
 * pass control to another driver by returning nonzero.  No drivers presently
 * do this, however.
 */


#if DEBUGCHOOSE
#   define DebugCmp(tn,pn) \
		Fprintf (stderr, "Comparing '%s' to '%s'...\t", tn, pn)
#   define DebugTrying(dn) \
		Fprintf (stderr, "match, trying driver %s...\t",dn)
#   define DebugResult(rsl)	Fprintf (stderr, "%s\n", rsl)
#   define DebugUsing(dn)	Fprintf (stderr, "Using driver %s\n", dn)
#else
#   define DebugCmp(tn,pn)
#   define DebugTrying(dn)
#   define DebugResult(rsl)
#   define DebugUsing(dn)
#endif

/* ChooseDriver decides which terminal driver is appropriate for the current
 * display, and invokes its setup function.  Returns SUCCEED if a driver was
 * found, FAIL if no available driver suits this terminal.
 */
visible success
ChooseDriver ()
{
    register char *tname = TTtermTypeName;
    register struct termtype *p;
    extern struct termtype termtable[];

    TTinWindowMgr = FALSE;
    /* Set up the default explanation message in case none of the drivers
     * fill it in themselves when they fail.
     */
    Sprintf (Msg_buf, Quit_notermdriver, tname);

    /* scan for driver using value of TERM.  If a driver returns nonzero
     * (i.e., if it fails), try the rest of them until one succeeds (i.e.,
     * returns zero).
     */
    for (p = termtable; p->name; p++) {
	DebugCmp (tname, p->name);
	if (strncmp(p->name, tname, strlen(p->name)) == SUCCEED) {
	    DebugTrying (p->driverName);
	    if ((*p->startup)(tname) == SUCCEED) {
		DebugResult ("succeeded");
		/* If TTdspIsBitmap is still DONTCARE, then no driver set it,
		 * so display is not a bitmap
		 */
		if (TTdspIsBitmap == DONTCARE)
		    TTdspIsBitmap = FALSE;
		return (SUCCEED);
	    }
	    DebugResult ("failed");
	} else
	    DebugResult ("no match");
    }
    /* No driver admitted to being suitable for this display type.
     * Any driver that fails is supposed to leave an explanatory message
     * Msg_buf.  If none did, we'll get the default explanation message
     * set up above.
     */
    errorstr (Msg_buf);
    return (FAIL);
}

/* PuntDumbTerminal is called by a driver if a terminal is too dumb to support
 * Emacs.  It must have clear-screen and direct-cursor-addressing.
 * This sets up an explanatory message in Msg_buf so that something may print
 * it if it wants to.
 */
visible
PuntDumbTerminal (reason)
char *reason;
{
    Sprintf (Msg_buf, Quit_dumbterminal, TTtermTypeName,
		    TTtermDeviceName, TTdriverName, reason);
}


/***************************************************************************\
*									    *
* 			Default terminal driver methods			    *
*									    *
\***************************************************************************/

/* This section sets up default driver vectors that may be overridden by a
 * terminal driver.
 */
#if !SYS_MAC

/* Generic versions of putstring, blanks, and writechars.  If these don't suit
 * a particular driver, it can define its own hidden versions of these.
 */

/* DflFlushOutput flushes the standard output buffer.  It is installed as the
 * default TTFlushOutput function, but may be overridden by a terminal driver.
 */
visible
DflFlushOutput ()
{
    Fflush (curTrm->t_outFILE);
}

/* DflPutc writes the given character to the current Trm channel.  It is
 * installed as the default TTputc function, but may be overridden by a
 * terminal driver.
 */
visible
DflPutc (c)
char c;
{
    Putc (c, curTrm->t_outFILE);
}

visible
DflPutString (str)
char	*str;
{
    while (*str)
	TTputc (*str++);
}

visible
DflBlanks (n)
register int n;
{
    while (n--) {
	TTputc (' ');
	TTcurX++;
    }
}

visible
DflWriteChars (start, end)
register char	*start, *end; 
{
    while (start <= end) {
	TTputc (*start++);
	TTcurX++;
    }
}

/* DflBeep is installed as the default beep function.  It may be
 * overridden by a terminal driver.
 */
hidden
DflBeep ()
{
    TTputc (07);
}

/* DflUpdateFrame is installed as the default frame update method; it may be
 * overridden by one installed by a terminal driver.
 */
hidden success
DflUpdateFrame ()
{
    int l = 0, w = 0;

    TtyScreenSize (&l, &w);		/* SysTty.c */
    PostFrameClientSize (TRUE, w, l);	/* 0 => no change */
    return (FAIL);			/* so DoDsp will update the frame */
}

/* TTSetScrollRegion is supposed to return SUCCEED if the scroll region was
 * set to the given height, or FAIL if it was not.  DflSetScrollRegion returns
 * FAIL, so that any driver that does not have its own TTSetScrollRegion
 * function will act as if the region can never be set.
 */
visible success
DflSetScrollRegion (n)
int n;
{
#ifdef lint
    n = n;
#endif
    return (FAIL);
}
#endif

/* DflCreateFrame is installed as the default TTCreateFrame action.  It is
 * supposed to return the "driver index" of the frame, which may be given to
 * TTSwitchFrame and TTSuspendFrame to identify this frame.  This default
 * function always returns zero, which is suitable for terminals that can
 * support only one frame.
 */
visible TrmFrameIndex
DflCreateFrame (gfi)
FrameIndex gfi;		    /* global frame index (unique among all frames) */
{
#ifdef lint
    gfi = gfi;
#endif
    return (0);
}


#if USESTDOUT
#if SYS_III || SYS_V
    extern char     _sobuf[];	/* in system library */
#else
    char        _sobuf[BUFSIZ];	/* if we're lucky this will be the same buffer
				 * defined in stdio but we don't really care
				 */
#endif
#endif

/* DflCreateTrm is invoked when the terminal is first created.
 */
DflCreateTrm (ti)
TrmIndex ti;
{
    Trm *trm = Trms[ti];

#if USESTDOUT
    if (trm->t_outStream == fileno (stdout)) {
	trm->t_outFILE = stdout;
	setbuf (stdout, _sobuf);
    } else
#endif
    {
	trm->t_outFILE = fdopen (trm->t_outStream, "w");
	if (trm->t_outFILE)
	    setbuf (trm->t_outFILE, trm->t_outputBuffer);
    }
}

/* DflDestroyTrm is invoked when the terminal is being taken down permanently.
 */
DflDestroyTrm (ti)
TrmIndex ti;
{
    Trm *trm = Trms[ti];

    (void) fclose (trm->t_outFILE);
    (void) close (trm->t_inStream);
}

/* DflWriteCStr writes the given string to the terminal device through its
 * output FILE.
 */
DflWriteCStr (s, len)
char *s;
int len;
{
    if (TToutFILE)
	(void) fwrite (s, sizeof (*s), len, (FILE *) TToutFILE);    
}

/* NoOperation is installed in the vector for those operations that drivers
 * have not explicitly intercepted themselves by installing own function in
 * the vector.
 */
NoOperation ()
{
}

/* Succeedor always returns success.
 */
success
Succeedor ()
{
    return (SUCCEED);
}

/* Failor always returns failure.
 */
success
Failor ()
{
    return (FAIL);
}

/***************************************************************************\
*									    *
* 		   Setting up terminal class and instance		    *
*									    *
\***************************************************************************/

/* ClearTrmClass clears the given Trm class so that a that a new terminal
 * driver can install its own vectors.
 */
visible
ClearTrmClass ()
{
    extern DflUpdateFrame ();
    extern DflBeep ();
    extern boolean DflBufEventPending ();
    extern boolean DflCommandEventPending ();
    extern int DflGetEvent ();
    extern success DflSetScrollRegion ();
    extern DflWriteChars ();
    extern DflPutString ();
    extern DflBlanks ();
    extern DflPutc ();
    extern DflCMCostInit ();
    extern DflCMGoto ();
    extern DflFlushOutputSlowly ();
    extern DflFlushOutput ();
    extern char *Dfltgoto ();
    extern char *titgoto ();
    extern tputs (), titputs ();
    extern TrmFrameIndex DflCreateFrame ();

    SetTT (t_DefSyms,			NoOperation);

    SetTT (t_CreateTrm,			DflCreateTrm);
    SetTT (t_DestroyTrm,		DflDestroyTrm);
    SetTT (t_SwitchTrm,			NoOperation);
    SetTT (t_SuspendTrm,		NoOperation);
    SetTT (t_ResumeTrm,			NoOperation);
    SetTT (t_OldInit,			NoOperation);

    SetTT (t_CreateFrame,		DflCreateFrame);
    SetTT (t_DestroyFrame,		NoOperation);
    SetTT (t_SwitchFrame,		NoOperation);
    SetTT (t_SuspendFrame,		NoOperation);
    SetTT (t_ResumeFrame,		NoOperation);

    SetTT (t_UpdateBegin,		NoOperation);
    SetTT (t_UpdateEnd,			NoOperation);
    SetTT (t_SetMouseCursor,		NoOperation);
    SetTT (t_MouseCursorToXY,		NoOperation);
    SetTT (t_OpenFont,			Succeedor);
    SetTT (t_CloseFont,			Succeedor);
    SetTT (t_SetFrameFont,		NoOperation);
    SetTT (t_SetFont,			NoOperation);
    SetTT (t_UpdateFrame,		DflUpdateFrame);

#if FRAMEMGR
    SetTT (t_SetFrameDefaultShape,	NoOperation);
    SetTT (t_SetFrameShape,		NoOperation);
    SetTT (t_GetFrameShape,		NoOperation);

    SetTT (t_SetFrameLocation,		NoOperation);
    SetTT (t_GetFrameLocation,		NoOperation);
    SetTT (t_SetFrameSize,		NoOperation);
    SetTT (t_GetFrameSize,		NoOperation);

    SetTT (t_SetFrameClientSize,	NoOperation);
    SetTT (t_GetFrameClientSize,	NoOperation);

    SetTT (t_SetFrameLabel,		NoOperation);
    SetTT (t_GetFrameLabel,		NoOperation);
    SetTT (t_SetIconLabel,		NoOperation);
    SetTT (t_GetIconLabel,		NoOperation);
    SetTT (t_SetIconImage,		NoOperation);
    SetTT (t_GetIconImage,		NoOperation);

    SetTT (t_FrameIsOpen,		NoOperation);
    SetTT (t_CloseFrame,		NoOperation);
    SetTT (t_OpenFrame,			NoOperation);
    SetTT (t_ShowFrame,			NoOperation);
    SetTT (t_HideFrame,			NoOperation);
    SetTT (t_FrameToBottom,		NoOperation);
    SetTT (t_FrameToTop,		NoOperation);
    SetTT (t_FrameGrabInputFocus,	NoOperation);
    SetTT (t_FocusIn,			NoOperation);
    SetTT (t_FocusOut,			NoOperation);
    SetTT (t_SetIconLocation,		NoOperation);
#endif
#if COLOR
    SetTT (t_SetColor,			NoOperation);
    SetTT (t_SetColorScheme,		NoOperation);
#endif

    SetTT (t_GetEvent,			DflGetEvent);
    SetTT (t_BufEventPending,		DflBufEventPending);
    SetTT (t_CommandEventPending,	DflCommandEventPending);

    SetTT (t_topos,			NoOperation);
    SetTT (t_wipeline,			NoOperation);
    SetTT (t_HLmode,			NoOperation);
    SetTT (t_INSmode,			NoOperation);
    SetTT (t_inslines,			NoOperation);
    SetTT (t_dellines,			NoOperation);
    SetTT (t_delchars,			NoOperation);
    SetTT (t_SetScrollRegion,		DflSetScrollRegion);
    SetTT (t_writechars,		DflWriteChars);
    SetTT (t_blanks,			DflBlanks);

    SetTT (t_putc,			DflPutc);
    SetTT (t_putstring,			DflPutString);
    SetTT (t_FlushOutput,		DflFlushOutput);
    SetTT (t_FlushOutputSlowly,		DflFlushOutputSlowly);
    SetTT (t_writecstr,			DflWriteCStr);

#if GENERICTERM
    SetTT (t_cmcostinit,		DflCMCostInit);
    SetTT (t_cmgoto,			DflCMGoto);

#if TERMINFO
    SetTT (t_tputs,			titputs);
    SetTT (t_tgoto,			titgoto);
#else
    SetTT (t_tputs,			tputs);
    SetTT (t_tgoto,			Dfltgoto);
#endif
#endif

    SetTT (t_flash,			NoOperation);
    SetTT (t_beep,			DflBeep);
    SetTT (t_tone,			DflBeep);
}

/* ClearTrmInstance clears the terminal instance (Trm) given by curTrm so that
 * a that a new terminal driver can make its own settings later.
 */
visible
ClearTrmInstance ()
{

    Bzero (curTrm, sizeof (Trm));

    TTsupfile		= NULL;
    TTdriverName	= "Uninitialized";
    TTsingleFrame	= TRUE;

    TTILnpf		= 0.0;
    TTILnov		= 0;
    TTILpf		= 0.0;
    TTILov		= MissingFeature;

    TTDLnpf		= 0.0;
    TTDLnov		= 0;
    TTDLpf		= 0.0;
    TTDLov		= MissingFeature;

    TTICmf		= 0.0;
    TTICov		= MissingFeature;
    TTDCmf		= 0.0;
    TTDCov		= MissingFeature;

    cursor_down			= "\n";
    carriage_return		= "\r";
    tab				= "\t";
    dont_send			= "\4\t\n\r\21\23";
				/* \4 => ^D, \21 => ^Q, \23 => ^S */

    backspace_moves_left	= -1;
    no_carriage_return		= -1;
    no_newline			= -1;
    cr_does_nl			= -1;

    memory_below		= -1;
    tilde_glitch		= -1;
    move_insert_mode		= -1;
    move_standout_mode		= -1;
    transparent_underline	= -1;
    eat_newline_glitch		= -1;
    ceol_standout_glitch	= -1;
    teleray_glitch		= -1;

    init_tabs			= -1;
    magic_cookie_glitch		= -1;
    underline_cookie_glitch	= -1;

#if 0	/* these are already zeroed by the bzero */

    exit_ca_mode		= NULL;
    enter_ca_mode		= NULL;
    cursor_visible		= NULL;
    cursor_normal		= NULL;
    auto_right_margin		= 0;

    cursor_left			= NULL;
    cursor_down			= NULL;
    flash_screen		= NULL;
    insert_line			= NULL;
    clr_eos			= NULL;
    clr_eol			= NULL;
    clear_screen		= NULL;
    column_address		= NULL;
    cursor_address		= NULL;
    carriage_return		= NULL;
    row_address			= NULL;
    delete_character		= NULL;
    delete_line			= NULL;
    enter_delete_mode		= NULL;
    exit_delete_mode		= NULL;
    exit_insert_mode		= NULL;
    cursor_home			= NULL;
    insert_character		= NULL;
    enter_insert_mode		= NULL;
    insert_padding		= NULL;
    pad_char			= NULL;
    cursor_to_ll		= NULL;
    cursor_right		= NULL;
    exit_standout_mode		= NULL;
    enter_standout_mode		= NULL;
    tab				= NULL;
    exit_underline_mode		= NULL;
    cursor_up			= NULL;
    enter_underline_mode	= NULL;
    parm_insert_line		= NULL;
    parm_delete_line		= NULL;
    change_scroll_region	= NULL;
    parm_ich			= NULL;
    parm_dch			= NULL;
#endif

    /* Force ReadTermEntry to read in a fresh termcap/terminfo entry
     */
    InitTermEntry ();

#ifdef lint
    lint_dummy ();
#endif
}

/* The following are normally defined in TrmGENERIC.
 */
#if !GENERICTERM
InitTermEntry ()
{

}

ReadTermEntry ()
{
    
}
#endif

/**********************************************************************/

/* The following is to keep lint happy when we aren't using a terminal
 * driver that needs the following variables.  (actually, all these
 * probably aren't necessary anymore but I don't care enough to hunt them
 * down -mg).
 */
#ifdef	lint
lint_dummy ()
{
    PhysScreenAt ((char *) NULL, (int *) NULL, 0, 0);
    WaitMS (0);
    pad(0, 0L);
    (void) TrmAdm3a();
    (void) TrmAmb();
    (void) TrmAmiga();
    (void) TrmBG();
    (void) TrmC100();
    (void) TrmCIT500();
    (void) TrmAAX364();
    (void) TrmCLNZ();
    (void) TrmGigi();
    (void) TrmGT40();
    (void) TrmH19();
    (void) TrmI400();
    (void) TrmMiniB();
    (void) TrmSun();
    (void) TrmTEK4025();
    (void) TrmTERM("");
    (void) TrmVT100("");
    (void) TrmXTERM();
}
#endif	/* lint */

/* Trm.c ends here */
