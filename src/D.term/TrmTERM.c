/* TrmTERM.c	 driver for terminals described by termcap or terminfo
 *
 *	    Copyright (c) 1986, 1989    UniPress Software, Inc.
 * 
 * This driver is chosen by Trm.c$ChooseDriver if no other driver module is
 * deemed suitable for the current terminal.  It calls upon the termcap or
 * terminfo terminal capabilities database.
 *
 * This driver (and cm.c) uses the following terminfo capabilities:
 * 
 * am      am  auto_right_margin    B Terminal has automatic margins
 * cbt     bt  back_tab		    S Back tab (P)
 * pb      pb  padding_baud_rate    N Lowest baud where cr/nl padding needed
 * cr      cr  carriage_return	    S Carriage return (P*)
 * xhp     xs  ceol_standout_glitch B Standout not erased by overwriting (hp)
 * csr     cs  change_scroll_region S change to lines #1 through #2(vt100)(PG)
 * clear   cl  clear_screen	    S Clear screen and home cursor (P*)
 * el      ce  clr_eol		    S Clear to end of line (P)
 * ed      cd  clr_eos		    S Clear to end of display (P*)
 * hpa     ch  column_address	    S Set cursor column (PG)
 * cols    co  columns		    N Number of columns in a line
 * cup     cm  cursor_address	    S Screen rel cursor motion row#1 col#2(PG)
 * cud1    do  cursor_down	    S Down one line
 * home    ho  cursor_home	    S Home cursor (if no cup)
 * cub1    le  cursor_left	    S Move cursor left one space
 * cnorm   ve  cursor_normal	    S Make cursor appear normal (undo vs/vi)
 * cuf1    nd  cursor_right	    S Non-destructive space (cursor right)
 * ll      ll  cursor_to_ll	    S Last line, first column (if no cup)
 * cuu1    up  cursor_up	    S Upline (cursor up)
 * cvvis   vs  cursor_visible	    S Make cursor very visible
 * dch1    dc  delete_character	    S Delete character (P*)
 * dl1     dl  delete_line	    S Delete line (P*)
 * xenl    xn  eat_newline_glitch   B newline ignored after 80 cols (Concept)
 * bold    md  enter_bold_mode	    S Turn on bold (extra bright) mode
 * smcup   ti  enter_ca_mode	    S String to begin programs that use cup
 * smdc    dm  enter_delete_mode    S Delete mode (enter)
 * dim     mh  enter_dim_mode	    S Turn on half-bright mode
 * smir    im  enter_insert_mode    S Insert mode (enter);
 * rev     mr  enter_reverse_mode   S Turn on reverse video mode
 * smso    so  enter_standout_mode  S Begin stand out mode
 * smul    us  enter_underline_mode S Start underscore mode
 * sgr0    me  exit_attribute_mode  S Turn off all attributes
 * rmcup   te  exit_ca_mode	    S String to end programs that use cup
 * rmdc    ed  exit_delete_mode	    S End delete mode
 * rmir    ei  exit_insert_mode	    S End insert mode
 * rmso    se  exit_standout_mode   S End stand out mode
 * rmul    ue  exit_underline_mode  S End underscore mode
 * flash   vb  flash_screen	    S Visible bell (may not move cursor)
 * km      km  has_meta_key	    B Has a meta key (shift, sets parity bit)
 * is1     i1  init_1string	    S Terminal initialization string
 * is2     i2  init_2string	    S Terminal initialization string
 * is3     i3  init_3string	    S Terminal initialization string
 * it      it  init_tabs	    N Tabs initially every # spaces
 * ich1    ic  insert_character	    S Insert character (P)
 * il1     al  insert_line	    S Add new blank line (P*)
 * in      in  insert_null_glitch   B Insert mode distinguishes nulls
 * ip      ip  insert_padding	    S Insert pad after character inserted (p*)
 * rmkx    ke  keypad_local	    S Out of "keypad transmit" mode
 * smkx    ks  keypad_xmit	    S Put terminal in "keypad transmit" mode
 * lines   li  lines		    N Number of lines on screen or page
 * xmc     sg  magic_cookie_glitch  N # of blank chars left by smso & rmso
 * db      db  memory_below	    B Display may be retained below the screen
 * smm     mm  meta_on		    S Turn on "meta mode" (8th bit)
 * mir     mi  move_insert_mode	    B Safe to move while in insert mode
 * msgr    ms  move_standout_mode   B Safe to move in standout modes
 * pad     pc  pad_char		    S Pad character (rather than null)
 * dl      DL  parm_delete_line	    S Delete #1 lines (PG*)
 * ich     IC  parm_ich		    S Insert #1 blank chars (PG*)
 * dch     DC  parm_dch		    S Delete #1 chars (PG*)
 * il      AL  parm_insert_line	    S Add #1 new blank lines (PG*)
 * rc      rc  restore_cursor	    S Restore cursor to position of last sc
 * vpa     cv  row_address	    S Vertical position absolute (set row)(PG)
 * sc      sc  save_cursor	    S Save cursor position (P)
 * ri      sr  scroll_reverse	    S Scroll text down (P)
 * ht      ta  tab		    S Tab to next 8 space hardware tab stop
 * xt      xt  teleray_glitch	    B Tabs ruin, magic so char (Teleray 1061)
 * hz      hz  tilde_glitch	    B Hazeltine; can not print ~'s
 * ul      ul  transparent_underline B underline character overstrikes
 *
 * Non-standard termcap capabilities with no terminfo equivalents
 *
 * These have no effect when using terminfo, because terminfo does not allow
 * non-standard names; it is not possible to add new capabilities to terminfo
 * because of the fixed format in which they are stored.  These are provided
 * only to support old, oddball terminals.
 *
 *  -	   bs	backspace_moves_left	B Backspace moves cursor left
 *  -	   rn	cr_does_nl		B Indicates that \r acts like \r\n
 *  -	   DS	dont_send		S Disallowed chars for cursor motion
 *  -	   nc	no_carriage_return	B Indicates that \r doesn't work
 *  -	   nn	no_newline		B Indicates that \n doesn't work
 *  -	   ug	underline_cookie_glitch N # of blank chars left by smul&rmul
 *
 * General Notes on termcap/terminfo Capabilities
 *
 *   -	:sg#<n>: (magic_cookie_glitch) indicates that the start of standout
 *	mode is associated with a particular space on the screen (i.e., it
 *	does not move with inserted text) and gives the number of blank
 *	spaces which it forces to be on the screen.  If "sg" is omitted
 *	altogether, then standout moves with inserted text and does not take
 *	up blank spaces on the screen.  If sg is given, we assume:
 *
 *	- If magic_cookie_glitch is = 0, standout mode behaves strangely.
 *	  Attributes consume no screen spaces, but they are position
 *	  dependent; sending an "attribute on" sequence immediately turns
 *	  on that attribute from the current cursor position to the end
 *	  of the line, and it does not move with inserted characters or
 *	  lines.  This is typical of HP2392A terminals.
 *
 *	- If magic_cookie_glitch > 0, attributes consume that number of spaces
 *	  (usually 1) on the screen, and are likewise position dependent.
 *
 *	- clr_eol will get rid of the standout attribute on/off markers.
 *
 *	- Standout goes from its initial location to the end of the line,
 *	  or the last character on the line, whichever is first.
 *
 *	- Normal cursor motion with cursor_address can be used to position
 *	  onto the standout marker (i.e. this is not a special or protected
 *	  location of any kind).
 *
 *	- exit_standout_mode is not needed unless there is no clr_eol.
 *
 *	NOTE: Many termcap entries incorrectly specify :sg#0: when they
 *	really should omit sg altogether.  (Some Masscomp console entries have
 *	this fault.) This causes Emacs to assume that clear-to-end-of-line
 *	will turn off standout when it really doesn't, so it highlights text
 *	that should not be.
 *
 *   -	:li#<n>: (lines) and :co#<n>: (columns) give the number of lines
 *	(rows) and columns on the screen.  These may be overridden by the
 *	environment variables LINES and COLUMNS, or by the command line
 *	switches -L and -C.
 *
 *   -	:it#<n>: (init_tabs) specifies that physical tabs work and have a
 *	width of <n>.  Default is width 8 and used only if stty tabs was in
 *	effect when Emacs was started.
 *
 *   -	:DS=<str>: (termcap only) gives a "don't send" string; these
 *	characters will not be written to the terminal for cursor motion
 *	(:cm=:).  If this is nonempty the terminal MUST have an upline and
 *	a backspace.  If defined, it is assumed to have a null in it.  If
 *	not defined, it defaults to ^D\t\n\r^Q^S.  To allow any character
 *	use ":ds=:" (required for Hazeltine 2000s).
 *
 * Implementation notes
 *
 * The cursor motion package (cm.c) uses termcap-style cursor addressing
 * template escape sequences and padding specifications, which are not
 * understood by terminfo's versions of tgoto and tputs.  cm.c has
 * "wrapper" functions that convert the strings into ones that terminfo can
 * understand.  This is really only necessary with terminal drivers that
 * use the cm package and have the termcap-style strings "wired" into them,
 * such as TrmVT100 -- TrmTERM reads the strings from terminfo, so they are
 * already in terminfo format.
 *
 * While the rest of Emacs works with one-origined screen coordinates, this
 * driver internally works with zero-origined screen coordinates because that
 * is the convention used by the terminfo library.  (Terminals that use
 * 1-origined coords, as do vt100's and all ansi termianls, must have the %i
 * specifier in their address template strings.)
 * 
 * The following variables are zero-origined:
 * 
 *	TTcurScrRegBottom
 *	TTcurX
 *	TTcurY
 *
 * LATER
 *
 * May want to support these:
 * 
 * init_file       if        if      Name of initialization file containing is
 * init_prog       iprog      iP      Path name of program for init.
 *
 * reset_1string    rs1       r1      Reset terminal completely to sane modes
 * reset_2string    rs2       r2      Reset terminal completely to sane modes
 * reset_3string    rs3       r3      Reset terminal completely to sane modes
 * reset_file	    rf        rf      Name of file containing reset string
 *
 * HISTORY
 *  {3} 15-Dec-87   unipress!mg
 *	Rewrote to use terminfo properly for V2.20.
 *     
 *  {2} 15-Jun-86   unipress!mg
 *	generalized and extended for terminfo and Emacs V2.10
 *
 *  {1}	23-Feb-84 A. Christopher Torek <chris@maryland>
 * 	Rewritten from version that was copyright (c) 1981,1980 James
 * 	Gosling which included fixes from Dan Hoey, JQ Johnson, Jeff Mogul
 * 	@ Stanford, and myself
 */

