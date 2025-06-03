/* D.term/cm.c	    cursor motion optimization subroutines
 *
 * Special version for Emacs.  This file is used by terminal drivers,
 * but not by any other Emacs modules. 
 */

#include "config.h"
#include "defs.h"

/*#define DEBUGSTDERR	TRUE	    /* uncomment to enable debug logging */
#include "debuglog.h"

#include "stringdefs.h"
#include "Trm.h"
#include "cm.h"


hidden int cost;		/* sums up costs */

/* EncNULevalcost increments the variable cost by the cost of sending the
 * character c, taking into account the encoded NUL characters.  In order to
 * accomodate binary cursor motion on certain terminals, the NUL character
 * '\0' is put into the string by "character stuffing" using 4 as the magic
 * escape code.  (0 breaks the termcap routines since that is their
 * end-of-string marker.)  The EncNULevalcost and EncNULput routines decode
 * these.
 */
hidden
EncNULevalcost (c)
char c;
{
    static boolean esc;

    if (esc) {
	esc = FALSE;
	return;
    }
    if (c == 4)
	esc = TRUE;
    cost++;
}

hidden
EncNULput (c)
char c;
{
    static boolean esc;

    if (esc) {
	esc = FALSE;
	if (c == 9)
	    c = '\0';
	TTputc (c);
	return;
    }
    if (c == 4) {
	esc = TRUE;
    }
    else
	TTputc (c);
}

/* evalcost increments the variable cost by the cost of sending the character
 * c, without accounting for encoded NUL characters.
 */
/*ARGSUSED*/
hidden
evalcost (c)
char c;
{
    cost++;
}


/* NEXT TWO ARE DONE WITH MACROS */
#if 0
/* at assumes the cursor is at row row, column col.  Normally used only after
 * clearing the screen, when the cursor is at (0, 0), but what the heck, let's
 * let the guy put it anywhere.
 */
hidden
at (row, col)
{
    TTcurY = row;
    TTcurX = col;
}

/* addcol adds n columns to the current cursor position.
 */
hidden
addcol (n)
{
    TTcurX += n;

    /* If cursor hit edge of screen, what happened?
     * N.B.: DO NOT!! write past edge of screen.  If you do, you
     * deserve what you get.  Furthermore, on terminals with
     * autowrap (but not magicwrap), don't write in the last column
     * of the last line.
     */
    if (TTcurX == TTColumns) {
	/*
	 * Well, if magicwrap, still there, past the edge of the
	 * screen (!).  If autowrap, on the col 0 of the next line.
	 * Otherwise on last column.
	 */

	if (MagicWrap)
	    ;			/* "limbo" */
	else if (auto_right_margin) {
	    TTcurX = 0;
	    TTcurY++;		/* Beware end of screen! */
	}
	else
	    TTcurX--;
    }
}
#endif

/* DflCMCostInit (re)initializes the cost_* factors.
 */
visible
DflCMCostInit ()
{
    char *p;

#define	COST(x,e)	(x ? (cost = 0, TTtputs (x, 1, e), cost) : BIG)

    cost_up =		COST (cursor_up, evalcost);
    cost_down =		COST (cursor_down, evalcost);
    cost_left =		COST (cursor_left, evalcost);
    cost_right =	COST (cursor_right, evalcost);
    cost_home =		COST (cursor_home, evalcost);
    cost_cr =		COST (carriage_return, evalcost);
    cost_nel =		COST (newline, evalcost);
    cost_ll =		COST (cursor_to_ll, evalcost);
    if (init_tabs > 0) {
	cost_tab = COST (tab, evalcost);
	cost_btab = COST (back_tab, evalcost);
    }
    else cost_tab = cost_btab = BIG;

    /* These last three are actually minimum costs.  When (if) they are
     * candidates for the least-cost motion, the real cost is computed.
     * (Note that "0" is assumed to generate the minimum cost.
     * While this is not necessarily true, I have yet to see a terminal
     * for which is not; all the terminals that have variable-cost
     * cursor motion seem to take straight numeric values.  --ACT)
     */
    p = TTtgoto (cursor_address, 0, 0);
    cost_abs_cm =  COST (p, EncNULevalcost);
    p = TTtgoto (column_address, 0, 0);
    cost_hor_cm = COST (p, EncNULevalcost);
    p = TTtgoto (row_address, 0, 0);
    cost_ver_cm = COST (p, EncNULevalcost);

#undef	COST
}

