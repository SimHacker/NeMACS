/* buffer.c	Buffer manipulation primitives
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * ScanLine	scans the current buffer for the n'th newline
 *
 * HISTORY
 * {8}	 5-Feb-85  David Medinets (dm) at unipress
 *	Added a line  of code  to SetBfp  that sets  the permanent buffer
 *	structure  of  the  current  buffer  equal  to  the  cache buffer
 *	structure.
 *
 * {1}	07-Dec-80 Dan J. Hoey
 *	Maintain vector of buffer names for use-old-buffer
 *
 * SJF - added Prefix strings
 */

#define RECYCLE	  FALSE	    /* TRUE to recycle buffer carcasses */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "Chan.h"		/* for ASYNCPROCESSES */

/*#define DEBUGLOG TRUE		/* uncomment to enable debug logging */
#include "debuglog.h"

#include "buffer.h"

#include "exob.h"		/* for struct exob for hooks */

#if	FULL_EMACS
#include "abbrev.h"
#include "syntax.h"
#include "keyboard.h"
#include "undo.h"
#endif

#include "DspTextFrame.h"
#include "window.h"

#include "mlgen.h"

/* The following are derived from fields of the current buffer; when
 * switching buffers these are saved back into and restored from a
 * buffer structure
 */
char           *p1_cache;	/* b_base + 1 */
char           *p2_cache;	/* b_base+gap+1, references chars after gap */
bufpos          s1_cache;	/* b_size1 */
bufpos          s2_cache;	/* b_size2 */
bufpos          gap_cache;	/* b_gap */
SysIntVar       modified_buffer_cache;	/* b_modified */

bufpos          dot;		/* current insertion point */

struct buffer  *buffers;	/* root of the list of extant buffers */

#if RECYCLE
struct buffer  *deadBuffers;	/* root of the list of deleted buffers */
#endif

struct buffer  *bf_cur;		/* the current buffer */
struct buffer  *bf_recent;	/* the most recent buffer */

hidden int      NBuffers;	/* How many buffers */
hidden char   **BufNames;	/* List of buffer names */
hidden int      BufNameFree;	/* How much space left over
				   BufNameFree >= 1 for null at end */

hidden SysIntVar DefaultNeedsCheckpointing;	/* {DP/SJF} */

SysIntVar       AskAboutBufferNames;
				/* Relevant when asked to create a new buffer
				 * whose name conflicts with an existing
				 * buffer.  If nonzero Emacs will ask for a
				 * new name rather than synthesizing one
				 * itself.  If it's then given a null name,
				 * Emacs will clobber the old buffer if
				 * positive, or will go ahead and synthesize a
				 * name if negative.
				 */

SysIntVar       MarkInsertions;	/* mark-insertions causes mark to be set at
				 * beginning of insertion.  dot is always left
				 * at end of insertion.
				 */

/*
 * The default values of several buffer-specific variables
 */
#if	FULL_EMACS

hidden SysIntVar DefaultCommentColumn;
hidden SysIntVar DefaultFoldCase;
hidden SysIntVar DefaultLeftMargin;
hidden char	 DefaultModeFormat[MAXMDFMTLEN];
hidden char      DefaultPrefixString[MAXPREFIXLEN];
hidden SysIntVar DefaultRightMargin;
hidden SysIntVar DefaultScrollStep;
hidden SysIntVar DefaultPrefWinLine;
hidden SysIntVar DefaultTabSize;
hidden SysIntVar DefaultWrapLongLines;
hidden SysIntVar DefaultWindowFlags;
hidden SysIntVar DefaultTabsUseOnlySpaces;
hidden SysIntVar DefaultTrackEol;
hidden SysIntVar DefaultLineMoveExtendsColumn;
hidden SysIntVar DefaultDeleteSpacesInsideTabs;
#if LINENUMBERS
hidden SysIntVar DefaultLineNumbers;
#endif
#if TILDES
hidden SysIntVar DefaultTildes;
#endif
#ifdef SUN_LINKSVC
visible SysIntVar DefaultShowLinks;
#endif

#if !SYS_MAC
hidden AdjustMarkers ();			    /* forward declaration */
#endif

MODESPECIFIC    mode_cache;	/* b_mode */
SysIntVar       DefaultReadOnly;

#else	/* FULL_EMACS */
int             WrapLongLines;

#endif	/* FULL_EMACS */


/* ScanLine scans the current buffer for the end of the k'th line (i.e., the
 * k'th end-of-line character) starting at position n; k may be negative.
 * Returns the position of the first character in the line after the
 * end-of-line character.  If the character does not occur before the end of
 * the buffer, returns one past the end of the buffer as if the character were
 * the last in the buffer.
 */
visible bufpos
ScanLine (n, k)
register bufpos n;
register int	k;
{
    while (k) {
	if (k > 0) {
	    register bufpos lim = NumCharacters;

	    for (;;) {
		if (n > lim)
		    return (n);
		if (EndsTextLine (CharAt (n)))
		    break;
		n++;
	    }
	    if (--k)
		n++;
	} else {
	    register bufpos lim = FirstCharacter;

	    for (;;) {
		n--;
		if (n < lim)
		    return (lim);
		if (EndsTextLine (CharAt (n)))
		    break;
	    }
	    k++;
	}
    }
    return (n + 1);
}

#if 0
/* ScanBf scans the current buffer for the k'th occurrence of character c,
 * starting at position n; k may be negative.  Returns the position of the
 * character following the one found.  If the character does not occur before
 * the end of the buffer, returns one past the end of the buffer as if the
 * character were the last in the buffer.
 */
visible bufpos
ScanBf (c, n, k)
register char   c;
register bufpos n;
register int	k;
{
    while (k) {
	if (k > 0) {
	    for (;;) {
		if (n > NumCharacters)
		    return (n);
		if (CharAt (n) == c)
		    break;
		n++;
	    }
	    if (--k)
		n++;
	} else {
	    for (;;) {
		n--;
		if (n < FirstCharacter)
		    return (FirstCharacter);
		if (CharAt (n) == c)
		    break;
	    }
	    k++;
	}
    }
    return (n + 1);
}
#endif

/* instring returns TRUE iff the character c is contained in the string s.
 * Doesn't work for c == NUL.  Very similar to index, but specialized to
 * the task at hand.
 */
hidden boolean
instring (c, s)
register char	 c;
register char	*s;
{
    while (*s)
	if (*s++ == c)
	    return (TRUE);
    return (FALSE);
}