#include <stdio.h>
#include <ctype.h>		/* isdigit */
#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGSTDERR TRUE	/* uncomment to enable debugging */
#include "debuglog.h"

#include "Trm.h"

#if GENERICTERM

#include "cm.h"
#include "exob.h"
#include "emalloc.h"


/***************************************************************************\
* 									    *
* 				  Variables				    *
* 									    *
\***************************************************************************/

/* The HP9000 series 500 linker refuses to find the following symbols in
 * libpost.a ospeed.o for some reason.  Everyone else finds them...
 */
#if MACH_HP9K5
    short ospeed;
    char PC;
#endif

char *tgetstr (), *malloc (), *getenv ();

/* NOTE:  Under TERMINFO, putp sends the given string to the terminal,
 * encoding the padding and other special characters in it.  It may have to be
 * changed to direct the output to some file other than stdout...
 */
#if TERMINFO
#   define tparm1		tparm
#   define tparm2		tparm
#else
#   define tparm1(s,p1)		TTtgoto (s, 0, p1)
#   define tparm2(s,p1,p2)	TTtgoto (s, p2, p1)
#   define putp(s)		TTmtputs (s, 1)
#endif

/***************************************************************************\
* 									    *
* 			  terminal driver functions			    *
* 									    *
\***************************************************************************/


hidden
TIINSmode (n)
IDmode n;
{
    TTdesInsMode = n;
}

hidden
TIHLmode (n)
boolean n;
{
    TTdesHL = n;
}

/* setHL places the terminal in the highlight mode last set by HLmode.  This
 * is called by functions internal to this driver to ensure that the terminal
 * is in the proper mode before inserting characters, lines, etc.
 *
 * This routine has to compensate for brain-damaged terminals, so it assumes
 * the following:
 *
 *	- If magic_cookie_glitch < 0, then standout is well-behaved and all
 *	  we have to do is dump the appropriate string.  
 *
 *	- If magic_cookie_glitch is = 0, standout mode behaves strangely.
 *	  Attributes consume no screen spaces, but they are position
 *	  dependent; sending an attribute on sequence immediately turns
 *	  on that attribute from the current cursor position to the end
 *	  of the line, and it does not move with inserted characters or
 *	  lines.  This is typical of HP2392A terminals.
 *
 *	- If magic_cookie_glitch > 0, attributes consume that number of spaces
 *	  (usually 1) on the screen, and are likewise position dependent.
 *
 *	- clr_eol will get rid of standout.
 *
 *	- Standout goes from its initial location to the end of the line,
 *	  or the last character on the line, whichever is first.
 *
 *	- exit_standout_mode is not needed unless there is no clr_eol.
 *
 *	- Normal cursor motion with cursor_address can be used to position
 *	  onto the standout marker (i.e. this is not a special or protected
 *	  location of any kind).
 *
 */
hidden
setHL (forceoff)
boolean forceoff;
{
    register boolean des = forceoff ? FALSE : TTdesHL;

    if (magic_cookie_glitch < 0) {
	if (des != TTcurHL) {
	    register char *s = des  ? enter_standout_mode
				    : exit_standout_mode;

	    if (s)
		putp (s);
	    TTcurHL = des;
	}
	return;
    }
    if (TThlByRow[TTcurY] == des || forceoff)
	return;
    /* we must have been called from TIWipeLine */
    if (des) {
	ltopos (TTcurY, 0);
	putp (enter_standout_mode);
	TTcmplus (magic_cookie_glitch);
	TThlByRow[TTcurY] = TRUE;
    } else {
	if (!clr_eol && exit_standout_mode) {
	    ltopos (TTcurY, 0);
	    putp (exit_standout_mode);
	    TTcmplus (magic_cookie_glitch);
	}
	TThlByRow[TTcurY] = 0;
    }
}

hidden
setIM (forceoverwrite)
boolean forceoverwrite;
{
    register IDmode des = forceoverwrite ? m_overwrite : TTdesInsMode;

    if (des == TTcurInsMode)
	return;
    putp (des == m_insert ? enter_insert_mode : exit_insert_mode);
    TTcurInsMode = des;
}

