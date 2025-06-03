/* DspTextFrame.h	definitions for presenting buffers in windows
 *
 *		Copyright(c) 1986	Unipress Software, Inc.
 *
 * Files that must be included before this file:
 *	buffer.h	for INVISCHARS, BufMode
 */

#ifndef TextFrameH
#define TextFrameH

/* +++ CONFIG +++ */

#define	    COLOR	TRUE   /* TRUE to support multiple colors */

/* --- CONFIG --- */


/* The following parameters control compilation of experimental features.
 */
#define	    EFFECTS	TRUE
#define	    RENDERBYTE	FALSE

#include "DspVScreen.h"	    /* VScreen, MaxDspLines */
#include "window.h"	    /* struct window */

#include "buffer.h"	    /* only for INVISLINES */

/***************************************************************************\
*									    *
* 			    Generic frame structure			    *
*									    *
\***************************************************************************/

typedef int	FrameType;
#define DF_TEXT	    0
#define DF_PS	    1

typedef int FrameAttrMask;

#define FR_CLIENTIMAGE	1
#define FR_ICONIMAGE	2
#define FR_ICONLABEL	4
#define FR_ICONLOCATION	8
#define FR_LABEL	16
#define FR_SIZE		32
#define FR_LOCATION	64
#define FR_CLIENTSIZE	128
#define FR_SHAPE	256
#define FR_OPEN		512
#define FR_MAPPED	1024
#define FR_COLORSCHEME	2048

#define MAXLABELLEN	63	/* max. length of frame & icon labels */
#define MAXCOLORLEN	255	/* max length of color scheme string */

/* DspFrame holds things common to all types of frames.
 */
typedef struct DspFrame {

    FrameIndex	df_frameIndex;	    /* global index of this frame (Frames) */

    FrameIndex	df_trmFrame;	    /* index of frame within its trm */

    TrmIndex	df_parentTrm;	    /* index of this frame's trm */

    FrameType	df_type;	    /* class of this frame */

    struct buffer *df_buffer;	    /* buffer associated with this frame */

    boolean df_screenGarbaged;	    /* entire frame needs repainting */

    boolean df_inhibitDisplay;	    /* inhibit frame update */

    int	    df_updatePending;	    /* update request made while inhibited */

    FrameAttrMask df_attrsChanged;  /* attributes that changed since the last
				     * update that the remote doesn't know
				     * about and still needs to be told about.
				     */
    boolean	df_isOpen;	    /* TRUE if frame is open, false if closed
				     * (iconified).  This is an interim hack
				     * used only for choosing the frame to
				     * make active when the current one is
				     * closed or deleted; it will probably go
				     * away.
				     */
    boolean	df_isMapped;	    /* TRUE if frame is mapped (visible) on
				     * the screen, false if unmapped
				     * (invisible).
				     */
    char  df_frameLabel[MAXLABELLEN+1];	/* label string displayed in frame */
    char  df_iconLabel[MAXLABELLEN+1];  /* label string displayed in icon */
    char  df_iconImage[MAXLABELLEN+1];  /* image displayed in icon */

    /* Graphics state: current font
     */
    FontIndex	df_curFontIndex;    /* current font for this frame.
				     */

    /* These give the dimensions of the frame in its parent coordinate system.
     */
    int	    df_frameX;		/* X coord of frame origin within parent */
    int	    df_frameY;		/* Y coord of frame origin within parent */
    int	    df_frameWidth;	/* width of frame in parent coords */
    int	    df_frameHeight;	/* height of frame in parent coords */
    int	    df_frameClientWidth;/* width of frame in client coords
				 * (character cells for TextFrame)
				 */
    int	    df_frameClientHeight;/* height of frame in client coords
				  * (character cells for TextFrame)
				  */
    int	    df_iconX;		/* X coord of icon origin within parent */
    int	    df_iconY;		/* Y coord of icon origin within parent */


    /* Mouse cursor
     */
    int	    df_curMouseCursor;	/* current cursor set by SetMouseCursor */

    /* These give the last known position of the mouse in frame client
     * coordinates (for textframes, these are (1,1)-based character
     * coordinates).  They are set by UpdateMousePosition, which gets called
     * (indirectly through CheckMouseXxx) by the input event manager upon all
     * mouse events.  They are also set by WMouseToXY and WMouseToDot.
     */
    int	    df_mouseFrameX;	/* X coord of mouse in frame coordinates
				 * (character cells for TextFrame)
				 */
    int	    df_mouseFrameY;	/* Y coord of mouse in frame coordinates
				 * (character cells for TextFrame)
				 */
#if COLOR
    /* Color variables.
     */
    int		df_maxColor;		/* max available color index */
    int		df_normalColor;		/* normal characters color */
    int		df_blankColor;		/* frame background color */
    int		df_highColor;		/* highlighted characters color */
    int		df_highStripeColor;	/* highlight background stripe */

    int		df_curColor;		/* current foreground color */
    int		df_curStripeColor;	/* current background color */
    char	df_colorScheme[MAXCOLORLEN+1];
					/* color scheme specifier string.
					 * This consists of four decimal
					 * numbers that give the color indices
					 * of the foreground, background,
					 * highlighted foreground, and
					 * highlighted background colors.
					 */
#endif
} DspFrame;

