/* buffer.h	Header file for the buffer manipulation primitives
 *
 *		Copyright(c) 1986	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Files that must be included before this one:
 *      "config.h"
 *      "defs.h"
 *	<sys/types.h>		for time_t, dev_t, ino_t
 *	"keyboard.h"
 *
 * This file uses pointers to structures defined in:
 *	"abbrev.h"		for ABBREVTABLE
 *	"exob.h"		for struct exob
 *	"keyboard.h"		for struct keymap
 *	"marker.h"		for struct marker
 *	"syntax.h"		for struct syntaxtable
 *
 * An Emacs buffer is maintained as a single block of storage that
 * contains all of the text involved (eg. the entire contents of a
 * file.  We're depending on the paging system to do a lot of work
 * for us).  This block is divided into two parts, which when
 * concatenated form one long text string.  The gap in the middle is
 * to allow insertions and deletions to be performed without
 * repeated copying of the entire buffer contents.  "dot" will not
 * necessarily be positioned at the gap, but if any insertions or
 * deletions are to be done around "dot" then the gap must be moved.
 *
 *	|<---------------size---------------------------------->|
 *	|<-----b_size1----->|<---b_gap--->|<------b_size2------>|
 *	^--b_base
 *
 *
 *
 * HISTORY
 * {5}	29-Apr-85  David Medinets (dm) at unipress
 * 	There was an extra semi-colon after the MD_LEFTOFFSET in  FULL_EMACS.
 * 
 * {4}	27-Sep-84  David Medinets (dm) at unipress
 *	moved #define for MODESPECIFIC to defs.h.
 *
 *  {3} 14-Sep-84  John McLaughlin (mcl) at unipress
 *	Added md_Overwrite for Overwrite mode.
 *	CN #1012
 *
 *  {2}	8-Sep-84 Mike Gallaher (mg) at Unipress Software
 *	Added pop field to mark structure to implement mark stack
 *
 *  {1} 7-Dec-80 Dan J. Hoey
 *	Maintain list of buffer names for ^x^o
 */

#ifndef BufferH
#define BufferH

/* +++ CONFIG +++ */

/* These should really be in DspTextFrame.h because they control how text is
 * viewed, but they require special buffer-specific variables, so here they
 * are.
 */
#define LINENUMBERS	TRUE	/* TRUE to maintain line number display */
#define TILDES		TRUE	/* TRUE to display tildes on non-lines */
#define GUARDLINES	TRUE
				/* TRUE to enable guarded lines (lines that
				 * resist trespass)
				 */
#define     INVISLINES	TRUE
				/* TRUE to enable invisible lines (lines
				 * that are not displayed).
				 */
    

/* --- CONFIG --- */

/***************************************************************************\
* 									    *
* 		     inclusion of other header files			    *
* 									    *
\***************************************************************************/

/* We need things in the following include files; they will not do anything if
 * they have already been included or if something includes them again later.
 */
#include "SysTypes.h"		/* for time_t */
#include "portfile.h"		/* for struct uniquefile */

/***************************************************************************\
* 									    *
* 		     		Markers					    *
* 									    *
\***************************************************************************/

/* A marker is conceptually a (buffer,position) pair.  m_buf
 * indicates which buffer is marked, and m_pos indicates which
 * position is marked.  All markers for a particular buffer are
 * chained together by m_next, rooted at b_markset.  The
 * interpretation if m_pos is rather odd: it is the index from the
 * beginning of the allocated area (b_base) of the marked position
 * -- it is not the character number of the marked position.  This
 * interpretation causes markers to be invariant over insertions and
 * deletions, the only things that affect them are gap motions,
 * which should be far less frequent.
 */

