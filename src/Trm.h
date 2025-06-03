/* Trm.h	Terminal control module header file
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Files that must be included before this file:
 *	"config.h"  for map.h
 *	"defs.h"    for SysIntVar
 *
 * See the file doc/termdriver.doc for details on how terminal drivers work.
 * 				   
 * The names defined here consist of a short prefix of uppercase letters that
 * identifies the class of object that the variable is associated with.  The
 * rest of the name contains only alphanumerics (no separators such as '_' or
 * '-') in which all letters are lowercase except the uppercase initial
 * letters of the words within the name.  If the name is that of a variable,
 * the initial letter of the name is lowercase.  If the name is that of a
 * function, the initial letter of the name is uppercase.  For example
 *
 *	TTYdeviceName	    a variable of the class TTY
 *	TTUpdateFrame	    a function of the class TT
 *
 * In general, the phrase "Tty" in identifiers refers to the interface
 * device that programs use to talk to terminals, and "Term" refers to the
 * terminal itself.  For instance, TtyDeviceName is the name of a special
 * file, such as "/dev/ttyi4", which gives Emacs access to the terminal.
 * TermTypeName is the name of the type of a terminal, such as "vt100".
 * "Kbd" refers to the input device abstraction presented by the terminal
 * driver, which may have mouse movements encoded as keystrokes.  "Dsp"
 * refers to the output display device abstraction presented by the
 * terminal driver.  "Trm" refers to "Kbd" and "Dsp" collectively.
 *
 */

#ifndef TrmH
#define TrmH

/* +++ CONFIG +++ */
#define TERMINFO	TRUE
				/* Set TERMINFO TRUE if your system has the
				 * terminfo library.  It does if there is a
				 * directory /usr/lib/terminfo.  Usually it is
				 * found only on System V.
				 */
#define GENERICTERM	TRUE
				/* TRUE to use a generic terminal driver
				 * (terminfo if TERMINFO, termcap otherwise)
				 * for terminal types that have no driver of
				 * their own.
				 */

#define FRAMEMGR	TRUE
				/* TRUE to provide Emacs functions for
				 * managing multiple display frames, such as
				 * moving, reshaping, opening and closing.
				 */
#define CHANGEFONT	TRUE
				/* TRUE to compile code to allow the session
				 * font to be changed on the fly.  This
				 * requires that the terminal driver define a
				 * TTXxxFont functions.  Define this FALSE if
				 * compiling only for terminals that lack
				 * multiple fonts.
				 */
#define DEBUGTRM	FALSE
				/* Include code for debugging terminal
				 * drivers, which reports which driver is
				 * being used, its internal state, etc.
				 */

#define MAXTERMS	5	/* max # terminals per session */
#define MAXFRAMES	20	/* max # frames per session */
#define MAXFONTS	64	/* max # fonts per terminal */

/* --- CONFIG --- */

#include "SysTypes.h"

#include "DspTextFrame.h"	/* COLOR */
#include "Chan.h"		/* Channel */
#include "keyboard.h"		/* CmdDispatcher */


/* The TrmPrintfx macros printf the given arguments onto the current
 * terminal's file.  This should only be used by terminal drivers, and only
 * when the terminal is known to be connected to a FILE.
 */
#define TrmPrintf(s)		    TTputstring (s)
#define TrmPrintf2(s,a)		    Fprintf (TToutFILE,s,a)
#define TrmPrintf3(s,a,b)	    Fprintf (TToutFILE,s,a,b)
#define TrmPrintf4(s,a,b,c)	    Fprintf (TToutFILE,s,a,b,c)
#define TrmPrintf5(s,a,b,c,d)	    Fprintf (TToutFILE,s,a,b,c,d)
#define TrmPrintf6(s,a,b,c,d,e)	    Fprintf (TToutFILE,s,a,b,c,d,e)
#define TrmPrintf7(s,a,b,c,d,e,f)   Fprintf (TToutFILE,s,a,b,c,d,e,f)
#define TrmPrintf10(s,a,b,c,d,e,f,g,h,i) Fprintf(TToutFILE,s,a,b,c,d,e,f,g,h,i)

/*======================================================================*/


#if COLOR
typedef short ColorIndex;	/* color index given to driver TTSetColor */
#endif

#define MaxFontNameLen  55	 /* 50 + ".ddd" suffix */

/***********************************************************************\
*								        *
* 				Emacs Font object		        *
*								        *
\***********************************************************************/


typedef struct EmacsFont {
    FontIndex	fn_fontIndex;	    /* index into TTfonts of this EmacsFont. */

    TrmIndex	fn_parentTrm;	    /* Trm on which this font is defined; it
				     * appears in that Trm's t_fonts table.
				     * If no parent term (only the zombie root
				     * font has not parent term), this is -1.
				     */
    char    fn_fullName[MaxFontNameLen+1];   /* Full name of this font. */
    char    fn_familyName[MaxFontNameLen+1];
    int	    fn_pointSize;
    boolean fn_isFixedPitch;	    /* TRUE if this font is fixed pitch.
				     */
    short   fn_charWidth;	    /* width of chars if fixed pitch */
    short   fn_charHeight;	    /* height of chars if all the same */
    short   fn_baseLine;	    /* character baseline measured from bottom
				     * of character cell
				     */
    char    fn_charWidths[256];	    /* For a character 'c' fontCharWidths[c]
				     * is positive iff the character c has a
				     * graphic rendition in the current font.
				     */
    char    *fn_driverData;	    /* This is a generic object pointer that
				     * the terminal driver may fill in with
				     * something that identifies the font
				     * within the driver, such as a
				     * window-system font descriptor.
				     */
} EmacsFont;

extern FontIndex  curFontIndex;
extern FontIndex  NewFont ();
extern EmacsFont *curFont;

#define CURFNT	    curFont->

#define FNparentTrm		CURFNT fn_parentTrm
#define FNfullName		CURFNT fn_fullName
#define FNfamilyName		CURFNT fn_familyName
#define FNpointSize		CURFNT fn_pointSize
#define FNisFixedPitch		CURFNT fn_isFixedPitch
#define FNcharWidth		CURFNT fn_charWidth
#define FNcharHeight		CURFNT fn_charHeight
#define FNbaseLine		CURFNT fn_baseLine
#define FNcharWidths		(CURFNT fn_charWidths)
#define FNdriverData		CURFNT fn_driverData

/***************************************************************************\
*									    *
*			Instance variables				    *
*									    *
\***************************************************************************/

/* This section contains things that are unique to each instance of 
 * terminal.
 */

/***************************************************************************\
*									    *
*			    Trm object manager				    *
*									    *
\***************************************************************************/

typedef struct TrmMgr {
    char	    tm_termTypeName[MAXTTYNAMELEN+1];
				/* This is filled in at the beginning
				 * of the session before the driver's setup
				 * function is called.  It is the string
				 * returned by terminal-type.  Terminal
				 * drivers may refer to it, though it is
				 * already passed as an argument to the
				 * driver setup function (TrmXxx).
				 */
    char	    tm_termDeviceName[MAXDSPLINELEN+1];
				/* This holds the name of the display/keyboard
				 * device that the driver is using, if it is
				 * different from the controlling terminal
				 * named by TtyDeviceName is filled in at the
				 * beginning of the session before the
				 * driver's setup function is called.  It is
				 * the string returned by display-name.
				 * Terminal drivers may refer to it to decide
				 * how to connect to a display server, etc.
				 * This will be a null string unless the
				 * session wants the driver to use a
				 * particular display.
				 */
    TrmIndex	    tm_trmIndex;	    /* index of this Trm */

    boolean	    tm_kbdIsTty; /* KbdIsTty is TRUE if the input device is
				  * the controlling tty, so that the modes of
				  * that tty must be changed to settings
				  * suitable for Emacs upon startup and when
				  * resuming after a pause.  This is set to
				  * FALSE if the controlling terminal cannot
				  * be determined at startup.  KbdIsTty may
				  * also be set to FALSE by a terminal driver
				  * if it uses some other input device as
				  * keyboard, so that the modes of the
				  * controlling tty will be left alone.  This
				  * must be set in the driver's TrmXxx setup
				  * function, before the first call to
				  * ResumeDsp et al.
				  */
    /* State of Frames on this terminal
     */
    FrameIndex	    tm_frames[MAXFRAMES];   /* List of DspFrames active on
					     * this terminal.
					     */
    FrameIndex	    tm_numFrames;	    /* Number of frames active on this
					     * terminal.  This will be zero
					     * if the terminal is open but
					     * has no active frames.
					     */
    FrameIndex	    tm_curFrameIndex;	    /* global frame index of the
					     * current frame for this
					     * terminal.  This is the frame
					     * that will be made current when
					     * this terminal becomes the
					     * current terminal.
					     */

    FrameIndex	    tm_focusFrameIndex;	    /* global index of frame that has
					     * has input focus, or -1 if no
					     * frame has input focus
					     */

    boolean	    tm_termAborted; /* TRUE if the terminal has been destroyed
				     * by something other than Emacs, as when
				     * the NeWS or X server goes away.  This
				     * is set when TTGetEvent returns
				     * EC_Abort, which informs Emacs that
				     * something else has already taken down
				     * the terminal and that Emacs should not
				     * try to do anything further to it.  No
				     * terminal driver functions will be
				     * called after a terminal has been
				     * aborted, except for the following:
				     * 
				     *	TTSwitchTrm
				     *	TTSwitchFrame
				     *	TTSuspendFrame
				     *	TTSuspendTrm
				     *	TTDestroyFrame
				     *	TTDestroyTrm
				     */
    boolean	    tm_termStarted;	    /* TRUE if the Kbd and Dsp devices
					     * of this Trm have been started.
					     * This is used to avoid setting
					     * terminal modes until we really
					     * have to.
					     */
    boolean	    tm_singleFrame;	    /* TRUE if this Trm may have only
					     * one frame.  This is used by the
					     * NewFrame methods to decide
					     * whether to create a new Trm for
					     * each new frame.
					     */
    /* State of Fonts on this terminal
     */
    EmacsFont	   *tm_fonts[MAXFONTS];     /* List of fonts active on
					     * this terminal.
					     */
    FontIndex	    tm_numFonts;	    /* Number of frames active on this
					     * terminal.
					     */
} TrmMgr;

