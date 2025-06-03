/* DspVScreen.c	    virtual screen management with optimized updating
 *
 *		Copyright(c) 1985,1986	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module is responsible for maintaining the virtual screen and
 * updating the real (physical) screen to look like the virtual screen.
 *
 * This module knows nothing about the screen format used by Emacs (indeed,
 * nor anything else about Emacs).  The Emacs-specific screen manager in
 * dispbuf.c knows the format of the Emacs screen (i.e., which lines are
 * modelines, which lines are associated with which windows, etc.)  and
 * calls functions in this module to draw the Emacs screen.
 *
 * The following functions are to be invoked by other modules:
 *
 *    VSmove	    positions cursor at row and col of the virtual screen
 *
 *    VSclrtoeol    clears current line in the image
 *
 *    VSstandout    turns on highlighting attribute
 *
 *    VSstandend    turns off highlighting attribute
 *
 *    VSaddch	    places the given character at the current location
 *		    (macro in DspVScreen.h)
 *
 *    VSrefresh  make the physical screen look like the virtual
 *		    screen
 *
 *    VSCurrentColumn  returns the column in which the next character placed by
 *		    VSaddch will lie (macro in DspVScreen.h)
 *
 *    VSSetLines    changes the height of the virtual screen
 *
 *    VSSetColumns   changes the width of the virtual screen
 * 
 *    VSSetRestCursor   sets the position at which the cursor will rest
 *		    in between updates
 *
 *    VSSetSkipColumns  sets the number of leftmost columns that will not be
 *		    placed on the virtual screen.  The first visible
 *		    column will be skipped-columns + 1.
 *		    (macro in DspVScreen.h)
 *
 *    VSRepairScreen  invoked by terminal driver to repaint the given rectangle
 *
 *    PhysScreenAt  invoked by terminal driver to get the character
 *		    that now lies at the given position.  This is
 *		    mainly used to maintain a character cursor that
 *		    inverts the character.
 *
 * The following global variables are accessible by other modules:
 * 
 *    VSlastRedisplayPaused TRUE if the last redisplay had paused because input
 *			    from from the keyboard was seen.
 *
 *
 * The following functions are used internally:
 *	line structure management
 *	    newline	returns a ptr to a new LINE object.
 *	    ReleaseLine	deletes a LINE object from the list. 
 *
 *	update cost calculation
 *	    hashline	computes a hash value for a line
 *	    CalcM
 *	    CalcID	perform an optimally calculated redraw of the screen.
 *	    CalcIDCosts
 *	    CalcLID
 *	    CalcDCIC
 *	    UpdateLine
 *
 *	debugging
 *	    PrintIDCosts
 *	    PrintDCICCosts
 *	    PrintM
 */
/********************************************************\
*							 *
* Ultra-hot screen management package			 *
* 							 *
* 		Copyright (c) 1981,1980 James Gosling	 *
*							 *
* Heavy hacking by Chris Torek <chris@maryland> Feb '84  *
* 							 *
\********************************************************/

/****************************************************************



			 /-------------\
			/		\
		       /		 \
		      /			  \
		      |	  XXXX	   XXXX	  |
		      |	  XXXX	   XXXX	  |
		      |	  XXX	    XXX	  |
		      \		X	  /
		       --\     XXX     /--
			| |    XXX    | |
			| |	      | |
			| I I I I I I I |
			|  I I I I I I	|
			 \	       /
			  --	     --
			    \-------/
		    XXX			   XXX
		   XXXXX		  XXXXX
		   XXXXXXXXX	     XXXXXXXXXX
			  XXXXX	  XXXXX
			     XXXXXXX
			  XXXXX	  XXXXX
		   XXXXXXXXX	     XXXXXXXXXX
		   XXXXX		  XXXXX
		    XXX			   XXX

			  **************
			  *  BEWARE!!  *
			  **************

			All ye who enter here:
		    Most of the code in this module
		       is twisted beyond belief!

			   Tread carefully.

		    If you think you understand it,
			      You Don't,
			    So Look Again.

 ****************************************************************/



#include "config.h"
#include "defs.h"
#include "messages.h"

/* #define DEBUGSTDERR	TRUE	/* uncomment to enable debug logging */
#include "debuglog.h"

#include "emalloc.h"

#include "buffer.h"
#include "Trm.h"
#include "DspVScreen.h"
#include "SysKbd.h"		/* for StdOutPend */

#ifdef DisplayDebug
#include "mlvars.h"		/* For DefIntVar */
#endif


#define HILITEFULLLINE	    TRUE

#define LINEREDRAWCHEAP	    FALSE   /* TRUE for experimental optimization */

/***********************************************************************\
* 								        *
* 			   Variables				        *
* 								        *
\***********************************************************************/


/**********************  Debugging variables  ************************/

#ifdef DisplayDebug
int RDdebug;			/* line redraw debug switch */
int IDdebug;			/* line insertion/deletion debug */
#endif

#if LINEREDRAWCHEAP
hidden SysIntVar LineRedrawIsCheap;	/* TRUE if redrawing the whole line is
					 * cheaper than figuring out how to
					 * use insert/delete character, etc.
					 */
#endif

/***********************************************************************\
* 								        *
* 			   Line object management		        *
* 								        *
\***********************************************************************/

#define MAXLINEOBJECTS	2*MaxDspLines	/* max extant line objects */

/* NewLine returns a pointer to a new line object, either from the free list
 * or from the general unix pool.
 */
hidden union line *
NewLine ()
{
    register union line *p = VSfreeLines;

    if (p) {
#ifdef DisplayDebug
	if (p->l_hash != 12345) {
	    ReportException ("*****Bogus value in display free list");
	    VSfreeLines = NULL;
	    return (NewLine ());
	}
#endif
	VSfreeLines = p->l_next;
    } else {
	DoMalloc (p, (union line *), sizeof (union line),
		  return (NULL), "NewLine");
	if (++VSlinesAllocated > MAXLINEOBJECTS)
	    ReportException ("*****Display core leakage!");
    }

    p->l_length = 0;
    p->l_hash = 0;
    p->l_highlighted = FALSE;
    return (p);
}

/* ReleaseLine returns a line object to the free list
 */
hidden
ReleaseLine (p)
register union line *p;
{
    if (p) {
#ifdef DisplayDebug
	if (p->l_hash == 12345) {
	    ReportException ("*****Bogus re-release!");
	    return;
	}
	p->l_hash = 12345;
#endif
	p->l_next = VSfreeLines;
	VSfreeLines = p;
    }
}