struct marker {
    struct buffer  *m_buf;	/* the buffer that this marker refers to */
    bufpos          m_pos;	/* the pos. in buf. of char. referred to */
    int             m_modified;	/* TRUE if this marker has been modified
				 * (i.e., moved) since it was set
				 */
    struct marker  *m_next;	/* the next marker that is chained to the
				 * same buffer
				 */
    struct marker  *m_prev;	/* back pointer in marker chain */
    struct marker  *m_pop;	/* {2} to be chased during a 'pop-mark' */
    int		    m_stime;	/* set when mark set or when something happens
				 * above the mark
				 */
};

#define MARKER struct marker

#define NULLMARKER  ((struct marker *) NULL)

extern MARKER  *CopyMark ( /* dst,src */ ); /* copy the value of a marker */
extern MARKER  *NewMark ();	/* create a new marker */

/***************************************************************************\
* 									    *
* 		     		struct buffer				    *
* 									    *
\***************************************************************************/

/* BUFFERKINDS identifies the type of information stored in a buffer.
 */
#define BUFFERKINDS 	int
#define	FileBuffer	1	/* Contains info from a file
				 * (WriteModifiedFiles will dump it)
				 */
#define	ScratchBuffer	2	/* Scratch stuff -- automatically generated by
				 * emacs for stuff like ^X^B
				 */
#define	MacroBuffer	3	/* contains the body of a macro, in which case
				 * the file name is actually the macro name
				 */
#define	DeletedBuffer	4	/* A buffer that has been deleted.  Such
				 * buffers are guaranteed not to be in the
				 * buffer list (buffers).
				 */

#if	FULL_EMACS

/* ModeSpecific	    per-buffer mode-specific information
 */