#define t_kbdIsTty	    t_trmMgr.tm_kbdIsTty
#define t_termTypeName	    t_trmMgr.tm_termTypeName
#define t_termDeviceName    t_trmMgr.tm_termDeviceName
#define t_trmIndex	    t_trmMgr.tm_trmIndex
#define t_frames	    t_trmMgr.tm_frames
#define t_numFrames	    t_trmMgr.tm_numFrames
#define t_curFrameIndex	    t_trmMgr.tm_curFrameIndex
#define t_focusFrameIndex   t_trmMgr.tm_focusFrameIndex
#define t_termAborted	    t_trmMgr.tm_termAborted
#define t_termStarted	    t_trmMgr.tm_termStarted
#define t_singleFrame	    t_trmMgr.tm_singleFrame
#define t_fonts		    t_trmMgr.tm_fonts
#define t_numFonts	    t_trmMgr.tm_numFonts

/***************************************************************************\
*									    *
*			    Display Device				    *
*									    *
\***************************************************************************/

typedef struct DspDevice {
    boolean d_inWindowMgr;	/* TRUE if running under some window manager,
				 * e.g.  X, Suntools, mex.  Set by the driver,
				 * defined in dispctl.c.  Accessible to MLisp
				 * as in-window-manager.
				 */
    int	    d_dspIsBitmap;	/* Set by Trm.c$ChooseDriver to tell the
				 * driver whether to use a special bitmap
				 * display, or to treat the display as an
				 * ascii terminal.  Typically, a bitmap
				 * display can be used as an ascii terminal in
				 * a "terminal emulator" mode, or as a
				 * graphics display upon which characters are
				 * drawn using graphics primitives.  The
				 * driver's setup function (TrmXxx) interprets
				 * the value of DspIsBitmap as follows
				 *
				 *		1   try to use bitmap
				 *		0   do not use bitmap
				 *	       -1   lets the driver decide
				 *
				 * The driver sets DspIsBitmap to 1 (TRUE) if
				 * it is actually using the bitmap, and to 0
				 * (FALSE) if it is not using the bitmap.  If
				 * a driver sets DspIsBitmap to -1 (DONTCARE),
				 * it will automatically be set to FALSE
				 * before any user MLisp code is executed.
				 * Defined in dispctl.c.  Accessible to MLisp
				 * as display-is-bitmap.
				 */

    SysIntVar	d_visibleBell;	    /* If true and the terminal will support
				     * it then the screen will flash instead
				     * of feeping.
				     */

    /* device output
     */
    SysIntVar	d_outputThreshhold;

} DspDevice;


#define CURDSP	    t_dspDevice.

#define t_inWindowMgr		CURDSP d_inWindowMgr
#define t_dspIsBitmap		CURDSP d_dspIsBitmap
#define t_visibleBell		CURDSP d_visibleBell
#define t_outputThreshhold	CURDSP d_outputThreshhold

#define TTinWindowMgr		CURTRM	t_inWindowMgr
#define TTdspIsBitmap		CURTRM	t_dspIsBitmap
#define TTvisibleBell		CURTRM	t_visibleBell
#define TToutputThreshhold	CURTRM	t_outputThreshhold




/***************************************************************************\
*									    *
* 			Character Terminal Instance			    *
*									    *
\***************************************************************************/

#define MissingFeature 99999
				/* IC and IL overheads should be set to
				 * MissingFeature value if the corresponding
				 * feature is missing.
				 */

/* Costs are expressed as number_affected * mf + ov.
 *	    Cost to insert one character: 1 * ICmf+ICov
 *	    Cost to delete n characters:  n * DCmf+DCov
 * Line costs are different because they have a pad factor.  Cost to
 * insert n lines at line l:
 *	    n * (ILnov + (length+1-l) * ILnpf) + ILov + (length+1-l) * ILpf
 * nov is the per-line cost, ov is the per-insert-op cost,
 * npf is the per-line pad, pf is the per-insert-op pad.
 * If the terminal lacks a capability, set the pad factor to zero and
 * set the overhead to MissingFeature.
 */
typedef struct CharTrm {

    int		td_lines, td_columns;	/* size of terminal screen */
    int		td_needspaces;		/* set from insert_null_glitch */
    int		td_hasMeta;		/* set from has_meta_key */
    int		td_padc;		/* set from pad_char */

    /* Insert/delete line/char costs
     */
    double	c_ILnpf;
    int		c_ILnov;
    double	c_ILpf;
    int		c_ILov;
    double	c_DLnpf;
    int		c_DLnov;
    double	c_DLpf;
    int		c_DLov;

    double	c_ICmf;		/* insert character multiply factor */
    int		c_ICov;		/* insert character overhead */
    double	c_DCmf;		/* delete character multiply factor */
    int		c_DCov;		/* delete character overhead */

} CharTrm;

#define CURCT	    t_charTrm.

#define t_lines			CURCT td_lines
#define t_columns		CURCT td_columns
#define t_needspaces		CURCT td_needspaces
#define t_HasMeta		CURCT td_hasMeta
#define t_padc			CURCT td_padc

#define t_ICov			CURCT c_ICov
#define t_DCov			CURCT c_DCov
#define t_ILov			CURCT c_ILov
#define t_DLov			CURCT c_DLov

#define t_ILpf			CURCT c_ILpf
#define t_ILnov			CURCT c_ILnov
#define t_ILnpf			CURCT c_ILnpf
#define t_DLpf			CURCT c_DLpf
#define t_DLnov			CURCT c_DLnov
#define t_DLnpf			CURCT c_DLnpf
#define t_DCmf			CURCT c_DCmf
#define t_ICmf			CURCT c_ICmf

#define TTLines				CURTRM t_lines
#define TTColumns			CURTRM t_columns

#define TTICov				CURTRM t_ICov
#define TTDCov				CURTRM t_DCov
#define TTILov				CURTRM t_ILov
#define TTDLov				CURTRM t_DLov

#define TTILpf				CURTRM t_ILpf
#define TTILnov				CURTRM t_ILnov
#define TTILnpf				CURTRM t_ILnpf
#define TTDLpf				CURTRM t_DLpf
#define TTDLnov				CURTRM t_DLnov
#define TTDLnpf				CURTRM t_DLnpf
#define TTDCmf				CURTRM t_DCmf
#define TTICmf				CURTRM t_ICmf

/***************************************************************************\
*									    *
* 		   Trm object instance	variables			    *
*									    *
\***************************************************************************/


#define TTttyDevice			CURTRM t_ttyDevice
#define TTdspDevice			CURTRM t_dspDevice

