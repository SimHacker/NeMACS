/* bufcmd.c	buffer manipulation commands
 *
 *	Copyright(c) 1984,1987	Unipress Software, Inc.
 *	Copyright(c) 1981,1980	James Gosling
 *
 * This module manipulates buffers in their entirety, or regions within
 * them.  It does handle low-level editing of their contents, such as
 * movement over lines, deleting characters, etc.  (see editcmd.c for those
 * operations).  This module contains the sections listed below.  The first
 * two sections have no knowledge of the buffer contents, other than that
 * it exists.  The last two sections have minimal knowledge of the
 * contents, dealing with it as blocks of characters with no special
 * interpretation.
 *
 *  creating, destroying, renaming, and presenting buffers
 *
 *  listing names of existing buffers
 *
 *  inquiring buffer characteristics
 *
 *  region manipulation
 *	setting and moving to markers, which delimit the region
 *	copying and moving regions to and from other buffers
 *	region restriction manipulation
 */
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"

#include "exob.h"		/* for DefOperator */

#include "keyboard.h"		/* CMDthisCommand, CMDpreviousCommand */
#include "DspTextFrame.h"	/* for the benefit of region-restrictions */
#include "window.h"


/***************************************************************************\
* 									    *
* 	   creating, destroying, renaming, and presenting buffers	    *
* 									    *
\***************************************************************************/


/* switch-to-buffer makes the given buffer be the current buffer and
 * associates it with the current window.  Creates it if the buffer does not
 * already exist.
 */
hidden WiredFunction
WSwitchToBuffer ()
{
    char *bfn = getbufname (": switch-to-buffer ", bf_recent->b_name, TRUE);
    struct buffer *oldb = bf_cur;

    if (SetBfn (bfn))	    /* TRUE if this created the buffer */
	DoAuto (bfn);	    /* perform auto-execute action */
    TieWin (IsMiniWindow (curWin) ? TFwindows : curWin, bf_cur);
    if (HasArg (2)) {
	int rv;

	FreeResult ();		/* 24-Sep-88 mg */
	rv = WProgN ();
	SetBfp (oldb);
	return (rv);
    }
    return (0);
}


/* pop-to-buffer creates the buffer if it does not exist and then makes sure a
 * window is looking at it, creating such a window if necessary.
 */
hidden WiredFunction
WPopToBuffer ()
{
    char   *bfn	= getbufname (": pop-to-buffer ", bf_recent->b_name, TRUE);
    struct buffer  *oldb = bf_cur;
    FrameIndex	    oldfi = curFrameIndex;

    if (SetBfn (bfn))	    /* TRUE if this created the buffer */
	DoAuto (bfn);	    /* perform auto-execute action */
    WindowOn (bf_cur, TRUE);
    if (HasArg (2)) {
	int rv;
	
	FreeResult ();		/* 24-Sep-88 mg */
	rv = WProgN ();
	SwitchFrame (oldfi);
	SetBfp (oldb);
	WindowOn (oldb, TRUE);
	return (rv);
    }
    return (0);
}

/* WTempUseBuffer switches to a buffer but does not display it on the screen.
 *
 */
hidden WiredFunction
WTempUseBuffer ()
{
    struct buffer *oldb = bf_cur;

    if (SetBfn (getstr (TRUE, ": temp-use-buffer ")))	/* if newly created */
	MD_NEEDSCKP = FALSE;
    if (HasArg (2)) {
	int rv;

	FreeResult ();		/* 24-Sep-88 mg */
	rv = WProgN ();
	SetBfp (oldb);
	return (rv);
    }
    return (0);
}


/* WUseOldBuffer gets the name of an existing buffer and associates it with the
 * current window - DJH - 7-Dec-80
 */
hidden WiredFunction
WUseOldBuffer ()
{
    char   *bfn = getbufname (": use-old-buffer ", bf_recent->b_name, FALSE);

    if (bfn && !Emacs_Err) {
	(void) SetBfn (bfn);
	TieWin (IsMiniWindow (curWin) ? TFwindows : curWin, bf_cur);
    }
    return (0);
}

hidden WiredFunction
WRenameBuffer ()
{
    char   *bfn = getbufname (": rename-buffer ", bf_cur->b_name, FALSE);
    register BUFFER *b;

    if (bfn && (b = FindBf (bfn))) {
	if (IsMiniBuffer (b))
	    error (Err_rnminibuf);
	else {
	    register char  *s;
	    char            msg_buf[MAXDSPLINELEN];

	    Sprintf (msg_buf, ": rename-buffer %s (to) ", bfn);

	    s = getstr (FALSE, msg_buf);
	    if (s)
		(void) RenameBf (b, s);
	}
    }
    return (0);
}

