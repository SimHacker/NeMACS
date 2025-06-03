/* DspVScreen.h	    virtual screen manager with optimized updating
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Ultra-hot screen management package
 *
 * Files that must be included before this one:
 *	none
 */
#ifndef DisplayH

/* +++ CONFIG +++ */
#define SMALLSCREEN	FALSE	/* uncomment for small screen */
				/* If TRUE, it sets a small maximum screen
				 * size to save space in the arrays in
				 * display.c.  Set SMALLSCREEN TRUE if you
				 * don't want to allow for screens larger than
				 * about 40 x 135.
				 */
/* --- CONFIG --- */

#define MALLOC_SCREEN_IMAGES	SYS_MAC
#define MALLOC_COST_ARRAYS	SYS_MAC

#ifndef SMALLSCREEN
#   define SMALLSCREEN	SMALL	    /* SMALL defined in config.h */
#endif

#if SYS_MAC
#   define		MaxDspColumns	100
#   define		MaxDspLines	40
#endif

#ifndef MaxDspColumns
#   if	SMALLSCREEN
#	define		MaxDspColumns	135
#	define		MaxDspLines	27
#   else
#	define		MaxDspColumns	256
#	define		MaxDspLines	256
#   endif
#endif



/***************************************************************************\
*									    *
* 		   Display character and graphics drawing		    *
*									    *
\***************************************************************************/


typedef int IDmode;
#	define  m_overwrite 0
#	define  m_insert    1

typedef int GridColor;


typedef struct CharGrid {

    int	    g_lines, g_columns;	    /* current screen dimensions */

    /* All of the following are intended to be used only by terminal
     * drivers.  Other modules should not touch them.  Their interpretation
     * may be driver-dependent; in particular, TTcurX, TTcurY, and
     * TTcurScrRegBottom may be either 0-origined or 1-origined.  The
     * coords passed to the driver by other modules are 1-origined, but the
     * driver is free to use internally whatever coordinate system is most
     * convenient for it.
     */
    /* cursor motion state */
    /* These give the current position of the cursor, and are maintained by
     * ther term driver.  They may be 0-origin or 1-origin, whichever is
     * more convenient for the driver.
     */
    int	    g_curY;		    /* current row */
    int	    g_curX;		    /* current column */

    /* In these pairs of mode variables, the "current" value is the actual
     * setting of the terminal at the moment, and the "desired" value is what
     * the driver will set it to before doing whatever operation(s) the mode
     * affects.  Drivers often have a function, e.g.  SetHL, for setting the
     * actual mode(s) to the desired mode(s).
     */
    IDmode g_curInsMode, g_desInsMode;	/* current/desired insert mode */

    int g_curScrRegBottom, g_desScrRegBottom;
					/* current/desired last line of
					 * insert/delete line window.
					 * inslines and dellines move only
					 * the current line through
					 * curScrRegBottom, inclusive.
					 * This may be 0-origin or 1-origin,
					 * at the whim of the term driver.
					 */

    boolean g_curHL, g_desHL;		/* current/desired hilite mode */
    char g_hlByRow[MaxDspLines+1];	/* highlight flags for each line on
					 * the display, used for magic-cookie
					 * highlighting terminals (iff SGnum
					 * >= 0)
					 */

    GridColor g_curColor, g_desColor;	/* current/desired char color */
    char *g_colorsByRow;		/* colors of each line on the display
					 */
} CharGrid;

#define CURCG	vs_CharGrid.

#define vs_lines		CURCG g_lines
#define vs_columns		CURCG g_columns

#define t_curY			CURCG g_curY
#define t_curX			CURCG g_curX
#define	t_curInsMode		CURCG g_curInsMode
#define	t_desInsMode		CURCG g_desInsMode
#define	t_curScrRegBottom	CURCG g_curScrRegBottom
#define	t_desScrRegBottom	CURCG g_desScrRegBottom
#define	t_curHL			CURCG g_curHL
#define	t_desHL			CURCG g_desHL
#define t_hlByRow		CURCG g_hlByRow
#define	t_curColor		CURCG g_curColor
#define	t_desColor		CURCG g_desColor
#define t_colorsByRow		CURCG g_colorsByRow


/***************************************************************************\
*									    *
* 			  Text Display surface control			    *
*									    *
\***************************************************************************/

typedef struct TextDisplay {

    SysIntVar   d_useInsDelLineChar;

    boolean d_inverseVideo;	/* TRUE if display should be inverse
				 * (foreground/background colors switched)
				 */
} TextDisplay;

#define CURTXD	vs_TextDisplay.

#define t_inverseVideo		CURTXD d_inverseVideo
#define t_useInsDelLineChar	CURTXD d_useInsDelLineChar


/***************************************************************************\
*									    *
*				line objects				    *
*									    *
\***************************************************************************/