#define CURDF	    curFrame->

#define DFframeIndex		CURDF df_frameIndex
#define DFtrmFrame		CURDF df_trmFrame
#define DFparentTrm		CURDF df_parentTrm
#define DFtype			CURDF df_type
#define DFbuffer		CURDF df_buffer
#define DFscreenGarbaged	CURDF df_screenGarbaged
#define DFframeResized		CURDF df_frameResized
#define DFinhibitDisplay	CURDF df_inhibitDisplay
#define DFupdatePending		CURDF df_updatePending
#define DFattrsChanged		CURDF df_attrsChanged
#define DFattrsRemote		CURDF df_attrsRemote
#define DFfont			CURDF df_font

#define DFisOpen		CURDF df_isOpen
#define DFisMapped		CURDF df_isMapped
#define DFframeLabel		CURDF df_frameLabel
#define DFiconLabel		CURDF df_iconLabel
#define DFiconImage		CURDF df_iconImage

#define DFframeX		CURDF df_frameX
#define DFframeY		CURDF df_frameY
#define DFframeWidth		CURDF df_frameWidth
#define DFframeHeight		CURDF df_frameHeight
#define DFframeClientWidth	CURDF df_frameClientWidth
#define DFframeClientHeight	CURDF df_frameClientHeight
#define DFiconX			CURDF df_iconX
#define DFiconY			CURDF df_iconY

#define DFcurMouseCursor	CURDF df_curMouseCursor
#define DFmouseFrameX		CURDF df_mouseFrameX
#define DFmouseFrameY		CURDF df_mouseFrameY

#if COLOR
#define DFmaxColor		(CURDF df_maxColor)
#define DFnormalColor		(CURDF df_normalColor)
#define DFblankColor		(CURDF df_blankColor)
#define DFhighColor		(CURDF df_highColor)
#define DFhighStripeColor	(CURDF df_highStripeColor)

#define DFcurColor		(CURDF df_curColor)
#define DFcurStripeColor	(CURDF df_curStripeColor)
#define DFcolorScheme		(CURDF df_colorScheme)
#endif

extern DspFrame	   *Frames[];		/* list of all frames */
extern FrameIndex   numFrames;		/* number of frames in all Trms */

extern FrameIndex   curFrameIndex;	/* index of currently active frame */
extern FrameIndex   NewFrame ();
extern DspFrame	   *curFrame;		/* currently active frame */


/***************************************************************************\
*									    *
* 				  Text Frame				    *
*									    *
\***************************************************************************/

#define textFrames  (TextFrame *) Frames

/* A TextFrame is a subclass of DspFrame -- a pointer to a TextFrame may be
 * used anywhere a pointer to a DspFrame is desired.
 */