typedef struct ModeSpecific {

    /* Window-manager variables.  These are used to set defaults for newly
     * created windows viewing this buffer.  (Actually, ModeString and
     * ModeFormat don't yet have per-window copies.)
     */
    char            md_ModeString[MAXMDSTRLEN];	/* The commentary string that
						 * appears in the modeline of
						 * each window
						 */
    char            md_ModeFormat[MAXMDFMTLEN];	/* The format of the mode line
						 * for this buffer
						 */

    SysIntVar       md_WindowFlags;	/* flags passed to the window manager.
					 * Their meaning depends on the window
					 * manager itself.
					 */

    /* View variables that affect how the buffer is displayed in a window.
     * These are interpreted by the modules that project views of buffers onto
     * frames (e.g.  DspTextFrame.h).
     */
    SysIntVar       md_LeftOffset;	/* Offset of the left edge of the
					 * display relative to the first
					 * column of text.  This is used to
					 * slide windows left and right over a
					 * buffer.
					 */
    SysIntVar       md_TabSize;	/* The size of one tab stop, 8 usually */

    SysIntVar       md_WrapLongLines;	/* true iff long lines should be
					 * wrapped when this buffer is
					 * displayed in a window.
					 */
#if LINENUMBERS
    SysIntVar       md_LineNumbers;	/* true => display line numbers */
#endif
#if TILDES
    SysIntVar       md_Tildes;		/* true => display tildes like vi */
#endif
#ifdef SUN_LINKSVC
    SysIntVar       md_ShowLinks;       /* true => display links */
#endif
#if INVISLINES
    SysIntVar       md_CollapseColumn;	/* lines indented >= this are
					 * invisible
					 */
    SysIntVar       md_InvisChar;	/* absolute value of this is the
					 * character of invisibility.  If > 0,
					 * lines that begin with this
					 * character are invisible.  If < 0,
					 * lines that do not begin with this
					 * character are invisible.
					 */
#endif
    SysIntVar       md_ScrollStep;	/* {6} the value of scroll-step for
					 * this buffer; i.e, the number of
					 * lines to try scrolling a window by
					 * when dot leaves the window; if it
					 * is <=0 then dot is centered in the
					 * window.
					 */
    SysIntVar       md_PrefWinLine;	/* the line within the window on which
					 * dot is preferred to lie.  If
					 * negative, specifies number of lines
					 * from the end; if positive,
					 * specifies number of lines from the
					 * beginning.  If zero (the default)
					 * dot will try to go to the center of
					 * the window.
					 */

    /* variables affecting general editor behavior while in the buffer */

    struct keymap  *md_keys;		/* Keys bound locally to this buffer */

    SysIntVar       md_AbbrevOn;	/* true iff abbrev mode has been
					 * enabled for this buffer
					 */
    SysIntVar       md_Overwrite;	/* {3} True iff Overwrite mode is on -
					 * chars will overwrite whatever is
					 * there rather than be inserted
					 * before it
					 */
    SysIntVar       md_ReadOnly;	/* true iff this buffer is read-only */
    SysIntVar       md_NeedsCheckpointing; /* true iff this buffer needs to be
					    * checkpointed
					    */

    bufpos          md_HeadClip;	/* The number of characters clipped
					 * off the head of the buffer by
					 * restrict-region +1
					 */
    bufpos          md_TailClip;	/* The number of characters clipped
					 * off the tail of the buffer by
					 * restrict-region
					 */

    /* variables affecting text editor behavior while in the buffer */

    struct SyntaxTable *md_syntax;	/* syntax table in use in this buffer
					 */
    struct AbbrevTable *md_abbrev;	/* abbrev table in use in this buffer
					 */

    SysIntVar       md_FoldCase;	/* true iff case folded comparisons
					 * are to be done
					 */
    SysIntVar       md_tabsUseOnlySpaces;	/* TRUE if tabs not allowed [KSU] */

    SysIntVar       md_deleteSpacesInsideTabs;	/* TRUE if spaces that would
						 * be "hidden" by following
						 * tabs should be deleted
						 * before inserting tabs.
						 */
    SysIntVar       md_trackEol;		/* true iff ^n and ^p should
						 * stick with eol's
						 */
    SysIntVar       md_lineMoveExtendsColumn;	/* TRUE if next-line and
						 * previous-line should add
						 * spaces (and tabs, if
						 * tabs-use-only-spaces is
						 * zero) to force dot to lie
						 * in the proper column.
						 * FALSE if movement over
						 * lines should not modify the
						 * buffer.
						 */
    /* Paragraph style options */
    char            md_PrefixString[MAXPREFIXLEN];  /* The auto-newline prefix
						     * string
						     */

    SysIntVar       md_RightMargin;	/* Right margin for auto-newline */
    SysIntVar       md_LeftMargin;	/* Left margin for auto-newline */
    SysIntVar       md_CommentColumn;	/* Comment column for auto-newline */

}               MODESPECIFIC;

#endif	/* FULL_EMACS */



/* buffer  structure that defines a buffer
 */
struct buffer {
    char           *b_base;	    /* points to the beginning of the block of
				     * storage used to hold the text in the
				     * buffer
				     */
    char           *b_name;	    /* the name of this buffer
				     */
    bufpos          b_size;	    /* the number of characters in the block
				     * pointed to by b_base.  Not all of the
				     * characters in the block may be valid
				     */
    bufpos          b_size1;	    /* the number of characters in the first
				     * part of the block
				     */
    bufpos          b_gap;	    /* the number of characters in the gap
				     * between the two parts
				     */
    bufpos          b_size2;	    /* the number of characters in the second
				     * part of the block
				     */
    struct buffer  *b_next;	    /* the next buffer in the chain of extant
				     * buffers
				     */
    struct marker  *b_markset;	    /* the markers that refer to this buffer */
    struct marker  *b_mark;	    /* The distinguished mark (set by ^@) for
				     * this buffer
				     */

    BUFFERKINDS     b_kind;	    /* The kind of thing in this buffer */

    bufpos          b_EphemeralDot; /* The value that dot had the last time
				     * that this buffer was visible in a
				     * window or accessed in any way
				     */
    int             b_modified;	    /* true iff this buffer has been modified
				     * since it was last written.  This is
				     * really a count of the number of changes
				     * made.
				     */