#define TTtermTypeName			CURTRM t_termTypeName
#define TTtermDeviceName		CURTRM t_termDeviceName
#define TTtrmIndex			CURTRM t_trmIndex
#define TTframes			CURTRM t_frames
#define TTnumFrames			CURTRM t_numFrames
#define TTkbdIsTty			CURTRM t_kbdIsTty
#define TTfocusFrameIndex		CURTRM t_focusFrameIndex

#define TTsingleFrame			CURTRM t_singleFrame
#define TTfonts				CURTRM t_fonts
#define TTnumFonts			CURTRM t_numFonts

#define	TTuseTabs			CURTRM t_usetabs

#define IsTrmStarted(trm)    ((trm) && (trm)->t_termStarted)


/*======================================================================*/

#define CURDSP	    t_dspDevice.
#define CURCT	    t_charTrm.

/***************************************************************************\
*									    *
*			    Class variables				    *
*									    *
\***************************************************************************/

#define TRMCLASSPTR	FALSE
				/* TRUE to keep pointer to separately
				 * allocated TrmClass in the Trm struct, FALSE
				 * to keep the TrmClass itself within the Trm.
				 */

#if TRMCLASSPTR
#define CURTRMCLASS t_class->
#else
#define CURTRMCLASS t_class.
#endif

#define	t_ModuleClass		CURTRMCLASS tc_ModuleClass
#define	t_TrmMgrClass		CURTRMCLASS tc_TrmMgrClass
#define	t_InputMgrClass		CURTRMCLASS tc_InputMgrClass
#define	t_DspDeviceClass    	CURTRMCLASS tc_DspDeviceClass
#define	t_CharTrmClass		CURTRMCLASS tc_CharTrmClass
#define	t_CursorMotionClass 	CURTRMCLASS tc_cursorMotionClass
#define	t_TimerClass		CURTRMCLASS tc_TimerClass
#define	t_SounderClass		CURTRMCLASS tc_SounderClass
#define	t_TermInfoClass		CURTRMCLASS tc_TermInfoClass
#define	t_TermInfoPlusClass 	CURTRMCLASS tc_TermInfoPlusClass

#define CURMDL	    t_ModuleClass.
#define CURTMGRCL   t_TrmMgrClass.
#define CURIMCL	    t_InputMgrClass.
#define CURDSPCL    t_DspDeviceClass.
#define CURCTRMCL   t_CharTrmClass.
#define CURTICL	    t_TermInfoClass.
#define CURTIPCL    t_TermInfoPlusClass.
#define CURCMCL	    t_CursorMotionClass.
#define CURTMRCL    t_TimerClass.
#define CURSNDCL    t_SounderClass.

#define CURG	    (CURTRM t_TermInfoPlusClass).

/* This section contains things that may be shared by many instances of the
 * same type of terminal, e.g., all VT100's.
 */

/***************************************************************************\
*									    *
* 			   General module support			    *
*									    *
\***************************************************************************/

typedef struct ModuleClass {
    char    *m_driverName;	/* the name of the terminal driver that has
				 * been chosen for this session.  This is
				 * filled in by the driver, and is of the form
				 * "TrmXxx (brief description)" where TrmXxx
				 * is the name of the driver, and the
				 * description tells what the driver does that
				 * is special.
				 */
    char    *m_supfile;		/* the name of a terminal-specific support
				 * MLisp file.  If driver fills in this field
				 * with a file name, emacs.c$LoadStartupFiles
				 * loads that file along with the other
				 * startup files.  Otherwise, it tries to load
				 * ${TERM}.ml
				 */
    int	    (*m_DefSyms) ();	/* invoked exactly once per session; never
				 * invoked in a dumped image
				 */

} ModuleClass;


#define t_DefSyms		CURMDL m_DefSyms
#define t_driverName		CURMDL m_driverName
#define t_supfile		CURMDL m_supfile



/***************************************************************************\
*									    *
*			      Input Event Handler			    *
*									    *
\***************************************************************************/

typedef struct InputMgrClass {
    int	    (*i_GetEvent) (/* Channel *ch; InputEvent *evp; */);
				/* Reads the next input event (keypress, mouse
				 * button, mouse motion, timeout) from the
				 * input device.  If AwaitEvent has not said
				 * that an input event has occurred, this may
				 * block until an event occurs.
				 */
    boolean    (*i_CommandEventPending) ();
				/* Returns nonzero if command input events
				 * (NOT mouse motions) are waiting to be read
				 * by TTGetEvent.  Accepts no args.
				 */

    boolean    (*i_BufEventPending) ();
				/* Returns nonzero if any events (including
				 * mouse motions) are waiting to be read by
				 * TTGetEvent.  This usually indicates events
				 * that have been buffered internally within
				 * the terminal driver.  Accepts no args.
				 */

} InputMgrClass;


#define t_AwaitEvent		CURIMCL i_AwaitEvent

/* These will later be taken over by the channel.
 */
#define t_GetEvent		CURIMCL i_GetEvent
#define t_CommandEventPending	CURIMCL i_CommandEventPending
#define t_BufEventPending	CURIMCL i_BufEventPending


/***************************************************************************\
*									    *
* 			Display device class				    *
*									    *
\***************************************************************************/

typedef struct DspDeviceClass {
    /* Sending output
     */
    int	    (*d_putstring) (/* char *s; */);
				/* Writes a string of characters to the
				 * terminal device at the current cursor
				 * position (without appending newline, as
				 * puts does).  Does not update TTcurX.
				 */
    int	    (*d_putc) (/* char c; */);
				/* Writes a single character to the terminal
				 * device.  This is given as an argument to
				 * TTtputs.
				 */
    int	    (*d_writecstr) (/* char *s; int *l; */);
				/* Writes a string of the given length to the
				 * terminal device.
				 */

    /* Output device control
     */
    int	    (*d_FlushOutput) ();    /* FlushOutput sends the output that has
				     * been queued by Emacs but has not yet
				     * been actually sent to the terminal.
				     * Accepts no args.
				     */

    int	    (*d_FlushOutputSlowly) (); /* FlushOutputSlowly flushes the output
					* queue (e.g., stdout) and tries to
					* prevent the system tty driver from
					* buffering the output by sleeping
					* when necessary to keep too much
					* unsent output from accumulating in
					* the system tty driver.  Accepts no
					* args.
				        */

} DspDeviceClass;


#define t_putc			CURDSPCL d_putc
#define t_putstring		CURDSPCL d_putstring
#define t_writecstr		CURDSPCL d_writecstr

#define t_FlushOutput		CURDSPCL d_FlushOutput
#define t_FlushOutputSlowly	CURDSPCL d_FlushOutputSlowly


/***************************************************************************\
*									    *
*			    Trm object manager				    *
*									    *
\***************************************************************************/


/* FrameShape is the type given to frame shape specification strings that are
 * interpreted by the terminal driver.
 */
#define FrameShape char

/* These are mouse cursor indices passed to the driver's d_SetMouseCursor
 * function.  NOTE:  These are experimental and will probably change or go
 * away.
 */
#define CURSOR_TEXT	    0
#define CURSOR_MODELINE	    1