/*******************************************************************\
* 								    *
* 		       Internal functions			    *
* 								    *
\*******************************************************************/


/* hashline computes a hash value for a line, unless the hash value is already
 * known.  This hash code has a few important properties:
 *
 *	- it is independent of the number of leading and trailing spaces
 *	  (unless the terminal needs leading spaces)
 *	- it will never be zero
 *
 * As a side effect, an estimate of the cost of redrawing the line is
 * calculated.
 */
hidden
hashline (p)
register union line *p;
{
    register char  *c,
                   *l;
    register int    h;

    if (p == NULL || p->l_hash) {
#	ifdef DisplayDebug
	if (p && p->l_hash == 12345)
	    ReportException ("****Free line in screen");
#	endif
	return;
    }
    h = 0;
    c = p->l_body;
    l = &c[p->l_length];
    while (--l >= c && *l == ' ')
	p->l_length--;
    if (!TTneedspaces)
	while (c <= l && *c == ' ')
	    c++;
    p->l_DrawCost = l - c + 1;
    if (p->l_highlighted) {
	p->l_hash = -200;
	return;
    }
    if (TTICov == MissingFeature)
	c = p->l_body;
    while (c <= l)
	h = (h << 5) + h + *c++;
#ifdef DisplayDebug
    if (h && h != 12345)
#else
    if (h)
#endif
	p->l_hash = h;
    else
	p->l_hash = 1;
}

/***************************************************************************\
* 									    *
* 				     CalcM				    *
* 									    *
\***************************************************************************/

struct Msquare {
    fixedpoint cost;		/* the value of Mij */
    Small      fromi,		/* the coordinates of the square that */
	       fromj;		/* gives the minimum cost */
};

/* M has boundary elements at 0; subscripts are 1..VSLines
 */
#if MALLOC_COST_ARRAYS
hidden struct Msquare (*M)[MaxDspLines + 1];
#else
hidden struct Msquare M[MaxDspLines + 1][MaxDspLines + 1];
#endif

/* CalcM
 *	       j
 *       1   2   3   4  ...
 *     +---+---+---+---+---
 *   1 |   |   |   |   |
 *     +---+---+---+---+---	Each Mij represents the minimum cost of
 *   2 |   |  \| ^ |   |	rearranging the first i lines to map onto
 * i   +---+---\-|-+---+---	the first j lines (the j direction
 *   3 |   | <-+Mij|   |	represents the desired contents of a line,
 *     +---+---+---+---+---	i the current contents).
 *   4 |   |   |   |   |
 *     +---+---+---+---+---
 *   . |   |   |   |   |
 *   .
 *   .
 *
 * The algorithm used is a dynamic programming one, where
 *    M[i,j] = MIN (M[i-1,j]+dcost,		# UP,   implies delete
 *		    M[i,j-1]+icost+redraw cost,	# LEFT, implies ins+redraw
 *		    M[i-1,j-1]+rewrite cost)	# BACK, implies rewrite
 *
 * (It is not necessary to count a redraw cost for UPs as they force an
 * equivalent number of LEFTs at some point.)
 *
 * The rewrite cost for a line is its redraw cost, unless line i matches line
 * j, where it is free.  The UP and LEFT cases must also add the cost for
 * doing an insert or delete.  This is actually rather tricky:  the cost for
 * an ID varies with the position above the bottom of the screen, and
 * sometimes with the number of line IDs.  As it turns out we can just look at
 * the UP'th or LEFT'th cell to see whether this is the first of a sequence.
 *
 * After we have finished putting UPs, LEFTs, and BACKs in the matrix, we
 * start at the lower right corner and work backward, following the arrows up,
 * left, or back, eventually reaching the top left.  Going up implies a
 * deletion; going left implies insertion and rewrite; and every back implies
 * a rewrite of old line i to new line j.  There is an exception:  UPs along
 * the right edge of the matrix, and LEFTs along the bottom, are merely
 * establishing a starting position and do not cause I/D operations (doing I/D
 * there would be pointless anyway).  (LEFTs do still cause redraws.)
 *
 * Note that the elements along the left edge (j=0) are constant, and that the
 * elements along the top (i=0) are constants plus the redraw sum for all
 * lines <= j.
 */