/* The following atrocity is to save space on most machines, but run
 * efficiently on the Vax, where accessing a longword is faster than a word or
 * a byte...  This should really move to config.h.
 */
#if MACH_VAX || MACH_TITAN
    typedef int Small;		/* a (relatively) small number */
#else
    typedef short Small;
#endif

union line {
    struct {			/* a line as it appears in an array of lines
				 * (as in the physical and virtual display
				 * lists)
				 */
#ifdef DisplayDebug
	union line *un_next;
#endif
	int   un_hash;		/* hash value for this line, 0 iff unknown */
	Small un_DrawCost;	/* the cost of redrawing this line */
	Small un_length;	/* the number of valid characters in the
				 * line
				 */
	char  un_highlighted;
	char  un_body[MaxDspColumns];/* the actual text of the line */
    } l_line;
    union line *l_next;		/* pointer to the next free line in a list */
};
#define l_hash        l_line.un_hash
#define l_DrawCost    l_line.un_DrawCost
#define l_length      l_line.un_length
#define l_highlighted l_line.un_highlighted
#define l_body        l_line.un_body


/***************************************************************************\
*									    *
* 			     Virtual Screen object			    *
*									    *
\***************************************************************************/

/* We define fixed point arithmetic so that we don't need
 * to use floating point.
 */
typedef long fixedpoint;

#define	fltofixp(f)	((fixedpoint) ((f) * 256))
#define	itofixp(i)	(((fixedpoint) (i))<<8)
#define	fixptofl(f)	((f)/256.)
#define fixptoi(f)	((f)>>8) /* presumably these are unsigned */
#define	fixpmul(a,b)	(((a)*(b))>>8)
#define	fixpdiv(a,b)	(((a)<<8)/(b))
/* addition/subtraction of fixed point is equiv. to integer */
#define	fixpplus(a,b)	((a) + (b))
#define	fixpminus(a,b)	((a) - (b))


typedef struct VScreen {

    CharGrid	    vs_CharGrid;

    TextDisplay	    vs_TextDisplay;

    /******************  interface to other modules  ********************/
    int	    vs_lastRedisplayPaused;	/* True if the last redisplay had
					 * paused because input from the
					 * keyboard was seen.
					 */


    /*******************  internally used variables  ********************/

    int	    vs_cursX, vs_cursY;	/* position at which physical cursor should
				 * rest between updates.  Other modules can
				 * set these via SetRestCursor.
				 */

    int	    vs_currentLine;	/* current line for writing to the virtual
				 * screen.
				 */
    int	    vs_checkForInput;	/* negative iff UpdateLine should bother
				 * checking for input
				 */

    int	    vs_idWindowSize;	 /* the number of lines on which ID operations
				  * should be done
				  */

    /*****************  update cost calculation arrays  ********************/

    /* See CalcIDCosts for comments on the arrays below.
     */
    int	    vs_idValid;		    /* true iff ILcost etc valid.  Set to
				     * FALSE by VSSetDspLines.
				     */
    int	    vs_dcicValid;	    /* true iff DC_ICcost valid.  Set to FALSE
				     * by VSSetDspColumns.
				     */
    
#if MALLOC_COST_ARRAYS
    fixedpoint	   *vs_ilCost;			/* ov(n) + 1*mf(n) */
    fixedpoint	   *vs_dlCost;			/* ov(n) + 1*mf(n) */
    fixedpoint	   *vs_ilNCost;			/* mf(n) */
    fixedpoint	   *vs_dlNCost;			/* mf(n) */
#else
    fixedpoint	    vs_ilCost[MaxDspLines+1];	/* ov(n) + 1*mf(n) */
    fixedpoint	    vs_dlCost[MaxDspLines+1];	/* ov(n) + 1*mf(n) */
    fixedpoint	    vs_ilNCost[MaxDspLines+1];	/* mf(n) */
    fixedpoint	    vs_dlNCost[MaxDspLines+1];	/* mf(n) */
#endif

#if MALLOC_COST_ARRAYS
    fixedpoint  *vs_dcicCost;
#else
    fixedpoint	vs_dcicCost[1 + 2 * MaxDspColumns];
#endif


    /* It turns out that the values across the top of the matrix computed by
     * calcM are (constant + variable); in yet another optimization we put the
     * constants in VSilInit.
     */
#if MALLOC_COST_ARRAYS
    fixedpoint	   *vs_ilInit;
#else
    fixedpoint	    vs_ilInit[MaxDspLines+1];
#endif

    /*****************  actual and desired screen images  *****************/

#if MALLOC_SCREEN_IMAGES
    union line	  **vs_physScreen;	    /* the current (physical) screen */
    union line	  **vs_desiredScreen;	    /* the desired (virtual) screen */
#else
    union line	   *vs_physScreen[MaxDspLines + 1];
    union line	   *vs_desiredScreen[MaxDspLines + 1];
#endif

    union line	   *vs_freeLines;	    /* free space list */
    int		    vs_linesAllocated;	    /* number of lines allocated */

    /******************  internally used ***********************************/

    /* The following are really internal to display.c, but they are used by
     * the VSaddch macro and the VSCurrentColumn macro (DspVScreen.h) so they
     * must be visible to all modules that use those macros.
     */
    char    *vs_cursor;		/* pointer into a line object, indicates where
				 * to put the next character
				 */

    int	    vs_dsSkip;		/* number of leading characters to skip */

    int	    vs_left;		/* number of columns left on the current line
				 * of the virtual screen.
				 */
} VScreen;