hidden WiredFunction
WDeleteBuffer ()
{
    char   *bfn = getbufname (": delete-buffer ", bf_cur->b_name, FALSE);
    register BUFFER *b;

    if (bfn)		    /* if they gave a name */
	b = FindBf (bfn);   /* then do that buffer */
    else		    /* else they defaulted */
	b = bf_cur;	    /* use current buffer */

    if (b == NULLBUFFER || IsMiniBuffer (b))
	return (0);

    if (interactive && b->b_kind != ScratchBuffer && BufModified (b) > 0) {
	char            msg_buf[MAXDSPLINELEN];

	Sprintf (msg_buf, ": delete-buffer %s; are you sure? ", bfn);
	if (!yes (FALSE, msg_buf))
	    return (0);
    }
    (void) DelBuf (b);
    return (0);
}


/***************************************************************************\
* 									    *
* 		listing names of existing buffers			    *
* 									    *
\***************************************************************************/


#define HDRLINE     "\
   Size  Type M Buffer         Mode           File\n\
   ----  ---- - ------         ----           ----\n"
#define HDRFORMAT   "%7ld%6.6s %c %-14.60s %-14.14s %.100s\n"
#define FMTLEN	    200	    /* max. string that can be printed by HDRFORMAT */

hidden int
DoListBuffers ()
{
    register BUFFER *p;

    InsStr (HDRLINE);
    for (p = buffers; p; p = p->b_next) {
	char            line[FMTLEN + 1], *bufkind;

	bufkind = p->b_kind == FileBuffer ? "File" :
	    p->b_kind == MacroBuffer ? "Macro" :
	    "Scr";
	Sprintf (line, HDRFORMAT,
			(long) (p->b_size1 + p->b_size2),
			bufkind,
			p->b_modified ? 'M' : ' ',
			p->b_name,
			p->b_mode.md_ModeString,
			BufferFileName (p) ? BufferFileName (p) : "");
	InsStr (line);
    }
    return (0);
}


hidden WiredFunction
WListBuffers ()
{
    return ( UseTypeoutWindow ("Buffer list", DoListBuffers) );
}

/* DoLstBufNames generates an unsorted word-list of names of all existing
 * buffers into the given buffer, which itself always appears in the list
 */
hidden
DoLstBufNames()
{
    register BUFFER *p;

    for (p = buffers; p; p = p->b_next) {
	InsStr (p->b_name);
	InsStr ("\n");
    }
    return (0);
}

hidden WiredFunction
WListBufNames ()
{
    register char  *bfn = "";

    if (HasArg (1)) {
	bfn = getstr (FALSE, ": list-buffer-names (into buffer) ");
	if (!bfn)
	    return (0);		/* aborted by ^G */
    }
    if (!*bfn)
	bfn = "*buffer-name-list*";	/* defaulted (typed return) */
    return ( UseTypeoutWindow (bfn, DoLstBufNames) );
}


/***********************************************************************\
* 								        *
* 		    inquiring buffer characteristics		        *
* 								        *
\***********************************************************************/

/* In general these return info about the buffer whose name is given as a
 * string argument, or about the current buffer if no argument is given.
 * [at least, they will when they are finished.]
 */


/* buffer-exists returns 1 if the buffer named as argument exists, 0
 * otherwise.
 */
hidden WiredFunction
WBufferExists ()
{
    register char  *bname = getstr (TRUE, ": buffer-exists ");

    if (Emacs_Err)
	return (0);
    FreeResult ();		/* 24-Sep-88 mg */
    SetResultInteger (FindBf (bname) ? 1 : 0);
    return (0);
}

hidden WiredFunction
WCurrentFileName ()
{
    register char *fn = BufferFileName (bf_cur) ? BufferFileName (bf_cur) : "";
    SetResultString (fn, NOFREE);
    return (0);
}

StrFunc (WCurrentBufferName, bf_cur->b_name);

/* buffer-size returns the size of the given buffer.  defaults to the
 * current buffer.  May 30, 1989 ajb
 */