hidden
calcM ()
{
    register struct Msquare *p;
    register union  line    *l;
    register int    i;
    register fixedpoint  cost;
    register VScreen	*vs = curVScreen;
    static   fixedpoint *ILp,
			*ILnp,
			*DLp,
			*DLnp;

    if (!vs->vs_idValid)
	CalcIDCosts ();		/* ... and left edge of M */

#ifdef DisplayDebug
    if (IDdebug >= 2)
	PrintIDCosts ();
#endif

    /* If VSidWindowSize != VSLines, then the screen has effectively been made
     * smaller and VSilCost etc.  should change.  As it turns out the change
     * can be simulated by starting in the middle of VSilCost etc., so we set
     * up these pointers.  (They are declared 'static' simply because that
     * produces better code.  This routine is never called recursively.)
     */
    i = vs->vs_lines - vs->vs_idWindowSize;
    ILp = &vs->vs_ilCost[i];
    ILnp = &vs->vs_ilNCost[i];
    DLp = &vs->vs_dlCost[i];
    DLnp = &vs->vs_dlNCost[i];
    {
	/* First, set up the cost values along the edges of the matrix and
	 * down the center (the center is necessary when VSidWindowSize !=
	 * VSLines).
	 */
	register fixedpoint *ip = vs->vs_ilInit;
	cost = itofixp (0);
	p = &M[1][1];
	for (i = 1; i <= vs->vs_lines; i++) {
	    if (l = vs->vs_desiredScreen[i])
		cost += itofixp (l->l_DrawCost);
#if SYS_XNX86
	    {
		struct Msquare *mp = &M[0][i];
		mp->cost = cost + *ip++;
	    }
#else
	    M[0][i].cost = cost + *ip++;
#endif
	/*  M[i][0].cost is already correct */
/*	    p = &M[i][i]; */
	    p->cost = itofixp (0);
	    p->fromi = p->fromj = i - 1;
	    p += MaxDspLines + 2;
	}
    }

 /* Now fill in the entire interior of the matrix. */
    for (i = 1; i <= vs->vs_idWindowSize; i++) {
	register int    j,
			from,
			IsBack;
	p = &M[i][0];
	for (j = 1; j <= vs->vs_idWindowSize; j++) {
/*	    p = &M[i][j]; */
	    p++;
	    if (l = vs->vs_desiredScreen[j]) {
		if (vs->vs_physScreen[i] && vs->vs_physScreen[i]->l_hash == l->l_hash)
		    cost = itofixp (0);
		else
		    cost = itofixp (l->l_DrawCost);
	    }
	    else
		cost = itofixp (0);

	/* start by assuming BACK */
/*	    p->cost = cost + M[i - 1][j - 1].cost; */
	    p->cost = cost + p[-MaxDspLines - 2].cost;
	    p->fromi = i - 1;
	    p->fromj = j - 1;

	/* then see if we want an UP (delete) */
/*	    cost = M[i - 1][j].cost + dcost (); */
	    cost = p[-MaxDspLines - 1].cost;
	    if (cost < p->cost) {/* figure out dcost() */
		IsBack = 0;
		if (p[-MaxDspLines - 1].fromj != j) {
		    from = i - 1;
		    if (p[-MaxDspLines - 1].fromi != from)
			IsBack++;
		    if (j != vs->vs_idWindowSize)
			cost += DLp[from];/* first of a sequence */
		}
		else {
		    from = p[-MaxDspLines - 1].fromi;
		    if (j != vs->vs_idWindowSize)
			cost += DLnp[from];/* another UP */
		}
		if (cost < p->cost + IsBack) {
		    p->cost = cost;/* delete wins */
		    p->fromi = from;
		    p->fromj++;
		}
	    }

	/* and finally see if we really want a LEFT (insert) */
/* 	    cost = M[i][j - 1].cost + reDrawCost + icost (); */
	    cost = p[-1].cost;
	    cost += l ? itofixp (l->l_DrawCost) : itofixp (0);
	    if (cost < p->cost) {/* figure out icost () */
		IsBack = 0;
		if (p[-1].fromi != i) {
		    from = j - 1;
		    if (p[-MaxDspLines - 1].fromj != from)
			IsBack++;
		    if (i != vs->vs_idWindowSize)
			cost += ILp[from];/* first of a sequence */
		}
		else {
		    from = p[-1].fromj;
		    if (i != vs->vs_idWindowSize)
			cost += ILnp[from];/* another LEFT */
		}
		if (cost < p->cost + IsBack) {
		    p->cost = cost;/* insert wins */
		    p->fromi = i;
		    p->fromj = from;
		}
	    }
	}
    }
#ifdef DisplayDebug
    if (IDdebug)
	PrintM ();
#endif
}

/* CalcID calculates and performs the optimal sequence of insertions/deletions
 * given the matrix M from routine calcM.
 */
hidden
CalcID (i, j, InsertsDesired)
register int i, j;
int InsertsDesired;		    /* this is *not* boolean */
{
    register struct Msquare *p;
    register union  line    *old;
    register VScreen	    *vs = curVScreen;

#ifdef DisplayDebug
    if (IDdebug)
	DEBUG4 ("CalcID (%2d, %2d, %2d)\n", i, j, InsertsDesired);
#endif

    /* If we are on a line, see what to do
     */
    if (i > 0 || j > 0) {
	p = &M[i][j];
	if (p->fromi == i) {	/* perform an insert */
	    CalcID (i, j - 1, i != vs->vs_idWindowSize ? InsertsDesired + 1 : 0);
	    InsertsDesired = 0;
	    old = vs->vs_physScreen[j];
	    if (TTinputPending) {	/* merely release line(s) */
		if (old != vs->vs_desiredScreen[j])
		    ReleaseLine (old);
		vs->vs_physScreen[j] = NULL;
		ReleaseLine (vs->vs_desiredScreen[j]);
		vs->vs_desiredScreen[j] = NULL;
		vs->vs_lastRedisplayPaused = TRUE;
	    } else {		/* rewrite */
		UpdateLine ((union line *) NULL, vs->vs_desiredScreen[j], j);
		if (old != vs->vs_desiredScreen[j])
		    ReleaseLine (old);
		vs->vs_physScreen[j] = vs->vs_desiredScreen[j];
		vs->vs_desiredScreen[j] = NULL;
	    }
	} else if (p->fromj == j) {	   /* perform a delete */
	    if (j != vs->vs_idWindowSize) {
		TTtopos (p->fromi + 1, 1);
		TTdellines (i - p->fromi);
	    }
	    CalcID (p->fromi, j, 0);
	} else {
	    old = vs->vs_physScreen[i];
	    /* All following lines inside this 'if' cause the bottom line of
	     * the screen to be redisplayed before any others if it has
	     * changed and would be redrawn in-place.  This is purely for
	     * Emacs; people using this package for other things might want to
	     * lobotomize this section.
	     */
	    if (i == vs->vs_lines && i == j) {
		if (vs->vs_desiredScreen[j] && vs->vs_desiredScreen[j] != old) {
		    UpdateLine (old, vs->vs_desiredScreen[j], j);
		    ReleaseLine (old);
		    vs->vs_physScreen[j] = vs->vs_desiredScreen[j];
		    vs->vs_desiredScreen[j] = NULL;
		}
		else
		    vs->vs_desiredScreen[j] = NULL;
		CalcID (i - 1, j - 1, 0);
	    } else {		/* rewrite */
		if (old == vs->vs_desiredScreen[i])
		    vs->vs_desiredScreen[i] = NULL;
		vs->vs_physScreen[i] = NULL;
		CalcID (i - 1, j - 1, 0);
		if (TTinputPending) {
		    if (vs->vs_physScreen[j] != old)
			ReleaseLine (vs->vs_physScreen[j]);
		    if (vs->vs_desiredScreen[j] != old
			    && vs->vs_desiredScreen[j] != vs->vs_physScreen[j])
			ReleaseLine (vs->vs_desiredScreen[j]);
		    vs->vs_physScreen[j] = old;
		    vs->vs_desiredScreen[j] = NULL;
		    vs->vs_lastRedisplayPaused = TRUE;
		} else {
		    if (vs->vs_desiredScreen[j] || i != j) {
			UpdateLine (old, vs->vs_desiredScreen[j], j);
			if (vs->vs_physScreen[j] != vs->vs_desiredScreen[j])
			    ReleaseLine (vs->vs_physScreen[j]);
			if (old != vs->vs_desiredScreen[j]
				&& old != vs->vs_physScreen[j])
			    ReleaseLine (old);
			vs->vs_physScreen[j] = vs->vs_desiredScreen[j];
			vs->vs_desiredScreen[j] = NULL;
		    } else	/* vs->vs_desiredScreen[j]==0 && i==j */
			vs->vs_physScreen[j] = old;
		}
	    }
	}
    }
    if (InsertsDesired) {
	TTtopos (j + 1, 1);
	TTinslines (InsertsDesired);
    }
}

