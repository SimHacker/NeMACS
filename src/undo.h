/* undo.h	definitions of objects used by the undo facility
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Files that must be included before this file:
 *	"config.h"
 *	"defs.h"
 *	<undetermined>
 */

#define UKINDS	int		/* The events that can exist in the undo */
				/*   queue. */
#define Uboundary	1
#define Unundoable	2	/* boundary between sets of undoable things */
#define Udelete		3	/* Delete characters to perform the undo */
#define Uinsert		4	/* Insert .... */
#define Uoverwrite      5	/* replace characters to perform the undo */

#if    FULL_EMACS
#define RECORDDELETE(d, n)    RecordHelper((bufpos)(d),(bufpos)(n),Uinsert)
#define RECORDINSERT(d, n)    RecordInsert((bufpos)(d),(bufpos)(n))
#else  /* FULL_EMACS */
#define RECORDDELETE(d, n)
#define RECORDINSERT(d, n)
#endif /* FULL_EMACS */

#if 1
#define RECORDOVERWRITE(d, n)	/* not implemented yet */
#else
#define RECORDOVERWRITE(d, n) RecordHelper((bufpos)(d),(bufpos)(n),Uoverwrite)
#endif

#define DoneIsDone()              NewUndo(Unundoable, dot, (bufpos) 0);

typedef struct UndoRec {	/* A record of a single undo action */
    UKINDS          kind;	/* the kind of action to be undone */
    BUFFER         *buffer;	/* the buffer where the action takes place */
    bufpos          dot;	/* Where dot is */
    bufpos          len;	/* The extent of the undo */
} UNDOREC;

/* The undo history consists of two  circular queues, one of characters and
   one of UndoRecs.  When Uinsert recs  are added,  UndoRQ  characters  get
   added to UndoCQ.  The position of the characters can be reconstructed by
   subtracting len from the fill pointer. */

#if SMALL
#   define NUNDO_RECS	200
#   define NUNDO_CHARS	2000
#else
#   define NUNDO_RECS	1000
#   define NUNDO_CHARS	10000
#endif