/* ScanChars (n, s, forward, included)
 *
 * Scan the current buffer forward/backward from position n for the first
 * occurrence of a character included/excluded in the string s.  Returns
 * the position of the character found.
 */
bufpos
ScanChars (n, s, forward, included)
register bufpos	    n;
register char	   *s;
boolean		    forward;
register boolean    included;
{
    if (forward) {
	for (;;) {
	    if (n > NumCharacters)
		return (n);
	    if (instring (CharAt (n), s) == included)
		n++;
	    else
		return (n);
	}
    } else {
	for (;;) {
	    n--;
	    if (n < FirstCharacter)
		return (FirstCharacter);
	    if (instring (CharAt (n), s) != included)
		return (n + 1);
	}
    }
}


/* CalcLineNumber returns the line number at character n
 */
visible int
CalcLineNumber (n)
register bufpos n;
{
    register int    rv = 1;

    while (--n >= 1) {
	register char c = CharAt (n);

	if (EndsTextLine (c))
	    rv++;
    }
    return (rv);
}


/* InsertAt inserts character c at position n in the current buffer.  It does
 * not change dot, nor does it even care where dot is.
 */
visible int
InsertAt (n, c)
register bufpos n;
int             c;
{
    CHECKREADONLY ( return );
    if (n != s1_cache + 1)
	GapTo (n);
    if (gap_cache < 1 && GapRoom ((bufpos) 1) != SUCCEED)
	return;
    p1_cache[++s1_cache] = c;
    gap_cache--;
    p2_cache--;
    if (EndsTextLine (c)) {
	register struct marker *m;
	TFSetCant1LineOpt (TRUE);
	for (m = bf_cur->b_markset; m; m = m->m_next)
	    if (m->m_pos >= n)
		m->m_stime++;
    }
    RECORDINSERT (n, (bufpos) 1);
    UPDATE_MODIFIED_BUFFER ();
    TFSetCantMoveOpt (TRUE);
}


/* InsCStr inserts the N character string S at dot.
 */
visible
InsCStr (s, n)
register char  *s;
register bufpos n;
{
    register int newlines;

    CHECKREADONLY ( return );
    if (dot != s1_cache + 1)
	GapTo (dot);
    if (gap_cache < n && GapRoom (n) != SUCCEED)
	return;
    RECORDINSERT (dot, n);
    newlines = 0;

    gap_cache -= n;
    if (gap_cache < 0) {	/* this used to be <= -mg */
	error (Err_gapoverrun);
    } else {
	register char *d = p1_cache + s1_cache;

	p2_cache -= n;
	DotRight (n);
	while (--n >= 0) {
	    register char c = (*(++d) = *s++);

	    if (EndsTextLine (c))
		newlines++;
	}
	s1_cache = d - p1_cache;
    }
    UPDATE_MODIFIED_BUFFER ();
    TFSetCantMoveOpt (TRUE);
    if (newlines) {		/* note marker stime */
	register struct marker *m;
	TFSetCant1LineOpt (TRUE);
	for (m = bf_cur->b_markset; m; m = m->m_next)
	    if (m->m_pos >= dot)
		m->m_stime++;
    }
}



/* DelFrwd deletes k characters forward from position n in the current
 * buffer
 */
visible int
DelFrwd (n, k)
register bufpos n, k;
{
    CHECKREADONLY ( return );
    if (n != s1_cache + 1)
	GapTo (n);

    /* since the gap now starts at n = s1_cache+1, there are now s2_cache
       (possibly out-of-virtual-bounds) characters after it in the buffer */
    if (k > s2_cache - MD_TAILCLIP)
	k = s2_cache - MD_TAILCLIP;

    /* If there are characters after n, grow the gap forward over them */
    if (k > 0) {
	gap_cache += k;
	RECORDDELETE (n, k);

	/* This would like to be
	 *    if (n != dot || k > 1 || EndsTextLine (CharAt (n)))
	 *	  TFSetCant1LineOpt (TRUE);
	 * but EndsTextLine macro may eval its arg more than once.
	 */
	if (n != dot || k > 1) {
	    TFSetCant1LineOpt (TRUE);
	} else {
	    register char c = CharAt (n);

	    if (EndsTextLine (c))
		TFSetCant1LineOpt (TRUE);
	}
	UPDATE_MODIFIED_BUFFER ();
	TFSetCantMoveOpt (TRUE);
	s2_cache -= k;
	p2_cache += k;
	AdjustMarkers (n);
    }
}



/* s1_size gives the number of visible characters in the first half of the
 * buffer (before the gap)
 */
#if	FULL_EMACS
#   define s1_NumVisible	s1_cache - mode_cache.md_HeadClip + 1
#else
#   define s1_NumVisible	s1_cache
#endif

/* DelBack deletes k characters backward from position n in the current
 * buffer 
 */
visible
DelBack (n, k)
register bufpos n, k;
{
    CHECKREADONLY ( return );
    if (n != s1_cache + 1)
	GapTo (n);
    if (k > s1_NumVisible)
	k = s1_NumVisible;
    if (k > 0) {

	/* This would like to be
	 *     if (n != dot || k > 1 || EndsTextLine (CharAt(n-1)))
	 *         TFSetCant1LineOpt (TRUE);
	 * but EndsTextLine macro may eval its arg twice.
	 */
	if (n != dot || k > 1) {
	    TFSetCant1LineOpt (TRUE);
	} else {
	    register char c = CharAt (n - 1);

	    if (EndsTextLine (c))
		TFSetCant1LineOpt (TRUE);
	}
	gap_cache += k;
	TFSetCantMoveOpt (TRUE);
	RECORDDELETE (n - k, k);
	UPDATE_MODIFIED_BUFFER ();
	p2_cache += k;
	s1_cache -= k;
	AdjustMarkers (n);
    }
}


/* GapTo moves the gap to position n
 */