/* Character ID costs are also precomputed, but are kept in a linear
 * array with the zero point in the middle.  Thus the cost to change 'o'
 * characters to 'n' characters is just
 *
 *	VSdcicCost[n - o + MaxDspColumns]
 *
 * which we can get more simply as DCICcost (n - o).
 * DCICcost returns the cost to insert or delete d characters,
 * as computed by CalcDCIC.
 */   
#define	DCICcost(d)	    (VSdcicCost[(d) + MaxDspColumns])

#if 1			    /* optimize -mg 12-Jun-89 */
#   if COLOR
#	define VSHLmode(on)	if (NLINT) { \
	    DFcurColor = on ? DFhighColor : DFnormalColor; \
	    DFcurStripeColor = on ? DFhighStripeColor : DFblankColor; \
	    TTSetColor (DFcurColor); \
	    TTHLmode (on); \
	} else
#   else
#	define VSHLmode(on)	    TTHLmode (on);
#   endif /* COLOR */

#else
hidden
VSHLmode (on)
boolean on;
{
#if COLOR
    DFcurColor = on ? DFhighColor : DFnormalColor;
    DFcurStripeColor = on ? DFhighStripeColor : DFblankColor;
    TTSetColor (DFcurColor);
#endif
    TTHLmode (on);	/* compatibility; will go away */
}
#endif

/* UpdateLine modifies current screen line 'old' to match desired line 'new',
 * the old line is at position ln.  Each line is scanned and partitioned into
 * 4 regions:
 *
 *	     <osp><----m1-----><-od--><----m2----->
 *    old:    "     Twas brillig and the slithy toves"
 *    new:    "        Twas brillig where a slithy toves"
 *             <-nsp--><----m1-----><-nd--><----m2----->
 *
 *	nsp, osp	- number of leading spaces on each line
 *	m1		- length of leading matching sequence
 *	m2		- length of trailing matching sequence
 *	nd, od		- length of the differing sequences
 */