hidden WiredFunction
WBufferSize ()
{
    register BUFFER *b;

    if (HasArg (1) || interactive) {
	char *bname = getstr (TRUE, ": buffer-size ");

	if (!bname)
	    return (0);		/* aborted, Emacs_Err already set by getstr */
	if (*bname)
	    b = FindBf (bname);	/* NULL if buffer doesn't exist */
	else
	    b = bf_cur;		/* defaulted to current buffer */
	FreeResult ();		/* 24-Sep-88 mg */
    } else
	b = bf_cur;

    SetResultInteger (b && b == bf_cur ? NumVisChars : BNumVisChars (b) );
    return (0);
}

/* buffer-is-modified returns nonzero if buffer is modified, zero if it is
 * not modified or does not exist.
 */
hidden WiredFunction
WBufferIsModified ()
{
    register int    m;
    register BUFFER *b;

    if (HasArg (1) || interactive) {
	char           *bname = getstr (TRUE, ": buffer-is-modified ");

	if (!bname)
	    return (0);		/* aborted, Emacs_Err already set by getstr */
	if (*bname)
	    b = FindBf (bname);	/* NULL if buffer doesn't exist */
	else
	    b = bf_cur;		/* defaulted to current buffer */
	FreeResult ();		/* 24-Sep-88 mg */
    } else
	b = bf_cur;

    m = ((b == bf_cur) ? (int) modified_buffer_cache : b && b->b_modified);
    SetResultInteger (m);
    return (0);
}


/***********************************************************************\
* 								        *
* 			   region manipulation			        *
* 								        *
\***********************************************************************/

/*****************  setting and moving to markers  ********************/

/* set-mark sets the buffer's mark to the current value of dot.
 */
visible WiredFunction
WSetMark ()
{
    if (bf_cur->b_mark == NULLMARKER)
	bf_cur->b_mark = NewMark ();
    SetMark (bf_cur->b_mark, bf_cur, dot);
    if (interactive)
	message (FALSE, Msg_markset);
    SetResultMarker (bf_cur->b_mark, NOFREE);	/* {4} */
    return (0);
}



/* exchange-dot-and-mark swaps dot and mark within  the current buffer.
 */
hidden WiredFunction
WExchangeDotAndMark ()
{
    register bufpos old_dot = dot;

    if (bf_cur->b_mark == NULLMARKER)
	error (Err_nomark);
    else {
	SetDot (ToMark (bf_cur->b_mark));
	SetMark (bf_cur->b_mark, bf_cur, old_dot);
    }
    return (0);
}



/* push-mark pushes the current value of dot onto the mark stack
 */
hidden WiredFunction
WPushMark ()
{
    if (bf_cur->b_mark != NULLMARKER) {
	register MARKER *newmk;

	newmk = NewMark ();
	(void) CopyMark (newmk, bf_cur->b_mark);
	newmk->m_pop = bf_cur->b_mark;
	bf_cur->b_mark = newmk;
    }
    (void) WSetMark ();
    return (0);
}



/* WPopMark pops the top entry off the mark stack and returns it.  Dot is not
 * changed.
 */
hidden WiredFunction
WPopMark ()
{
    if (bf_cur->b_mark == NULLMARKER) {
	error (Err_nomark);
	VoidResult ();
    } else {
	register MARKER *oldmk = bf_cur->b_mark;

	DelinkMark (oldmk);
	bf_cur->b_mark = oldmk->m_pop;
	if (bf_cur->b_mark) {
	    SetResultMarker (bf_cur->b_mark, NOFREE);
	} else
	    VoidResult ();
    }
    return (0);
}


hidden WiredFunction
WDot ()
{
    SetResultMarker (NewMark (), FREE);
    SetMark (ResultMarker, bf_cur, dot);
    return (0);
}

hidden WiredFunction
WMark ()
{
    bufpos          n = FAIL;

    SetResultMarker (NewMark (), FREE);
    if (bf_cur->b_mark)
	n = ToMark (bf_cur->b_mark);
    else
	error (Err_nomark);

    SetMark (ResultMarker, bf_cur, n);
    return (0);
}


/********  copying and moving regions to and from other buffers  ********/

hidden WiredFunction
WCopyRegionToBuffer ()
{
    register char  *name;

    if (bf_cur->b_mark == 0)
	error (Err_nomark);
    else if (name = getbufname (": copy-region-to-buffer ",
					    bf_recent->b_name, TRUE))
	(void) DelToBuf ((bufpos) (ToMark (bf_cur->b_mark) - dot),
			 0, FALSE, name);
    return (0);
}