typedef struct TextFrame {

    DspFrame	tf_dspFrame;
    VScreen    *tf_vscreen;

    /* Pane control
     */
    struct window *tf_windows;		/* root of the window list */

    int	    tf_sumOfPaneHeights;	/* Holds the sum of the heights of all
					 * the panes on the frame.  This is
					 * set to the current height of the
					 * frame by InitWin, and is used and
					 * updated by PostWindowSize as it
					 * adjusts the panes to fit changes in
					 * the screen size.
					 */
    int	    tf_sumOfPaneWidths;		/* Holds the sum of the widths of all
					 * the panes on the frame.
					 */
    struct window	  *tf_curWin;		/* current window */


    /*********  display optimization flags used by DspTextFrame.c  **********/

    /* The following variables are all involved in a rather lamentable
     * compromising of principles:  doing the full-blown redisplay is just too
     * expensive, so various functions throughout Emacs that do things that
     * will affect the display (e.g., modify a buffer's contents, or change
     * something that affects a modeline) drop hints about how their action is
     * likely to affect the display, for later optimization (by DoDsp).
     */
    boolean	tf_cantMoveOpt;	    /* TRUE iff we can't do the line move
				     * optimization (it lets the user type ^N
				     * without having the full redisplay
				     * calculation happen)
				     */
    boolean	tf_cant1LineOpt;    /* TRUE if can't use the one line
				     * optimized redisplay
				     */
    boolean	tf_cant1WinOpt;	    /* TRUE if can't use the one window
				     * optimized redisplay
				     */
    boolean	tf_cantEverOpt;	    /* true if can't ever use any optimized
				     * redisplay (eg.  two windows on same
				     * buffer)
				     */
    boolean	tf_redoModes;	    /* TRUE iff we should redraw the mode
				     * lines on the next redisplay
				     */

    /* Minibuffer.  Each frame has its own minibuffer, which is the buffer
     * used to collect text strings from the user.  In the "traditional" frame
     * configuration, the minibuffer is displayed in a special window (usually
     * one line) at the bottom of the frame.  Other configurations may use a
     * special frame to hold the minibuffer.
     */
    struct buffer *tf_miniBuffer;	/* the buffer that is used to collect
					 * command input from the user while
					 * this is the current frame.
					 */
    struct window     *tf_miniWindow;	/* window showing the minibuf */

    int		tf_miniWinLine;	    /* The line on which the minibuffer
				     * starts.
				     */
    char       *tf_miniString;
    char       *tf_savedMiniString; /* the text to be displayed in miniwindow
				     * upon each cmd-display cycle.
				     */
    boolean	tf_inMiniBuf;	    /* TRUE if the text cursor should be
				     * placed after the ministring in the
				     * miniwindow while waiting for user
				     * input, even if the miniwindow is not
				     * the current window.
				     */
    int		tf_gSaveMiniString; /* TRUE if the ministring should remain on
				     * display in the miniwindow; FALSE if it
				     * should be cleared.  This is set by
				     * UpdateTextFrame from its argument.  It
				     * is FALSE when DoDsp (UpdateTextFrame)
				     * is called from ProcessKeys before a
				     * command key is read; this causes the
				     * ministring to disappear when the next
				     * key is typed.
				     */

    /* User-settable option variables
     */
    int		tf_leftOffset;	    /* The number of leading chars to skip.
				     * Set from the window's leftoffset.
				     */

    int		tf_tabSize;	    /* Size of displayed tabs.  Set from
				     * tab-size by CalcWinCol, DumpStr, and
				     * DumpBfl.
				     */
    SysIntVar	tf_ctlArrow;	    /* true iff control characters are to be
				     * displayed with ^'s rather than \nnn
				     */
#   if EFFECTS
    SysIntVar	tf_renderEffects;
#   endif

#   if INVISLINES
    SysIntVar	tf_skipInvisibleLines;	/* TRUE if invisible lines should be
					 * skipped by motion commands
					 */
#   endif

    SysIntVar	tf_quickRD;		/* True iff quick redisplay alg.  is
					 * to be used
					 */
    SysIntVar   tf_quickModeRedisplay;	/* When TRUE, operations that only
					 * move the cursor within the current
					 * window are allowed not to update
					 * the mode line
					 */

    /* Variables used to communicate with other modules.  These enable other
     * modules, such as editors, to find out about the image of the object now
     * displayed.  For example, tf_dotCol is used by the text editor to
     * manipulate text in terms of display columns; the mapping of characters
     * in the buffer to columns in the display is known only to the text
     * rendering (view) object, the TextFrame.
     */
    boolean	tf_firstVisible;    /* TRUE iff the first character of a
				     * buffer was displayed in the last window
				     * drawn.  Set by DumpWin (via FullUpd).
				     */
    boolean	tf_lastVisible;	    /* TRUE iff the last character of a buffer
				     * was displayed in the last window drawn.
				     * These two variables are really only
				     * useful in the construction of a
				     * window's modeline.  Set by DumpWin (via
				     * FullUpd).
				     */

    int         tf_colValid;	    /* TRUE if column given by dotCol is
				     * correct.
				     */
    int         tf_dotCol;	    /* print column for the character
				     * immediately to the right of dot (the
				     * one that CharAt(dot) gives you)
				     */
    int		tf_maxCol;	    /* The maximum column number in the text
				     * that is to be visible in the current
				     * window, taking into account the
				     * window's left offset.  This is the
				     * column in the text that will be visible
				     * in the last column on the display.
				     */

    int		tf_lineWrapped;	    /* True iff the line just dumped has
				     * wrapped, this really slows down the the
				     * redisplay if it's the current line.
				     */

    /* Internal state of frame display
     */
    struct marker *tf_oneLStart;    /* Starting character position of the line
				     * containing dot -- used when doing the
				     * one line redisplay optimization.
				     */
    int		tf_oneLValid;	    /* True iff OneLStart points at something
				     * valid
				     */
    int		tf_oneLLine;	    /* The display line which contains dot */

    bufpos	tf_lineStart[MaxDspLines + 2]; /* The buffer position of the
						* first character in line i
					        */

    char	tf_isMode[MaxDspLines + 2];    /* TRUE if line i is a mode
						* line
					        */

    /* NextUnGuardedLine steps ndot to the n'th unguarded line from dot
     */
#   if GUARDLINES
#   define NextUnGuardedLine(ndot, dot, occur)	\
    { \
	int dir; \
	int count; \
	if (occur >= 0) { \
	    dir = 1; \
	    count = occur; \
	} else  { \
	    dir = -2; \
	    count = -occur - 1; \
	} \
	ndot = dot; \
	while (count-- > 0) { \
	    do { \
		   ndot = ScanLine ((bufpos) ndot, dir); \
	    } while (InBufBounds (ndot) && LineIsGuarded (ndot)); \
	} \
    }
#   else
#   define NextUnGuardedLine(ndot,dot,occur)  ndot=ScanLine((bufpos)dot,occur)
#   endif
    
} TextFrame;