hidden
UpdateLine (old, new, ln)
register union line *old, *new;
int		     ln;
{
    register char  *op, *np, *ol, *nl;
    int		    osp, nsp, m1, m2, nd, od, t, OldLen;
    boolean	    OldHL, NewHL;
#if KANJI
    register int    kstate = 0;
#endif

#   define col1	    1

    /* If the lines are identical then return. */
    if (old == new)
	return;
    /*
     * Set up local instances of line to play with;
     * if there is no old line a template is used.
     */
    if (old) {
	op = old->l_body;
	ol = &op[old->l_length];
	OldHL = old->l_highlighted;
	OldLen = old->l_length;
    }
    else
	op = "", ol = op, OldHL = FALSE, OldLen = 0;
    if (new) {
	np = new->l_body;
	nl = &np[new->l_length];
	NewHL = new->l_highlighted;
    }
    else
	np = "", nl = np, NewHL = FALSE;
    osp = 0, nsp = 0, m1 = 0, m2 = 0;


#if LINEREDRAWCHEAP
    if (LineRedrawIsCheap) {
	if (new && old && new->l_hash == old->l_hash)
	    goto cleanup;

	VSHLmode (NewHL);

	/* If the highlight mode is going to change then clear the line. */
	if (NewHL != OldHL) {
	    TTtopos (ln, 1);
#	    if HILITEFULLLINE
		TTwipeline (TRUE, VSColumns);	/* TRUE => changing highlight */
#	    else
		TTwipeline (TRUE, OldLen);	/* TRUE => changing highlight */
#	    endif
	    OldLen = 1;
	}
	TTtopos (ln, col1);
	TTINSmode (FALSE);
	nl--;
	TTwritechars (np, nl, OldLen);
	TTwipeline (FALSE, OldLen);
	goto cleanup;
    }
#endif	    /* LINEREDRAWCHEAP */


    /* calculate the magic parameters
     */
    if (NewHL == OldHL) {
	/* Back up over trailing white space. */
	while (*--ol == ' ' && ol >= op)
#if 0
	    --OldLen;
#else
	    /* If line is highlighted, don't ignore the spaces at the end.
	       This should induce TTwipeline to erase the extra highlighted
	       spaces later. */
	    if (!NewHL)
		--OldLen;
#endif
	while (*--nl == ' ' && nl >= np)
	    continue;
	/* Move forward over leading white space. */
	while (*op == ' ' && op <= ol)
	    op++, osp++;
	while (*np == ' ' && np <= nl)
	    np++, nsp++;
	if (!NewHL && ol < op && !TTneedspaces)
	    osp = nsp;

	/* Find matching leading sequence. */
	while (*op == *np && op <= ol && np <= nl) {
#if KANJI
	    if (kstate)
		kstate = 0;
	    else
		kstate = Is2ByteChar(*op);
#endif
	    op++, np++, m1++;
	}
#if KANJI
        if (kstate)
            op--, np--, m1--;
#endif
	if (!NewHL && op > ol && !TTneedspaces)
	    while (*np == ' ' && np <= nl)
		np++, m1++;
	if (m1 == 0 && osp != nsp) {
	    if (osp > nsp)
		op -= osp - nsp, osp = nsp;
	    else
		np -= nsp - osp, nsp = osp;
	}
	/* Find matching trailing sequence. */
	while (*ol == *nl && op <= ol && np <= nl)
	    ol--, nl--, m2++;
    }
    else {
	ol--;
	nl--;
	osp = 0;
	while (*np == ' ' && np < nl)
	    np++, nsp++;
    }
    od = ol - op + 1;
    nd = nl - np + 1;
    /*
     * forget matches which would be expensive to capitalize on
     */
    if (m1 || m2) {
	register fixedpoint c0, c1, c2, c3;

	if (!VSdcicValid)
	    CalcDCIC ();
	c0 = itofixp (nsp + m1 + m2);
	c1 = DCICcost (nsp - osp);
	c3 = DCICcost (nd - od);
	c2 = DCICcost ((nsp + nd) - (osp + od));
	c3 += c1;
	c1 += itofixp (m2);
	c2 += itofixp (m1);
	if (m2 && (c0 < c2 && c0 < c3 || c1 < c2 && c1 < c3)) {
	    /* Cheaper to redraw trailing match than to use it. */
	    nd += m2;
	    od += m2;
	    ol += m2;
	    nl += m2;
	    m2 = 0;
	}
	if (m1 && (c0 < c1 && c0 < c3 || c2 < c1 && c2 < c3)) {
	    /* Cheaper to redraw leading match than to use it. */
	    nd += m1;
	    od += m1;
	    np -= m1;
	    op -= m1;
	    m1 = 0;
	}
    }
#ifdef DisplayDebug
    if (RDdebug && (m1 || m2 || nd || od)) {
	DEBUG8( "%2d nsp=%2d osp=%2d  m1=%2d  nd=%2d od=%2d  m2=%2d\n",
		ln, nsp, osp, m1, nd, od, m2);
    }
#endif
    VSHLmode (NewHL);

    /* If the highlight mode is going to change then clear the line. */
    if (NewHL != OldHL) {
	TTtopos (ln, 1);
#if HILITEFULLLINE
	TTwipeline (TRUE, VSColumns);	/* TRUE => changing highlight */
#else
	TTwipeline (TRUE, OldLen);	/* TRUE => changing highlight */
#endif
	OldLen = 1;
    }
    if (m1 == 0) {
	if (m2 == 0) {
	    if (od == 0 && nd == 0)
		goto cleanup;
	    TTtopos (ln, (t = MIN (nsp, osp)) + col1);
	    TTINSmode (FALSE);
	    if (nsp > osp)
		TTblanks (nsp - osp);
	    TTwritechars (np, nl, OldLen);/* XXX should compare against old */
	    if (nsp + nd < osp + od)
		TTwipeline (FALSE, OldLen);
	}
	else {			/* m1==0 && m2!=0 && (nd!=0 || od!=0) */
	    t = (nsp + nd) - (osp + od);
	    TTtopos (ln, MIN (nsp, osp) + col1);
	    if (nsp > osp)
		np -= nsp - osp;
	    if (t >= 0) {
		if (nl - t >= np)
		    TTINSmode (FALSE), TTwritechars (np,nl-t,OldLen);/* XXX */
		if (t > 0)
		    TTINSmode (TRUE), TTwritechars (nl - t + 1, nl, OldLen);
	    }
	    else {
		TTINSmode (FALSE);
		TTwritechars (np, nl, OldLen);	/* XXX */
		TTdelchars (-t);
	    }
	}
    }
    else {			/* m1!=0 */
	register    lsp = osp;

	if (nsp < osp) {
	    TTtopos (ln, col1);
	    TTdelchars (osp - nsp);
	    OldLen -= osp - nsp;
	    lsp = nsp;
	}
	if (m2 == 0) {
	    if (nd == 0 && od == 0) {
		if (nsp > osp) {
		    TTtopos (ln, col1);
		    TTINSmode (TRUE);
		    TTblanks (nsp - osp);
		}
		goto cleanup;
	    }
	    TTtopos (ln, lsp + m1 + col1);
	    TTINSmode (FALSE);
/*	    if (nsp >= osp)	/* ensure have not done TTdelchars */
/*		TTwritechars (np, nl, OldLen);/* XXX */
/*	    else */
		TTwritechars (np, nl, OldLen);
	    if (nd < od)
		TTwipeline (FALSE, OldLen);
	    if (nsp > osp) {
		TTtopos (ln, col1);
		TTINSmode (TRUE);
		TTblanks (nsp - osp);
	    }
	}
	else {			/* m1!=0 && m2!=0 && (nd!=0 || od!=0) */
	    TTtopos (ln, lsp + m1 + col1);
	    t = nd - od;
	    if (nd > 0 && od > 0) {
		TTINSmode (FALSE);
		TTwritechars (np, np + MIN (nd, od) - 1, OldLen);/* XXX */
	    }
	    if (t < 0)
		TTdelchars (-t);
	    else if (t > 0)
		TTINSmode (TRUE), TTwritechars (np + od, nl, OldLen);
	    if (nsp > osp) {
		TTtopos (ln, col1);
		TTINSmode (TRUE);
		TTblanks (nsp - osp);
	    }
	}
    }
cleanup: 
    if (--VScheckForInput < 0
	    && !ChanCheckCmdPending ((Channel *) curTrm)
	    && (StdOutPend (stdout) > TToutputThreshhold)) {
	TTFlushOutputSlowly ();
	VScheckForInput = TTYbaudRate ? TTYbaudRate / 2400 : 5;
    }
}

/* CalcIDCosts calculates the insert and delete line costs, and fill in the
 * left and and top edges of the M matrix.
 *
 * We keep the ID costs in a precomputed array based on the position at which
 * the I or D is performed.  Also, there are two kinds of ID costs:  the
 * "once-only" and the "repeated".  This is to handle both those terminals
 * that are able to insert N lines at a time (once- only) and those that must
 * repeatedly insert one line.
 *
 * The cost to insert N lines at line L is
 *   	    [TTILov  + (VSLines + 1 - L) * TTILpf] +
 *	N * [TTILnov + (VSLines + 1 - L) * TTILnpf]
 *
 * ILov represents the basic insert line overhead.  ILpf is the padding
 * required to allow the terminal time to move a line:  insertion at line L
 * changes (VSLines + 1 - L) lines.
 *
 * The first bracketed expression above is the overhead; the second is the
 * multiply factor.  Both are dependent only on the position at which the
 * insert is performed.  We store the overhead in VSilCost and the multiply
 * factor in VSilNCost.  Note however that any insertion must include at least
 * one multiply factor.  Rather than compute this as
 * VSilCost[line]+VSilNCost[line], we add VSilNCost into VSilCost.  This is
 * reasonable because of the particular algorithm used in calcM.
 *
 * Deletion is essentially the same as insertion.
 */
hidden
CalcIDCosts ()
{
    register struct Msquare *dp;
    register fixedpoint	    *ip;
    register int	     i;
    register fixedpoint	     ic, dc;
    register VScreen	    *vs = curVScreen;
    
    CalcLID (TTILov, TTILpf, TTILnov, TTILnpf, vs->vs_ilCost, vs->vs_ilNCost);
    CalcLID (TTDLov, TTDLpf, TTDLnov, TTDLnpf, vs->vs_dlCost, vs->vs_dlNCost);
    dc = vs->vs_dlCost[0];
    ic = vs->vs_ilCost[0];
    dp = &M[0][0];
    ip = &vs->vs_ilInit[0];
    dp->cost = 0;
    dp->fromi = -1;
    dp->fromj = -1;
    for (i = 1; i <= vs->vs_lines; i++) {
/*	dp = &M[i][0]; */
	dp += MaxDspLines + 1;
	dp->cost = dc;
	dp->fromi = 0;
	dp->fromj = 0;
	*ip++ = ic;
	M[0][i].fromi = 0;
	M[0][i].fromj = 0;
	dc += vs->vs_dlNCost[0];
	ic += vs->vs_ilNCost[0];
    }
    vs->vs_idValid = TRUE;
}