visible
GapTo (n)
register bufpos n;
{
    register MARKER *m = bf_cur->b_markset;
    register char  *p1, *p2, *lim;
    register bufpos delt;
    bufpos          old_s1 = s1_cache;

    if (n < 0)
	n = 0;
    if (n > s1_cache + s2_cache)
	n = s1_cache + s2_cache + 1;
    /* if the gap is already where we want it then no other work is needed */
    if (n == s1_cache + 1)
	return;
    if (n <= s1_cache) {
	/* Moving the gap left (into the first part). */
	/* p1 = p1_cache+1 + s1_cache + gap_cache; */
	p2 = p1_cache + 1 + s1_cache;
	p1 = p2 + gap_cache;
	lim = p1_cache + n;
	delt = p2 - lim;
	while (p2 > lim)
	    *--p1 = *--p2;
	s1_cache -= delt;
	s2_cache += delt;
	while (m) {		/* adjust markers */
	    if (m->m_pos > old_s1) {
		if (m->m_pos <= old_s1 + gap_cache) {
		    m->m_pos = old_s1 + gap_cache + 1;
		    m->m_modified++;
		}
	    } else if (m->m_pos > s1_cache + 1) {
		m->m_pos += gap_cache;
		m->m_modified++;
	    }
	    m = m->m_next;
	}
    } else {
	/* Moving the gap right (into the second part). */
	p1 = p1_cache + 1 + s1_cache;
	p2 = p1 + gap_cache;
	lim = p2_cache + n;
	delt = p2 - lim;	/* delt < 0 */
	while (p2 < lim)
	    *p1++ = *p2++;
	s1_cache -= delt;
	s2_cache += delt;
	while (m) {		/* adjust Markers */
	    if (m->m_pos > old_s1 && m->m_pos <= s1_cache + gap_cache + 1) {
		if (m->m_pos > old_s1 + gap_cache)
		    m->m_pos -= gap_cache;
		else
		    m->m_pos = old_s1 + 1;
		m->m_modified++;
	    }
	    m = m->m_next;
	}
    }
}				/* GapTo */



/* GapRoom makes sure that the gap in the current buffer is at least k
 * characters wide.  Returns SUCCEED if it was able to do so; FAIL otherwise.
 *
 * The routine is very careful to avoid trashing the buffer if the request
 * is too large or if (re)allocating the buffer fails.  It counts on
 * realloc leaving the old space valid if it fails.
 */
visible int
GapRoom (k)
bufpos          k;
{
    register struct buffer *b = bf_cur;
    register char  *p1, *p2, *lim;
    register MARKER *m;
    register bufpos old_gap;
    char		*old_base;
    bufpos		old_size;

    if (gap_cache >= k)
	return (SUCCEED);
    old_gap = gap_cache;
    old_base = b->b_base;
    old_size = b->b_size;

    b->b_size += k + 2000;

    if (b->b_base)
	b->b_base = (char *) Realloc (b->b_base, b->b_size);
    if (b->b_base == NULLCHARP) {
	b->b_size = old_size;
	b->b_base = old_base;
	error2 (Err_outofbufmem, b->b_name);
	return (FAIL);
    }
    p1_cache = b->b_base - 1;
    p1 = b->b_base + b->b_size;
    lim = b->b_base + s1_cache + gap_cache;
    p2 = lim + s2_cache;
    gap_cache += p1 - p2;
    while (lim < p2)
	*--p1 = *--p2;
    p2_cache = p1_cache + gap_cache;
    for (m = b->b_markset; m; m = m->m_next)
	if (m->m_pos > s1_cache + old_gap) {
	    m->m_pos += gap_cache - old_gap;
	    m->m_modified++;
	}
    return (SUCCEED);
}


/*********  inserting entire buffers, moving regions to buffers  ************/

/* DelToBuf delete n (signed) characters from the region around dot, moving
 * them to the named buffer.  The text will be prepended to the buffer if
 * where<0, will replace all of the buffer's contents if where==0, and will
 * be appended to the buffer if where>0.  The deletion is only actually
 * performed if doit is true.  DelToBuf returns a pointer to the buffer to
 * which the text was moved.
 */
visible struct buffer *
DelToBuf (n, where, doit, name)
bufpos          n;
int             where;
boolean         doit;
char           *name;
{
    register struct buffer *old = bf_cur;
    register struct buffer *kill = FindBf (name);
    register bufpos p = dot;

    /* If buffer does not exist then create a new one. */
    if (kill == NULLBUFFER)
	kill = NewBf (name);
    if (where == 0)
	EraseBf (kill);

    if (n < 0) {
	n = -n;			/* size of region      */
	p = p - n;		/* beginning of region */
    }
    if (p < FirstCharacter) {
	n = n + p - FirstCharacter;
	p = FirstCharacter;
    }
    if (p + n > NumCharacters + 1)
	n = NumCharacters + 1 - p;
    if (n <= 0)
	return (kill);
    GapTo (p);
    SetBfp (kill);
    SetDot (where <= 0 ? FirstCharacter : NumCharacters + 1);
    (void) InsCStr (old->b_base + old->b_size1 + old->b_gap, (bufpos) n);
    SetBfp (old);
    if (doit) {
	DelFrwd (p, n);
	SetDot (p);
    }
    return (kill);
}


/* InsertBuffer inserts the contents of the given buffer into the current
 * buffer at dot.
 */
visible
InsertBuffer (name)
char           *name;
{
    register BUFFER *who = FindBf (name);

    if (who == NULLBUFFER) {
	error2 (Err_nobuffer, name);
    } else if (who == bf_cur)
	error (Err_simplecoms1);
    else {
	if (MarkInsertions && !IsMiniBuffer (bf_cur))
	    (void) WSetMark ();
	(void) InsCStr (who->b_base, (bufpos) who->b_size1);
	(void) InsCStr (who->b_base + who->b_size1 + who->b_gap,
			(bufpos) who->b_size2);
    }
}

/***************************************************************************\
* 									    *
* 		    buffer creation/deletion primitives			    *
* 									    *
\***************************************************************************/


/******************  buffer name space management  *********************/

#define INITBUFSLOTS	10
				/* number of buffer name slots to allocate
				   initially */

/* InitBufNameSpace sets up the buffer namespace for future DefBufName's
 */
#define InitBufNameSpace() \
    if (BufNames == (char **) NULL) {  /* will be nonzero in dumped image */ \
	BufNameFree = INITBUFSLOTS; \
	BufNames = (char **) Malloc ( (INITBUFSLOTS+1) * sizeof(char *)); \
	if (BufNames == (char **) NULL) { \
	    quit (TRUE, "Could not get memory for buffer name table.\n"); \
	    /*NOTREACHED*/ \
	} \
	NBuffers = 0; \
    } else

/* DefBufName stores given name in the buffer name space (BufNames).  Reallocs
 * namespace if necessary.  Returns pointer to name, which has been malloc'ed.
 */