extern VScreen *NewVScreen ();
extern VScreen *curVScreen;

#define CURVS	curVScreen->

#define VSlastRedisplayPaused	CURVS vs_lastRedisplayPaused
#define VScursX			CURVS vs_cursX
#define VScursY			CURVS vs_cursY
#define VScurrentLine		CURVS vs_currentLine
#define VScheckForInput		CURVS vs_checkForInput
#define VSidWindowSize		CURVS vs_idWindowSize
#define VScursor		CURVS vs_cursor
#define VSdsSkip		CURVS vs_dsSkip
#define VSleft			CURVS vs_left
#define VSidValid		CURVS vs_idValid
#define VSdcicValid		CURVS vs_dcicValid

#define VSilCost		CURVS vs_ilCost
#define VSdlCost		CURVS vs_dlCost
#define VSilNCost		CURVS vs_ilNCost
#define VSdlNCost		CURVS vs_dlNCost
#define VSdcicCost		CURVS vs_dcicCost
#define VSilInit		CURVS vs_ilInit

#define VSphysScreen		CURVS vs_physScreen
#define VSdesiredScreen		CURVS vs_desiredScreen
#define VSfreeLines		CURVS vs_freeLines
#define VSlinesAllocated	CURVS vs_linesAllocated

#define VSLines			CURVS vs_lines
#define VSColumns		CURVS vs_columns

#define	TTcurY				CURVS t_curY
#define	TTcurX				CURVS t_curX

#define	TTcurInsMode			CURVS t_curInsMode
#define	TTdesInsMode			CURVS t_desInsMode
#define	TTcurScrRegBottom		CURVS t_curScrRegBottom
#define	TTdesScrRegBottom		CURVS t_desScrRegBottom
#define	TTcurHL				CURVS t_curHL
#define	TTdesHL				CURVS t_desHL
#define TThlByRow			CURVS t_hlByRow
#define	TTcurColor			CURVS t_curColor
#define	TTdesColor			CURVS t_desColor
#define TTcolorsByRow			CURVS t_colorsByRow

#define TTinverseVideo			CURVS t_inverseVideo
#define TTuseInsDelLineChar		CURVS t_useInsDelLineChar


/***************************************************************************\
*									    *
* 			Internally used macros				    *
*									    *
\***************************************************************************/

#define VSCurrentColumn(vs)	(vs->vs_columns + 1 - vs->vs_left)
#define VSSetSkipColumns(vs,nc)	vs->vs_dsSkip = (nc)


/***************************************************************************\
*									    *
* 			macros to emulate curses			    *
*									    *
\***************************************************************************/

/* VSaddch places a character at the current position on the display, the
 * character must be a simple one, taking up EXACTLY one position on the
 * screen.  ie.  tabs and \n's shouldn't be passed to VSaddch.  This will
 * *NOT* wrap at the end of the line to the beginning of the next line.
 */
#define VSaddch(vs, c) \
    if (--(vs->vs_dsSkip) < 0 && --(vs->vs_left) >= 0) { \
	*(vs->vs_cursor)++ = (c);} else


/* VSclrtoeol erases the part of the line after the position of the cursor.
 */
#define VSclrtoeol(vs)	vs->vs_desiredScreen[vs->vs_currentLine]->l_length \
				    = VSCurrentColumn (vs) - 1;

/* VSstandout arranges that the next characters sent will be highlighted.
 * NOTE: at the moment, this just turns on hiliting for the whole line!
 */
#define VSstandout(vs) \
	if (vs->vs_currentLine > 0) {\
	    vs->vs_desiredScreen[vs->vs_currentLine]->l_highlighted = TRUE; \
	} else

/* VSstandend arranges that the next characters sent will not be highlighted.
 * NOTE: at the moment, this just doesn't do anything!
 */
#define VSstandend(vs)

/******************  Other curses functions for later  **********************/
#if 0

/* window-related things
 */