hidden
TIInsLines (n)
int n;
{
    register int i = n;

    setHL (TRUE);

    if (change_scroll_region)
	setwindow (TTcurY, TTcurScrRegBottom);	/* args are 0-origin */

    /* First, use a parametized multi-line insert if possible. */
    if (parm_insert_line && (n > 1 || !insert_line))
	TTmtputs (tparm1 (parm_insert_line, n), lines - TTcurY);

    /* Before getting desperate and using a scroll region, see if we can
     * insert a single line at a time.  If so, and if the number of lines
     * to be inserted is small (<= 5), we will just insert the necessary
     * lines.  Note that the choice of the maximum of 5 lines to be done
     * this way is totally arbitrary.  There should be some intelligent way
     * to figure out the maximum number of lines that should be done this
     * way, but I'm too lazy to think about it.  Besides, I'm not sure it
     * would be worth investing the computrons to figure it out each time.
     */
    else if (insert_line && n <= 5)
	while (i-- > 0)
	    TTmtputs (insert_line, lines - TTcurY);

    /* Insert n lines by scrolling the current line through TTcurScrRegBottom,
     * inclusive, down by n lines.  This is done by setting the scroll region
     * to enclose only the lines to be moved, going to the first line of the
     * scrolling region, and issuing n scroll-reverse commands, which causes
     * the region to scroll down.
     */
    else if (change_scroll_region && scroll_reverse) {
	while (i-- > 0)
	    putp (scroll_reverse);
    }

    /* Well, there's nothing left to do but insert a line at a time. */
    else while (i-- > 0)
	TTmtputs (insert_line, lines - TTcurY);

    if (magic_cookie_glitch >= 0) {
	for (i = lines - n; --i >= TTcurY; )
	    TThlByRow[i + n] = TThlByRow[i];
	for (i = TTcurY + n; --i >= TTcurY; )
	    TThlByRow[i] = 0;
    }

    if (change_scroll_region)
	setwindow (0, lines - 1);
}

hidden
TIDelLines (n)
int n;
{
    register int i = n;

    setHL (TRUE);

    if (change_scroll_region)
	setwindow (TTcurY, TTcurScrRegBottom);	/* args are 0-origin */

    /* First, use a parametized multi-line delete if possible. */
    if (parm_delete_line && (n > 1 || !delete_line))
	TTmtputs (tparm1 (parm_delete_line, n), lines - TTcurY);

    /* Before getting desperate and using a scroll region, see if we can
     * delete a single line at a time.  If so, and if the number of lines
     * to be deleted is small (<= 5), we will just delete the necessary
     * lines.  Note that the choice of the maximum of 5 lines to be done
     * this way is totally arbitrary.  There should be some intelligent way
     * to figure out the maximum number of lines that should be done this
     * way, but I'm too lazy to think about it.  Besides, I'm not sure it
     * would be worth investing the computrons to figure it out each time.
     */
    else if (delete_line && n <= 5)
	while (i-- > 0)
	    TTmtputs (delete_line, lines - TTcurY);

    /* Delete n lines by scrolling the current line through TTcurScrRegBottom
     * inclusive, up by n lines.  This is done by setting the scroll region to
     * enclose only the lines to be moved, going to the last line of the
     * scrolling region, and issuing n cursor_down commands, which causes
     * the region to scroll up.
     */
    else if (change_scroll_region && cursor_down) {
	register int savX = TTcurX, savY = TTcurY;

	if (save_cursor)
	    putp (save_cursor);
	TIToPos (TTcurScrRegBottom + 1, 1);	    /* args are 1-origined */
	while (i-- > 0)
	    TTmtputs (cursor_down, TTcurScrRegBottom - TTcurY + 1);
	if (restore_cursor)
	    putp (restore_cursor);
	else
	    ltopos (savY, savX);
	TTcurX = savX;
	TTcurY = savY;
    }

    /* Well, there's nothing left to do but delete a line at a time. */
    else while (i-- > 0)
	TTmtputs (delete_line, lines - TTcurY);

    if (magic_cookie_glitch >= 0) {
	for (i = TTcurY + n; i < lines; i++)
	    TThlByRow[i - n] = TThlByRow[i];
	for (i = lines - n; i < lines; i++)
	    TThlByRow[i] = 0;
    }

    if (memory_below)
	if (clr_eos) {
	    TIToPos (lines - n + 1, 1);	    /* 1-origined */
	    TTmtputs (clr_eos, lines - TTcurY);
	} else for (i = lines - n; ++i <= lines; ) {
	    TIToPos (i, 1);
	    TIWipeLine (FALSE, columns);
	}

    if (change_scroll_region)
	setwindow (0, lines - 1);	/* 0-origined */
}

hidden
TIWriteChars (start, end)
register char *start, *end;
{
    setHL (FALSE);
    setIM (FALSE);
    while (start <= end) {
	if (TTdesInsMode == m_insert && insert_character)
#if TERMINFO
	    putp (insert_character);
#else
	    TTmtputs (insert_character, TTColumns - TTcurX);
#endif
	if (*start == '_' 
		&& TTdesInsMode == m_overwrite && transparent_underline) {
	    TTputc (' ');
	    putp (cursor_left);	    /* ASSUMES cursor_left EXISTS */
	}
	if (tilde_glitch && *start == '~') {
	    TTputc ('`');
	    start++;
	} else
	    TTputc (*start++);
	TTcurX++;
	if (TTdesInsMode == m_insert && insert_padding)
	    TTmtputs (insert_padding, TTColumns - TTcurX);
    }
}

hidden
TIBlanks (n)
register int n;
{
    setHL (FALSE);
    setIM (FALSE);
    if (TTdesInsMode == m_insert && parm_ich) {
	TTmtputs (tparm1 (parm_ich, n), TTColumns - TTcurX);
	return;
    }
    while (n-- > 0) {
	if (TTdesInsMode == m_insert && insert_character)
#if TERMINFO
	    putp (insert_character);
#else
	    TTmtputs (insert_character, TTColumns - TTcurX);
#endif
	TTputc (' ');
	TTcurX++;
	if (TTdesInsMode == m_insert && insert_padding)
	    TTmtputs (insert_padding, TTColumns - TTcurX);
    }
}

/* TIToPos moves the cursor to the given 1-origined position, compensating
 * for magic-cookie highlighting spaces.
 */
hidden
TIToPos (row, col)
int row, col;
{
    if (TThlByRow[TTcurY] && magic_cookie_glitch > 0)
	col += magic_cookie_glitch;
    ltopos (row - 1, col - 1);
}

/* ltopos moves the cursor to the given zero-origined position.
 */
hidden
ltopos (row, col)
int row, col;
{
    if (TTcurY == row && TTcurX == col)
	return;
    if (!move_standout_mode)
	setHL (TRUE);
    if (!move_insert_mode)
	setIM (TRUE);
    TTcmgoto (row, col);
}

hidden
TIFlash ()
{
    putp (flash_screen);
}

#if TERMINFO
/* pfcostof computes the cost of sending "str".
 * Store overhead in *ov and pad factor in *pf.
 *
 * This routine only knows about terminfo style padding specifier, which
 * may be embedded anywhere in the string but is always bracketed by the
 * characters $<..>.
 */