    struct uniquefile b_filetag;    /* The unique-file tag used by VisitFile.
				     * See file.c for details.
				     */
    char           *b_fname;	    /* the name of the file associated with
				     * this buffer
				     */
    char           *b_checkpointfn; /* file name used for checkpointing this
				     * buffer
				     */
    int             b_BackedUp;	    /* true iff this buffer has been been
				     * backed up (if you write to its
				     * associated file and it hasn't been
				     * backed up, then a backup will be made)
				     */
    int             b_checkpointed; /* the value of b_modified at the last
				     * checkpoint.  Since b_modified is
				     * actually a count of the number of
				     * changes made (which gets zeroed when
				     * the file is written), deciding whether
				     * or not to checkpoint is done on the
				     * basis of the difference between
				     * b_modified and b_checkpointed
				     */
    time_t          b_readtime;	    /* the time at which the file and buffer
				     * were last known to be consistent -- the
				     * time of the last read in or write out.
				     * This is used as a check when a buffer
				     * is written to a file to check that the
				     * file hasn't been modified while the
				     * user was editing it.
				     */
			  
#if	FULL_EMACS
    MODESPECIFIC    b_mode;	    /* The mode specific information for this
				     * buffer
				     */
    struct exob *b_AutoFillHook;    /* The command that will be executed when
				     * the right margin is passed
				     */
#else	/* FULL_EMACS */
    struct keymap         *b_keys;	    /* the global keymap */
    int             b_NeedsCheckpointing;
#endif	/* FULL_EMACS */
};				/* struct buffer */

typedef struct buffer BUFFER;
#define NULLBUFFER  ((struct buffer *) NULL)

/***********	Buffer Mode Cache shorthand macro definitions    ***********/

#define	    TrackEol		    mode_cache.md_trackEol
#define	    LineMoveExtendsColumn   mode_cache.md_lineMoveExtendsColumn
#define	    TabsUseOnlySpaces	    mode_cache.md_tabsUseOnlySpaces
#define	    DeleteSpacesInsideTabs  mode_cache.md_deleteSpacesInsideTabs

#if	FULL_EMACS
#define	    MD_KEYS		    mode_cache.md_keys
#define	    MD_SCROLLSTEP	    mode_cache.md_ScrollStep
#define	    MD_PREFWINLINE	    mode_cache.md_PrefWinLine
#define	    MD_WRAPLONG		    mode_cache.md_WrapLongLines
#define	    MD_NEEDSCKP		    mode_cache.md_NeedsCheckpointing
#define	    MD_LEFTOFFSET	    mode_cache.md_LeftOffset	/* {5} */
#define	    MD_WINFLAGS		    mode_cache.md_WindowFlags
#define	    MD_TAILCLIP		    mode_cache.md_TailClip
#define	    MD_TABSIZE		    mode_cache.md_TabSize

#else	/* FULL_EMACS */

#define	    MD_KEYS		    bf_cur->b_keys
#define	    MD_WRAPLONG		    WrapLongLines
#define	    MD_NEEDSCKP		    bf_cur->b_NeedsCheckpointing
#define	    MD_LEFTOFFSET	    (bufpos) 0
#define	    MD_WINFLAGS		    0
#define	    MD_TAILCLIP		    (bufpos) 0
#define	    MD_TABSIZE		    8

#endif	/* FULL_EMACS */


/*********************  Buffer information macros  ************************/

