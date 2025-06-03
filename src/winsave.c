/* winsave.c	    saving/restoring window configurations
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * SaveScreen	
 * RestoreScreen
 */

#include <ctype.h>

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "stringdefs.h"
#include "buffer.h"
#include "portfile.h"		/* only for {Read,Write}MemoryFile */

#include "DspTextFrame.h"	/* for TFLines */
#include "window.h"

#include "exob.h"		/* for DefOperator */

#define DEBUGLOG    TRUE	/* uncomment to enable debug logging */
#include "debuglog.h"

hidden SysIntVar UseMemoryFile;	    /* load the .emacs_uid file if true */

/***************************************************************************\
* 									    *
* 		  Saving/Restoring window configuration			    *
* 									    *
\***************************************************************************/

/* SaveWindow saves the state of the given window into the given struct
 * windowsave such that RestoreWindow will restore the window to that state.
 * Does not change curWin, but does leave the buffer associated with the given
 * window as the current buffer.
 */
visible
SaveWindow (w, ws)
struct window         *w;
struct windowsave *ws;
{
    MARKER         *wst = ws->ws_start = NewMark ();
    MARKER         *wd = ws->ws_dot = NewMark ();
    BUFFER         *b = ws->ws_buf = w->w_buf;

    SetMark (wd, b, (bufpos) ((curWin == w && bf_cur == b)
					? dot : ToMark (w->w_dot)));
    SetMark (wst, b, ToMark (w->w_start));	/* save window start */

    if (b->b_mark) {		/* save mark if one exists */
	register MARKER *wm = NewMark ();

	SetMark (wm, b, ToMark (b->b_mark));
	ws->ws_mark = wm;
    } else
	ws->ws_mark = NULLMARKER;

    ws->ws_height	= w->w_height;
    ws->ws_width	= w->w_width;
    ws->ws_flags	= w->w_flags;
    ws->ws_leftoffset	= w->w_leftoffset;
}


/* RestoreWindow leaves buffer associated with window as current buffer, but
 * does not change curWin.
 */
visible
RestoreWindow (w, ws)
struct window	  *w;
struct windowsave *ws;
{
    BUFFER         *b = ws->ws_buf;
    bufpos	    ndot = ToMark (ws->ws_dot);

    if (ndot < 1) {
	DEBUG2 ("Bogus ws_dot %ld in RestoreWindow\n", ndot);
	ndot = 1;
    }
    TieWin (w, b);				    /* change buffer */

    /* Here we assume that the sum of the window heights in the saved window
     * configuration equals the saved height of the frame.
     */
    TFSetCant1WinOpt (TRUE);
    w->w_height = ws->ws_height;


    if (w == curWin && b == bf_cur)		    /* change position */
	dot = ndot;
/*    else*/
	SetMark (w->w_dot, b, ndot);
    SetMark (w->w_start, b, ToMark (ws->ws_start));
    w->w_force = TRUE;
    if (ws->ws_mark) {
	if (b->b_mark == NULLMARKER)
	    b->b_mark = NewMark ();
	SetMark (b->b_mark, b, ToMark (ws->ws_mark));
    }
    /* note that the window-specific things were set to the buffer-specific
     * defaults by TieWin, above, but we override those values here
     */
    w->w_flags	    = ws->ws_flags;
    w->w_leftoffset = ws->ws_leftoffset;
}

hidden
DestWinSave(ws)
struct windowsave *ws;
{
    DestMark (ws->ws_dot);
    DestMark (ws->ws_start);
    if (ws->ws_mark) {
	DestMark (ws->ws_mark);
    }
}


/* SaveScreen
 * RestoreScreen
 * 
 * SaveScreen saves in the given struct screensave the current state of the
 * windows in the current frame, i.e.  their sizes, which buffers they are
 * looking at, the positions of dot and mark, which window is the miniwindow
 * and which window is the current window.
 *
 * RestoreScreen sets up the screen according to the screensave,
 * which makes the screen look the way it did when SaveScreen was called.
 */