hidden WiredFunction
WPrependRegionToBuffer ()
{
    register char  *name;

    if (bf_cur->b_mark == NULLMARKER)
	error (Err_nomark);
    else if (name =getbufname (": prepend-region-to-buffer ", 
						bf_recent->b_name, TRUE))
	(void) DelToBuf ((bufpos) (ToMark (bf_cur->b_mark) - dot),
			 -1, NULL, name);
    return (0);
}

hidden WiredFunction
WAppendRegionToBuffer ()
{
    register char  *name;

    if (bf_cur->b_mark == NULLMARKER)
	error (Err_nomark);
    else if (name = getbufname (": append-region-to-buffer ",
						bf_recent->b_name, TRUE))
	(void) DelToBuf ((bufpos) (ToMark (bf_cur->b_mark) - dot),
			 1, FALSE, name);
    return (0);
}

hidden WiredFunction
WDeleteRegionToBuffer ()
{
    char *fn;

    fn = getbufname (":_move region to buffer: ", bf_recent->b_name, TRUE);
    if (!STRNULL (fn))
	if (bf_cur->b_mark == 0)
	    error (Err_nomark);
	else
	    (void) DelToBuf ((bufpos) (ToMark (bf_cur->b_mark) - dot),
			     0, TRUE, fn);
    return (0);
}

hidden WiredFunction
WYankBuffer ()
{
    char *bfn = getbufname (": yank-buffer ", bf_recent->b_name, FALSE);

    if (bfn)
	InsertBuffer (bfn);
    return (0);
}


hidden WiredFunction
WDeleteToKillbuffer ()
{
    register BUFFER *bf;

    if (bf_cur->b_mark == NULLMARKER)
	error (Err_nomark);
    else {
	if (interactive) {
	    CMDthisCommand = -17397;
	    if (CMDthisCommand == CMDpreviousCommand) {
		error2 (Err_string, "");
		return (0);
	    }
	}
	bf = DelToBuf ((bufpos) (ToMark (bf_cur->b_mark) - dot),
			 0, TRUE, "Kill buffer");
	if (bf)
	    bf->b_mode.md_NeedsCheckpointing = FALSE;
    }
    return (0);
}

hidden WiredFunction
WYankFromKillbuffer ()
{
    InsertBuffer ("Kill buffer");
    return (0);
}


/* erase-region deletes all characters in the current region.
 */
hidden WiredFunction
WEraseRegion ()
{
    if (bf_cur->b_mark == NULLMARKER)
	error (Err_nomark);
    else {
	register bufpos n = ToMark (bf_cur->b_mark) - dot;

	if (n < 0) {
	    n = -n;
	    DotLeft (n);
	}
	DelFrwd (dot, n);
    }
    return (0);
}

hidden WiredFunction
WEraseBuffer ()
{
    register BUFFER *b;
    if (HasArg (1) || interactive) {
	char   *bfn = getbufname (": erase-buffer ", bf_cur->b_name, FALSE);

	if (!bfn)
	    return(0);
	if (*bfn)		    /* if they gave a name... */
	    b = FindBf (bfn);	    /* ...then find that buffer */
	else			    /* else they defaulted... */
	    b = bf_cur;		    /* ...so use current buffer */

	if (b == NULLBUFFER)
	    return (0);

	/* ask a few questions before erasing the buffer... */
	/* ask only if this was called interactively and the buffer is not a
	 * scratch buffer and the buffer was modified, otherwise just erase
	 * the buffer without asking any questions.
	 */
	if (interactive && b->b_kind != ScratchBuffer && BufModified (b) > 0) {
	    /* find out how wide the screen is...*/
	    char            msg_buf[MAXDSPLINELEN];

	    Sprintf (msg_buf, ": erase-buffer %s; are you sure? ", bfn);
	    /* if the user did not really want to delete this buffer then
	     * abort right here
	     */
	    if (!yes (FALSE, msg_buf))
		return (0);
	}
	/* erase the buffer that the user specified */
        (void) EraseBf (b);
	return(0);
    }
    else {
	/* if erase-buffer was called from MLisp with no argument, then just
	 * erase the current buffer
	 */
	(void) EraseBf (bf_cur);
	return (0);
    }
}


/*******************  Region restriction manipulation  ***************/


visible WiredFunction
WWidenRegion ()
{
    bf_cur->b_mode.md_HeadClip = mode_cache.md_HeadClip = 1;
    bf_cur->b_mode.md_TailClip = mode_cache.md_TailClip = 0;
    TFSetCant1WinOpt (TRUE);
    return (0);
}