hidden
pfcostof (str, ov, pf)
register char *str;
int *ov;
double *pf;
{
    register int pad = 0;

    *ov = 0;
    while (*str) {
	if (*str == '$' && *str+1 == '<') {
	    str += 2;
	    while (isdigit (*str))
		pad = pad * 10 + *str++ - '0';
	    pad *= 10;
	    if (*str == '.' && isdigit (*(str+1))) {
		str++;
		pad += *str++ - '0';
	    }
	    *pf = pad * TTYbaudRate / 100000.0;
	    if (*str == '*') {
		*pf *= lines / 2.0;
		str++;
	    }
	}
	else (*ov)++;
	str++;
    }
}

/* costof is like pfcostof:  it computes the cost of sending "str" -- however,
 * str may be undefined; if it is defined, use TTColumns rather than TTLines
 * as the multiplier value for '*', and always add to *c
 */
hidden
costof (str, c)
register char *str;
double *c;
{
    register int pad;

    if (str == NULL)
	return;
    pad = 0;
    while (*str) {
	if (*str == '$' && *str+1 == '<') {
	    str += 2;
	    while (isdigit (*str))
		pad = pad * 10 + *str++ - '0';
	    pad *= 10;
	    if (*str == '.' && isdigit (*(str+1))) {
		str++;
		pad += *str++ - '0';
	    }
	    if (*str == '*') {
		*c += pad * TTYbaudRate / 100000.0 * columns / 2.0;
		str++;
	    }
	    else *c += pad * TTYbaudRate / 100000.0;
	}
	else *c += 1.0;
	str++;
    }
}

#else	/* not TERMINFO */

/* pfcostof computes the cost of sending "str".  Store overhead in *ov and pad
 * factor in *pf.
 */
hidden
pfcostof (str, ov, pf)
register char *str;
int *ov;
double *pf;
{
    register int npad = 0;

    while (isdigit (*str))
	npad = npad * 10 + *str++ - '0';
    npad *= 10;
    if (*str == '.' && isdigit (str[1])) {
	str++;
	npad += *str++ - '0';
    }
#if 1
    *pf = npad * TTYbaudRate / 100000.0;
    if (*str == '*') {
	*pf *= TTLines / 2.0;
	str++;
    }
#else
    if (*str == '*') {
	*pf = npad * TTYbaudRate / 100000.0 * TTLines / 2.0;
	str++;
    }
    else
	*pf = npad * TTYbaudRate / 100000.0;
#endif
    *ov = strlen (str);
}

/* costof, like pfcostof, computes the cost of sending "str" -- however, str
 * may be undefined; if it is defined, use TTColumns rather than TTLines
 * as the multiplier value for '*', and always add to *c
 */
hidden
costof (str, c)
register char *str;
double *c;
{
    register int pad;

    if (str == 0)
	return;
    pad = 0;
    while (isdigit (*str))
	pad = pad * 10 + *str++ - '0';
    pad *= 10;
    if (*str == '.' && isdigit (str[1])) {
	str++;
	pad += *str++ - '0';
    }
    if (*str == '*') {
	*c += pad * TTYbaudRate / 100000.0 * TTColumns / 2.0;
	str++;
    }
    else
	*c += pad * TTYbaudRate / 100000.0;
    *c += strlen (str);
}
#endif	    /* TERMINFO */

hidden
TIResume ()
{
    if (!TTuseTabs)
	init_tabs = 0;	    /* Use tabs only if tty modes => 'stty tabs' */

    /* Here we set the insert/delete line overhead and pad factors according
     * to the capability template strings.  Note that we use the template for
     * parm_insert_line and parm_delete_line, which includes '%d', instead of
     * the string that would actually be sent, which would have a number in
     * place of the %d.  This happens to work because pfcostof cares only
     * about the length of the string, and '%d' has two digits, just as the
     * worst-case number does.
     */
    /* Calculate the insert/delete line overhead and pad factors, based
     * on the multi-line strings if they exist, or the single line ones if
     * they don't.
     */
    if (parm_insert_line) {
	TTILnov = 0;
	TTILnpf = 0.0;
	pfcostof (parm_insert_line,  &TTILov, &TTILpf);
    } else if (insert_line) {
	TTILov = 0;
	TTILpf = 0.0;
	pfcostof (insert_line,  &TTILnov, &TTILnpf);
    } else if (change_scroll_region && scroll_reverse) {
	pfcostof (change_scroll_region,  &TTILov, &TTILpf);
	pfcostof (scroll_reverse,  &TTILnov, &TTILnpf);
    } else TTILov = MissingFeature;

    if (parm_delete_line) {
	TTDLnov = 0;
	TTDLnpf = 0.0;
	pfcostof (parm_delete_line,  &TTDLov, &TTDLpf);
    } else if (delete_line) {
	TTDLov = 0;
	TTDLpf = 0.0;
	pfcostof (delete_line,  &TTDLnov, &TTDLnpf);
    } else if (change_scroll_region && cursor_down) {
	pfcostof (change_scroll_region,  &TTDLov, &TTDLpf);
	pfcostof (cursor_down,  &TTDLnov, &TTDLnpf);
    } else TTDLov = MissingFeature;

    /* The cost formulae below assume that:
     *
     * - For 70% of inserts we will already be in insert mode.
     *
     * - If delete mode == insert mode, 50% of those we will already
     *	 be in insert mode, also.
     */
    if (insert_character || (enter_insert_mode && exit_insert_mode)) {
	TTICmf = 0.0;
	if (enter_insert_mode && exit_insert_mode) {
	    costof (enter_insert_mode,  &TTICmf);
	    costof (exit_insert_mode, &TTICmf);
	    TTICov = TTICmf * 0.3;
	    TTICmf = 0.0;
	}
	costof (insert_character, &TTICmf);
	costof (insert_padding, &TTICmf);
    } else
	TTICov = MissingFeature;

    if (delete_character) {
	TTDCmf = 0.0;
	if (enter_delete_mode && exit_delete_mode) {
	    costof (enter_delete_mode, &TTDCmf);
	    costof (exit_delete_mode, &TTDCmf);
	    TTDCov = TTDCmf * (TTdeleteIsInsert ? 0.5 : 1.0);
	    TTDCmf = 0.0;
	}
	costof (delete_character, &TTDCmf);
    } else
	TTDCov = MissingFeature;

    TTcmcostinit ();		/* set up cursor motion costs */
}

hidden
TISuspend ()
{
    setHL (TRUE);		    /* force highlight off */
    setIM (TRUE);		    /* force overwrite mode */
    if (keypad_local)
	putp (keypad_local);
    if (cursor_normal)
	putp (cursor_normal);
    if (exit_ca_mode)
	putp (exit_ca_mode);
    if (change_scroll_region) {
	register int savX, savY;

	if (save_cursor)
	    putp (save_cursor);
	else {
	    savX = TTcurX;
	    savY = TTcurY;
	}
	putp (tparm2 (change_scroll_region, 0, TTcurScrRegBottom));
	if (restore_cursor)
	    putp (restore_cursor);
	else {
	    TTcmat (0, 0);
	    ltopos (savY, savX);
	}
    }
}

hidden
TIReset ()
{
    if (init_1string)
	putp (init_1string);
    if (init_2string)
	putp (init_2string);
    if (init_3string)
	putp (init_3string);
    if (enter_ca_mode)
	putp (enter_ca_mode);
    if (cursor_visible)
	putp (cursor_visible);
    if (keypad_xmit)
	putp (keypad_xmit);
    TTcurScrRegBottom = TTLines - 1;  /* 0-origined */
    TIWipeScreen ();
}