/* CalcLID calculate the line ID overhead and multiply factor values
 */
hidden
CalcLID (ov1, pf1, ovn, pfn, ov, mf)
int		     ov1, ovn;
double		     pf1, pfn;
register fixedpoint *ov, *mf;
{
    register int i;

    if (ov1 == MissingFeature) {
	for (i = VSLines; --i >= 0;)
	    *ov++ = *mf++ = itofixp (MissingFeature);
    }
    else {
	register fixedpoint fpf1 = fltofixp (pf1),
			    fpfn = fltofixp (pfn);
	register fixedpoint fov1 = itofixp (ov1),
			    fovn = itofixp (ovn);

    /* This could be done without multiplies at all, but what the heck. */
	for (i = VSLines; i > 0; i--)
	    *ov++ = fov1 + i * fpf1 + (*mf++ = fovn + i * fpfn);
    }
}

/* CalcDCIC Character ID costs are also precomputed, but are kept in a linear
 * array with the zero point in the middle.  Thus the cost to change 'o'
 * characters to 'n' characters is just
 *
 *	VSdcicCost[n - o + MaxDspColumns]
 *
 * which we can get more simply as DCICcost (n - o).
 */
hidden
CalcDCIC ()
{
    register int i;
    register fixedpoint *p, c, fmf;

    /* Delete costs are at negative offsets */
    p = &DCICcost (0);
    if (TTDCov == MissingFeature) {
	for (i = VSColumns; --i >= 0;)
	    *--p = itofixp (MissingFeature);
    } else {
	c = itofixp (TTDCov);
	fmf = fltofixp (TTDCmf);
	for (i = VSColumns; --i >= 0;)
	    *--p = (c += fmf);
    }

    /* Doing nothing is free */
    p = &DCICcost (0);
    *p++ = itofixp (0);

    /* Insert costs are at positive offsets */
    if (TTICov == MissingFeature) {
	for (i = VSColumns; --i >= 0;)
	    *p++ = itofixp (MissingFeature);
    } else {
	c = itofixp (TTICov);
	fmf = fltofixp (TTICmf);
	for (i = VSColumns; --i >= 0;)
	    *p++ = (c += fmf);
    }

    VSdcicValid = TRUE;

#ifdef DisplayDebug
    if (RDdebug >= 2)
	PrintDCICCosts ();
#endif
}

/***********************************************************************\
* 								        *
* 		    externally callable functions		        *
* 								        *
\***********************************************************************/

/* VSSetRestCursor sets the position at which the cursor will be left in
 * between display updates.
 */
visible
VSSetRestCursor (row, col)
{
    VScursX = col;
    VScursY = row;
}


/* VSmove positions the cursor at the position (row,col) in the virtual
 * screen.  If row is zero, stays on the current line.
 */
visible
VSmove (row, col)
register int row, col;
{
    register union line *p;
    register int   n;
    register VScreen *vs = curVScreen;

    if (vs->vs_currentLine > 0) {
	p = vs->vs_desiredScreen[vs->vs_currentLine];
	n = vs->vs_columns - vs->vs_left;
	if (p->l_length <= n)
	    p->l_length = vs->vs_left > 0 ? n : vs->vs_columns;
    }
    if (row == 0)
	row = vs->vs_currentLine;	/* stay on current line */
    /* If the row is not there then allocate space for it. */
    if ((p = vs->vs_desiredScreen[row]) == NULL) {
	vs->vs_desiredScreen[row] = p = NewLine ();

	/* If no memory available for line, return without doing anything.
	 */
	if (p == NULL) {
	    vs->vs_currentLine = 0;
	    return;
	}
    }
    
    p->l_hash = 0;

    /* Limit our attention to what will actually show
     * on the screen (thus also avoiding buffer overruns).
     */
    if (col > vs->vs_columns)
	col = vs->vs_columns;
    col--;			/* make it 0 origin */
    while (p->l_length < col)
	p->l_body[p->l_length++] = ' ';
#if KANJI
    {
	register int	i = 0;
	register char	*s = p->l_body;

	while (i < col) {
	    if (IsKanji(CharMask(s[i])))
		i++;
	    i++;
	}
	if (i > col)
	    s[col - 1] = ' ';
    }
#endif
    vs->vs_currentLine = row;
    vs->vs_left = vs->vs_columns - col;
    vs->vs_cursor = &p->l_body[col];
}


/* VSrefresh updates the physical screen, assuming that it looks like
 * VSPhysScreen, and makes it look like the VSdesiredScreen.  hard is set iff
 * the view manager thinks we should use calcM.  If copy is true then after
 * calling VSrefresh, VSdesiredScreen will be unchanged, otherwise it
 * will be blank.
 */