hidden char *
DefBufName (name)
char *name;
{
    char *sn = savestr (name);

    BufNames[NBuffers++] = sn;
    if (--BufNameFree == 0) {
	DoRealloc (BufNames, (char **), 2 * NBuffers * sizeof (char *),
		   return (NULLCHARP), "DefBufName:BufNames");
	BufNameFree = NBuffers;
    }
    BufNames[NBuffers] = NULL;
    return (sn);
}


/* UnDefBufName removes the given name from the buffer namespace
 */
hidden
UnDefBufName (name)
register char *name;
{
    register int    i;

    for (i = 0; i < NBuffers; i++) {
	if (name == BufNames[i]) {
	    BufNames[i] = BufNames[--NBuffers];
	    BufNames[NBuffers] = NULL;
	    break;
	}
    }
}

/* Buffer NameSpace object
 *
 * name,item	<add-to-table>		DefBufName
 * name		<remove-from-table>	UnDefBufName
 * name		-> item			FindBf
 * index	-> item			BufNames[i]
 * name		-> index		getword (&BufNames,...)
 * item		-> index		BufNames[getword (&BufNames,...)]
 * typein	-> item			getbufname
 * tables	-> list			DoListBufferNames
 *		-> unnamed-item		AllocBuf
 * unnamed-item	<delete-item>		DeAllocBuf
 *
 * Sorted		false
 * index		
 * LinkItemToName	true
 * LinkNameToItem	false
 */

/* getbufname reads an existing buffer name from the minibuffer.
 * Returns the name typed, or NULL if it didn't exist.
 */
visible char *
getbufname (prompt, dflbufname, allownew)
char *prompt;
char *dflbufname;
boolean allownew;
{
    int i;
    char *dflname, *newname;
    static char newnamebuf[MAXMBUFINLEN + 1];

    dflname = dflbufname && *dflbufname ? dflbufname : NULLCHARP;
    newname = allownew ? newnamebuf : NULLCHARP;

    /* use given default, maybe allow new names, don't allow spaces
     */
    i = getword (&BufNames, YesP, prompt, dflname, newname, FALSE);

    if (i == -2)
	return (newnamebuf);
    
    return ( (i < 0) ? NULL : BufNames[i]);
}

/**********************  buffer space management  *************************/

/* This subsection allocates and de-allocates space for storing the buffer
 * structure (the "overhead" associated with keeping the buffer around)
 * and the buffer's contents (the stored text itself).  This level is
 * responsible for initializing b_base, b_size, b_size1, b_size2, and b_gap.
 */

/* AllocBuf allocates space to hold the buffer structure, and initializes
 * it so that it describes an empty buffer.  A block of memory is allocated
 * that will be filled in the first time text is inserted into the buffer.
 * Returns	pointer to new struct buffer describing an empty buffer
 *	or	NULL if memory could not be allocated.
 */
hidden struct buffer *
AllocBuf ()
{
    register BUFFER *b;


#if RECYCLE
    b = deadBuffers;

    if (b)
	deadBuffers = b->b_next;
    else
#endif
	DoMalloc (b, (BUFFER *), sizeof (BUFFER),
		  return (NULLBUFFER), "AllocBuf:b");

    b->b_size = 2000;
    b->b_base = (char *) Malloc (b->b_size);
    if (b->b_base == NULL)
	b->b_size = 0;		/* Out of memory -- give the error message
				 * when we try to enlarge the buffer, i.e.,
				 * the first time something is inserted.
				 */
    /* Make the newly allocated struct describe an empty buffer. */
    b->b_size1 = b->b_size2 = 0;
    b->b_gap		    = b->b_size;
    return (b);
}

/* DeAllocBuf releases the storage associated with the given buffer.  The
 * buffer's text storage is released, but the struct buffer is not -- it is
 * made to describe an empty buffer and is marked deleted so that various
 * buffer operations ignore it.  We have to leave it around because various
 * objects may still point at it, such as processes, markers, etc.  (but no
 * window will point at it).  It is too expensive to garbage-collect these
 * pointers when we delete the buffer, so we live with it.  In theory, any
 * function that accepts a pointer to a buffer name should explicitly
 * ignore deleted buffers.  The following functions explicitly ignore
 * deleted buffers:
 *
 *	DelBuf, SetBfn, DelWin, TieWin
 *
 * Note that some objects associated with the buffer are not released, such
 * as its local keymap and abbrev table.  Since these objects have names
 * and can be used by other things, they should be left around for later use.
 * Arguably the buffer's local keymap could be deleted if it had been
 * created by a local-bind-to-key rather than assigned by a
 * use-local-map...
 */
hidden
DeAllocBuf (b)
register struct buffer *b;
{
#if RECYCLE
    b->b_next = deadBuffers;
    deadBuffers = b;
#endif

    if (b->b_base)
	DoFree (b->b_base, "DeAllocBuf");
    b->b_base = NULL;
    b->b_size = b->b_size1 = b->b_size2 = b->b_gap = 0;
}


/******************  buffer create/delete primitives *********************/


/* SetModeDefaults sets the buffer specific variables to their default values
 */