/* UpdateFrame is called by DspTextFrame.c$DoDsp before it begins laying out
 * windows on the screen.  It is supposed to update Emacs' idea of the screen
 * size by calling PostFrameClientSize.  UpdateFrame calls TtyScreenSize to
 * ask the system's tty driver how big the screen is, if the driver can tell
 * at all.
 */
hidden success
TIUpdateFrame ()
{
    int l = 0, w = 0;

    TtyScreenSize (&l, &w);	/* SysTty.c */
    if (w) {
	if (auto_right_margin && !eat_newline_glitch)
	    w--;		/* do not use last column due to autowrap */
	if (magic_cookie_glitch > 0)		/* a crying shame... */
	    w -= magic_cookie_glitch;
    }
    PostFrameClientSize (TRUE, w, l);    /* 0 => no change */
    return (FAIL);
}

#define MAXWINDOWSIZE lines

/* TTSetScrollRegion sets the last line of the vertical scrolling region to
 * the given line, counting the first line as 1 (1-origined).  The next
 * insert/delete line operation will move lines between the current line and
 * the line most recently given to TTSetScrollRegion.  (This is stored here in
 * the driver as the 0-origined TTcurY and TTcurScrRegBottom.)  
 * 
 * Returns SUCCEED if this terminal supports scrolling regions, or FAIL if it
 * does not.  This will never be called if change_scroll_region is NULL;
 * instead, a stub in Trm.c that always returns FAIL will be called.
 *
 * This merely remembers the value; it does not actually set the scrolling
 * region in the terminal.  setwindow will do that later, just before the
 * insert/delete line operation is done.
 */
hidden success
TISetScrollRegion (lastline)
int lastline;
{
    if (lastline <= 0 || lastline > MAXWINDOWSIZE)
	TTcurScrRegBottom = MAXWINDOWSIZE - 1;
    else
	TTcurScrRegBottom = lastline - 1;	/* store as zero origin */
    return (SUCCEED);
}

/* setwindow is called by TIInsLines and TIDelLines to set the scrolling
 * region to enclose the lines between the ones given, inclusive.
 * The first line is numbered zero.
 */
hidden
setwindow (firstline, lastline)
int firstline;
int lastline;
{
    register int savX, savY;

    if (save_cursor)
	putp (save_cursor);
    else {
	savX = TTcurX;
	savY = TTcurY;
    }
    /* tparm2 wants the lines zero-origined, which they already are */
    putp (tparm2 (change_scroll_region, firstline, lastline));
    if (restore_cursor)
	putp (restore_cursor);
    else {
	TTcmat (0, 0);
	ltopos (savY, savX);
    }
}


/* h set iff changing highlight
 */
hidden
TIWipeLine (h, l)
boolean h;
int l;
{
    if (magic_cookie_glitch < 0)
	setHL (1);
    else if (magic_cookie_glitch > 0 && clr_eol && h)
	ltopos (TTcurY, 0);	/* reposition to kill standout marker */
    if (clr_eol)
#if TERMINFO
	putp (clr_eol);
#else
	TTmtputs (clr_eol, TTColumns - TTcurX);
#endif
    else {			/* have to do it the hard way */
	register int i = l - TTcurX + 1;
	if (i > 0) {
	    setIM (TRUE);
	    TTcmplus (i);
	    while (--i >= 0)
		TTputc (' ');
	}
    }
    if (magic_cookie_glitch >= 0 && h)
	setHL (FALSE);		/* do the hard standout work */
}

hidden
TIWipeScreen ()
{
    setHL (TRUE);		/* don't clear screen while highlighting */
    TTmtputs (clear_screen, 1);	    /* the '1' should really be 'TTLines' to
				     * be strictly correct, but it leads to
				     * obnoxiously long delays, and I have yet
				     * to see a terminal that really cared.
				     */
    if (magic_cookie_glitch >= 0) {		/* clear TThlByRow */
	register int i = TTLines;
	while (--i >= 0)
	    TThlByRow[i] = 0;
    }
    TTcmat (0, 0);
}

hidden
TIDelChars (n)
register int n;
{
    setHL (TRUE);	    /* don't delete chars while highlighting */
    if (enter_delete_mode) {
	if (TTdeleteIsInsert) {
	    if (TTcurInsMode == m_insert)
		goto del;
	    TTcurInsMode = m_insert;
	} else
	    setIM (TRUE);
	putp (enter_delete_mode);
    }
del:
    while (--n >= 0)
	TTmtputs (delete_character, TTColumns - TTcurX);

    /* bug!  /etc/termcap pads exit_insert_mode but not exit_delete_mode;
     * instead compare DM/IM
     */
    if (exit_delete_mode && !TTdeleteIsInsert)
	putp (exit_delete_mode);
}

/***************************************************************************\
*									    *
* 			  Cursor Motion Optimization			    *
*									    *
\***************************************************************************/

/* The functions in this section are installed as vectors for use by the
 * cursor motion optimization package (cm.c).
 */

/* Here is a major difference between terminfo and termcap.  Under terminfo,
 * we don't have to worry about null characters in binary cursor addressing
 * strings.  There are two reasons; first, terminfo generates octal 200s
 * instead of octal 0s, so there is no confusion over the end of string.
 * Second, terminfo cursor positioning sequences are allowed only simple
 * padding, not variable cost padding; therefore, the addressing strings
 * can be sent out via putp, which is guaranteed not to get confused by
 * the binary addressing strings.
 *
 * As a consequence of this, we don't need to screw around with several
 * different forms of evalcost and put.  The simple forms will do fine.
 */

#if TERMINFO

hidden int cost;

hidden
evalcost (c)
char c;
{
    cost++;
}

hidden
TIcostinit ()
{
    char *p;

#define COST(x)  (x!=NULL ? (cost=0, TTtputs (x, 1, evalcost), cost) : BIG)

    cost_up =	 COST (cursor_up);
    cost_down =  COST (cursor_down);
    cost_left =  COST (cursor_left);
    cost_right = COST (cursor_right);
    cost_home =  COST (cursor_home);
    cost_cr =	 COST (carriage_return);
    cost_nel =	 COST (newline);
    cost_ll =	 COST (cursor_to_ll);
    if (init_tabs > 0) {
	cost_tab = COST (tab);
	cost_btab = COST (back_tab);
    }
    else cost_tab = cost_btab = BIG;

    cost_abs_cm = COST (tparm (cursor_address, 0, 0));
    cost_hor_cm = COST (tparm (column_address, 0));
    cost_ver_cm = COST (tparm (row_address, 0));

#undef COST
}