visible
VSrefresh (hard)
register boolean hard;
{
    register int    n, c;
    register VScreen *vs = curVScreen;

    if (DisableAllDisplay)
	return;

    /*
     * Wrap up incomplete state left over from
     * the last virtual screen building operation.
     */
    if (vs->vs_currentLine > 0
	    && vs->vs_desiredScreen[vs->vs_currentLine]->l_length < VSCurrentColumn (vs))
	vs->vs_desiredScreen[vs->vs_currentLine]->l_length
			    = MIN(VSCurrentColumn (vs) - 1, vs->vs_columns);
    vs->vs_currentLine = 0;

    vs->vs_checkForInput = TTYbaudRate / 2400;
    if (DFscreenGarbaged) {
#if COLOR
 	TTSetColor (DFblankColor);
#endif
	TTreset ();
	DFscreenGarbaged = FALSE;
	hard = FALSE;
	for (n = 1; n <= vs->vs_lines; n++) {
	    ReleaseLine (vs->vs_physScreen[n]);
	    vs->vs_physScreen[n] = 0;
	}
    }

    TTUpdateBegin ();

    /* if no line I/D, don't use calcM */
    if (TTILov == MissingFeature && TTDLov == MissingFeature)
	hard = FALSE;
    if (hard) {			/* Might want to use I/D line */
	for (n = 1; n <= vs->vs_lines; n++) {
	    if (vs->vs_desiredScreen[n] == NULL)
		vs->vs_desiredScreen[n] = vs->vs_physScreen[n];
	    else
		hashline (vs->vs_desiredScreen[n]);
	    hashline (vs->vs_physScreen[n]);
	}

#define eq(p,d) (p == d || (p && p->l_hash == d->l_hash))
#define ne(p,d) (p != d && p && p->l_hash != d->l_hash)

	/*
	 * Make sure enough lines are to be changed to make it
	 * worth our while to do line insertions and deletions.
	 * We fall back to a brute force update for under two
	 * lines to be changed.
	 */
	c = 0;
	for (n = vs->vs_lines; n >= 1 && c <= 1; n--)
	    if (ne (vs->vs_physScreen[n], vs->vs_desiredScreen[n]))
		c++;		/* ...but only if */
	if (c <= 1)		/* ...at least 2 lines changed */
	    hard = FALSE;
	else {
	    /* Reduce the area of the screen to be affected by the redisplay
	     * operations as much as possible by moving the bottom of the
	     * scrolling region up over unchanged lines.
	     */
	    n = vs->vs_lines;
	    while (n >= 1 && eq (vs->vs_physScreen[n], vs->vs_desiredScreen[n]))
		n--;
	    if (TTSetScrollRegion (n) != SUCCEED)
		n = vs->vs_lines;
	    vs->vs_idWindowSize = n;

	    /* Figure out how best to update and do it.
	     */
	    calcM ();
	    CalcID (vs->vs_lines, vs->vs_lines, 0);
	}
#undef eq
#undef ne
    }
    if (!hard) {
	/* Brute force, fast update (no line I/D) */
	for (n = 1; n <= vs->vs_lines; n++) {
	    register union line *ds;
	    
	    if (ds = vs->vs_desiredScreen[n]) {
		register union line *ps = vs->vs_physScreen[n];

		if (TTinputPending) {
		    if (ps != ds)
			ReleaseLine (ds);
		    vs->vs_desiredScreen[n] = NULL;
		    vs->vs_lastRedisplayPaused = TRUE;
		    continue;
		} else {
		    UpdateLine (ps, ds, n);
		    if (ps != ds)
			ReleaseLine (ps);
		    vs->vs_physScreen[n] = ds;
		    vs->vs_desiredScreen[n] = NULL;
		}
	    }
	}
    }
    VSHLmode (FALSE);
    if (!TTinputPending)
	TTtopos (vs->vs_cursY, MAX (MIN (vs->vs_cursX, vs->vs_columns), 1));
    TTUpdateEnd ();
    TTFlushOutput ();
}

/* VSRepairScreen redraws the given rectangular region from scratch.  This is
 * called by the event dispatcher upon receiving an EC_RepairDamage event
 * reporting that some region of the screen has been damaged.
 */
/*ARGSUSED*/
visible
VSRepairScreen (srow,scol, erow,ecol)
{
    register int ln;

    if (DFscreenGarbaged)
	return;

    if (erow < srow || ecol < scol)
	return;					/* vacuous */

    if (srow < 1) srow = 1;			/* erroneous */
    if (srow > MaxDspLines) srow = MaxDspLines;
    if (erow < 1) erow = 1;
    if (erow > MaxDspLines) erow = MaxDspLines;
    if (scol < 1) scol = 1;
    if (ecol < 1) scol = 1;

    TTUpdateBegin ();
    for (ln = srow; ln <= erow; ln++) {
	register union line *l = VSphysScreen[ln];

	if (!l)
	    continue;

	VSHLmode (l->l_highlighted);
	TTtopos (ln, scol);
	TTwipeline (TRUE, ecol-scol);	/* TRUE => changing highlight */
	TTINSmode (0);

	if (scol <= l->l_length) {
	    TTtopos (ln, scol);
	    TTwritechars (l->l_body + scol - 1,
			  l->l_body + MIN(ecol,l->l_length) - 1,
			  0);
	}
    }

    VSHLmode (FALSE);
    if (!TTinputPending)
	TTtopos (VScursY, MAX (MIN (VScursX, VSColumns), 1));
    TTUpdateEnd ();
}

/* VSGetLineWidths writes into the given string a list of space-separated
 * decimal numbers that give the widths of the lines between and including the
 * two given limits.  The top line is counted as 1.
 */
visible
VSGetLineWidths (s, srow, erow)
register char *s;
int srow;	/* first row */
int erow;	/* last row */
{
    int ln;

    for (ln = srow; ln <= erow; ln++) {
	register union line *l = VSphysScreen[ln];

	Sprintf (s, "%d ", l ? l->l_length + 1 : 0);
	while (*++s)
	    continue;
    }
}

/* PhysScreenAt returns the string of bytes that comprises the glyph that now
 * appears at the given position on the physical screen.  It returns FAIL with
 * a string containing a single space character if there is no glyph at that
 * position, or SUCCEED otherwise.
 */
visible success
PhysScreenAt (str, strl, x, y)
char *str;
int *strl;
int x, y;
{
    *strl = 1;
    str[0] = ' ';

    if (VSphysScreen[y] && x <= VSphysScreen[y]->l_length) {
	register unsigned char c = VSphysScreen[y]->l_body[x-1];

	str[0] = c;
#if KANJI
	if (Is2ByteChar(c)) {
	    if (x >= VSphysScreen[y]->l_length)
		return (FAIL);
	    str[1] = VSphysScreen[y]->l_body[x];
	    *strl = 2;
	}
#endif
	return (SUCCEED);
    }
    return (FAIL);
}

/* PostVScreenSize is called by the frame class that uses it (TextFrame).
 * when the frame client canvas changes size.
 */
visible
PostVScreenSize (newwidth, newheight)
register int newwidth, newheight;
{
    if (newheight && newheight != VSLines) {
	VSLines = newheight;
	VSidValid = FALSE;
	(void) TTSetScrollRegion (VSLines);
    }

    if (newwidth && newwidth != VSColumns) {
	VSColumns = newwidth;
	VSdcicValid = FALSE;
    }
}



/*******************************************************************\
* 								    *
* 		Initialization code,  called at startup		    *
* 								    *
\*******************************************************************/


/* SymsOfVScreen is called exactly once for each fresh (non-dumped) session
 * and is intended to define externally accessible symbol names.
 * InitVScreen is called once at startup for each session, including dumped
 * ones.
 */