hidden
SetModeDefaults (b)
register struct buffer *b;
{
#if	FULL_EMACS
    b->b_mode.md_keys		= NULLKEYMAP;
    b->b_mode.md_abbrev		= NULLABBRTABLE;
    b->b_mode.md_syntax		= &GlobalSyntaxTable;

    /* options affecting how the buffer is displayed in a window.
       These are interpreted by the buffer rendition part of the Emacs
       window manager (dispbuf.c). */
    
    Strcpy (b->b_mode.md_ModeFormat, DefaultModeFormat);
    Strcpy (b->b_mode.md_ModeString, "Normal");
#if LINENUMBERS
    b->b_mode.md_LineNumbers	= DefaultLineNumbers;
#endif
#if TILDES
    b->b_mode.md_Tildes		= DefaultTildes;
#endif
#ifdef SUN_LINKSVC
    b->b_mode.md_ShowLinks      = DefaultShowLinks;
#endif
#if INVISLINES
    b->b_mode.md_CollapseColumn = 9999;
    b->b_mode.md_InvisChar	= 0;
#endif
    b->b_mode.md_WindowFlags	= DefaultWindowFlags;
    b->b_mode.md_TabSize	= DefaultTabSize;
    b->b_mode.md_WrapLongLines	= DefaultWrapLongLines;
    b->b_mode.md_LeftOffset	= 0;
    b->b_mode.md_ScrollStep	= DefaultScrollStep;
    b->b_mode.md_PrefWinLine	= DefaultPrefWinLine;

    /* options affecting editor behavior while in this buffer */
    /* if global abbrevs have been defined, buffers are in abbrev-mode */
    b->b_mode.md_AbbrevOn	= AbbrevsActive ();
    b->b_mode.md_FoldCase	= DefaultFoldCase;
    b->b_mode.md_Overwrite	= FALSE;	/* {3} */
    /* note this must be false so that other functions can load the buffer */
    b->b_mode.md_ReadOnly	= FALSE;
    b->b_mode.md_TailClip	= 0;	/* virtual bounds enclose entire */
    b->b_mode.md_HeadClip	= 1;	/* buffer */

    b->b_mode.md_tabsUseOnlySpaces	= DefaultTabsUseOnlySpaces;
    b->b_mode.md_trackEol		= DefaultTrackEol;
    b->b_mode.md_lineMoveExtendsColumn	= DefaultLineMoveExtendsColumn;
    b->b_mode.md_deleteSpacesInsideTabs = DefaultDeleteSpacesInsideTabs;


    /* paragraph style options */
    Strncpy ((char *) b->b_mode.md_PrefixString,	/* DP/SJF */
		    (char *) DefaultPrefixString, (int) MAXPREFIXLEN);

    b->b_mode.md_CommentColumn	= DefaultCommentColumn;
    b->b_mode.md_RightMargin	= DefaultRightMargin;
    b->b_mode.md_LeftMargin	= DefaultLeftMargin;
    b->b_mode.md_NeedsCheckpointing= DefaultNeedsCheckpointing;

    b->b_AutoFillHook		= NULLEXOB;

#else	/* FULL_EMACS */
    b->b_keys			= NULLKEYMAP;
    b->b_NeedsCheckpointing	= DefaultNeedsCheckpointing;
#endif	/* FULL_EMACS    */
}


/* NewBf creates a buffer with the given name
 */
visible BUFFER *
NewBf (name)
char           *name;
{
    register BUFFER *b = AllocBuf ();

    if (b == NULLBUFFER)	    /* if space could not be allocated */
	return (b);		    /* return NULLBUFFER */

    b->b_markset	    = NULLMARKER;
    b->b_mark		    = NULLMARKER;

    b->b_name		    = DefBufName (name);
    b->b_kind		    = ScratchBuffer;
    b->b_modified 	    = FALSE;
    b->b_EphemeralDot 	    = 1;

    b->b_BackedUp 	    = FALSE;
    b->b_checkpointed 	    = 0;
    b->b_checkpointfn 	    = NULL;
    b->b_readtime 	    = 0;

    /* Set buffer's unique-file tag so it will not match any file */
    file_clear_cache ();
    file_set_tag ((char *) NULL, &b->b_filetag);

    b->b_fname		    = NULLCHARP;

    SetModeDefaults (b);	/* buffer-specific internal variables */

    /* Link the newly built buffer into the buffer list */
    b->b_next = buffers;
    buffers = b;

    /* execute extension-language hook in the newly created buffer */
    {
	extern struct exob *BufferCreationHook;

	if (BufferCreationHook) {
	    struct buffer  *oldb = bf_cur;

	    SetBfp (b);
	    (void) ExecuteBound (BufferCreationHook);
	    SetBfp (oldb);
	}
    }
    return (b);
}				/* NewBf */



/* DelBuf deletes the given buffer.  Any windows that were looking at the
 * buffer are also deleted.  If a buffer-deletion-hook is installed (via
 * set-buffer-deletion-hook), it will be invoked just before the buffer is
 * deleted.  If the hook indicates failure by returning a nonzero extension
 * language value, the buffer will not be deleted and DelBuf will return FAIL.
 * Otherwise, the buffer will be deleted and DelBuf will return SUCCEED.
 */
visible int			/* maybe hidden? */
DelBuf (b)
register BUFFER *b;
{
    register BUFFER *p;

    if (b == NULLBUFFER || b->b_kind == DeletedBuffer || IsMiniBuffer (b))
	return (0);

    /* execute extension-language hook in the buffer that is about to be
     * deleted
     */
    {
	extern struct exob *BufferDeletionHook;

	if (BufferDeletionHook) {
	    struct buffer  *oldb = bf_cur;

	    SuspendGeneration ();
	    SetBfp (b);
	    (void) ExecuteBound (BufferDeletionHook);
	    SetBfp (oldb);
	    ResumeGeneration ();
	    if (ResultIsInteger && ResultInteger != 0) {
		return (FAIL);
	    }
	}
    }

#if    ASYNCPROCESSES
    if (FlushBufferProcess (b) == FAIL)	/* returns FAIL if process active */
	return (FAIL);
#endif

    /* Remove the buffer from the buffer list and mark it deleted.
     */
    if (buffers == b)
	buffers = b->b_next;

    for (p = buffers; p; p = p->b_next) {
	if (p->b_next == b) {
	    p->b_next = b->b_next;
	    break;
	}
    }
    b->b_kind = DeletedBuffer;

    UnDefBufName (b->b_name);	    /* remove name from namespace */
    DelWinAssocWithBuf (b);	    /* delete all windows looking at it; must
				     * be done after removal from list.
				     * This also switches to another buffer.
				     */

    DeAllocBuf (b);		    /* release buffer's associated storage */

    return (SUCCEED);
}				/* DelBuf */


/* FindBf  finds a buffer with the given name, even if it is deleted.
 *
 * Returns:	NULL if no such buffer exists
 *		pointer to struct buffer descriptor of buffer
 */
visible struct buffer *
FindBf (name)
char           *name;
{
    register BUFFER *b = buffers;

    while (b && strcmp (name, b->b_name) != SAME)
	b = b->b_next;
    return (b);
}


/* SetBfp makes the existing buffer given by p be the current buffer.
 * If the buffer is the one visible in the current window, dot will be
 * forced to the window's idea of dot.  Otherwise, dot will be set to the
 * buffer's EphemeralDot value.
 */