/* calccost calculates the cost to move from (srcy, srcx) to (dsty, dstx)
 * using up and down, and left and right, motions, and tabs.  If doit is set
 * actually perform the motion.  This is used only by DflCMGoto in this module.
 */
hidden
calccost (srcy, srcx, dsty, dstx, doit)
{
    register int    deltay,
                    deltax,
                    c,
                    totalcost;
    int     ntabs,
            n2tabs,
            tabx,
            tab2x,
            tabcost;
    register char  *p;

    totalcost = 0;
    if ((deltay = dsty - srcy) == 0)
	goto x;
    if (deltay < 0)
	p = cursor_up, c = cost_up, deltay = -deltay;
    else
	p = cursor_down, c = cost_down;
    if (c == BIG) {		/* caint get thar from here */
	if (doit)
	    TTputstring ("OOPS");
	return c;
    }
    totalcost = c * deltay;
    if (doit)
	while (--deltay >= 0)
	    TTmtputs (p, 1);
x: 
    if ((deltax = dstx - srcx) == 0)
	goto done;
    if (deltax < 0) {
	p = cursor_left, c = cost_left, deltax = -deltax;
	goto dodelta;		/* skip all the tab junk */
    }
    /* Tabs (the toughie) */
    if (cost_tab >= BIG || !TTuseTabs)
	goto olddelta;		/* forget it! */

    /* ntabs is # tabs towards but not past dstx; n2tabs is one more
     * (ie past dstx), but this is only valid if that is not past the
     * right edge of the screen.  We can check that at the same time
     * as we figure out where we would be if we use the tabs (which
     * we will put into tabx (for ntabs) and tab2x (for n2tabs)).
     */
    ntabs = deltax / init_tabs;
    n2tabs = ntabs + 1;
    tabx = (srcx / init_tabs + ntabs) * init_tabs;
    tab2x = tabx + init_tabs;

    if (tab2x >= TTColumns)	/* too far (past edge) */
	n2tabs = 0;

    /* Now set tabcost to the cost for using ntabs, and c to the cost
     * for using n2tabs, then pick the minimum.
     */
		/* cost for ntabs     +    cost for right motion */
    tabcost = ntabs ? ntabs * cost_tab + (dstx - tabx) * cost_right : BIG;

		/* cost for n2tabs    +    cost for left motion */
    c = n2tabs  ?    n2tabs * cost_tab + (tab2x - dstx) * cost_left : BIG;

    if (c < tabcost)		/* then cheaper to overshoot & back up */
	ntabs = n2tabs, tabcost = c, tabx = tab2x;

    if (tabcost >= BIG)		/* caint use tabs */
	goto newdelta;

    /* See if tabcost is less than just moving right
     */
    if (tabcost < (deltax * cost_right)) {
	totalcost += tabcost;	/* use the tabs */
	if (doit)
	    while (--ntabs >= 0)
		TTmtputs (tab, 1);
	srcx = tabx;
    }

    /* Now we might as well just recompute the delta.
     */
newdelta: 
    if ((deltax = dstx - srcx) == 0)
	goto done;
olddelta: 
    if (deltax > 0)
	p = cursor_right, c = cost_right;
    else
	p = cursor_left, c = cost_left, deltax = -deltax;

dodelta: 
    if (c == BIG) {		/* caint get thar from here */
	if (doit)
	    TTputstring ("OOPS");
	return c;
    }
    totalcost += c * deltax;
    if (doit)
	while (--deltax >= 0)
	    TTmtputs (p, 1);
done: 
    return totalcost;
}

#define	USEREL	0
#define	USEHOME	1
#define	USELL	2
#define	USECR	3