hidden
ticalccost (srcy, srcx, dsty, dstx, doit)
int srcy, srcx, dsty, dstx, doit;
{
    register int tmpcost, totalcost, delta;
    int ntabs, n2tabs, nxtab, tabx, tab2x, tabcost;
    register char *p;

    totalcost = 0;
    if ((delta = dsty - srcy) == 0)
	goto x;
    if (delta < 0) {
	p = cursor_up;
	tmpcost = cost_up;
	delta = -delta;
    }
    else {
	p = cursor_down;
	tmpcost = cost_down;
    }
    if (tmpcost == BIG) {
	if (doit)
	    TTputstring ("OOPS");
	return (tmpcost);
    }
    totalcost = tmpcost * delta;
    if (doit)
	while (--delta >= 0)
	    putp (p);
x:
    if ((delta = dstx - srcx) == 0)
	goto done;
    if (delta < 0) {
	p = cursor_left;
	tmpcost = cost_left;
	delta = -delta;
	if (cost_btab < BIG) {
	    nxtab = (srcx - 1) / init_tabs * init_tabs;
	    if (dstx > nxtab)
		ntabs = 0;
	    else ntabs = (delta - (srcx - nxtab)) / init_tabs + 1;
	    n2tabs = ntabs + 1;
	    tabx = nxtab - (ntabs - 1) * init_tabs;
	    tab2x = tabx - init_tabs;
	    if (tab2x < 0)
		n2tabs = 0;
	    tabcost = ntabs ? ntabs*cost_btab+(tabx-dstx)*cost_left : BIG;
	    tmpcost = n2tabs ? n2tabs*cost_btab+(dstx-tab2x)*cost_right : BIG;
	    if (tmpcost < tabcost) {
		ntabs = n2tabs;
		tabcost = tmpcost;
		tabx = tab2x;
	    }
	    if (tabcost >= BIG)
		goto dodelta;
	    if (tabcost < (delta * cost_left)) {
		totalcost += tabcost;
		if (doit)
		    while (--ntabs >= 0)
			putp (back_tab);
		srcx = tabx;
		goto newdelta;
	    }
	    else goto dodelta;
	}
	else goto dodelta;
    }
    if (cost_tab >= BIG)
	goto olddelta;
    nxtab = (srcx / init_tabs + 1) * init_tabs;
    if (dstx < nxtab)
	ntabs = 0;
    else ntabs = (delta - (nxtab - srcx)) / init_tabs + 1;
    n2tabs = ntabs + 1;
    tabx = nxtab + (ntabs - 1) * init_tabs;
    tab2x = tabx + init_tabs;
    if (tab2x > columns)
	n2tabs = 0;
    tabcost = ntabs ? ntabs * cost_tab + (dstx - tabx) * cost_right : BIG;
    tmpcost = n2tabs ? n2tabs * cost_tab + (tab2x - dstx) * cost_left : BIG;
    if (tmpcost < tabcost) {
	ntabs = n2tabs;
	tabcost = tmpcost;
	tabx = tab2x;
    }
    if (tabcost >= BIG)
	goto olddelta;
    if (tabcost < (delta * cost_right)) {
	totalcost += tabcost;
	if (doit)
	    while (--ntabs >= 0)
		putp (tab);
	srcx = tabx;
    }

newdelta:
    if ((delta = dstx - srcx) == 0)
	goto done;
olddelta:
    if (delta > 0) {
	p = cursor_right;
	tmpcost = cost_right;
    }
    else {
	p = cursor_left;
	tmpcost = cost_left;
	delta = -delta;
    }
dodelta:
    if (tmpcost == BIG) {
	if (doit)
	    TTputstring ("OOPS");
	return (tmpcost);
    }
    totalcost += tmpcost * delta;
    if (doit)
	while (--delta >= 0)
	    putp (p);
done:
    return (totalcost);
}

#define	USEREL	0
#define	USEHOME	1
#define	USELL	2
#define	USECR	3
#define USENEL	4

hidden
TIgoto (row, col)
int row, col;
{
    int     use, usecost, tmpcost;
    char    *dcm;

    /* 
     * Pick least-cost motions
     */
    usecost = ticalccost (TTcurY, TTcurX, row, col, 0);
    use = USEREL;
    if ((tmpcost = cost_home) < BIG)
	tmpcost += ticalccost (0, 0, row, col, 0);
    if (tmpcost < usecost)
	usecost = tmpcost, use = USEHOME;
    if ((tmpcost = cost_ll) < BIG)
	tmpcost += ticalccost (lines - 1, 0, row, col, 0);
    if (tmpcost < usecost)
	usecost = tmpcost, use = USELL;
    if ((tmpcost = cost_cr) < BIG)
	tmpcost += ticalccost (TTcurY, 0, row, col, 0);
    if (tmpcost < usecost)
	usecost = tmpcost, use = USECR;
    if ((tmpcost = cost_nel) < BIG)
	tmpcost += ticalccost (TTcurY + 1, 0, row, col, 0);
    if (tmpcost < usecost)
	usecost = tmpcost, use = USENEL;
    tmpcost = cost_abs_cm, dcm = cursor_address;
    if (row == TTcurY && cost_hor_cm < BIG)
	tmpcost = cost_hor_cm, dcm = column_address;
    else if (col == TTcurX && cost_ver_cm < BIG)
	tmpcost = cost_ver_cm, dcm = row_address;
    /* 
     * In the following comparison, the = in <= is because when the costs
     * are the same, it looks nicer (I think) to move directly there.
     */
    if (tmpcost <= usecost) {
	if (dcm == column_address)
	    putp (tparm (column_address, col));
	else putp (tparm (dcm, row, col));
	TTcurY = row, TTcurX = col;
	return;
    }

    switch (use) {
	case USEHOME: 
	    putp (cursor_home);
	    TTcurY = 0, TTcurX = 0;
	    break;
	case USELL: 
	    putp (cursor_to_ll);
	    TTcurY = lines - 1, TTcurX = 0;
	    break;
	case USECR: 
	    putp (carriage_return);
	    TTcurX = 0;
	    break;
	case USENEL: 
	    putp (newline);
	    TTcurY++, TTcurX = 0;
	    break;
    }
    (void) ticalccost (TTcurY, TTcurX, row, col, 1);
    TTcurY = row, TTcurX = col;
}
#endif /* TERMINFO */

/***********************************************************************\
* 								        *
*		    Termcap/Terminfo entry digestion		        *
* 								        *
\***********************************************************************/

#if TERMINFO

hidden boolean EntryRead;	/* TRUE if terminfo entry has been read */

visible
InitTermEntry ()
{
    EntryRead = FALSE;
}

visible
ReadTermEntry (term, global)
char *term;
boolean global;
{
    int rc;

    if (EntryRead)
	return (SUCCEED);

    setupterm (term, 1, &rc);
    if (rc != 1) {
	register char *p = getenv ("TERMINFO");

	Sprintf (Msg_buf, Quit_noterminal,
	    term ? term : "(null)", p ? p : "/usr/lib/terminfo");
	return (FAIL);
    }
    curTrm->t_TermInfoClass = *cur_term;
    EntryRead = TRUE;
    return (SUCCEED);
}

#else	/*********************  Termcap entry digestion  ********************/

/* This section is the only place that Emacs interfaces with the termcap
 * library (terminfo on System V).  Other drivers may call upon it to read
 * capability information from their terminal's termcap entry.
 */

/* ReadTermEntry reads the termcap entry for the given terminal if it has not
 * already done so, and reads one of two sets of capabilities fields into
 * variables.  If global is TRUE, it reads the global set of fields into the
 * global variables where other modules can get them.  If global is FALSE it
 * reads the local set of fields into local variables for use by this module
 * (TrmTERM).  Each set of fields is read only once; subsequent calls to read
 * them just return without doing anything.
 *
 * ReadTermEntry returns SUCCEED if it could read the termcap entry. If it
 * couldn't read the entry, it constructs an explanatory message in Msg_buf
 * and returns FAIL.
 *
 * We assume that the terminal type will not change during the session, in
 * particular between calls to ReadTermEntry.
 *
 */