hidden WiredFunction
WNarrowRegion ()
{
    if (bf_cur->b_mark == NULLMARKER)
	error (Err_nomark);
    else {
	register bufpos lo = ToMark (bf_cur->b_mark);
	register bufpos hi = dot;

	if (hi < lo) {
	    register bufpos t = hi;

	    hi = lo;
	    lo = t;
	}
	bf_cur->b_mode.md_HeadClip = mode_cache.md_HeadClip = lo;
	bf_cur->b_mode.md_TailClip = mode_cache.md_TailClip =
	    s1_cache + s2_cache + 1 - hi;
	TFSetCant1WinOpt (TRUE);
    }
    return (0);
}

hidden WiredFunction
WSaveRestriction ()
{
    register MARKER *ml = NewMark (), *mh = NewMark ();
    register struct buffer *b = bf_cur, *b2;
    int    rv;
    bufpos hc, tc;

    SetMark (ml, b, mode_cache.md_HeadClip);
    SetMark (mh, b, (bufpos) (s1_cache + s2_cache + 2 - MD_TAILCLIP));

    rv = WProgN ();

    b2 = bf_cur;

    hc = ToMark (ml);
    tc = s1_cache + s2_cache + 2 - ToMark (mh);
    if (tc > s1_cache + s2_cache)
	tc = 0;

    DestMark (ml);
    DestMark (mh);

    if (b == b2) {
	mode_cache.md_HeadClip = hc;
	mode_cache.md_TailClip = tc;
    } else {
	b->b_mode.md_HeadClip = hc;
	b->b_mode.md_TailClip = tc;
	SetBfp (b2);	/* ToMark may switch buffer? */
    }

    if (dot < FirstCharacter)
	SetDot (FirstCharacter);
    if (dot > NumCharacters)
	SetDot (NumCharacters + 1);

    TFSetCant1WinOpt (TRUE);
    return (rv);
}

/***********************************************************************\
* 								        *
* 			   module initialization		        *
* 								        *
\***********************************************************************/

/* SymsOfBfCmd defines externally accessible symbols.
 */
visible
SymsOfBfCmd ()
{
    /* creating, destroying, renaming, and presenting buffers */

    DefOperator ("pop-to-buffer",	WPopToBuffer);
    DefOperator ("temp-use-buffer",	WTempUseBuffer);
    DefOperator ("buffer-exists",	WBufferExists);
    DefOperator ("delete-buffer",	WDeleteBuffer);
    DefOperator ("switch-to-buffer",	WSwitchToBuffer);
    DefOperator ("rename-buffer",	WRenameBuffer);
    DefOperator ("use-old-buffer",	WUseOldBuffer);

    /* listing names of existing buffers */

    DefOperator ("list-buffers",	WListBuffers);
    DefOperator ("&list-buffer-names",	WListBufNames);

    /* inquiring buffer characteristics */

    DefOperator ("buffer-size",		WBufferSize);
    DefOperator ("buffer-is-modified",	WBufferIsModified);
    DefOperator ("current-buffer-name", WCurrentBufferName);
    DefOperator ("current-file-name",	WCurrentFileName);

    /* region manipulation */

    DefOperator ("exchange-dot-and-mark", WExchangeDotAndMark);
    DefOperator ("set-mark",		WSetMark);
    DefOperator ("push-mark",		WPushMark);
    DefOperator ("pop-mark",		WPopMark);
    DefOperator ("dot",			WDot);
    DefOperator ("mark",		WMark);

    DefOperator ("prepend-region-to-buffer", WPrependRegionToBuffer);
    DefOperator ("append-region-to-buffer", WAppendRegionToBuffer);
    DefOperator ("copy-region-to-buffer", WCopyRegionToBuffer);
    DefOperator ("delete-region-to-buffer", WDeleteRegionToBuffer);
    DefOperator ("yank-buffer",		WYankBuffer);
    DefOperator ("delete-to-killbuffer", WDeleteToKillbuffer);
    DefOperator ("yank-from-killbuffer", WYankFromKillbuffer);

    DefOperator ("narrow-region",	WNarrowRegion);
    DefOperator ("save-restriction",	WSaveRestriction);
    DefOperator ("widen-region",	WWidenRegion);
    DefOperator ("erase-region",	WEraseRegion);
    DefOperator ("erase-buffer",	WEraseBuffer);
}