extern FrameIndex   NewTextFrame ();	/* create new TextFrame object */

#define curTextFrame	((TextFrame *) curFrame)

#define CURTF		curTextFrame->

#define tf_columns		tf_dspFrame.df_frameClientWidth
#define tf_lines		tf_dspFrame.df_frameClientHeight

#define TFcolumns		CURTF tf_columns
#define TFlines			CURTF tf_lines

#define TFvscreen		CURTF tf_vscreen

#define TFwindows		CURTF tf_windows
#define TFsumOfPaneHeights	CURTF tf_sumOfPaneHeights
#define TFcurWin		CURTF tf_curWin

#define TFcantMoveOpt		CURTF tf_cantMoveOpt
#define TFcant1LineOpt		CURTF tf_cant1LineOpt
#define TFcant1WinOpt		CURTF tf_cant1WinOpt
#define TFcantEverOpt		CURTF tf_cantEverOpt

#define TFminiBuffer		CURTF tf_miniBuffer
#define TFminiWindow		CURTF tf_miniWindow
#define TFminiWinLine		CURTF tf_miniWinLine

#define TFminiString		CURTF tf_miniString
#define TFsavedMiniString	CURTF tf_savedMiniString

#define TFinMiniBuf		CURTF tf_inMiniBuf
#define TFgSaveMiniBuf		CURTF tf_gSaveMiniBuf

#define TFfirstVisible		CURTF tf_firstVisible
#define TFlastVisible		CURTF tf_lastVisible
#define TFleftOffset		CURTF tf_leftOffset
#define TFskipInvisibleLines	CURTF tf_skipInvisibleLines
#define TFctlArrow		CURTF tf_ctlArrow
#if EFFECTS
#define TFrenderEffects		CURTF tf_renderEffects
#endif
#if INVISLINES
#define TFskipInvisibleLines	CURTF tf_skipInvisibleLines
#endif
#define TFquickRD		CURTF tf_quickRD
#define TFquickModeRedisplay	CURTF tf_quickModeRedisplay

#define TFredoModes		CURTF tf_redoModes
#define TFcolValid		CURTF tf_colValid
#define TFdotCol		CURTF tf_dotCol

#define TFoneLStart		CURTF tf_oneLStart
#define TFoneLValid		CURTF tf_oneLValid
#define TFoneLLine		CURTF tf_oneLLine
#define TFlineStart		CURTF tf_lineStart
#define TFisMode		CURTF tf_isMode
#define TFmaxCol		CURTF tf_maxCol
#define TFlineWrapped		CURTF tf_lineWrapped
#define TFtabSize		CURTF tf_tabSize

#define TFSetCantMoveOpt(b)	TFcantMoveOpt	= (b)
#define TFSetCant1LineOpt(b)	TFcant1LineOpt	= (b)
#define TFSetCant1WinOpt(b)	TFcant1WinOpt	= (b)
#define TFSetCantEverOpt(b)	TFcantEverOpt	= (b)
#define TFSetRedoModes(b)	TFredoModes	= (b)


/* SaveWinOpt saves the window optimization flag so that it may be restored by
 * a later RestoreWinOpt.  This pair of macros should bracket calls to
 * functions that may set the optimization flags when it is known that those
 * functions will not really have an effect on the display.
 */