visible
SymsOfVScreen ()
{
#if LINEREDRAWCHEAP
    LineRedrawIsCheap = FALSE;
    DefIntVar ("line-redraw-is-cheap",	    &LineRedrawIsCheap);
#endif

#ifdef DisplayDebug
    DefIntVar ("IDdebug", &IDdebug);
    DefIntVar ("RDdebug", &RDdebug);
#endif
}


/* alloc mallocs a block of memory large enough to hold n objects of the type
 * pointed at by p, and sets p to point at it.  The block is set to all zeros.
 * This is used only in InitVScreen.
 */
#define alloc(p,type,n) \
	DoMalloc ((p), type, (n) * sizeof *(p), \
		  return (FAIL), "display:InitVScreen"); \
	Bzero ((p), (unsigned) (n) * sizeof *(p)); \

visible VScreen  *curVScreen;

/* NewVScreen creates a new VScreen object and returns a pointer to it.
 * Returns NULL if the object could not be created.
 */
visible VScreen *
NewVScreen (fi)
int fi;		    /* Frame index of frame in which this vscreen lies */
{
    register VScreen *vs;
    TextFrame *tf = textFrames[fi];

    DoMalloc (vs, (VScreen *), sizeof (VScreen), return (NULL),
	      "NewVScreen");

    curVScreen = vs;

    vs->vs_cursX	= 1;	/* X and Y coordinates of the cursor */
    vs->vs_cursY	= 1;	/* between updates. */
    vs->vs_currentLine  = 0;	/* current line for writing to the virtual
				 * screen.
				 */
    vs->vs_left		= -1;	/* number of columns left on the current line
				 * of the virtual screen.
				 */
    vs->vs_idValid	= 0;
    vs->vs_dcicValid    = 0;
								      
    vs->vs_lines	= tf->tf_lines;	    /* take up the whole text frame */
    vs->vs_columns	= tf->tf_columns;

    vs->vs_freeLines	= NULL;	    /* free space list */
    vs->vs_linesAllocated = 0;	    /* number of lines allocated */

    /* user-settable option variables
     */
    TTinverseVideo	= 0;
    TTuseInsDelLineChar = TRUE;
    TTvisibleBell	= 0;


#if MALLOC_SCREEN_IMAGES
    alloc (vs->vs_physScreen, (union line **), (MaxDspLines+1));
    alloc (vs->vs_desiredScreen, (union line **), (MaxDspLines+1));
#else
    Bzero (vs->vs_physScreen, (MaxDspLines+1) * sizeof (union line *));
    Bzero (vs->vs_desiredScreen, (MaxDspLines+1) * sizeof (union line *));
#endif
#if MALLOC_COST_ARRAYS
    alloc (vs->vs_ilCost, (fixedpoint *), (MaxDspLines + 1));
    alloc (vs->vs_dlCost, (fixedpoint *), (MaxDspLines + 1));
    alloc (vs->vs_ilNCost, (fixedpoint *), (MaxDspLines + 1));
    alloc (vs->vs_dlNCost, (fixedpoint *), (MaxDspLines + 1));
    alloc (vs->vs_dcicCost, (fixedpoint *), (1 + 2 * MaxDspColumns));
    alloc (ILinit, (fixedpoint *), (MaxDspLines + 1));

    DoMalloc (M, (struct Msquare (*)[MaxDspLines+1]),
    	      ((MaxDspLines+1) * (MaxDspLines+1)) * sizeof (struct Msquare),
	      return (FAIL), "display:InitVScreen");
    Bzero (M, ((MaxDspLines+1) * (MaxDspLines+1)) * sizeof (struct Msquare));
#endif

    return (curVScreen);
}

/* DestroyVScreen frees the storage associated with the given VScreen.
 * This assumes that SuspendVScreen (QuitVScreen?) has already been called.
 */
visible
DestroyVScreen (vs)
VScreen *vs;
{
    DoFree (vs, "DestroyVScreen");
}

/* If given a NULL argument, SwitchVScreen makes no VScreen be current.
 */
visible
SwitchVScreen (vs)
VScreen *vs;
{
    curVScreen	= vs;
}


SuspendVScreen (vs)
VScreen *vs;
{
#ifdef lint
    vs = vs;
#endif
}

ResumeVScreen (vs)
VScreen *vs;
{
#ifdef lint
    vs = vs;
#endif
}

/***********************************************************\
* 							    *
* 		    Debugging code			    *
* 							    *
\***********************************************************/


#ifdef DisplayDebug
hidden
PrintIDCosts ()
{
    register int i;

    DEBUG ("\nVSilCost:\n");
    for (i = 0; i < VSLines; i++)
	DEBUG1 ("%2.2f ", fixptofl (VSilCost[i]));
    DEBUG ("\nVSdlCost:\n");
    for (i = 0; i < VSLines; i++)
	DEBUG2 ("%2.2f ", fixptofl (VSdlCost[i]));
    DEBUG ("\nVSilNCost:\n");
    for (i = 0; i < VSLines; i++)
	DEBUG2 ("%2.2f ", fixptofl (VSilNCost[i]));
    DEBUG ("\nVSdlNCost:\n");
    for (i = 0; i < VSLines; i++)
	DEBUG2 ("%2.2f ", fixptofl (VSdlNCost[i]));
    DEBUG ("\nILinit:\n");
    for (i = 0; i < VSLines; i++)
	DEBUG2 ("%2.2f ", fixptofl (ILinit[i]));
    DEBUG ("\n");
}

hidden
PrintDCICCosts ()
{
    register int i;

    DEBUG ("\nDCcost:\n");
    for (i = 1; i <= VSColumns; i++)
	DEBUG2 ("%2.2f ", fixptofl (DCICcost (-i)));
    DEBUG ("\nICcost:\n");
    for (i = 1; i <= VSColumns; i++)
	DEBUG2 ("%2.2f ", fixptofl (DCICcost(i)));
    DEBUG ("\n");
}

hidden
PrintM ()
{
    register    i,
                j;
    register struct Msquare *p;

    DEBUG ("\nM:\n");
    for (i = 0; i <= VSidWindowSize; i++) {
	p = &M[i][0];
	for (j = 0; j <= VSidWindowSize; j++) {
	    DEBUG5 ("%5.2f(%d,%d)%c", fixptofl (p->cost),
		    p->fromi, p->fromj,
		    p->fromi == i ? '<' : p->fromj == j ? '^' : '\\');
	    p++;
	}
	DEBUG ("\n");
    }
}
#endif	    /* DisplayDebug */