visible
SaveScreen (screen)
register struct screensave *screen;
{
    register struct window  *w;
    register struct windowsave *ws;
    register int i;
    
    screen->ss_height = 0;	/* total height of all windows */
    screen->ss_current = 0;	/* in case no current window */
    i = 0;			/* window index (top is zero) */
    ws = screen->ss_wins;
    for (w = TFwindows; w; w = w->w_next) {
	screen->ss_height += w->w_height;
	SaveWindow (w, ws);
	if (w == TFminiWindow)
	    screen->ss_miniWindow = i;
	if (w == curWin)
	    screen->ss_current = i;
	ws++;
	i++;
    }
    ws->ws_height = 0;		/* the terminator entry */

    /* SaveWindow changes to a different buffer, so we use the following cheap
     * way to revert to the buffer we started in.
     */
    RestoreWindow (curWin, &screen->ss_wins[screen->ss_current]);
}


/* RestoreScreen arranges windows on the screen as dictated by the given
 * screensave structure.  Upon exit, current buffer is current window's
 * buffer.
 */
visible
RestoreScreen (screen)
register struct screensave *screen;
{
    register struct windowsave *ws;
    register struct window     *w;
    struct window	       *wcur = NULLWIN;
    boolean			oldForceThaw = ForceThawWindows;
    int				i;

    ForceThawWindows = TRUE;    /* allow DelWin and SplitWin to work */
    TFminiWindow = NULLWIN;	/* so all other windows will be deleted */
    w = TFwindows;
    SetWin (w);
    (void) WDeleteOtherWindows ();

    /* Now we have exactly one window in the entire frame.  Create as many as
     * we need by repeatedly splitting the largest.
     */
    for (ws = screen->ss_wins + 1; ws->ws_height; ws++)
	(void) SplitLargestWin ();

    TFsumOfPaneHeights = 0;
    TFminiWindow = NULLWIN;	/* in case there's no miniwin in this ss */
    w = TFwindows;
    i = 0;
    for (ws = screen->ss_wins; ws->ws_height; ws++) {
	/* If this is the miniwindow, use this frame's minibuffer instead of
	 * the one saved in the screensave, because the screensave may have
	 * been from a different frame.
	 */
	if (i == screen->ss_miniWindow) {
	    TFminiWindow = w;
	    ws->ws_buf = TFminiBuffer;
	}
	RestoreWindow (w, ws);
	if (i == screen->ss_current)
	    wcur = w;
	TFsumOfPaneHeights += ws->ws_height;
	w = w->w_next;
	i++;
    }
    SetWin (wcur ? wcur : TFwindows);

    /* compensate for changes in the frame height since the window state was
     * saved.  PostWindowSize does nothing if the size hasn't changed.
     */
    PostWindowSize (DFframeClientWidth, DFframeClientHeight);

    ForceThawWindows = oldForceThaw;
}

/* DestScrSave frees up storage used by markers in all the windowsaves
 */
visible
DestScrSave (ss)
struct screensave *ss;
{
    struct windowsave *ws;
    for (ws = ss->ss_wins; ws->ws_height; ws++) {
	DestWinSave (ws);
    }
}

/******************  save/restore screen state to/from buffer ***************/

#define MAXBUFNAMELEN	100	/* max length of buffer name */

/* BufToScrSave	    returns a pointer to a struct screensave built as
 *		    dictated by the contents of the current buffer.
 * 
 * InsertScrSave    inserts a representation of the given struct screensave
 *		    into the current buffer.
 *
 * IsScrSaveBuffer  is TRUE if the current buffer contains a struct screensave
 *
 */
#define BINSCRSAVE FALSE
				/* If TRUE, the screensave info is stored in
				 * the buffer as a binary image of the struct
				 * screensave.  This is fast, but it is
				 * neither pretty nor easy to manipulate.
				 */