/* Macros with 'B' prefix accept buffer name argument, others use current
 * buffer.  Macros with "Abs" in their name deal with the entire buffer
 * contents, disregarding virtual bounds.  Macros with "Vis" in their name
 * deal only with the visible part of the buffer between the virtual bounds.
 *
 * FirstVisChar		    Dot value of the first visible character in
 *			    the buffer.
 *
 * LastVisChar		    Dot value of the last visible character in the
 *			    buffer.
 *
 * FirstAbsChar		    Dot value of the first character in the
 *			    buffer, regardless of virtual bounds.
 *
 * LastAbsChar		    Dot value of the last character in the
 *			    buffer, regardless of virtual bounds.
 *
 * NumVisChars		    number of characters visible in current buffer
 * 
 * NumAbsChars		    number of characters in the entire buffer,
 *			    regardless of virtual buffer bounds.  In the
 *			    present implementation, this happens to be the
 *			    same as LastAbsChar.
 * 
 * BNumVisChars		    number of characters visible in given buffer
 * 
 * BNumAbsChars		    number of characters in the buffer, disregarding
 *			    virutal buffer bounds
 *
 * CharAt		    return the character at position n in the 
 *			    current buffer; n had better be in bounds!
 *			    n=1 is the first character
 *
 * InBufBounds		    TRUE if the given dot position lies within the
 *			    virtual buffer bounds.
 * 
 * BufMode		    given a modespecific field name, returns the
 *			    current value for that mode, taking it from the
 *			    mode_cache if the buffer is the current buffer.
 * 
 * BufModified		    returns TRUE if the given buffer is modified,
 *			    taking it from the mode_cache if the buffer is
 *			    the current buffer.
 */

#define FirstVisChar	    mode_cache.md_HeadClip
#define FirstAbsChar	    ((bufpos) 1)
#define LastVisChar	    (bufpos) (s1_cache+s2_cache-mode_cache.md_TailClip)
#define LastAbsChar	    (bufpos) (s1_cache+s2_cache)

#define NumVisChars	    (bufpos) (LastVisChar + 1 - FirstVisChar)
#define NumAbsChars	    LastVisChar

#define BNumAbsChars(b)	    ((b) == bf_cur ? s1_cache + s2_cache \
					   : (b)->b_size1 + (b)->b_size2)

#define BNumVisChars(b)	    (bufpos) (b->b_size1 + b->b_size2 + 1 \
			       - b->b_mode.md_TailClip - b->b_mode.md_HeadClip)


#define InBufBounds(n)	    (n >= FirstVisChar && n <= LastVisChar)

#define BufMode(b, m)	    (((b) == bf_cur) ? mode_cache.m : ((b)->b_mode).m)
#define BufModified(b)	    (((b) == bf_cur) ? modified_buffer_cache \
					     : (b)->b_modified)
#define BufferFileName(b)   ((b)->b_fname)

#define CharAt(n)	    *((((bufpos) n)>s1_cache ? p2_cache : p1_cache) \
				+ ((bufpos) n))

/* Synonyms used by old modules, until we get to updating all of those modules
 */
#define NumCharacters	    LastVisChar
#define FirstCharacter	    FirstVisChar
#define BufVisChars	    NumVisChars


/* SetLocalMap installs the given keymap as the current buffer's local keymap.
 * This probably need not set b_mode.md_keys, but it always has done so.
 */
#if FULL_EMACS
#   define SetLocalMap(m)	MD_KEYS = bf_cur->b_mode.md_keys = (m)
#else
#   define SetLocalMap(m)	MD_KEYS = (m)
#endif

/* PushLocalMap remembers the current local keymap and installs the given map
 * as the current buffer's local map.  PopLocalMap reverts the local keymap
 * to the one most recently pushed.  Pop must match Push, Restore must match
 * Save.
 */
#define SaveLocalMap()	    {	struct keymap *oldmap = MD_KEYS;
#define RestoreLocalMap()	SetLocalMap (oldmap); }
#define PushLocalMap(m)		SaveLocalMap (); SetLocalMap (m)
#define PopLocalMap()		RestoreLocalMap ()

/* PushBfn remembers the current buffer and switches to the buffer whose name
 * is given.  PushBfp remembers the current buffer and switches to the buffer
 * whose pointer is given.  PopBf reverts to the buffer most recently pushed.
 * Pop must match Push, Restore must match Save.
 */