visible
SetBfp (p)
register BUFFER *p;
{
    if (p == NULLBUFFER || p->b_kind == DeletedBuffer)
	return;

    if (curFrame)
	TFSetCant1WinOpt (TRUE);

    if (bf_cur) {
	/* if there is a current buffer then reset the buffer structure with
	 * the cache values.
	 */
#if DEBUGLOG
	if (dot < 1) {
	    bf_cur->b_EphemeralDot = dot = 1;
	}
#endif
	if (curFrame && curWin && bf_cur == curWin->w_buf)
	    /* if the current buffer is associated with the current window. */
	    SetMark (curWin->w_dot, bf_cur, dot);

	if (bf_cur->b_modified != modified_buffer_cache)
	    bf_cur->b_modified = (int) modified_buffer_cache;
	bf_cur->b_mode		= mode_cache;	/* {8} */
	bf_cur->b_size1		= s1_cache;
	bf_cur->b_size2		= s2_cache;
	bf_cur->b_gap		= gap_cache;
	bf_cur->b_EphemeralDot	= dot;
    }
    /* change the current buffer and set the cache values. */
    bf_cur = p;
#if	FULL_EMACS
    mode_cache		    = p->b_mode;
#endif
    modified_buffer_cache   = p->b_modified;
    s1_cache		    = p->b_size1;
    s2_cache		    = p->b_size2;
    gap_cache		    = p->b_gap;
    p1_cache		    = p->b_base - 1;
    p2_cache		    = p1_cache + gap_cache;
    if (curFrame) {
	register bufpos bp;

	bp = (curWin && p == curWin->w_buf 
		? ToMark (curWin->w_dot)
		: p->b_EphemeralDot);
	SetDot (bp);
    }
}				/* SetBfp */


/* SetBfn sets the current buffer to the one named.  If the buffer doesn't
 * exist it will be created.  Returns TRUE if the buffer was newly created,
 * FALSE if it existed before.
 */
visible boolean
SetBfn (name)
char           *name;
{
    boolean rv = FALSE;

    if (!STRNULL (name)) {
	register BUFFER *p = FindBf (name);

	if (p == NULLBUFFER) {
	    p = NewBf (name);
	    rv = TRUE;
	}
	SetBfp (p);
    }
    return (rv);
}


/* RenameBf	gives a new name to an existing buffer
 *
 *  Returns SUCCEED if all went well
 *	    FAIL    if error.  Also signals error using errorn macro.
 */
visible int
RenameBf (b, new)
register BUFFER *b;
register char  *new;
{
    register        n = 0;
    register char  *old = b->b_name;

    if (IsMiniBuffer (b))
	return (FAIL);
    if (STRNULL (new)) {
	error (Err_invalbuf);
	return (FAIL);
    }
    if (FindBf (new)) {
	error2 (Err_bufnminuse, new);
	return (FAIL);
    }
    while (n < NBuffers && strcmp (BufNames[n], old) != SAME)
	++n;
    if (n >= NBuffers)		/* "Can't happen" */
	return (FAIL);
    DoFree (old, "RenameBf");
    b->b_name = BufNames[n] = savestr (new);
    return (SUCCEED);
}

/* BufUniqueName deposits into bufname a new buffer name based on the given
 * basename string.  If there is no buffer by that name already, the new name
 * will be the basename itself.  If there is already a buffer by that name,
 * and we are being called from an interactive command, and the ask parameter
 * is TRUE, the user will be prompted to type in a new name to use.  If
 * non-interactive and the buffer name is already taken, then a new name is
 * constructed by tacking an integer onto the basename according to the given
 * printf format string.  The format string should have one '%s' and one '%d'
 * in it, as in "%s<%d>".  (Note that the args are given to BufUniqueName in
 * the same order as to sprintf.)  Returns SUCCEED if the buffer name was
 * constructed properly, FAIL if the user aborted the interactive prompt.
 */
visible
BufUniqueName (bufname, fmt, basename, ask)
char *bufname;
char *fmt;
char *basename;
boolean ask;
{
#if 0
    if (!FindBf (basename)) {
	strcpy (bufname, basename);	    /* it's already unique */
    } else if (ask && interactive && AskAboutBufferNames) {
	char            msg_buf[MAXDSPLINELEN];
	register char  *p;

	Sprintf (msg_buf,
		 "Buffer %s is in use, type a new name or <CR> to clobber: ",
		 basename);
	if ((p = getstr (FALSE, msg_buf)) == NULL)
	    return (FAIL);
	strcpy (bufname, *p ? p : basename);
    } else {
	/* If not interactive find a unique name on our own by tacking a
	 * number onto the existing name.
	 */
	register int    seq = 1;

	/* I'm making the (perhaps) brash assumption that the following
	 * loop is guaranteed to terminate.  To those who think that this
	 * is an inefficient technique:  you have been deluded.  Findbf
	 * returns NULL if the given buffer does not exist.
	 */
	do {
	    Sprintf (bufname, fmt, basename, ++seq);
	} while (FindBf (bufname));
    }
    return (SUCCEED);
#else
    if (!FindBf (basename)) {
	strcpy (bufname, basename);	    /* it's already unique */
	return (SUCCEED);
    }

    if (ask && interactive && AskAboutBufferNames) {
	char            msg_buf[MAXDSPLINELEN];
	register char  *p;

	Sprintf (msg_buf,
		AskAboutBufferNames > 0 ? 
		"Buffer %s is in use, type new name or <CR> to clobber: " :
		"Buffer %s is in use, type new name or <CR> for me to do it: ",
		 basename);
	if ((p = getstr (FALSE, msg_buf)) == NULL)
	    return (FAIL);
	if (*p) {
	    strcpy (bufname, p);
	    return (SUCCEED);
	}
	/* The user typed <CR>.
	 */
	if (AskAboutBufferNames > 0) {
	    strcpy (bufname, basename);
	    return (SUCCEED);
	}
	/* ask-about-buffer-names is negative.  Fall through an dream up a new
	 * name ourselves.
	 */
    }
    /* Either we're not interactive, or the user wants us to dream up a new
     * name ourselves.  Find a unique name on our own by tacking a number onto
     * the existing name.
     */
    {
	register int    seq = 1;

	/* I'm making the (perhaps) brash assumption that the following
	 * loop is guaranteed to terminate.  To those who think that this
	 * is an inefficient technique:  you have been deluded.  Findbf
	 * returns NULL if the given buffer does not exist.
	 */
	do {
	    Sprintf (bufname, fmt, basename, ++seq);
	} while (FindBf (bufname));
    }
    return (SUCCEED);
#endif
}

/* EraseBf erases the contents of a buffer.
 */