#if BINSCRSAVE
struct screensave *
BufToScrSave (ssp)
struct screensave *ssp;
{
#ifdef lint
    ssp = ssp;
#endif
    GapTo ((bufpos) (NumCharacters + 1));
    return ((struct screensave *) &CharAt (FirstCharacter));
}

InsertScrSave (ssp)
struct screensave *ssp;
{
    InsCStr ((char *) ssp, (bufpos) sizeof (struct screensave));
}

#define IsScrSaveBuffer()   (NumCharacters == sizeof (struct screensave))

#else

/* BufToScrSave fills in the given struct screensave as dictated by the
 * printable representation in the current buffer.  Returns a pointer to the
 * struct screensave, or NULL if the buffer does not contain a valid
 * screensave.
 */
struct screensave *
BufToScrSave (ssp)
struct screensave *ssp;
{
    register struct windowsave *ws;
    char *s, *lim;

    GapTo ((bufpos) (NumCharacters + 1));
    s = &CharAt (FirstCharacter);	    /* s points at first char */
    lim = s + NumCharacters;		    /* lim points *after* last char */
    if (sscanf (s, "%d %d %d\n",
	     &ssp->ss_height, &ssp->ss_current, &ssp->ss_miniWindow) != 3)
	return (NULL);

    for (ws = &ssp->ss_wins[0]; s = index (s, '\n'); ws++) {
	bufpos		sdot, smark, sstart;
	struct buffer  *b;
	char bufname[MAXBUFNAMELEN+1];

	s++;	    /* skip over newline */
	if (s >= lim)
	    break;

	(void) sscanf (s, "%d %d %d %d  %ld %ld %ld\t|%200[^\n]\n",
		 &ws->ws_height, &ws->ws_width, &ws->ws_flags,
		 &ws->ws_leftoffset,
		 &sdot, &smark, &sstart,
		 bufname);


	if (!(b = FindBf (bufname)))
	    b = NewBf (bufname);

	ws->ws_buf	= b;

	ws->ws_dot = NewMark ();
	SetMark (ws->ws_dot, b, sdot);
	ws->ws_start = NewMark ();
	SetMark (ws->ws_start, b, sstart);

	if (smark) {
	    ws->ws_mark = NewMark ();
	    SetMark (ws->ws_mark, b, smark);
	} else
	    ws->ws_mark = NULL;
    }
    ws->ws_height = 0;
    return (ssp);
}

/* InsertScrSave inserts a printable representation of the given struct
 * screensave into the current buffer.
 */
InsertScrSave (ssp)
struct screensave *ssp;
{
    char buf[MAXDSPLINELEN];
    struct windowsave *ws;

    sprintf (buf, "%d %d %d\n",
	     ssp->ss_height, ssp->ss_current, ssp->ss_miniWindow);
    InsStr (buf);
    for (ws = &ssp->ss_wins[0]; ws->ws_height; ws++) {
	sprintf (buf, "%d %d %d %d  %ld %ld %ld\t|%s\n",
		 ws->ws_height, ws->ws_width, ws->ws_flags, ws->ws_leftoffset,
		 MarkPos (ws->ws_dot),
		 ws->ws_mark ? MarkPos (ws->ws_mark) : 0,
		 MarkPos (ws->ws_start),
		 ws->ws_buf->b_name);
	InsStr (buf);
    }
}

#define IsScrSaveBuffer()   (NumCharacters != 0)

#endif

hidden WiredFunction
WBufSaveScreen ()
{
    char *ssbuf = getstr (FALSE, ": save-window-layout (in buffer) ");

    if (Emacs_Err)
	return (0);
    if (STRNULL (ssbuf))
	ssbuf = "*window-layout*";
    {
	register struct buffer *oldb = bf_cur;
	struct screensave ss;

	SaveScreen (&ss);
	(void) SetBfn (ssbuf);
	MD_NEEDSCKP = FALSE;
	EraseBf (bf_cur);
	InsertScrSave (&ss);	/* insert screensave info in current buffer */
#if !BINSCRSAVE
	DestScrSave (&ss);
#endif
	SetBfp (oldb);
    }
    return (0);
}