visible
DflCMGoto (row, col)
{
    int     homecost,
            crcost,
            llcost,
            relcost,
            directcost;
    int     use;
    char   *p,
           *dcm;

    /* First the degenerate case */
    if (row == TTcurY && col == TTcurX)/* already there */
	return;
    /* 
     * Pick least-cost motions
     */
    relcost = calccost (TTcurY, TTcurX, row, col, 0);
    use = USEREL;
    if ((homecost = cost_home) < BIG)
	homecost += calccost (0, 0, row, col, 0);
    if (homecost < relcost)
	relcost = homecost, use = USEHOME;
    if ((llcost = cost_ll) < BIG)
	llcost += calccost (TTLines - 1, 0, row, col, 0);
    if (llcost < relcost)
	relcost = llcost, use = USELL;
    if ((crcost = cost_cr) < BIG) {
	if (cr_does_nl > 0)
	    if (TTcurY + 1 >= TTLines)
		crcost = BIG;
	    else
		crcost += calccost (TTcurY + 1, 0, row, col, 0);
	else
	    crcost += calccost (TTcurY, 0, row, col, 0);
    }
    if (crcost < relcost)
	relcost = crcost, use = USECR;
    directcost = cost_abs_cm, dcm = cursor_address;
    if (row == TTcurY && cost_hor_cm < BIG)
	directcost = cost_hor_cm, dcm = column_address;
    else if (col == TTcurX && cost_ver_cm < BIG)
	directcost = cost_ver_cm, dcm = row_address;
    /* 
     * In the following comparison, the = in <= is because when the costs
     * are the same, it looks nicer (I think) to move directly there.
     */
    if (directcost <= relcost) {
	/* compute REAL direct cost */
	cost = 0;
	p = dcm == column_address ? TTtgoto (dcm, row, col) :
				 TTtgoto (dcm, col, row);
	TTtputs (p, 1, EncNULevalcost);
	if (cost <= relcost) {	/* really is cheaper */
	    TTtputs (p, 1, EncNULput);
	    TTcurY = row, TTcurX = col;
	    return;
	}
    }
    switch (use) {
	case USEHOME: 
	    TTmtputs (cursor_home, 1);
	    TTcurY = 0, TTcurX = 0;
	    break;
	case USELL: 
	    TTmtputs (cursor_to_ll, 1);
	    TTcurY = TTLines - 1, TTcurX = 0;
	    break;
	case USECR: 
	    TTmtputs (carriage_return, 1);
	    if (cr_does_nl > 0)
		TTcurY++;
	    TTcurX = 0;
	    break;
    }
    (void) calccost (TTcurY, TTcurX, row, col, 1);
    TTcurY = row, TTcurX = col;
}

#define DbgLine(rpt)   DEBUG2 ("cm: %s\r\n", rpt)

/* InitCursorMotion is invoked by the terminal driver when the terminal
 * is created.  It initializes the package for this
 * character grid screen.  Returns SUCCEED if cursor motion will work on this
 * screen, or FAIL if it will not.
 */
visible
InitCursorMotion ()
{

    /* Check that we know the size of the screen.... */
    if (TTLines <= 0 || TTColumns <= 0) {
	DbgLine ("failed, I don't know the screen size");
	return (FAIL);
    }
    if (cursor_address && !dont_send) {
	return (SUCCEED);
    }

    /* Require up and left, and, if no absolute, down and right */
    if (!cursor_up || !cursor_left) {
	DbgLine ("failed, term lacks cursor up or cursor left");
	return (FAIL);
    }

    if (!cursor_address && (!cursor_down || !cursor_right)) {
	DbgLine ("failed, term lacks abs. cursor addr. and down or right");
	return (FAIL);
    }
    return (SUCCEED);
}

/* TTtgoto is similar to the standard termcap tgoto, which is also provided by
 * terminfo.  It accepts a cursor-addressing string template, as given by the
 * cm capability, and a column and row (zero-origin).  It returns a string
 * that, when sent to the terminal via tputs (or titputs), will move the
 * cursor to the given row and column.  The bsd version of this function (the
 * first one here) doesn't interpret terminfo strings properly, so under
 * terminfo we have to use an alternative definition (the second one).  The
 * real solution might be to make the first definition of cmtgoto understand
 * terminfo escape sequences.
 */

#if !TERMINFO
/* This version of Dfltgoto tries to interpret all the escape sequences in
 * the string itself.  This is a lot like the standard tgoto routine except
 * that it knows:
 *
 *	%m   - for NIH 7000 terminals.  (We had someone using one.)
 *	%<xy - if value < x add y
 *	Magic cm stuff for faking a NUL (and ^D...)
 */
