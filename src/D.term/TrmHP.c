/* TrmHP.c	Terminal control module for HP terminals
 *
 *	    Copyright (c) Chris Torek @ University of Maryland
 *
 * This driver is used by many different HP terminals.  It examines the
 * terminal type name to decide how big the screen should be, etc.  The
 * terminals it explicitly supports are:
 *
 *	HP26xx 
 *	HP9837
 *
 * Note: this driver assumes that highlighting is done entire lines at a
 * time.
 *
 * HISTORY
 * {1}	2-Jun-86	mg  (Mike Gallaher @ Unipress Software)
 *	allow for other screen sizes besides 24 x 80, added resize
 */

#include <stdio.h>
#include "config.h"
#include "defs.h"
#include "Trm.h"
#include "cm.h"

#define ILpad	2000L		/* 2ms */
#define DLpad	2000L		/* 2ms */
#define ICpad	3000L		/* 3ms */
#define DCpad	4000L		/* 4ms */

#define MAXROWS 80		/* max rows on screen {1} */

hidden int Text[MAXROWS], MayBeJunkBelow;

hidden
INSmode (new)
IDmode new;
{
	TTdesInsMode = new;
}

hidden
HLmode (new)
{
	TTdesHL = new;
}

/* The HP terminal has a number of oddities: highlight is weird; it runs
   less than 9600 baud when overwriting text; and (sigh) the cursor wraps.
   These macros are mostly to get around these limitations. */

/* Must do all highlighting at column 0. */
#define SetHL()		if (TTdesHL != TThlByRow[TTcurY]) {		\
				TTputstring (TTdesHL?"\033&dB":"\033&d@");\
				TThlByRow[TTcurY] = TTdesHL;		\
			} else

/* Distressingly normal! */
#define SetIns()	if (TTdesInsMode != TTcurInsMode) { 		\
				TTputc (033); 				\
				TTputc (TTdesInsMode==m_insert?'Q':'R'); \
				TTcurInsMode = TTdesInsMode;		\
			} else

/* When overwriting text, must pad */
#ifndef MIN
#   define	MIN(a,b) ((a)<(b)?(a):(b))  /* defined in defs.h */
#endif
#define	PadText(n)	if (TTdesInsMode==m_overwrite&&TTcurX<=Text[TTcurY]){	\
				register zz = Text[TTcurY] - TTcurX;	\
				pad (MIN (zz, n), 1000L);		\
			} else

#define	SetText()	if (TTcurX > Text[TTcurY])				\
				Text[TTcurY] = TTcurX;			\
			else

/* Cursor wrap from last line?  Must un-scroll */
#define	FixCurs()	if (TTcurY >= TTLines) {			\
				TTputstring ("\033H");			\
				TTcurY = 0;				\
			} else

hidden
inslines (n)
register n;
{
	register i;
	for (i = TTLines - n; --i >= TTcurY; )
		TThlByRow[i + n] = TThlByRow[i], Text[i + n] = Text[i];
	for (i = TTcurY + n; --i >= TTcurY; ) {
		TThlByRow[i] = 0, Text[i] = 0;
		TTputc (033), TTputc ('L');
		pad (TTLines - TTcurY, ILpad);
	}
	MayBeJunkBelow++;
}

hidden
dellines (n)
register n;
{
	register i;
	for (i = TTcurY + n; i < TTLines; i++)
		TThlByRow[i - n] = TThlByRow[i], Text[i - n] = Text[i];
	for (i = TTLines - n; i < TTLines; i++) {
		TThlByRow[i] = 0, Text[i] = 0;
		TTputc (033), TTputc ('M');
		pad (TTLines - TTcurY, DLpad);
	}
	/* Clear new lines (delete line brings up stuff that was held below) */
	if (MayBeJunkBelow) {
		MayBeJunkBelow = 0;
		TTcmgoto (TTLines - n, 0);
		TTputc (033), TTputc ('J');
		pad (49 - n, 1000L);
	}
}