typedef struct TrmMgrClass {
    /* Trm management
     */
    success (*d_CreateTrm) (/* TrmIndex ti; */);
				    /* Creates a new terminal object, which
				     * may manage one or more display frames.
				     * This may be a system tty device, a
				     * window system server connection, etc.
				     * Returns SUCCEED if the terminal was
				     * created successfully, or FAIL if the
				     * frame couldn't be created.
				     */
    success (*d_DestroyTrm) (/* TrmIndex ti; */);
				    /* Destroys a Trm previously created
				     * by CreateTrm.  Accepts the Trm ID
				     * number returned by CreateTrm as the
				     * argument identifying the Trm to be
				     * deleted.
				     */
    success (*d_SwitchTrm) (/* TrmIndex ti; */);
				    /* Makes the terminal whose ID number is
				     * given as an argument be the current
				     * Trm, on which subsequent display
				     * updates, etc. will be done.
				     */
    int	    (*d_ResumeTrm) (/* TrmIndex ti; */);
				    /* Prepare the given terminal object,
				     * previously created by TTCreateTrm, for
				     * use as an Emacs display.  This must be
				     * done before any frames are created,
				     * etc.  This is done just after a
				     * terminal is first created, and when it
				     * is restarted after being suspended.
				     */
    int	    (*d_SuspendTrm) (/* TrmIndex ti; */);
				    /* Temporarily take down the given
				     * terminal object, so it may be
				     * restarted by TTResumeTrm.  This is
				     * invoked when pausing the session.
				     */
    int	    (*d_OldInit) (/* int baud; int usesTabs; */);
				    /* For compatibility with old drivers
				     * only.  This is called at startup and
				     * when resuming after a pause.  This
				     * function is passed the baud rate
				     * (TTYbaudRate) as an integer (e.g., 1200
				     * or 9600), and a boolean flag
				     * (TTYusesTabs) that is TRUE if the
				     * terminal reponds properly to tab
				     * characters.  New drivers should use the
				     * ResumeTrm function, and refer to the
				     * TTY variables directly rather than
				     * relying on the passed arguments.
				     */
    /* Frame management
     */
    TrmFrameIndex (*d_CreateFrame) (/* FrameIndex globalID; */);
				    /* Creates a new frame on the display
				     * screen.  This is usually a window
				     * maintained by a window-system.  Accepts
				     * the global FrameID that identifies the
				     * parent frame.  Returns the frame ID of
				     * the newly created frame within its
				     * owning Trm.  This TrmFrameID is
				     * distinct from the parent's global
				     * FrameID.  Returns -1 if the frame
				     * couldn't be created.
				     */
    success (*d_DestroyFrame) (/* FrameIndex fi; */);
				    /* Destroys a frame previously created
				     * by CreateFrame.  Accepts the frame ID
				     * number returned by CreateFrame as the
				     * argument identifying the frame to be
				     * deleted.
				     */
    success (*d_SwitchFrame) (/* FrameIndex fi; */);
				    /* Makes the frame whose ID number is
				     * given as an argument be the current
				     * frame in which display will be drawn.
				     */
    int	    (*d_ResumeFrame) (/* FrameIndex fi; */);
				    /* Start the frame, making it visible and
				     * preparing it for subsequent display
				     * operations.  This is called by
				     * ResumeFrame.
				     */
    int	    (*d_SuspendFrame) (/* FrameIndex fi; */);
				    /* clean up terminal settings.  Called by
				     * SuspendFrame.
				     */
    /* Frame control operations
     */
    success    (*d_UpdateFrame) ();
				    /* Updates the current frame.  Accepts no
				     * arguments.  This is called by the frame
				     * manager when the frame is to be updated
				     * to account for changes in the viewed
				     * object.  If TTUpdateFrame returns FAIL,
				     * the default frame update mechanism will
				     * be used to update the frame.  If
				     * TTUpdateFrame returns SUCCEED, it is
				     * assumed to have done everything
				     * necessary to update the frame, and
				     * nothing further will be done about it.
				     * This is generally used by terminal
				     * drivers that need to respond to
				     * changing frame sizes -- this procedure
				     * is where the size change calculations
				     * should be done.
				     */
    int	    (*d_SetMouseCursor) (/* int index; */);
				    /* Set the mouse cursor for the current
				     * frame to the one identified by the
				     * given index.  The mouse cursor will
				     * thereafter assume this shape whenever
				     * it is over this frame.
				     */
    int	    (*d_MouseCursorToXY) (/* int x, y; */);
				    /* Move the mouse cursor to the given
				     * character position within this frame.
				     */
    int	    (*d_UpdateBegin) ();    /* Called just before updating the frame.
				     * Most drivers remove the mouse cursor,
				     * etc.  in this method.
				     */
    int	    (*d_UpdateEnd) ();	    /* Called just after updating the frame.
				     */
    int	    (*d_reset) ();	    /* Places current frame in a known state.
				     */
    int	    (*d_flash) ();	    /* Flash the screen -- not set if this
				     * terminal type won't support it.
				     */
#if CHANGEFONT
    /* Font management
     */
    int	    (*d_OpenFont) (/* EmacsFont *fn; */);
				    /* Open the font described by the given
				     * EmacsFont object, and fill in the
				     * EmacsFont object with the info on the
				     * font actually used.  Returns an integer
				     * font index if it worked, or FAIL (-1)
				     * if the font could not be opened.
				     */
    int	    (*d_CloseFont) (/* EmacsFont *fn; */);
				    /* Free resources associated with the
				     * given font.
				     */
    int     (*d_SetFrameFont) (/* EmacsFont *fn; */);
				    /* Sets the frame's default font to the
				     * one given.  This is the font whose
				     * metrics determine the dimensions of the
				     * frame.  TTSetFont may be called to
				     * cause characters to appear in a
				     * different font, but the character cell
				     * dimensions will still be determined by
				     * the frame's default font.  Because
				     * the new font may have different
				     * metrics than the previous default font,
				     * TTSetFrameFont may causes the client
				     * drawing area of the frame to have
				     * different client dimensions than before,
				     * even though its dimensions in parent
				     * coordinates does not change.  Thus,
				     * TTSetFrameFont usually results in an
				     * EC_ClientResized event.
				     */
    int     (*d_SetFont) (/* EmacsFont *fn; */);
				    /* Arranges that characters drawn
				     * hereafter will appear in the given
				     * font, until another call to TTSetFont
				     * switches to a different font.
				     */
#endif	/* CHANGEFONT */

#if FRAMEMGR
    /* There is no SetFrameClientLocation because the location of the client
     * canvas within its parent, the frame canvas, is determined by its frame
     * class.
     */
    int		(*d_SetFrameClientSize) (/* int w, h; */);
				    /* Resizes the frame so that the client
				     * (drawing) canvas has the given size, in
				     * frame (view) coordinates.  This is
				     * distinct from the frame shape, which
				     * gives the size of the entire frame.
				     * For text frames, these dimensions are
				     * in character cell units.
				     */
    int		(*d_GetFrameClientSize) (/* int *wp, *hp; */);
				    /* Returns the current size of the client
				     * (drawing) canvas in frame coordinates
				     * (e.g.  character cells for textframes).
				     */
    int	    (*d_SetFrameShape) (/* FrameShape *shape; */);
				    /* Reshapes the current frame according to
				     * the shape specification string, which
				     * makes sense to the driver but not
				     * necessarily to anything else.  It is
				     * intended for restoring shapes saved by
				     * GetFrameShape.  The shape specification
				     * string might simply be four integer
				     * dimensions, or it might be a PostScript
				     * description of a path.
				     */
    int		 (*d_SetFrameDefaultShape) (/* FrameShape *shape; */);
				    /* sets the frame shape used for newly
				     * created frames.  If no default is set,
				     * most drivers ask the user to indicate
				     * the shape somehow (eg dragging out its
				     * bounding box with the mouse).
				     */
    int	    (*d_GetFrameShape) (/* FrameShape *s, len */);
				    /* Fills in the given FrameShape,
				     * specifying the shape of the current
				     * frame.  This string may be given to
				     * SetFrameShape to restore the frame to
				     * its shape.  The shape specification
				     * string makes sense to the driver but
				     * not necessarily to anything else.  It
				     * is intended for restoring shapes saved
				     * by GetFrameShape.
				     */
    int		(*d_SetFrameSize) (/* int w, h; */);
					/* Resizes the frame so that the frame
					 * canvas itself has the given size in
					 * its parent coordinate system.
					 */
    int		(*d_GetFrameSize) (/* int *wp, *hp; */);
					/* Returns the size of the canvas
					 * itself has the given size in its
					 * parent coordinate system.
					 */
    int		(*d_SetFrameLocation) (/* int x, y; */);
					/* Moves the frame so that its origin
					 * lies at the given point in frame
					 * parent coordinates.
					 */
    int		(*d_GetFrameLocation) (/* int *xp, *yp; */);
					/* Returns the current location of the
					 * frame in frame parent coordinates.
					 */
    int		(*d_FrameIsOpen) (/* boolean *open; */);
					/* Sets the given boolean to TRUE if
					 * the current frame is open, or
					 * to FALSE if it is closed (iconic).
					 * This makes sense only for drivers
					 * that support iconified Emacs
					 * frames.
					 */
    int	    (*d_CloseFrame) ();		/* Closes (iconifies) the current
					 * frame.  This makes sense only for
					 * drivers that support iconified
					 * Emacs frames.
					 */
    int	    (*d_OpenFrame) ();		/* Opens (deiconifies)) the current
					 * frame.  This makes sense only for
					 * drivers that support iconified
					 * Emacs frames.
					 */
    int	    (*d_HideFrame) ();		/* Makes the current frame invisible;
					 * removes it from the screen
					 * temporarily so that it may be
					 * restored by ShowFrame.
					 */
    int	    (*d_ShowFrame) ();		/* Makes the current frame visible,
					 * after it has been made invisible by
					 * HideFrame.
					 */
    int	    (*d_FrameToBottom) ();	/* Puts the current frame on the
					 * bottom of the scene, so that
					 * overlapping frames obscure it.
					 */
    int	    (*d_FrameToTop) ();		/* Puts the current frame on the
					 * top of the scene, so that it
					 * obscures other frames that it
					 * overlaps.
					 */
    int	    (*d_FrameGrabInputFocus) ();
					/* Assigns the input focus to the
					 * current frame, so that subsequent
					 * user input events will be directed
					 * at that frame.
					 */
    int	    (*d_FocusIn) ();
					/* Called when this frame gets the
					 * input focus.
					 */
    int	    (*d_FocusOut) ();
					/* Called when this frame loses the
					 * input focus.
					 */
    int	    (*d_SetFrameLabel) (/* char *s; */);
					/* Sets the frame label of the current
					 * frame to the given string.
					 */
    int	    (*d_GetFrameLabel) (/* char *s, maxlen */);
					/* Fills in the given string with the
					 * label of the current frame.
					 */
    int	    (*d_SetIconLabel) (/* char *s; */);
					/* Sets the icon label of the current
					 * frame to the given string.
					 */
    int	    (*d_GetIconLabel) (/* char *s, maxlen */);
					/* Fill in the given string with the
					 * icon label of the current frame.
					 */
    int	    (*d_SetIconImage) (/* char *s; */);
					/* Sets the icon of the current
					 * frame as specified by the given
					 * image specification string.  The
					 * meaning of the string is entirely
					 * up to the driver.  The string
					 * might be the name of the icon in
					 * some database or font, the name of
					 * a file describing its bitmap, or a
					 * PostScript program that draws the
					 * icon image.  The string may also
					 * give an integer index.
					 */
    int	    (*d_GetIconImage) (/* char *s, maxlen */);
					/* Fills in the given string with a
					 * representation of the icon image of
					 * the current frame.  This may be the
					 * name of the icon in some database
					 * or font, the name of a file
					 * describing its bitmap, or a
					 * PostScript program that draws the
					 * icon image.  The string may also
					 * give an integer index.  This string
					 * may be given to TTSetIconImage to
					 * restore the icon to the present
					 * image.
					 */
    int	    (*d_SetIconLocation) (/* int x, y; */);
					/* Moves the icon to the given
					 * location specified in the
					 * coordinate system of its parent.
					 */

#endif	/* FRAMEMGR */
#if COLOR
    int	    (*d_SetColor) (/* ColorIndex ci; */);
					/* Arranges that future graphics
					 * images be rendered in the color
					 * whose color index is given.  The
					 * color index is an integer that
					 * makes sense to the driver, but not
					 * necessarily to anything else in
					 * Emacs.
					 */
    int	    (*d_SetColorScheme) (/* char *colorscheme; */);
					/* Set the color scheme of the current
					 * frame according to the given
					 * specifier string.  This consists of
					 * four decimal numbers that give the
					 * color indices of the foreground,
					 * background, highlighted foreground,
					 * and highlighted background colors.
					 */
#endif /* COLOR */
} TrmMgrClass;