visible
EraseBf (b)
register BUFFER *b;
{
    register BUFFER *old = bf_cur;

    SetBfp (b);
    DelFrwd (FirstCharacter, BufVisChars);
    SetDot (FirstCharacter);
    TFSetCant1LineOpt (TRUE);
    modified_buffer_cache = 0;
    SetBfp (old);
}				/* EraseBf */


/* SetBufFile sets the name of the buffer's associated file.  If given a null
 * name, turns buffer into a "scratch" buffer.
 */
visible
SetBufFile (b, fn)
register struct buffer *b;
char *fn;
{
    if (fn == NULL)
	return;

    if (BufferFileName (b))
	DoFree (BufferFileName (b), "SetBufferFileName");

    b->b_fname = (*fn ? savestr (fn) : NULL);
    b->b_kind = BufferFileName (b) ? FileBuffer : ScratchBuffer;
    TFSetCant1WinOpt (TRUE);
}

/* ResetCkpFileName resets the current buffer's checkpoint filename to NULL,
 * so that the buffer will be checkpointed (if needs-checkpointing is nonzero)
 * with a new name upon the next checkpoint event.
 */
ResetCkpFileName (b)
struct buffer *b;
{
    if (b->b_checkpointfn)
	DoFree (b->b_checkpointfn, "ResetCkpFileName");
    b->b_checkpointfn = NULL;
    b->b_checkpointed = 0;
}

/***********************  Marker manipulation  ************************/

hidden
AdjustMarkers (n)
bufpos n;
{
    register struct marker *m;
    register bufpos lim = s1_cache + gap_cache;

    for (m = bf_cur->b_markset; m; m = m->m_next) {
	if (m->m_pos > s1_cache && m->m_pos <= lim) {
	    m->m_pos = s1_cache + 1;
	    m->m_modified++;
	}
	if (m->m_pos >= n)
	    m->m_stime++;
    }
}



/* ToMark sets bf_cur to the buffer indicated by the given marker
 *
 *  Returns:	the position ("dot" value) within that buffer
 * 		0 iff the marker wasn't set.
 */
visible bufpos
ToMark (m)
register struct marker *m;
{
    if (m == NULLMARKER || m->m_buf == NULLBUFFER)
	return (0);
    if (bf_cur != m->m_buf)
	SetBfp (m->m_buf);
    if (m->m_pos <= s1_cache)
	return (m->m_pos);
    if (m->m_pos <= s1_cache + gap_cache)
	return (s1_cache + 1);
    return (m->m_pos - gap_cache);
}

/* MarkPos returns the position ("dot" value) of the marker, or 0 iff not set
 */
visible bufpos
MarkPos (m)
register struct marker *m;
{
    register struct buffer *b;

    if (m == NULLMARKER || m->m_buf == NULLBUFFER)
	return (0);

    b = m->m_buf;
    if (b != bf_cur) {
	if (m->m_pos <= b->b_size1)
	    return (m->m_pos);
	if (m->m_pos <= b->b_size1 + b->b_gap)
	    return (b->b_size1 + 1);
	return (m->m_pos - b->b_gap);
    } else {
	if (m->m_pos <= s1_cache)
	    return (m->m_pos);
	if (m->m_pos <= s1_cache + gap_cache)
	    return (s1_cache + 1);
	return (m->m_pos - gap_cache);
    }
}

/* ModExist returns the number of modified file buffers that exist
 */
visible int
ModExist ()
{
    register BUFFER *b;
    register int    i = 0;

    SetBfp (bf_cur);
    for (b = buffers; b; b = b->b_next)
	if (b->b_modified && b->b_kind == FileBuffer)
	    i++;
    return (i);
}

/* GetRegion returns the current region (the block of text between dot and
 * mark in the current buffer) as a counted string, by setting the given
 * variables to the region's starting address and length.  Moves the gap as
 * necessary to guarantee that the string is contiguous.  DO NOT CHANGE THE
 * STRING RETURNED BY THIS FUNCTION, OR YOU WILL CORRUPT THE BUFFER'S
 * CONTENTS.  Raises error and returns FAIL if no mark set in buffer or if it
 * coincides with mark.
 */
visible success
GetRegion (start, length)
char	**start;
bufpos	 *length;
{
    register bufpos left, right;

    if (bf_cur->b_mark == NULLMARKER) {
	error (Err_nomark);
	return (FAIL);
    }
    left = ToMark (bf_cur->b_mark);
    if (left <= dot)
	right = dot;
    else {
	right = left;
	left = dot;
    }
    if (right - left <= 0) {
	error (Err_nullregion);
	return (FAIL);
    }
    if (left < s1_cache && right >= s1_cache)
	GapTo (left);
    *length = right - left;
    *start = &CharAt (left);
    return (SUCCEED);
}

/* OpenBufferHole opens a contiguous hole n characters long at dot in the
 * current buffer and returns a pointer to its beginning.  Use this to open a
 * block of bytes in the current buffer that a C function can fill in.  This
 * function is given to the ndbm package to tell it where to place the
 * contents of fetched entries so that they will be inserted into the current
 * buffer.
 */
visible char    *
OpenBufferHole (n)
bufpos          n;
{
    GapTo (dot);
    if (GapRoom (n))
	return (NULL);

    DoneIsDone ();
    if (n > 0) {
	s1_cache += n;
	gap_cache -= n;
	p2_cache -= n;
    }
    modified_buffer_cache++;
    return (&CharAt (dot));
}

/* ForceFitBuffer ensures that the current buffer has fewer than limit
 * characters by removing characters from the beginning, if necessary.
 */
visible
ForceFitBuffer (limit)
bufpos limit;
{
    if (limit > 0) {
	register bufpos spill = (s1_cache + s2_cache) - limit;
	if (spill > 0) {
	    DelFrwd ((bufpos) 1, spill);
	    DotLeft (spill);
	}
    }
}

/***********************************************************************\
* 								        *
* 			    Module Initialization		        *
* 								        *
\***********************************************************************/


visible
InitBf ()
{
    InitBufNameSpace ();

    /* Set up the default buffer, "main".
     * 
     * NOTE:  This should really be done only after SymsOfBf has been called
     * to set up the associations of the buffer-specific variables with their
     * default values, but things are presently not quite finished.
     */
    (void) SetBfn ("main");
    bf_cur->b_kind = ScratchBuffer;
    bf_recent = bf_cur;
}