struct tcsinfo {	/* termcap string info */
    char   *tcname;
    char **tcaddr;
};
struct tcninfo {		/* termcap numeric (and flag) info */
    char   *tcname;
    int   *tcaddr;
};


/* We have to have our own statically allocated terminfo structure so that the
 * initializers below can point at its members.  We can't use the terminfo
 * field in the current Trm structure, which is used by the rest of Emacs,
 * because the Trm structure is allocated dynamically at runtime so we can't
 * point at them at compile time.  Later we might just do away with this
 * initializer table and just do the calls to tgetstr, tgetflag, and tgetnum
 * inline.  (But that might take as much room! Figure it out first.)
 */
#define TISTRUCT	    (CURTRM t_TermInfoClass)
#define TPSTRUCT	    (CURTRM t_TermInfoPlusClass)

struct term Lterminfo;
TermInfoPlusClass Lterminfoplus;

#define TCfield(name, var)	name, &(Lterminfo.var),
#define TPfield(name, var)	name, &(Lterminfoplus.var),

/* Global fields used by all of Emacs.  Note that all these variables are
 * defined in other modules, and are available to all drivers (see Trm.h)
 */
hidden struct tcsinfo TCSglobal[] = {
    TCfield ("i1", Init_1string)
    TCfield ("i2", Init_2string)
    TCfield ("i3", Init_3string)
    TCfield ("is", Init_1string)
    TCfield ("ti", Enter_ca_mode)
    TCfield ("vs", Cursor_visible)
    TCfield ("ks", Keypad_xmit)
    TCfield ("mm", Meta_on)

    TCfield ("ke", Keypad_local)
    TCfield ("ve", Cursor_normal)
    TCfield ("te", Exit_ca_mode)
    NULL, (char **) NULL
};
hidden struct tcninfo TCFglobal[] = {
    TCfield ("km",  Has_meta_key)
    TCfield ("am",  Auto_right_margin)
    NULL, (int *) NULL
};
hidden struct tcninfo TCNglobal[] = {
    TCfield ("co",  Columns)
    TCfield ("li",  Lines)
    NULL, (int *) NULL
};

/* local fields used only by this module */
hidden struct tcsinfo TCSlocal[] = {
    TPfield ("DS",  Dont_send)
    TCfield ("vb",  Flash_screen)
    TCfield ("al",  Insert_line)
    TCfield ("cd",  Clr_eos)
    TCfield ("ce",  Clr_eol)
    TCfield ("cl",  Clear_screen)
    TCfield ("ch",  Column_address)
    TCfield ("cm",  Cursor_address)
    TCfield ("cr",  Carriage_return)
    TCfield ("cv",  Row_address)
    TCfield ("dc",  Delete_character)
    TCfield ("dl",  Delete_line)
    TCfield ("dm",  Enter_delete_mode)
    TCfield ("ed",  Exit_delete_mode)
    TCfield ("im",  Enter_insert_mode)
    TCfield ("ei",  Exit_insert_mode)
    TCfield ("ic",  Insert_character)
    TCfield ("ip",  Insert_padding)

    TCfield ("pc",  Pad_char)
    TCfield ("ta",  Tab)
    TCfield ("bt",  Back_tab)
    TCfield ("bc",  Cursor_left)
    TCfield ("le",  Cursor_left)	/* overrides bc */
    TCfield ("nl",  Cursor_down)
    TCfield ("do",  Cursor_down)	/* overrides nl */
    TCfield ("up",  Cursor_up)
    TCfield ("nd",  Cursor_right)
    TCfield ("ho",  Cursor_home)
    TCfield ("ll",  Cursor_to_ll)
    TCfield ("sc",  Save_cursor)
    TCfield ("rc",  Restore_cursor)

    TCfield ("AL",  Parm_insert_line)
    TCfield ("DL",  Parm_delete_line)
    TCfield ("IC",  Parm_ich)
    TCfield ("DC",  Parm_dch)
    TCfield ("cs",  Change_scroll_region)
    TCfield ("sr",  Scroll_reverse)
    TCfield ("sf",  Scroll_forward)

    TCfield ("se",  Exit_standout_mode)
    TCfield ("so",  Enter_standout_mode)
    TCfield ("us",  Enter_underline_mode)
    TCfield ("ue",  Exit_underline_mode)

    TCfield ("mr",  Enter_reverse_mode)
    TCfield ("md",  Enter_bold_mode)
    TCfield ("mh",  Enter_dim_mode)
    TCfield ("me",  Exit_attribute_mode)

    NULL, (char **) NULL
};
hidden struct tcninfo TCFlocal[] = {
    TPfield ("bs",  Backspace_moves_left)
    TPfield ("nc",  No_carriage_return)	    /* don't send carriage_return */
    TPfield ("nn",  No_newline)		    /* don't send cursor_down */
    TPfield ("rn",  Cr_does_nl)		    /* carriage_return does newline */

    TCfield ("db",  Memory_below)
    TCfield ("hz",  Tilde_glitch)
    TCfield ("in",  Insert_null_glitch)	    /* used only by cm.c */
    TCfield ("mi",  Move_insert_mode)
    TCfield ("ms",  Move_standout_mode)
    TCfield ("ul",  Transparent_underline)
    TCfield ("xn",  Eat_newline_glitch)
    TCfield ("xs",  Ceol_standout_glitch)
    TCfield ("xt",  Teleray_glitch)
    NULL, (int *) NULL
};
hidden struct tcninfo TCNlocal[] = {
    TCfield ("it",  Init_tabs)
    TCfield ("sg",  Magic_cookie_glitch)
    TCfield ("pb",  Padding_baud_rate)
    TPfield ("ug",  Underline_cookie_glitch)
    NULL, (int *) NULL
};

hidden	 GlobalsRead, LocalsRead, EntryRead;

/* InitTermEntry arranges that ReadTermEntry will read the termcap entry
 * afresh.  This ensures that we will get the entry for the proper terminal in
 * case this is a dumped image.  Otherwise, the settings from a previous
 * session may remain in the tables.  This is called as one of the very first
 * actions upon startup (both cold and warm).
 */
visible
InitTermEntry ()
{
    GlobalsRead = FALSE;
    LocalsRead  = FALSE;
    EntryRead   = FALSE;
}

ReadTermEntry (term, global)
char *term;
boolean global;
{
    static char *combuf, *fill;
    static char	 tbuf[1024];

    if ((global && GlobalsRead) || (!global && LocalsRead))
	return (SUCCEED);

    if (!EntryRead) {
	if (term && tgetent (tbuf, term) <= 0) {
	    register char *p = getenv ("TERMCAP");
	    Sprintf (Msg_buf, Quit_noterminal,
		term ? term : "(null)",
		p ? p : "/etc/termcap");
	    return (FAIL);
	}
	EntryRead = TRUE;
	if (!combuf && (combuf = malloc (sizeof tbuf)) == NULL) {
	    Sprintf (Msg_buf, "TrmTERM out of memory!\n");
	    return (FAIL);
	}
	fill = combuf;
    }

     /* Gather the termcap info */
    {
	register struct tcsinfo *p;

	for (p = global ? TCSglobal : TCSlocal; p->tcaddr; p++)
	    *p->tcaddr = tgetstr (p->tcname, &fill);
    }
    {
	register struct tcninfo *p;

	for (p = global ? TCFglobal : TCFlocal; p->tcaddr; p++)
	    *p->tcaddr = tgetflag (p->tcname);
	for (p = global ? TCNglobal : TCNlocal; p->tcaddr; p++)
	    *p->tcaddr = tgetnum (p->tcname);
    }
    if (global)
	GlobalsRead = TRUE;
    else
	LocalsRead = TRUE;

    /* Copy the structures we just read into those in the current trm.
     */
    TISTRUCT = Lterminfo;
    TPSTRUCT = Lterminfoplus;
    return (SUCCEED);
}
#endif	    /* not TERMINFO */