#define SaveBf()	{ struct buffer *old = bf_cur
#define RestoreBf()	SetBfp (old); }
#define PushBfp(b)	SaveBf (); SetBfp (b)
#define PushBfn(n)	SaveBf (); (void) SetBfn (n)
#define PopBf()		RestoreBf ()

/* Operations on the current buffer
 *
 * ToAbsEndOfBuffer	    moves dot to the absolute end of the buffer,
 *			    ignoring virtual buffer bounds.
 *
 * ToVisEndOfBuffer	    moves dot to the visible end of the buffer,
 *			    accounting for virtual buffer bounds.
 *
 * InsStr		    insert the given string in the current buffer
 *			    at dot
 * 
 * CHECKREADONLY	    Generates a "buffer is readonly" error
 *			    and executes statement given by arg
 * 
 * UPDATE_MODIFIED_BUFFER   This will update the buffer-is-modified
 *			    variable. The test makes sure that the mode
 *			    line is only updated for the first change.
 * 
 * WIDENREGION		    Widens the virtual buffer bounds to enclose the
 *			    entire contents of the buffer, making all of the
 *			    buffer visible
 */
#define ToAbsEndOfBuffer()  SetDot (LastAbsChar + 1)
#define ToVisEndOfBuffer()  SetDot (LastVisChar + 1)

#define InsStr(s)	    InsCStr(s, (bufpos) strlen(s))

#define CHECKREADONLY(s)  if (mode_cache.md_ReadOnly) { \
	    error2(Err_bufreadonly, bf_cur->b_name); s; } else

#define UPDATE_MODIFIED_BUFFER()  \
    if (modified_buffer_cache == 0) \
	TFSetCant1LineOpt (TRUE); \
    modified_buffer_cache++;

#define	    WIDENREGION()   (void) WWidenRegion()

/*****************************************************************************\
*                                                                             *
* 			     extern definitions                               *
*                                                                             *
\*****************************************************************************/


/* The following are derived from fields of the current buffer; when
 * switching buffers these are saved back into and restored from a
 * buffer structure.
 *
 * LATER: change the names of the following vars to start with CACHE
 */
extern char    *p1_cache;
extern char    *p2_cache;
extern bufpos   s1_cache;
extern bufpos   s2_cache;
extern bufpos   gap_cache;
extern SysIntVar modified_buffer_cache;

#if	FULL_EMACS
extern MODESPECIFIC mode_cache;		/* b_mode */
extern SysIntVar DefaultReadOnly;	/* for the -R flag */
#endif

extern struct buffer  *bf_cur;	    /* the current buffer */
extern struct buffer  *bf_recent;   /* the most recent buffer */
extern struct buffer  *buffers;	    /* root of the list of extant buffers */


extern struct buffer  *NewBf ();    /* create a new buffer */
extern struct buffer  *DelToBuf (); /* Delete/move text into a buffer */
extern struct buffer  *FindBf ();   /* find the named buffer, rets null if not
				   found */
extern char    *getbufname ();	/* read name of existing buffer from the
				   minibuffer (via getword) */
extern bufpos   ToMark ();	/* switch to buffer, return position */
extern bufpos   MarkPos ();	/* don't switch to buffer, return position */
extern bufpos   ScanLine ();	/* returns the position of the start of the
				 * nth line past the given position in the
				 * current buffer.  n may be negative; in
				 * particular, n == -1 specifies the start of
				 * the current line.  If there are no more
				 * line boundaries, returns one character past
				 * the end of the buffer.
				 */
extern bufpos   ScanBf ();	/* scan from pos for char, return its pos */
extern bufpos	ScanChars ();	/* scan from pos for any char included or 
				   excluded from a string, returns its pos */

extern bufpos   dot;		/* value of dot from the current window */

#endif	/* BufferH */