visible
SymsOfBf ()
{
    extern char    *Dfl_Modeline;

    AskAboutBufferNames		= TRUE;
    MarkInsertions = FALSE;

    DefIntVar ("ask-about-buffer-names",	&AskAboutBufferNames);
    DefIntVar ("mark-insertions",		&MarkInsertions);

#if    FULL_EMACS
    /* First define buffer-specific variables that don't have defaults */
    DefIntVar ("buffer-is-modified",		&modified_buffer_cache);
    DefIntVar ("overwrite-mode",		&mode_cache.md_Overwrite);
    DefStrVar ("mode-string",			mode_cache.md_ModeString);

#if INVISLINES
    DefIntVar ("display-collapse-column",	&mode_cache.md_CollapseColumn);
    DefIntVar ("character-of-invisibility",	&mode_cache.md_InvisChar);
#endif

    /* these are defaults for what are really window-specific variables */
    DefIntVar ("left-offset",			&mode_cache.md_LeftOffset);


    /* Now define buffer-specific vars that do have defaults.  First set the
     * default value for the system, then do a DefIntVar or DefStrVar of the
     * regular variable, then do a SetSysDefault.  These must be done in
     * order.
     */
    DefaultWindowFlags = 0;
    DefIntVar ("_default-window-flags",		&DefaultWindowFlags);
    DefIntVar ("buffer-window-flags",		&mode_cache.md_WindowFlags);
    SetSysDefault;

    Strcpy (DefaultModeFormat, Dfl_Modeline);
    DefStrVar ("default-mode-line-format",	DefaultModeFormat);
    DefStrVar ("mode-line-format",		mode_cache.md_ModeFormat);
    SetSysDefault;

    DefaultFoldCase = FALSE;
    DefIntVar ("default-case-fold-search",	&DefaultFoldCase);
    DefIntVar ("case-fold-search",		&mode_cache.md_FoldCase);
    SetSysDefault;

    DefaultTabsUseOnlySpaces	    = FALSE;
    DefaultTrackEol		    = TRUE;
    DefaultLineMoveExtendsColumn    = FALSE;
    DefaultDeleteSpacesInsideTabs   = TRUE;
    
    DefIntVar ("_default-tabs-use-only-spaces",	&DefaultTabsUseOnlySpaces);
    DefIntVar ("tabs-use-only-spaces",		&mode_cache.md_tabsUseOnlySpaces);
    SetSysDefault;

    DefIntVar ("_default-delete-spaces-inside-tabs", &DefaultDeleteSpacesInsideTabs);
    DefIntVar ("delete-spaces-inside-tabs",	&mode_cache.md_deleteSpacesInsideTabs);
    SetSysDefault;

    DefIntVar ("_default-track-eol-on-^N-^P",	&DefaultTrackEol);
    DefIntVar ("track-eol-on-^N-^P",		&mode_cache.md_trackEol);
    SetSysDefault;

    DefIntVar ("_default-line-move-extends-column", &DefaultLineMoveExtendsColumn);
    DefIntVar ("line-move-extends-column",	&mode_cache.md_lineMoveExtendsColumn);
    SetSysDefault;

    DefaultRightMargin = 1000;
    DefIntVar ("default-right-margin",		&DefaultRightMargin);
    DefIntVar ("right-margin",			&mode_cache.md_RightMargin);
    SetSysDefault;

    DefaultLeftMargin = 1;
    DefIntVar ("default-left-margin",		&DefaultLeftMargin);
    DefIntVar ("left-margin",			&mode_cache.md_LeftMargin);
    SetSysDefault;

    DefaultCommentColumn = 33;
    DefIntVar ("default-comment-column",	&DefaultCommentColumn);
    DefIntVar ("comment-column",		&mode_cache.md_CommentColumn);
    SetSysDefault;

    DefaultPrefixString[0] = '\0';				/* [DP/SJF] */
    DefStrVar ("default-prefix-string",		DefaultPrefixString);
    DefStrVar ("prefix-string",			mode_cache.md_PrefixString);
    SetSysDefault;

    DefaultTabSize = 8;
    DefIntVar ("default-displayed-tab-size",	&DefaultTabSize);
    DefIntVar ("displayed-tab-size",		&MD_TABSIZE);
    SetSysDefault;

    DefaultScrollStep = 0;
    DefIntVar ("default-scroll-step", &DefaultScrollStep);
    DefIntVar ("scroll-step", &mode_cache.md_ScrollStep);
    SetSysDefault;

    DefaultPrefWinLine = 0;
    DefIntVar ("preferred-window-line",		&mode_cache.md_PrefWinLine);
    DefIntVar ("_default-preferred-window-line", &DefaultPrefWinLine);
    SetSysDefault;

#else	/* FULL_EMACS */
    WrapLongLines = TRUE;
#endif	/* FULL_EMACS */

    DefaultNeedsCheckpointing = TRUE;
    DefIntVar ("default-needs-checkpointing",	&DefaultNeedsCheckpointing);
    DefIntVar ("needs-checkpointing",		&MD_NEEDSCKP);
    SetSysDefault;

    /* The variables set up below are ones whose default settings shouldn't
       affect main and the Minibuf. */

#if LINENUMBERS
    DefIntVar ("default-display-line-numbers", &DefaultLineNumbers);
    DefIntVar ("display-line-numbers", &mode_cache.md_LineNumbers);
    SetSysDefault;
#endif

#if TILDES
    DefIntVar ("default-display-tildes", &DefaultTildes);
    DefIntVar ("display-tildes", &mode_cache.md_Tildes);
    SetSysDefault;
#endif

#ifdef SUN_LINKSVC
    DefaultShowLinks = FALSE;
    DefIntVar("default-display-links", &DefaultShowLinks);
    DefIntVar ("display-links", &mode_cache.md_ShowLinks);
    SetSysDefault;
#endif

    /* DefaultReadOnly is set (in main) by the -R command line option. */
#if FULL_EMACS
    DefIntVar ("default-read-only",		&DefaultReadOnly); /* [KSU] */
    DefIntVar ("read-only",			&mode_cache.md_ReadOnly);
    SetSysDefault;

    DefaultWrapLongLines = TRUE;
    DefIntVar ("default-wrap-long-lines",	&DefaultWrapLongLines);
    DefIntVar ("wrap-long-lines",		&MD_WRAPLONG);
    SetSysDefault;
#endif /* FULL_EMACS */
}