#define t_CreateTrm		CURTMGRCL d_CreateTrm
#define t_DestroyTrm		CURTMGRCL d_DestroyTrm
#define t_SwitchTrm		CURTMGRCL d_SwitchTrm
#define t_ResumeTrm		CURTMGRCL d_ResumeTrm
#define t_OldInit		CURTMGRCL d_OldInit
#define t_SuspendTrm		CURTMGRCL d_SuspendTrm

#define t_CreateFrame		CURTMGRCL d_CreateFrame
#define t_DestroyFrame		CURTMGRCL d_DestroyFrame
#define t_SwitchFrame		CURTMGRCL d_SwitchFrame
#define t_ResumeFrame		CURTMGRCL d_ResumeFrame
#define t_SuspendFrame		CURTMGRCL d_SuspendFrame

#define t_UpdateBegin		CURTMGRCL d_UpdateBegin
#define t_UpdateEnd		CURTMGRCL d_UpdateEnd
#define t_UpdateFrame		CURTMGRCL d_UpdateFrame

#define t_reset			CURTMGRCL d_reset
#define t_flash			CURTMGRCL d_flash

#define t_OpenFont		CURTMGRCL d_OpenFont
#define t_SetFrameFont		CURTMGRCL d_SetFrameFont
#define t_SetFont		CURTMGRCL d_SetFont
#define t_CloseFont		CURTMGRCL d_CloseFont

#define t_SetMouseCursor	CURTMGRCL d_SetMouseCursor
#define t_MouseCursorToXY	CURTMGRCL d_MouseCursorToXY

#if FRAMEMGR
#define t_SetFrameClientSize	CURTMGRCL d_SetFrameClientSize
#define t_GetFrameClientSize	CURTMGRCL d_GetFrameClientSize
#define t_SetFrameDefaultShape	CURTMGRCL d_SetFrameDefaultShape
#define t_GetFrameShape		CURTMGRCL d_GetFrameShape
#define t_SetFrameShape		CURTMGRCL d_SetFrameShape
#define t_SetFrameSize		CURTMGRCL d_SetFrameSize
#define t_GetFrameSize		CURTMGRCL d_GetFrameSize
#define t_SetFrameLocation	CURTMGRCL d_SetFrameLocation
#define t_GetFrameLocation	CURTMGRCL d_GetFrameLocation
#define t_FrameIsOpen		CURTMGRCL d_FrameIsOpen
#define t_CloseFrame		CURTMGRCL d_CloseFrame
#define t_OpenFrame		CURTMGRCL d_OpenFrame
#define t_ShowFrame		CURTMGRCL d_ShowFrame
#define t_HideFrame		CURTMGRCL d_HideFrame
#define t_FrameToBottom		CURTMGRCL d_FrameToBottom
#define t_FrameToTop		CURTMGRCL d_FrameToTop
#define t_FrameGrabInputFocus	CURTMGRCL d_FrameGrabInputFocus
#define t_FocusIn		CURTMGRCL d_FocusIn
#define t_FocusOut		CURTMGRCL d_FocusOut
#define t_SetFrameLabel		CURTMGRCL d_SetFrameLabel
#define t_GetFrameLabel		CURTMGRCL d_GetFrameLabel
#define t_SetIconImage		CURTMGRCL d_SetIconImage
#define t_GetIconImage		CURTMGRCL d_GetIconImage
#define t_SetIconLabel		CURTMGRCL d_SetIconLabel
#define t_GetIconLabel		CURTMGRCL d_GetIconLabel
#define t_SetIconLocation	CURTMGRCL d_SetIconLocation
#endif
#if COLOR
#define t_SetColor		CURTMGRCL d_SetColor
#define t_SetColorScheme	CURTMGRCL d_SetColorScheme
#endif

/***************************************************************************\
*									    *
* 		   Display character and graphics drawing		    *
*									    *
\***************************************************************************/

typedef struct CharTrmClass {
    int	    (*g_topos) (/* int row, column; */);
				    /* move the cursor to the indicated
				     * (row,column); (1,1) is the upper left
				     */
    int	    (*g_HLmode) ();	    /* set or reset highlighting */

    success (*g_SetScrollRegion) (/* int n; */);
				    /* set the screen window so that IDline
				     * operations only affect the first n
				     * lines of the screen.  Checks n to make
				     * sure that it does not go past the
				     * screen's boundaries.
				     */
    int	    (*g_INSmode) (/* boolean on; */);
				    /* set or reset character insert mode */

    int	    (*g_inslines) (/* int n; */);
			   	/* insert n lines.  If terminal can't do this,
				 * leave this set to NULL rather than setting
				 * it to NoOperation.
				 */
    int	    (*g_dellines) (/* int n; */);
				/* delete n lines.  If terminal can't do this,
				 * leave this set to NULL rather than setting
				 * it to NoOperation.
				 */
    int	    (*g_blanks) (/* int n; */);
				/* writes given number of spaces on the screen
				 * at the current physical cursor position.
				 * Updates TTcurX.
				 */
    int	    (*g_wipeline) (/* boolean oldHL; int oldWidth; */);
				/* Erase from current cursor position to the
				 * end of the line.  oldHL is TRUE if the line
				 * was formerly highlighted, oldWidth gives
				 * the total number of characters on the
				 * entire line (not just those after the
				 * cursor).
				 */
    int	    (*g_wipescreen) ();	/* erase the entire screen */
    int	    (*g_delchars) (/* int n; */);
				/* delete the n characters that lie to the
				 * right of the current cursor position.
				 */
    int	    (*g_writechars) (/* char *start, *end; */);
				/* Writes characters starting at start, ending
				 * at end, to the screen at the current
				 * physical cursor position, either inserting
				 * or overwriting according to the current
				 * character insert mode.  Updates TTcurX.
				 */

} CharTrmClass;