visible char *
Dfltgoto (CM, col, line)
char	*CM;
int	col, line;
{
    static char cmbuf[100],
                add[100];
    register char  *cp,
                   *op;
    register int    c;
    int     val,
            toggle;

    if ((cp = CM) == 0)
	return 0;
    op = cmbuf;
    val = line;
    toggle = 0;
    *add = 0;
    *op = 0;
    while (c = *cp++) {
	if (c != '%') {
	    *op++ = c;
	    continue;
	}
	switch (c = *cp++) {
	    case 0: 
		cp--;
		break;
	    case 'm': 
		col ^= 0177;
		line ^= 0177;
		goto setval;
	    case 'n': 
		col ^= 0140;
		line ^= 0140;
		goto setval;
	    case 'd': 
		if (val < 10)
		    goto onedigit;
		if (val < 100)
		    goto twodigit;
	    case '3': 
		*op++ = (val / 100) + '0';
		val %= 100;
	    case '2': 
twodigit: 
		*op++ = (val / 10) + '0';
onedigit: 
		*op++ = (val % 10) + '0';
swap: 
		toggle = 1 - toggle;
setval: 
		val = toggle ? col : line;
		continue;
	    case '>': 
		if (val > *cp++)
		    val += *cp++;
		else
		    cp++;
		continue;
	    case '<':
		if (val < *cp++)
		    val += *cp++;
		else
		    cp++;
		continue;
	    case '+': 
		val += *cp++;
	    case '.': 
	use: 
		if (dont_send) {
		    while (val == 0 || (index (dont_send, val) != NULL)) {
#if MACH_APOLLO
			if (toggle) 
			    Strcat (add, cursor_left);
			else
			    Strcat (add, cursor_up);
#else
			Strcat (add, toggle ? cursor_left : cursor_up);
#endif
			++val;
		    }
		}
		if (val == 0) {
		    *op++ = 4;
		    *op++ = 9;	/* 4 and 9 are "magic" */
		}
		else if (val == 4) {
		    *op++ = 4;
		    *op++ = 4;	/* another magic combo */
		}
		else
		    *op++ = val;
		goto swap;
	    case 'r': 
		toggle = 1;
		goto setval;
	    case 'i': 
		++col, ++line, ++val;
		continue;
	    case '%': 
		*op++ = c;
		continue;
	    case 'B': 
		val = ((val / 10) << 4) + val % 10;
		continue;
	    case 'D': 
		val = val - 2 * (val % 16);
		continue;
	    default: 
		val += c;
		goto use;
	}
    }
    cp = add;
    while (*cp)
	*op++ = *cp++;
    *op = 0;
    return cmbuf;
}
#else

/* TCtoTI_parms accepts a string with embedded termcap-style parameters, and
 * returns a pointer to a static string with equivalent terminfo parameters
 */
hidden char *
TCtoTI_params (src)
char *src;
{
    static char buf[128]; 
    register char c, *t = buf;
    int parm = '1';			    /* terminfo parameter number */

    while (c = (*t++ = *src++)) {	    /* convert escape sequences */
	if (c == '%') {
	    switch (c = *src++) {
		case 'd':
		    *t++ = 'p';
		    *t++ = parm++;
		    *t++ = '%';
		/* intentional fall-through */
		default:
		    *t++ = c;
	    }
	}
    }
    return (buf);
}

/* This titgoto is used under TERMINFO.  It doesn't try to handle all escape
 * sequences itself, as does the termcap version (above).  It tries to convert
 * the termcap-style cursor addressing string into something that terminfo can
 * understand, and then passes it to terminfo's own tgoto.
 */
visible char *
titgoto (CM, col, line)
register char	*CM;
int		 col, line;
{
    extern char *tgoto ();
    if (CM == NULL)
	return (NULL);
    return (tgoto (TCtoTI_params (CM), col, line));
}

#include <ctype.h>	/* isdigit */

/* titputs calls the terminfo function tputs after translating termcap leading
 * padding specification to equivalent terminfo embedded padding
 * specifications.  Termcap gives padding as a leading integer possibly
 * followed by '*', whereas terminfo gives it as an integer (also with
 * optional '*') enclosed in $<...>  anywhere in the string.
 */
visible
titputs (s, affcnt, put)
register char *s;
int affcnt;
int (*put) ();
{
    if (isdigit(*s)) {			    /* convert leading padding */
	char buf[128];
	register char *t = &buf[2];

	buf[0] = '$'; buf[1] = '<';
	while (isdigit(*s) || *s == '*')
		*t++ = *s++;
	*t++ = '>';
	while (*t++ = *s++)
	    continue;
        s = buf;
    } 
    tputs (s, affcnt, put);
}
#endif /* TERMINFO */