hidden
writechars (start, end)
register char *start, *end;
{
	int n = end-start+1;

	PadText (n);
	SetIns ();
	while (start <= end)
		TTputc (*start++);
	TTcmplus (n);
	if (TTcurInsMode) {
		Text[TTcurY] += n;
		pad (n, ICpad);
	}
	else
		SetText ();
	FixCurs ();
}

hidden
blanks (n)
{
	register k = n;

	PadText (k);
	SetIns ();
	while (--k >= 0)
		TTputc (' ');
	TTcmplus (n);
	if (TTcurInsMode) {
		Text[TTcurY] += n;
		pad (n, ICpad);
	}
	else
		SetText ();
	FixCurs ();
}

hidden
topos (row, col)
{
	TTcmgoto (row-1, col-1);
	pad (1, 1000L);
}

hidden
init (BaudRate, tabok)
{
	double BaudFactor = BaudRate / 10000.;

	TTILnpf = BaudFactor * (ILpad/1000.);
	TTDLnpf = BaudFactor * (DLpad/1000.);
	TTICmf = BaudFactor * (ICpad/1000.);
	TTDCmf = 2.0 + BaudFactor * (DCpad/1000.);
	TTuseTabs = tabok;	/* redundant */
	TTcmcostinit ();
}

hidden
reset ()
{
	TTputstring ("\033R");
	TTcurInsMode = 0;
	wipescreen ();
}

hidden
cleanup ()
{
	TTputstring ("\033&d@\033R\033J");
	MayBeJunkBelow = 0;
}

hidden
wipeline (h)
{
	TTputc (033);
	TTputc ('K');
	if (TTcurX == 0)
		TThlByRow[TTcurY] = 0;
	if (h || TTcurX == 0)
		SetHL ();
	Text[TTcurY] = TTcurX;
	pad (1, 2000L);
}

hidden
wipescreen ()
{
	register i;

	for (i = 0; i < TTLines; i++)
		TThlByRow[i] = 0, Text[i] = 0;
	TTputstring ("\033H\033J");
	TTcmat (0, 0);
	MayBeJunkBelow = 0;
	pad (1, 20000L);
}

hidden
delchars (n)
{
	register k = n;
	while (--k >= 0)
		TTputc (033), TTputc ('P');
	Text[TTcurY] -= n;
	pad (n, DCpad);
}


visible int
TrmHP (name)
char *name;
{
    int llines, lcols;

    TTdriverName		= "TrmHP (handles magic-cookie highlighting)";

    if (sindex (name, "9837") != NULL) {
	llines			= 47;
	lcols			= 128;
    } else {
	llines			= 24;
	lcols			= 80;
    }
    if (!TTLines)
	TTLines			= llines;
    if (!TTColumns)
	TTColumns		= lcols;

    TTILov			= 2;
    TTDLov			= 2;
    TTICov			= 2;

    cursor_up			= "\033A";
    cursor_down			= "\n";
    cursor_left			= "\b";
    cursor_right		= "\033C";
    cursor_home			= "\033H";  /* wonder if all HPs have these? */
    carriage_return		= "\r";
    tab				= "\t";
    init_tabs			= 8;
    cursor_address		= "\033&a%dr%dC";
    column_address		= "\033&a%dC";
    row_address			= "\033&a%dR";
    auto_right_margin		= TRUE;

    SetTT (t_INSmode,		INSmode);
    SetTT (t_HLmode,		HLmode);
    SetTT (t_inslines,		inslines);
    SetTT (t_dellines,		dellines);
    SetTT (t_blanks,		blanks);
    SetTT (t_ResumeTrm,		init);
    SetTT (t_SuspendTrm,	cleanup);
    SetTT (t_wipeline,		wipeline);
    SetTT (t_wipescreen,	wipescreen);
    SetTT (t_topos,		topos);
    SetTT (t_reset,		reset);
    SetTT (t_delchars,		delchars);
    SetTT (t_writechars,	writechars);

    return ( InitCursorMotion () );
}