newwin(lines, cols, begin_y, begin_x)	/* create new window */
delwin(win)	    /* delete win */
endwin()	    /* end window modes */
touchwin(win)	    /* change all of win */
scroll(win)	    /* scroll win one line */
scrollok(win, flag) /* allow terminal to scroll if flag != 0 */
subwin(win, lines, cols, begin_y, begin_x)
		    /* create a subwindow */

/* pads
 */
newpad(nlines, ncols)	/* create new pad */
prefresh(pad, pminrow, pmincol, sminrow, smincol, smaxrow, smaxcol)
		/* refresh from pad starting with given upper left corner of
		 * pad with output to given portion of screen
		 */
pnooutrefresh()	/* like prefresh but no output until doupdate called */

/* input related things
 */
inch()		    /* get char at current y, x coords */
getch()		    /* get a char from tty */
getstr()	    /* get a string through stdscr */
flushinp()	    /* throw away any typeahead */
nodelay()	    /* enable nodelay input mode through getch */

/* terminal-related things
 */
clear()
box(win, vert, hor)
setscrreg(t, b)	    /* set scrolling region to lines t through b */
initscreens()	    /* 
unctrl(ch)	    /* printable version of ch */
getyx(win, y, x)    /* get y, x co-ordinates */

/* Terminal control
 */
newterm(type, fd)   /* set up new terminal of given type to output on fd */
longname()	    /* verbose name of terminal */
setterm(type)	    /* establish terminal with given type */
resetterm(type)	    /* (SUSPEND) set tty modes to "out of curses" state */
fixterm()	    /* (RESUME) restore tty to "in curses" state (called by
		     * setupterm)
		     */

setupterm(term, fd, rc)	/* read in database.  Terminal type is the character
			 * string term, all output is to Unix System file
			 * descriptor fd.  A status value is returned in the
			 * integer pointed to by rc:  1 is normal.  The
			 * simpletst call would be setupterm(0,1,0) which uses
			 * all defaults.
			 */
set_term(new)	    /* now talk to terminal new */
leaveok(win,flag)   /* ok to leave cursor anywhere after refresh if flag != 0
		     * for win, otherwise cursor must be left at current
		     * position.
		     */
doupdate()	    /* update screen from all wnooutrefresh */

/*********************  tty related things
 */
savetty()	    /* save current modes as "in curses" state */
resetty()	    /* reset tty flags to stored value */
gettmode()	    /* establish current tty modes */


raw()		    STTYMODE (RAW)
noraw()		    /* unset raw mode */
cbreak()	    /* set cbreak mode */
nocbreak()	    /* unset cbreak mode */
echo()		    /* turn on echoing of input characters */
noecho()	    /* turn off echoing of input characters */
nl()		    /* set newline mapping */
nonl()		    /* unset newline mapping */

typeahead(fd)	    /* use file descriptor fd to check typeahead */
has_ic()	    /* TRUE if terminal can do insert character
has_il()	    /* TRUE if terminal can do insert line */
idlok(win, bf)	    /* use terminal's insert/delete line if bf != 0 */
intrflush(win, br)  /* interrupts flush output if bf is TRUE */
keypad(win, bf)	    /* enable keypad input */
meta(win,flag)	    /* allow meta characters on input if flag != 0 */

erasechar()
killchar()

flash()
beep()
delay_output(ms)	pad(ms)


#endif


/****************************************************************************\
*									     *
* 			Functions defined in display.c:			     *
*									     *
\****************************************************************************/


extern VSmove (/*row,col*/);	/* VSmove positions the cursor at position
				 * (row,col) in the virtual screen
				 */

extern VSSetRestCursor (/*row,col*/);	/* arranges that the terminal's cursor
					 * will be placed at the given
					 * position in between screen updates
					 * (as when waiting for input)
					 */

extern VSRepairScreen ();	/* Redraws the given rectangle of the screen
				 */
extern PhysScreenAt ();		/* Returns the code of the character that lies
				 * at the given position
				 */

extern VSSetLines ();		/* Resize the screen to fit n lines */
extern VSSetColumns ();		/* Resize the screen to fit n columns */

extern VSrefresh (/*copy*/);	/* UpdateScreen updates the physical screen,
				 * assuming that it looks like the
				 * VSPhysScreen, making it look like the
				 * VSdesiredScreen.  If copy is true then
				 * after calling VSrefresh, VSdesiredScreen
				 * will be unchanged, otherwise it will be
				 * blank.
				 */
extern BoxHighlight(/*TopRow,BottomRow,LeftCol,RightCol*/);
			/* (not implemented) set up highlights for the
			 * rectangular region extending from the BottomRow to
			 * the TopRow and from the LeftColumn to the
			 * RightColumn.  This highlight will be applied when
			 * next the screen is updated.
			 */

#define DisplayH
#endif	    /* DisplayH */