#define SaveWinOpt()	    {	int LTFcant1WinOpt = TFcant1WinOpt;
#define RestoreWinOpt()		TFcant1WinOpt = LTFcant1WinOpt; }

#if INVISLINES
extern boolean	LineIsInvisible ();  /*	TRUE if line beginning at bufpos n is
				      * not to be displayed
				      */

#   define LineIsGuarded(n)  (TFskipInvisibleLines&&LineIsInvisible((bufpos)n))
				    /* LineIsGuarded is TRUE if line beginning
				     * at n is not to be trespassed upon by
				     * NextLine et al.
				     */
#else

#   define LineIsGuarded(n)	FALSE
#   define LineIsInvisible(n)	FALSE
#endif

/* Choose one of these treatments of tabs when TFtabSize == 0 */
/*#define GetDspTabSize() ((int)(MD_TABSIZE>0 ? MD_TABSIZE : 1)) /* as space */
#define GetDspTabSize()	  ((int)MD_TABSIZE) /* "" (tabSize==0) ^I (tabSize<0)*/

/* EOLchar is the preferred newline character, which will be used to create
 * new line breaks.  It is guaranteed to satisfy EndsTextLine.
 *
 * EndsTextLine returns TRUE if the given character is considered to end a
 * text line.  
 * 
 * IsGraphic returns TRUE if the given character has a graphic representation
 * in the current font.
 */
#define WIREDCHARWIDTHS	    FALSE
#define WIREDLINEBREAKS	    TRUE
#define EOL_IS_RETURN	    SYS_MAC

#if WIREDCHARWIDTHS
#   define IsGraphic(c)		((c) >= 0x20 && (c) < DEL)
#else
#   define IsGraphic(c)		(FNcharWidths[CharMask(c)] > 0)
#endif

#if EOL_IS_RETURN
#   define EOLchar		'\r'
#else
#   define EOLchar		'\n'
#endif

#if WIREDLINEBREAKS
#   if EOL_IS_RETURN
#	define EndsTextLine(c)	((c) == '\n' || (c) == '\r')
#   else
#	define EndsTextLine(c)	((c) == '\n')
#   endif
#else
#   define EndsTextLine(c) 	(FNcharWidths[CharMask(c)] < 0)
#endif

/* IsMiniBuffer		    TRUE if current buffer is minibuffer even if the
 *			    minibuffer is visible in some window other than
 *			    its normal one.  See also IsMiniWindow in
 *			    window.h, which tells if the given window is
 *			    the minibuffer window.
 */
#define IsMiniBuffer(b)	    ((b) == TFminiBuffer)

/****************************************************************************\
*									     *
* 	    Interface between buffer operations and view		     *
*									     *
\****************************************************************************/

/* NextColumn:  given a character and the current display column, sets the col
 * argument to the column after the character (in which the next character
 * would be displayed).
 */
#if KANJI
#   define IFCOLKANJI(c, col) \
        else if (IsKanji(c)) \
            col += 2; \
        else if (IsKana(c)) \
            col++;
#else
#   define IFCOLKANJI(c, col)
#endif

#define NextColumn(tf, c, col)   if (NLINT) { \
        if (c == '\t' && tf->tf_tabSize > 0) \
            col = ((col - 1) / tf->tf_tabSize + 1) * tf->tf_tabSize + 1; \
        IFCOLKANJI (c, col) \
        else if (!IsGraphic(c)) \
            col += tf->tf_ctlArrow ? 2 : 4; \
        else \
            col += 1; \
    } else


/* The following set of macros should be called when setting or moving Dot.
 * The first ones presume that the setting of dot invalidates the idea of
 * which column dot lies (TFdotCol), so that it must be recalculated when it
 * is needed.  The second set accepts a new value of dot and a new column,
 * and is to be used when we know both the new value of dot and the column
 * in which it lies.
 */
#define SetDot(n)	(TFcolValid = FALSE, dot  = (bufpos) (n))
#define DotRight(n)	(TFcolValid = FALSE, dot += (bufpos) (n))
#define DotLeft(n)	(TFcolValid = FALSE, dot -= (bufpos) (n))

#define SetDotCol(n,c)	(dot = (bufpos)(n), TFdotCol = c, TFcolValid = TRUE)

/* CurCol returns the current print column number for dot, which may
 * have to be calculated
 */
#define CurCol (TFcolValid ? TFdotCol : CalcWinCol())


#endif	/* TextFrameH */