/***************************************************************************\
* 									    *
* 			     Driver initialization			    *
* 									    *
\***************************************************************************/

/* tgetstr <field-name> looks up the termcap string field whose name is given
 * and returns its value as a string.  Returns the null string if the field
 * does not exist.
 */
hidden WiredFunction
Wtgetstr ()
{
    char *s = getstr (TRUE, ": tgetstr (termcap field) ");

    if (s) {
#if TERMINFO
	s = tgetstr (s, (char **) NULL);
	if (!s || s == (char *) -1)
	    s = "";
	SetResultString (s, NOFREE);
#else
	char *buf, *fill;

	DoMalloc (buf, (char *), 255, return (0), "tgetstr");
	fill = buf;
	s = tgetstr (s, &fill);
	if (s) {
	    SetResultString (s, FREE);
	} else {
	    DoFree (buf, "tgetstr");
	    SetResultString ("", NOFREE);
	}
#endif
    }
    return (0);
}

#if TERMINFO
hidden WiredFunction
Wtigetstr ()
{
#if !MACH_IBMRT
    char *s = getstr (TRUE, ": tigetstr (terminfo field) ");
    if (s) {
	s = tigetstr (s);
	if (s && s != (char *) -1)
	    SetResultString (s, NOFREE);
    }
#endif
    return (0);
}
#endif

hidden
TIDefSyms ()
{
    static beenhere;

    if (beenhere)
	return;
    beenhere = TRUE;

    DefIntVar ("terminal-standout-glitch",	&magic_cookie_glitch);
    DefIntVar ("terminal-auto-margin",		&auto_right_margin);
    DefIntVar ("terminal-tab-width",		&init_tabs);
    DefOperator ("tgetstr",			Wtgetstr);
#if TERMINFO
    DefOperator ("tigetstr",			Wtigetstr);
#endif
}

/* Read all the interesting stuff out of termcap, and quit if the terminal
 * can't be used.
 */
visible int
TrmTERM (term)
char *term;
{
    TTdriverName = "TrmTERM (generic termcap/terminfo driver)";

    /* Read termcap entry, quit if it isn't found, and read both local (used
     * only in TrmTERM) and global (used by all drivers) fields.
     * ReadTermEntry will leave an explanatory message in Msg_buf if it fails.
     */
    if (ReadTermEntry (term, TRUE) || ReadTermEntry (term, FALSE))
	return (FAIL);

    if (clear_screen == NULL) {
	PuntDumbTerminal ("it lacks the 'clear screen' (cl) capability");
	return (FAIL);
    }

#define default(name,to) if (!name) name = to
    default (cursor_down, "\n");
    default (carriage_return, "\r");
    default (tab, "\t");
    default (dont_send, "\4\t\n\r\21\23");/* \4 => ^D, \21 => ^Q, \23 => ^S */
#undef default

    /* The next four are pseudo-terminfo capabilities.
     */
    if (backspace_moves_left)
	cursor_left = "\b";		/* can't possibly be longer! */
    if (no_carriage_return)
	carriage_return = 0;
    if (no_newline)
	cursor_down = 0;
    if (*dont_send == '\0')
	dont_send = NULL;	/* binary is OK */

    if (pad_char)
	TTpadc = PC = *pad_char;
    if (init_tabs < 0)
	init_tabs = 8;	    /* TIResume will set to 0 if not 'stty tabs' */
    if (teleray_glitch)
	tab = 0;

    if (enter_standout_mode == NULL && enter_reverse_mode) {
	enter_standout_mode	= enter_reverse_mode;
	exit_standout_mode	= exit_attribute_mode;
    }
    if (enter_standout_mode == NULL && enter_bold_mode) {
	enter_standout_mode	= enter_bold_mode;
	exit_standout_mode	= exit_attribute_mode;
    }
    if (enter_standout_mode == NULL && enter_dim_mode) {
	enter_standout_mode	= enter_dim_mode;
	exit_standout_mode	= exit_attribute_mode;
    }
    if (enter_standout_mode == NULL && enter_underline_mode) {
	enter_standout_mode	= enter_underline_mode;
	exit_standout_mode	= exit_underline_mode;
	if (magic_cookie_glitch < 0)
	    magic_cookie_glitch	= underline_cookie_glitch;
    }

    TTdeleteIsInsert = enter_delete_mode && enter_insert_mode
		&& strcmp (enter_delete_mode, enter_insert_mode) == SAME;

    if (magic_cookie_glitch < 0 && ceol_standout_glitch)
	magic_cookie_glitch = 0;

    TTColumns	= columns;
    TTLines	= lines;
    TTHasMeta   = has_meta_key;
    TTneedspaces = insert_null_glitch;

    if (meta_on != NULL)
	has_meta_key = TRUE;
    if (auto_right_margin && !eat_newline_glitch)
	TTColumns--;		/* do not use last column due to autowrap */
    if (magic_cookie_glitch > 0)		/* a crying shame... */
 	TTColumns -= magic_cookie_glitch;

    if (change_scroll_region)
	SetTT (t_SetScrollRegion,	TISetScrollRegion);

    if (flash_screen)
	SetTT (t_flash,			TIFlash);

    SetTT (t_ResumeTrm,			TIResume);
    SetTT (t_SuspendTrm,		TISuspend);
    SetTT (t_DefSyms,			TIDefSyms);
    SetTT (t_UpdateFrame,		TIUpdateFrame);

    SetTT (t_reset,			TIReset);
    SetTT (t_INSmode,			TIINSmode);
    SetTT (t_HLmode,			TIHLmode);
    SetTT (t_inslines,			TIInsLines);
    SetTT (t_dellines,			TIDelLines);
    SetTT (t_blanks,			TIBlanks);
    SetTT (t_writechars,		TIWriteChars);
    SetTT (t_wipeline,			TIWipeLine);
    SetTT (t_wipescreen,		TIWipeScreen);
    SetTT (t_topos,			TIToPos);
    SetTT (t_delchars,			TIDelChars);

#if TERMINFO
    SetTT (t_cmcostinit,		TIcostinit);
    SetTT (t_cmgoto,			TIgoto);
#endif

    /* Punt if we can't do cursor motion.  Note that the message is not
     * strictly true; we could still get by even if it didn't have direct
     * cursor addressing as long as it had up, left, down, and right.
     * InitCursorMotion will also fail if the terminal has cursor addressing
     * but has a non-null "don't send" string ('ds') and lacks up and left.
     * If you can think of a way to explain all that in one line, by all means
     * do so.
     */
    if (InitCursorMotion () != SUCCEED) {
	PuntDumbTerminal ("it cannot support direct-cursor addressing");
	return (FAIL);
    }

    return (SUCCEED);
}


#else /* GENERICTERM */
    int TrmTERM_dummy;	/* keep symbol table from being empty */
#endif /* GENERICTERM */