#define t_topos			CURCTRMCL g_topos
#define t_INSmode		CURCTRMCL g_INSmode
#define t_HLmode		CURCTRMCL g_HLmode
#define t_inslines		CURCTRMCL g_inslines
#define t_dellines		CURCTRMCL g_dellines
#define t_blanks		CURCTRMCL g_blanks
#define t_wipeline		CURCTRMCL g_wipeline
#define t_wipescreen		CURCTRMCL g_wipescreen
#define t_delchars		CURCTRMCL g_delchars
#define t_writechars		CURCTRMCL g_writechars
#define t_SetScrollRegion	CURCTRMCL g_SetScrollRegion


/***********************************************************************\
*								        *
* 			    Terminal Information		        *
*								        *
\***********************************************************************/


#if GENERICTERM && TERMINFO

#undef TRUE		/* curses.h defines TRUE and FALSE */
#undef FALSE
#define  NOMACROS
#include <curses.h>
#undef   NOMACROS

#ifndef TRUE		/* in case curses.h didn't really define them */
#   define TRUE	    (1)
#   define FALSE    (0)
#endif

#include <term.h>
#include <ctype.h>

#else /* !GENERICTERM || !TERMINFO */

struct term {
	char	    *Carriage_return;
	char	    *Column_address;
	char	    *Cursor_address;
	char	    *Cursor_down;
	char	    *Cursor_home;
	char	    *Cursor_left;
	char	    *Cursor_right;
	char	    *Cursor_to_ll;
	char	    *Cursor_up;
	char	    *Row_address;
	char	    *Tab;
	char	    *Back_tab;
	char	    *Cursor_normal;
	char	    *Cursor_visible;
	char	    *Enter_ca_mode;
	char	    *Exit_ca_mode;
	char	    *Newline;

	char	    *Clear_screen;	    /* clear screen */
	char	    *Clr_eol;		    /* clear to end of line */
	char	    *Clr_eos;		    /* clear to end of display */
	char	    *Delete_character;	    /* delete character */
	char	    *Delete_line;	    /* delete line */
	char	    *Enter_delete_mode;	    /* begin delete mode */
	char	    *Enter_insert_mode;	    /* begin insert mode */
	char	    *Enter_standout_mode;   /* begin standout mode */
	char	    *Enter_underline_mode;
	char	    *Enter_bold_mode;	    /* */
	char	    *Enter_dim_mode;	    /* */
	char	    *Enter_reverse_mode;    /* */
	char	    *Exit_attribute_mode;   /* */
	char	    *Exit_delete_mode;	    /* end delete mode */
	char	    *Exit_insert_mode;	    /* end insert mode */
	char	    *Exit_standout_mode;    /* end standout mode */
	char	    *Exit_underline_mode;
	char	    *Insert_character;	    /* insert character */
	char	    *Insert_line;	    /* insert line */
	char	    *Insert_padding;	    /* insert character pad */
	char	    *Parm_insert_line;	    /* insert multiple lines */
	char	    *Parm_delete_line;	    /* delete multiple lines */
	char	    *Parm_ich;		    /* insert multiple characters */
	char	    *Parm_dch;		    /* delete multiple characters */
	char	    *Save_cursor;	    /* save cursor position */
	char	    *Restore_cursor;	    /* restore cursor position */
	char	    *Change_scroll_region;  /* change scrolling region */
	char	    *Scroll_forward;	    /* scroll vert. forward */
	char	    *Scroll_reverse;	    /* scroll vert. reverse */
	char	    *Flash_screen;	    /* visible bell */

	char	    *Init_1string;	    /* terminal init string */
	char	    *Init_2string;	    /* terminal init string */
	char	    *Init_3string;	    /* terminal init string */
	char	    *Keypad_local;	    /* put term out of "keypad xmit" */
	char	    *Keypad_xmit;	    /* put term in "keypad transmit" */
	char	    *Meta_on;		    /* turn on "meta" mode (8th bit) */
        char        *Pad_char;

	int	    Padding_baud_rate;	    /* lowest needing crnl padding */
	int	    Ceol_standout_glitch;
	int	    Magic_cookie_glitch;
	int	    Memory_below;
	int	    Move_insert_mode;
	int	    Move_standout_mode;
	int	    Teleray_glitch;
	int	    Tilde_glitch;
	int	    Transparent_underline;

	int	    Lines;
	int	    Columns;
	int	    Auto_right_margin;
	int	    Init_tabs;
	int	    Eat_newline_glitch;
        int         Has_meta_key;
        int         Insert_null_glitch;
};


#define clear_screen		CUR Clear_screen
#define clr_eol			CUR Clr_eol
#define clr_eos			CUR Clr_eos
#define delete_character	CUR Delete_character
#define delete_line		CUR Delete_line
#define enter_bold_mode		CUR Enter_bold_mode
#define enter_dim_mode		CUR Enter_dim_mode
#define enter_reverse_mode	CUR Enter_reverse_mode
#define enter_delete_mode	CUR Enter_delete_mode
#define enter_insert_mode	CUR Enter_insert_mode
#define enter_standout_mode	CUR Enter_standout_mode
#define enter_underline_mode	CUR Enter_underline_mode
#define exit_delete_mode	CUR Exit_delete_mode
#define exit_insert_mode	CUR Exit_insert_mode
#define exit_standout_mode	CUR Exit_standout_mode
#define exit_underline_mode	CUR Exit_underline_mode
#define exit_attribute_mode	CUR Exit_attribute_mode
#define insert_character	CUR Insert_character
#define insert_line		CUR Insert_line
#define insert_padding		CUR Insert_padding
#define parm_insert_line	CUR Parm_insert_line
#define parm_delete_line	CUR Parm_delete_line
#define parm_ich		CUR Parm_ich
#define parm_dch		CUR Parm_dch
#define change_scroll_region	CUR Change_scroll_region
#define save_cursor		CUR Save_cursor
#define restore_cursor		CUR Restore_cursor
#define scroll_forward		CUR Scroll_forward
#define scroll_reverse		CUR Scroll_reverse
#define flash_screen		CUR Flash_screen

#define init_1string		CUR Init_1string
#define init_2string		CUR Init_2string
#define init_3string		CUR Init_3string
#define keypad_local		CUR Keypad_local
#define keypad_xmit		CUR Keypad_xmit
#define meta_on			CUR Meta_on

#define pad_char                CUR Pad_char
#define has_meta_key		CUR Has_meta_key

#define	auto_right_margin	CUR Auto_right_margin
#define	carriage_return		CUR Carriage_return
#define	column_address		CUR Column_address
#define	cursor_address		CUR Cursor_address
#define	cursor_down		CUR Cursor_down
#define	cursor_home		CUR Cursor_home
#define	cursor_left		CUR Cursor_left
#define	cursor_right		CUR Cursor_right
#define	cursor_to_ll		CUR Cursor_to_ll
#define	cursor_up		CUR Cursor_up
#define	eat_newline_glitch	CUR Eat_newline_glitch
#define	init_tabs		CUR Init_tabs
#define	row_address		CUR Row_address
#define	tab			CUR Tab
#define back_tab		CUR Back_tab
#define cursor_normal		CUR Cursor_normal
#define cursor_visible		CUR Cursor_visible
#define enter_ca_mode		CUR Enter_ca_mode
#define exit_ca_mode		CUR Exit_ca_mode
#define newline			CUR Newline
#define padding_baud_rate	CUR Padding_baud_rate
#define lines			CUR Lines
#define columns			CUR Columns

#define ceol_standout_glitch	CUR Ceol_standout_glitch
#define magic_cookie_glitch	CUR Magic_cookie_glitch
#define memory_below		CUR Memory_below
#define move_insert_mode	CUR Move_insert_mode
#define move_standout_mode	CUR Move_standout_mode
#define teleray_glitch		CUR Teleray_glitch
#define tilde_glitch		CUR Tilde_glitch
#define transparent_underline	CUR Transparent_underline
#define insert_null_glitch      CUR Insert_null_glitch

#endif	/* GENERICTERM && TERMINFO */