hidden WiredFunction
WBufRestoreScreen ()
{
    char *ssbuf = getstr (FALSE, ": restore-window-layout (from buffer) ");

    if (Emacs_Err)
	return (0);
    if (STRNULL (ssbuf))
	ssbuf = "*window-layout*";
    (void) SetBfn (ssbuf);
    if (IsScrSaveBuffer()) {
	struct screensave ss, *ssp;

	if (ssp = BufToScrSave (&ss)) {
	    RestoreScreen (ssp);
#if !BINSCRSAVE
	    DestScrSave (ssp);
#endif
	}
    }
    return (0);
}

/***********************************************************************\
* 								        *
* 		    reading and writing memory file		        *
* 								        *
\***********************************************************************/


/* If MLISPMEMORY, the session state is saved in the memory file as MLisp code.
 * Obviously this requires that MLisp (or some other extension language) be
 * turned on.
 */

#define MLISPMEMORY FALSE


/* WriteMemoryFile saves the state of each active window so that it may be
 * restored by ReadMemoryFile.
 */
visible
WriteMemoryFile ()
{
    register struct window  *w;
    register BufferedFile   *fp;
    char		     buf[PATHLEN];

    if (!UseMemoryFile)
	return;

    user_memfile (buf);
    fp = BufOpen (buf, "w");
    if (fp == NULLFILE)
	return;

    for (w = TFwindows; w; w = w->w_next) {
	SetBfp (w->w_buf);
	if (BufferFileName (bf_cur)
		     && !file_is_temp (BufferFileName (bf_cur))) {
	    Sprintf (buf, "%ld", (long) WinDot (w));

#if MLISPMEMORY
	    BufPutS ("(visit-file \"", fp);
	    BufPutS (BufferFileName (bf_cur), fp);
	    BufPutS (") (goto-character ", fp);
	    BufPutS (buf, fp);
	    BufPutS (")\n", fp);
#else
	    BufPutS (BufferFileName (bf_cur), fp);
	    BufPutC ('\001', fp);
	    BufPutS (buf, fp);
	    BufPutC (EOLchar, fp);
#endif
	}
    }

    (void) BufClose (fp);
}

/* ReadMemoryFile restores the windows to the state recorded by WriteMemoryFile
 * in an earlier session.  This is called at the start of the session.
 */
visible
ReadMemoryFile ()
{
    char	    buf[PATHLEN];

    if (!UseMemoryFile)
	return;
    user_memfile (buf);

#if MLISPMEMORY
    ExecuteMLispFile (buf, TRUE, FALSE);
#else
    {
	register BufferedFile *fp;

	fp = BufOpen (buf, "r");
	if (fp == NULLFILE)
	    return;

	while (BufGetS (buf, sizeof (buf), fp)) {
	    register char  *q = buf;
	    register int    j;

	    while (CharMask (*q) >= ' ')
		q++;
	    j = *q;
	    *q++ = '\0';
	    Emacs_Err = FALSE;
	    (void) VisitFile (buf, TRUE, TRUE);
	    if (j == 1) {
		j = 0;
		while (isdigit (*q))
		    j = j * 10 + *q++ - '0';
		if (j >= FirstCharacter && j <= NumCharacters + 1)
		    SetDot (j);
	    }
	}
	BufClose (fp);
    }
#endif
}

SymsOfWinSave ()
{
    UseMemoryFile = TRUE;
    DefIntVar ("use-memory-file",		&UseMemoryFile);

    DefOperator ("save-window-layout",	WBufSaveScreen);
    DefOperator ("restore-window-layout", WBufRestoreScreen);
}
