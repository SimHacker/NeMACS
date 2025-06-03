/* undo.c	support routines for the undo facility
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * HISTORY
 * {1}	30-Nov-84  Liz Martin (lm) at unipress
 *	I found out that UndoMore should never be called interactively so
 *	I have added an error message to that effect.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"
#include "DspTextFrame.h"	/* SetDot */
#include "exob.h"
#include "keyboard.h"	    /* PrefixArg */

#include "undo.h"

/* If MALLOC_UNDO_MEMORY is TRUE, storage for the undo records will be
 * allocated using malloc.  Otherwise, it will be stored in an array.
 */
#define MALLOC_UNDO_MEMORY	SYS_MAC


#define DECREMENTQUEUE(p)   \
  p--; \
  if (p < UndoRQ) \
    p = &UndoRQ[NUNDO_RECS - 1]; \

/*
 * Declare space for the undo records and the characters
 * associated with them.
 */
#if MALLOC_UNDO_MEMORY
#   include "emalloc.h"
    static UNDOREC	*UndoRQ;
    static char		*UndoCQ;
#else
    static UNDOREC  UndoRQ[NUNDO_RECS];
    static char     UndoCQ[NUNDO_CHARS];
#endif

static UNDOREC *LastUndoRec;	/* ptr to previous undo prec */
static UNDOREC *LastUndone;
static int      FillRQ;		/* current location in UndoRQ */
static int      FillCQ;		/* current location in UndoCQ */
static int      LastUndoneC;
static int      NUndone;
static bufpos   NCharsLeft;

#if !SYS_MAC
hidden int      WUndoMore ();	/* forward declaration */
#endif

visible
NewUndo (kind, udot, len)
UKINDS          kind;
bufpos          udot, len;
{
    register UNDOREC *currentloc = &UndoRQ[FillRQ];
    register UNDOREC *nextloc;

    /* wrap around the circular queue if needed */
    if (FillRQ >= NUNDO_RECS - 1) {
	FillRQ = 0;
	nextloc = UndoRQ;
    } else {
	FillRQ++;
	nextloc = currentloc + 1;
    }
    /* after incrementing around the queue make sure that we cannot undo past
       the current undo rec. */
    nextloc->kind = Unundoable;

    currentloc->kind = kind;
    currentloc->buffer = bf_cur;
    currentloc->dot = udot;
    currentloc->len = len;

    LastUndoRec = currentloc;

    if (kind != Uboundary)
	LastUndone = 0;
    return;
}

visible
RecordInsert (udot, n)
register bufpos udot, n;
{
    /* if the last undo was also an delete and at the current pos (udot) then
       simply add to the last undo instead of adding to the queue. */
    if (LastUndoRec &&
	LastUndoRec->kind == Udelete &&
	LastUndoRec->dot + LastUndoRec->len == udot)
	LastUndoRec->len += n;
    else
	NewUndo (Udelete, udot, n);
}

visible
RecordHelper (udot, n, undotype)
register bufpos udot, n;
register int    undotype;
{
#if 1
    /* if the last undo was also an insert and at the current pos (udot) then
     * simply add to the last undo instead of adding to the queue.  Note that
     * the position check differs from that in RecordInsert, since the
     * insertion's contents arise from deleting out of bf_cur, which doesn't
     * affect position.
     * XXX:  This code no longer considers the possibility
     * of extending anything other than inserts.  If undo is ever implemented
     * for overwrites, this test should be re-examined.
     */
    if (LastUndoRec
	    && LastUndoRec->kind == undotype 
	    && undotype == Uinsert
	    && LastUndoRec->dot == udot)
	LastUndoRec->len += n;
    else
	NewUndo (undotype, udot, n);
#else
    /* if the last undo was also an insert and at the current pos (udot) then
     * simply add to the last undo instead of adding to the queue.
     */
    if (LastUndoRec
	    && LastUndoRec->kind == undotype
	    && LastUndoRec->dot + LastUndoRec->len == udot)
	LastUndoRec->len += n;
    else
	NewUndo (undotype, udot, n);
#endif

    NCharsLeft -= n;
    while (--n >= 0) {
	UndoCQ[FillCQ++] = CharAt (udot);
	if (FillCQ >= NUNDO_CHARS)
	    FillCQ = 0;
	udot++;
    }
}

visible WiredFunction
WUndoBoundary ()
{
    NewUndo (Uboundary, dot, (bufpos) 0);
    return (0);
}

hidden WiredFunction
WUndo ()
{
    PrefixArg++;
    LastUndone = LastUndoRec;
    NCharsLeft = NUNDO_CHARS;
    NUndone = 0;
    LastUndoneC = FillCQ;
    (void) WUndoMore ();
    return (0);
}

hidden WiredFunction
WUndoMore ()
{
    register UNDOREC *p = LastUndone;
    register bufpos n = 0;
    register bufpos chars;

    if (interactive)
	error (Err_notinteractive);
    else if (!LastUndone)
	error (Err_nomoreundo);

    if (Emacs_Err)
	return (0);

    while (TRUE) {
	while (p->kind != Uboundary) {
	    if (p->kind == Uinsert && (NCharsLeft -= p->len) < 0 ||
		p->kind == Unundoable ||
		NUndone >= NUNDO_RECS) {
		error (Err_undo1);
		return (0);
	    }
	    NUndone++;
	    n++;
	    DECREMENTQUEUE (p);
	}
	NUndone++;
	n++;
	if (--PrefixArg <= 0)
	    break;
	DECREMENTQUEUE (p);
    }
    p = LastUndone;
    chars = LastUndoneC;
    while (--n >= 0) {
	if (bf_cur != p->buffer)
	    SetBfp (p->buffer);
	SetDot (p->dot);
	switch (p->kind) {
	case Uboundary:
	    break;
	case Udelete:
	    DelFrwd (dot, p->len);
	    break;
	case Uinsert:
	    {
		register bufpos len = p->len;

		chars -= len;
		if (chars < 0) {
		    (void) InsCStr (UndoCQ, (bufpos) (len + chars));
		    len = -chars;
		    chars += NUNDO_CHARS;
		}
		(void) InsCStr (UndoCQ + chars, (bufpos) len);
	    }
	    break;
#if    0
	case Uoverwrite:
	    CharAt (dot) = *UndoCQ;
	    chars--;
	    break;
#endif /* 0 */
	case Unundoable:
	    error (Err_undo2);
	    return (0);
	default:
	    error2 (Err_undo3, p->kind);
	    return (0);
	}
	DECREMENTQUEUE (p);
    }
    LastUndone = p;
    LastUndoneC = chars;
#if KANJI
    if (dotstate (dot) == -1)
	(void) WUndoMore();
#endif
    return (0);
}

visible
InitUndo ()
{
#if MALLOC_UNDO_MEMORY
    DoMalloc (UndoRQ, (UNDOREC *), NUNDO_RECS * sizeof (UNDOREC),
	      return (FAIL), "undo:InitUndo");
    DoMalloc (UndoCQ, (char *), NUNDO_CHARS,
	      return (FAIL), "undo:InitUndo");
#endif
    DoneIsDone ();
}

visible
SymsOfUndo ()
{
    DefOperator ("undo-last",		WUndo);
    DefOperator ("undo-boundary",	WUndoBoundary);
    DefOperator ("undo-more",		WUndoMore);
}