typedef struct term TermInfoClass;

#undef	CUR			/* override term.h */
#define CUR			(CURTRM t_TermInfoClass).



/***************************************************************************\
*									    *
*		  Terminal information not supplied by Terminfo		    *
*									    *
\***************************************************************************/

#if MACH_8086 || MACH_80286
#   define	BIG	2000	    /* For 16 bit machines use 2000 */
#else
#   define	BIG	9999	    /* For 32 bit machines use 9999 */
#endif

/* TermInfoPlusClass holds things related to cursor movement optimization
 * that aren't already in terminfo.
 */
typedef struct TermInfoPlusClass {

    /* standard termcap capabilities that have no terminfo analog
     */
    int	    Backspace_moves_left;	/* (bs) term can backspace with ^H */
    int	    Underline_cookie_glitch;    /* (ug) underline leaves n spaces */
    int	    No_carriage_return;		/* (nc) don't send carriage_return */

    /* nonstandard termcap capabilities
     */
    int     No_newline;		    /* (nn) don't send newline */
    char   *Dont_send;		    /* (ds) "don't send" string */
    int	    Cr_does_nl;		    /* (rn) \r performs a \r\n */
} TermInfoPlusClass;


extern char	PC;			/* Pad character */


#define backspace_moves_left	CURG Backspace_moves_left
#define underline_cookie_glitch	CURG Underline_cookie_glitch
#define no_carriage_return	CURG No_carriage_return

#define no_newline		CURG No_newline
#define cr_does_nl		CURG Cr_does_nl
#define dont_send		CURG Dont_send


/***************************************************************************\
*									    *
* 		Character Grid Cursor Movement optimization		    *
*									    *
\***************************************************************************/

typedef struct CursorMotionClass {

    boolean cm_deleteIsInsert;	    /* TRUE if the sequence to enter
				     * insert mode is the same as the
				     * sequence to exit insert mode.
				     */
    int	    cm_usetabs;		    /* if set, use tabs */

    /* Costs */
    int	    cc_up;		    /* cost for up */
    int	    cc_down;		    /* etc */
    int	    cc_left;
    int	    cc_right;
    int	    cc_home;
    int	    cc_cr;
    int	    cc_nel;
    int	    cc_ll;
    int	    cc_abs;		    /* abs costs are actually min costs */
    int	    cc_habs;
    int	    cc_vabs;
    int	    cc_tab;
    int	    cc_btab;

    /* Functions */
    int	    (*cx_costinit) ();	/* initialize cost factors */
    int	    (*cx_goto) ();	/* (*cx_goto) (row, col) moves cursor to
				 * specified coordinates (0 origin!!)
				 */
    char    *(*cx_tgoto) ();    /* Returns a string which, when output via
				 * TTtputs, will move the cursor to the
				 * given position.
				 */
    int	    (*cx_tputs) ();	/* Writes a string to the terminal using
				 * the given character-writing function,
				 * accounting for padding specifications
				 * that might be in the string.
				 */

} CursorMotionClass;

/* TTcmat forces the internal cursor position to the given position.
 * TTcmplus moves the cursor position forward, accounting for wraparound.
 */
#define	TTcmat(row,col)	    (TTcurY = (row), TTcurX = (col))
#define	TTcmplus(n)	    {if ((TTcurX += (n)) >= TTColumns \
				 && !eat_newline_glitch) \
				    if (auto_right_margin) {\
					TTcurX = 0; TTcurY++; \
				    } else TTcurX--;}



#define t_deleteIsInsert	CURCMCL cm_deleteIsInsert
#define t_usetabs		CURCMCL cm_usetabs

#define	t_cost_up		CURCMCL cc_up
#define	t_cost_down		CURCMCL cc_down
#define	t_cost_left		CURCMCL cc_left
#define	t_cost_right		CURCMCL cc_right
#define	t_cost_home		CURCMCL cc_home
#define	t_cost_cr		CURCMCL cc_cr
#define t_cost_nel		CURCMCL cc_nel
#define	t_cost_ll		CURCMCL cc_ll
#define	t_cost_tab		CURCMCL cc_tab
#define t_cost_btab		CURCMCL cc_btab
#define	t_cost_abs_cm		CURCMCL cc_abs
#define	t_cost_hor_cm		CURCMCL cc_habs
#define	t_cost_ver_cm		CURCMCL cc_vabs

#define t_cmcostinit		CURCMCL cx_costinit
#define t_cmgoto		CURCMCL cx_goto
#define t_tgoto			CURCMCL cx_tgoto
#define t_tputs			CURCMCL cx_tputs

/***************************************************************************\
*									    *
* 				   TimerClass				    *
*									    *
\***************************************************************************/

typedef struct TimerClass {
    int	    (*tmr_wait) ();	/* wait(time,stoponpendinginput) -- wait for
				 * n/10 seconds.  If second arg is nonzero,
				 * stop waiting if pending input is detected
				 */
    int	    (*tmr_shortwait) ();    /* shortwait (milliseconds) */
} TimerClass;


#define t_wait			CURTMRCL tmr_wait
#define t_shortwait		CURTMRCL tmr_shortwait


/***************************************************************************\
*									    *
* 				   Sound				    *
*									    *
\***************************************************************************/

typedef struct SounderClass {
    int	    (*snd_beep) ();	/* audible beep */
    int	    (*snd_tone) ();	/* turn single-pitch tone on or off */
} SounderClass;


#define t_beep			CURSNDCL snd_beep
#define t_tone			CURSNDCL snd_tone



/***************************************************************************\
*									    *
* 		Terminal - display/keyboard combination			    *
*									    *
\***************************************************************************/


#include "SysTty.h"	    /* for TtyDevice */
#include "DspVScreen.h"

typedef struct TrmClass {
    /* Class variables and methods, shared by Trms of the same type
     */
    ModuleClass		tc_ModuleClass;

    TrmMgrClass		tc_TrmMgrClass;
    InputMgrClass	tc_InputMgrClass;
    DspDeviceClass	tc_DspDeviceClass;

    CharTrmClass	tc_CharTrmClass;
    TermInfoClass	tc_TermInfoClass;
    TermInfoPlusClass	tc_TermInfoPlusClass;
    CursorMotionClass	tc_cursorMotionClass;
    TimerClass		tc_TimerClass;
    SounderClass	tc_SounderClass;
} TrmClass;


typedef struct Trm {
    /* Instance variables, replicated for each Trm
     */
    Channel	        t_channel;	    /* the channel connected to this
					     * terminal's stream pair
					     */
    CmdDispatcher      *t_cmdDispatcher;    /* Command dispatcher that acts on
					     * the events received by this Kbd
					     */

    DspDevice	        t_dspDevice;
    TtyDevice	       *t_ttyDevice;
    TrmMgr		t_trmMgr;
    CharTrm		t_charTrm;

#if TRMCLASSPTR
    TrmClass	       *t_class;
#else
    TrmClass		t_class;
#endif
} Trm;

extern Trm	   *NewTrm ();

extern TrmIndex	    numTrms;
extern Trm	   *Trms[];

extern TrmIndex	    curTrmIndex;
extern Trm	   *curTrm;

#define CURTRM	    curTrm->


/* Channel-related things.  These are actually part of the Trm's channel.
 */
#define t_streamPair			t_channel.ch_streamPair
#define t_outputBuffer			t_channel.ch_outputBuffer
#define t_inStream			t_channel.ch_inStream
#define t_outStream			t_channel.ch_outStream
#define t_outFILE			t_channel.ch_outFILE
#define	t_inputPending			t_channel.ch_inputPending
#define	t_inputCount			t_channel.ch_inputCount
#define	t_inputPointer			t_channel.ch_inputPointer
#define	t_inputBuffer			t_channel.ch_inputBuffer

#define TTinStream			CURTRM	t_inStream
#define TToutStream			CURTRM	t_outStream
#define TToutFILE			CURTRM	t_outFILE
#define TToutputBuffer			CURTRM	t_outputBuffer
#define TTinputPending		        CURTRM	t_inputPending

/***********************************************************************\
*								        *
* 			       Shorthand			        *
*								        *
\***********************************************************************/

/* SetTT sets the given method of the TT object (specified as t_xxx) to the
 * function whose address is given.
 */
#define SetTT(m, v)		CURTRM m = (v)

/* The following are used by modules outside of the terminal drivers to refer
 * to driver functions and variables.
 */
#define TTDefSyms			(*CURTRM t_DefSyms)
#define TTdriverName			CURTRM t_driverName
#define TTsupfile			CURTRM t_supfile

#define TTGetEvent			(*CURTRM t_GetEvent)
#define TTAwaitEvent			(*CURTRM t_AwaitEvent)
#define TTCommandEventPending		(*CURTRM t_CommandEventPending)
#define TTBufEventPending		(*CURTRM t_BufEventPending)

#define TTCreateTrm			(*CURTRM t_CreateTrm)
#define TTDestroyTrm			(*CURTRM t_DestroyTrm)
#define TTSwitchTrm			(*CURTRM t_SwitchTrm)
#define TTResumeTrm			(*CURTRM t_ResumeTrm)
#define TTOldInit			(*CURTRM t_OldInit)
#define TTSuspendTrm			(*CURTRM t_SuspendTrm)

#define TTCreateFrame			(*CURTRM t_CreateFrame)
#define TTDestroyFrame			(*CURTRM t_DestroyFrame)
#define TTSwitchFrame			(*CURTRM t_SwitchFrame)
#define TTResumeFrame			(*CURTRM t_ResumeFrame)
#define TTSuspendFrame			(*CURTRM t_SuspendFrame)

#define TTSetFrameClientSize		(*CURTRM t_SetFrameClientSize)
#define TTGetFrameClientSize		(*CURTRM t_GetFrameClientSize)
#define TTSetFrameDefaultShape		(*CURTRM t_SetFrameDefaultShape)
#define TTSetFrameShape			(*CURTRM t_SetFrameShape)
#define TTGetFrameShape			(*CURTRM t_GetFrameShape)
#define TTSetFrameSize			(*CURTRM t_SetFrameSize)
#define TTGetFrameSize			(*CURTRM t_GetFrameSize)
#define TTSetFrameLocation		(*CURTRM t_SetFrameLocation)
#define TTGetFrameLocation		(*CURTRM t_GetFrameLocation)
#define TTFrameIsOpen			(*CURTRM t_FrameIsOpen)
#define TTCloseFrame			(*CURTRM t_CloseFrame)
#define TTOpenFrame			(*CURTRM t_OpenFrame)
#define TTShowFrame			(*CURTRM t_ShowFrame)
#define TTHideFrame			(*CURTRM t_HideFrame)
#define TTFrameToBottom			(*CURTRM t_FrameToBottom)
#define TTFrameToTop			(*CURTRM t_FrameToTop)

#define TTFrameGrabInputFocus		(*CURTRM t_FrameGrabInputFocus)
#define TTFocusIn			(*CURTRM t_FocusIn)
#define TTFocusOut			(*CURTRM t_FocusOut)

#define TTSetColor			(*CURTRM t_SetColor)
#define TTSetColorScheme		(*CURTRM t_SetColorScheme)
#define TTSetFrameLabel			(*CURTRM t_SetFrameLabel)
#define TTGetFrameLabel			(*CURTRM t_GetFrameLabel)
#define TTSetIconLabel			(*CURTRM t_SetIconLabel)
#define TTGetIconLabel			(*CURTRM t_GetIconLabel)
#define TTSetIconImage			(*CURTRM t_SetIconImage)
#define TTGetIconImage			(*CURTRM t_GetIconImage)
#define TTSetIconLocation		(*CURTRM t_SetIconLocation)

#define TTUpdateBegin			(*CURTRM t_UpdateBegin)
#define TTUpdateEnd			(*CURTRM t_UpdateEnd)
#define TTUpdateFrame			(*CURTRM t_UpdateFrame)

#define TTOpenFont			(*CURTRM t_OpenFont)
#define TTSetFrameFont			(*CURTRM t_SetFrameFont)
#define TTSetFont			(*CURTRM t_SetFont)
#define TTCloseFont			(*CURTRM t_CloseFont)

#define TTSetMouseCursor		(*CURTRM t_SetMouseCursor)
#define TTMouseCursorToXY		(*CURTRM t_MouseCursorToXY)
#define TTputc				CURTRM t_putc
#define TTputstring			(*CURTRM t_putstring)
#define TTwritecstr			(*CURTRM t_writecstr)

#define TTFlushOutput			CURTRM t_FlushOutput
#define TTFlushOutputSlowly		CURTRM t_FlushOutputSlowly
#define TTreset				(*CURTRM t_reset)
#define TTflash				(*CURTRM t_flash)

#define TTtopos				(*CURTRM t_topos)
#define TTINSmode			(*CURTRM t_INSmode)
#define TTHLmode			(*CURTRM t_HLmode)
#define TTinslines			(*CURTRM t_inslines)
#define TTdellines			(*CURTRM t_dellines)
#define TTblanks			(*CURTRM t_blanks)
#define TTwipeline			(*CURTRM t_wipeline)
#define TTwipescreen			(*CURTRM t_wipescreen)
#define TTdelchars			(*CURTRM t_delchars)
#define TTwritechars			(*CURTRM t_writechars)
#define TTSetScrollRegion		(*CURTRM t_SetScrollRegion)

#define TTneedspaces			CURTRM t_needspaces
#define TTHasMeta			CURTRM t_HasMeta
#define TTpadc				CURTRM t_padc

#define TTdeleteIsInsert		CURTRM t_deleteIsInsert

#define	cost_up				CURTRM t_cost_up
#define	cost_down			CURTRM t_cost_down
#define	cost_left			CURTRM t_cost_left
#define	cost_right			CURTRM t_cost_right
#define	cost_home			CURTRM t_cost_home
#define	cost_cr				CURTRM t_cost_cr
#define cost_nel			CURTRM t_cost_nel
#define	cost_ll				CURTRM t_cost_ll
#define	cost_tab			CURTRM t_cost_tab
#define cost_btab			CURTRM t_cost_btab
#define	cost_abs_cm			CURTRM t_cost_abs_cm
#define	cost_hor_cm			CURTRM t_cost_hor_cm
#define	cost_ver_cm			CURTRM t_cost_ver_cm

#define	TTcmcostinit			(*CURTRM t_cmcostinit)
#define	TTcmgoto			(*CURTRM t_cmgoto)
#define TTtgoto				(*CURTRM t_tgoto)
#define TTtputs				(*CURTRM t_tputs)

#define TTmtputs(s, n)	TTtputs (s, n, CURTRM t_putc)

#define TTwait				(*CURTRM t_wait)

#define TTbeep				(*CURTRM t_beep)
#define TTtone				(*CURTRM t_tone)


/***********************************************************************\
*								        *
* 			       Compatibility			        *
*								        *
\***********************************************************************/

/* The following are only for compatibility with previous releases, so that
 * older drivers need not be changed (too much).
 */
#define tt				curTrm

#define CurInsMode			TTcurInsMode
#define DesInsMode			TTdesInsMode
#define WindowSize			TTcurScrRegBottom
#define DesWindowSize			TTdesScrRegBottom
#define CurHL				TTcurHL
#define DesHL				TTdesHL
#define HLflags				TThlByRow
#define	curY				TTcurY
#define	curX				TTcurX
#define InverseVideo			TTinverseVideo

#define DspIsBitmap			TTdspIsBitmap
#define TermTypeName			TTtermTypeName

#define TtyDeviceName			TTYdeviceName
#define baud_rate			TTYbaudRate
#define TtyUsesTabs			TTYusesTabs
#define XonFlow				TTYxonFlow
#define TtyInFd				TTYinStream
#define TtyOutFd			TTYoutStream

#define t_init				t_OldInit
#define t_cleanup			t_SuspendTrm
#define t_window			t_SetScrollRegion
#define t_length			t_lines
#define t_width				t_columns

#define t_ILmf				t_ILpf


/***************************************************************************\
*									    *
* 			 Generic functions				    *
*									    *
\***************************************************************************/

/* The following are generic functions that serve the needs of many drivers.
 * A driver may set to NoOperation the vectors for operations that it does not
 * want to intercept.
 */

extern NoOperation ();			/* function that does nothing.
					 * Terminal drivers can put this into
					 * the Trm function vectors for
					 * operations they don't need.
					 */

extern int pad (/* n, t */);		/* called by terminal drivers when
					 * padding is required:  first
					 * argument is number of times to
					 * repeat, second is time delay in
					 * microseconds.
					 */

extern boolean DisableAllDisplay;	/* TRUE to inhibit updating of all
					 * displays.  This is set to TRUE
					 * while initializing to avoid
					 * spurious display updates from
					 * happening while startup files are
					 * being loaded, etc.
					 */
#endif /* TrmH */
