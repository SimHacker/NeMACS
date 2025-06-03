/* TrmOpus.c	    terminal control module for Opus PC console
 *
 *	Memory mapped video driver - watson @ paninfo.  24/10/86
 *
 *	This driver is for the console of an Opus5 system in a PC, XT, AT,
 * or compatible system.  It takes advantage of two features:
 *
 *	- The PC console is basically a memory-mapped video display.
 *	  This means that there is a section of memory in the DOS system
 *	  that is designated as the screen memory.  Anything written to
 *	  this section of memory will appear on the display automatically.
 *
 *	- The Opus5 Unix implementation includes functions for reading and
 *	  writing to specific DOS memory locations.
 *
 */

#include <stdio.h>
#include "config.h"
#include "defs.h"
#include "Trm.h"

#define cursX cursor.b.l
#define cursY cursor.b.r
#define curs_loc cursor.position
#define cursor_offset (2 * ((int) cursY * 80 + cursX))

typedef union {
    unsigned short position;
    struct {
	unsigned char l, r;
    } b;
} screen_location;

static screen_location cursor, *current_location;

static char CurrentAttribute, *screen_buffer, *blank_screen;

static unsigned short scr_size, scr_loc;

/*  Turn off the inverse attribute (cursor) at the old location. */
hidden
UpdateBegin () {
    static char NormalAttribute = 0x7;

    syswritemem (scr_loc, (unsigned short) cursor_offset + 1,
						&NormalAttribute, 1);
}

/* Turn on the inverse attribute (cursor) at the new location. */
hidden
UpdateEnd () {
    static char BoldAttribute = 0x70;

    syswritemem (scr_loc, (unsigned short) cursor_offset + 1,
				&BoldAttribute, 1);
}

/* Just make a note of what the current mode is. */
hidden
INSmode (new)
boolean new;
{
    TTcurInsMode = new;
}

/* Just make a note of what the current attribute byte is. */
hidden
HLmode (on)
boolean on;
{
    CurrentAttribute = on ? 0x70 : 0x7;
}

/* Accept a string to be written to the display.  If we are currently in
   insert mode, we have to first push the current contents of the line down
   by the appropriate number of characters, allowing the same number of
   characters to "fall off the end".  Then, insert it into alternate
   characters of the screen output buffer, interspersed with the current
   attribute value.  Write this buffer to the display memory at the current
   cursor position, again allowing for different handling of insert and
   overwrite modes, and update the position accordingly.
 */
hidden
writechars (start, end)
register char *start, *end;
{
    register char *c;
    register int n = end - start + 1;
    static char lbuf[160];

    if (TTcurInsMode == m_insert) {
	memcpy (lbuf, screen_buffer + cursor_offset, 160 - (cursX + n) * 2);
	memcpy (screen_buffer + cursor_offset + n * 2, lbuf,
						160 - (cursX + n) * 2);
    }
    for (current_location = screen_buffer + cursor_offset,
	    c = start; c <= end; current_location++, c++) {
	current_location->b.r = CurrentAttribute;
	current_location->b.l = *c;
    }
    syswritemem (scr_loc, (unsigned short) cursor_offset,
			screen_buffer + cursor_offset,
			TTcurInsMode == m_insert ? 160 - cursX * 2 : n * 2);
    cursX += n;
}

/* Insert n blanks on the display.  This is handled exactly the same as
   inserting characters with writechars().
 */
hidden
blanks (n)
register n;
{
    register int i = n;
    static char lbuf[160];

    if (TTcurInsMode == m_insert) {
	memcpy (lbuf, screen_buffer + cursor_offset, 160 - (cursX + n) * 2);
	memcpy (screen_buffer + cursor_offset + n * 2, lbuf,
						160 - (cursX + n) * 2);
    }
    for (current_location = screen_buffer + cursor_offset;
	    i-- > 0; current_location++) {
	current_location->b.r = CurrentAttribute;
	current_location->b.l = ' ';
    }
    syswritemem (scr_loc, (unsigned short) cursor_offset,
			screen_buffer + cursor_offset,
			TTcurInsMode == m_insert ? 160 - cursX * 2 : n * 2);
    cursX += n;
}

/* Insert n blank lines at the current location.  This is actually done by
   moving lines down in our screen buffer, blanking out the required space
   and then updating the display memory.  It would be nice to use a call to
   memcpy() here, but it does not handle overlapping blocks of memory.
 */
hidden
inslines (n) {
    register short l;

    for (l = TTcurScrRegBottom - 1; l > cursY; l--)
	memcpy (screen_buffer + l * 160, screen_buffer + (l - n) * 160, 160);
    memcpy (screen_buffer + cursor_offset, blank_screen, n * 160);
    syswritemem (scr_loc, (unsigned short) cursor_offset,
		 screen_buffer + cursor_offset,
		 TTcurScrRegBottom * 160 - cursor_offset);
}

/* This time we can use memcpy() to update our screen buffer, because the
   blocks to be copied overlap differently.  Just grab a hunk of the screen
   buffer from somewhere lower down, yank it up to the current offset, and
   blank out the end of the buffer.  Then update the display memory.
 */
hidden
dellines (n) {
    memcpy (screen_buffer + cursor_offset,
	    screen_buffer + cursor_offset + n * 160,
	    TTcurScrRegBottom * 160 - (cursor_offset + n * 160));
    memcpy (screen_buffer + (TTcurScrRegBottom - n) * 160, blank_screen, n * 160);
    syswritemem (scr_loc, (unsigned short) cursor_offset,
		 screen_buffer + cursor_offset,
		 TTcurScrRegBottom * 160 - cursor_offset);
}

/* Delete n characters from the current line.  This is easy, just grab
   everything from the current offset plus n to the end of this line,
   rewrite it at the current offset, and blank out the last n characters
   on this line.
*/
hidden
delchars (n) {
    memcpy (screen_buffer + cursor_offset,
	    screen_buffer + cursor_offset + n * 2, 160 - (cursX + n) * 2);
    memcpy (screen_buffer + cursor_offset + (80 - cursX - n) * 2,
						blank_screen, n * 2);
    syswritemem (scr_loc, (unsigned short) cursor_offset,
		 screen_buffer + cursor_offset, 160 - cursX * 2);
}

/* Just make a note of the new cursor location */
hidden
topos (row, column)
{
    cursX = column - 1;
    cursY = row - 1;
}
/* Set the current window size to n.  We just make a note of the size, which
 * will be used in other fuctions to determine the end of the screen.
 */
hidden success
setscrollregion (n)
{
    if (n <= 0 || n > 25)
	n = 25;
    TTcurScrRegBottom = n;
    return (SUCCEED);
}

/* Set things to a known state -
 *	Hide the hardware cursor off the display
 *	Clear the screen
 *	Set the current attribute to normal
 *
 * Note that when we write the cursor address to DOS memory location 0x450,
 * the cursor does not actually move there until DOS sees the next output
 * to the display.  This is a pain, because the Opus console driver keeps
 * its own record of the cursor location, which it writes back to DOS after
 * each screen update.  Therefore, if we write through the Opus driver the
 * cursor does not end up where we wanted it, but rather where the Opus
 * console driver thinks it is.  So, we have to use doswrite() to send one
 * character directly to the DOS console driver, which then puts the cursor
 * where we wanted it.
 */
hidden
reset ()
{
    cursY = 26;
    cursX = 0;
    syswritemem ((unsigned short) 0, (unsigned short) 0x450,
						&cursor.position, 2);
    doswrite (0, " ", 1);
    TTcurScrRegBottom = 25;
    HLmode (FALSE);
    wipescreen();
}

/* Clean up for exiting -
 *	Put the hardware cursor back at the bottom of the display.
 */
hidden
cleanup ()
{
    Fprintf (stderr, "[25H");
}

/* Clear to the end of the current line, by writing an appropriate number
   of nulls to the display memory.
 */
hidden
wipeline ()
{
    register short n = (80 - cursX) * 2;

    memcpy (screen_buffer + cursor_offset,
			blank_screen, n);
    syswritemem (scr_loc, (unsigned short) cursor_offset,
			screen_buffer + cursor_offset, n);
}

/* Clear the display, by writing nulls to all the display memory. */
hidden
wipescreen ()
{
    register short i;

    cursX = cursY = 0;
    memcpy (screen_buffer, blank_screen, scr_size);
    syswritemem (scr_loc, (unsigned short) 0, screen_buffer, scr_size);
}

/* Visible bell - It is very difficult (impossible?) to flash the entire
   console display.  Besides, flashing displays are hideous.  Here we just
   run across the minibuf turning it into reverse video, then run across it
   again turning it back to normal video.  Two nice points:  because the
   attribute bytes are independent of the character bytes, we don't have to
   worry about anything that might be currently displayed in the minibuf,
   and because we make individual calls to syswritemem() for each byte, the
   overhead of the system call slows things down enough to make it visible.
 */
hidden
flash () {
    register short i, offset = 24 * 160 + 1;
    unsigned char Normal = 0x7, Reverse = 0x70;

    for (i = 0; i < 80; i++)
	syswritemem (scr_loc, (unsigned short) offset + 2 * i, &Reverse, 1);
    for (i = 0; i < 80; i++)
	syswritemem (scr_loc, (unsigned short) offset + 2 * i, &Normal, 1);
}

/* Sound the bell.  I actually just put this in for fun and education.
 */
beep () {
    unsigned short s, f;

    s = sysreadio ((unsigned int) 0x61);
    f = 1193280L / 1250;
    syswriteio ((unsigned int) 0x43, 0xb6);
    syswriteio ((unsigned int) 0x42, f & 0x7f);
    syswriteio ((unsigned int) 0x42, (f & 0x7f00) >> 8);
    syswriteio ((unsigned int) 0x61, s | 3);
    for (f = 0 ; f < 15000 ; f++) ;
    f = 1193280L / 1100;
    syswriteio ((unsigned int) 0x43, 0xb6);
    syswriteio ((unsigned int) 0x42, f & 0x7f);
    syswriteio ((unsigned int) 0x42, (f & 0x7f00) >> 8);
    syswriteio ((unsigned int) 0x61, s | 3);
    for (f = 0 ; f < 15000 ; f++) ;
    syswriteio ((unsigned int) 0x61, s);
}

/* Delay for n/10'ths of a second.  We can't use the standard sitfor for
   two reasons; first, it sends nulls to the display, which really screws
   up the console, and second, this thing is memory-mapped video, so there
   is no "baud rate" such as the standard routine depends on to figure out
   how long it takes to send characters out.

   The method we use is clearly garbage, but the fact is that this is never
   used for anything that is really time sensitive, it is just used to help
   with display tricks like sitting on a matching paren for a short time.
*/
hidden
sitfor (n) {
    register short i;

    while (n--)
	for (i = 0; i < 10000; i++)
		;
}

/* Set up the driver, including -
 *	Determine the video mode, and thus the display memory location
 *	Determine how large the video memory is
 *	Allocate and initialize a buffer to be used to clear the display
 *	Allocate a buffer for screen updating.
 */
visible int
TrmOpus (term)
char *term;
{
    char *c, m;
    unsigned short i;

    TTdriverName		= "TrmOpus";

    sysreadmem ((unsigned short) 0, (unsigned short) 0x449, &m, 1);
    scr_loc			= m == 7 ? 0xb000 : 0xb800;
    sysreadmem ((unsigned short) 0, (unsigned short) 0x44C, &scr_size, 2);
    screen_buffer = malloc (scr_size);
    c = blank_screen = malloc (scr_size);

    for (i = 0; i < scr_size; i++)
	*c++ = '\0';

    TTLines			= 25;
    TTColumns			= 80;

    SetTT (t_Suspend,		cleanup);

    SetTT (t_SetScrollRegion,	setscrollregion);
    SetTT (t_UpdateBegin,	UpdateBegin);
    SetTT (t_UpdateEnd,		UpdateEnd);
    SetTT (t_beep,		beep);
    SetTT (t_flash,		flash);
    SetTT (t_wait,		sitfor);

    SetTT (t_topos,		topos);
    SetTT (t_reset,		reset);
    SetTT (t_INSmode,		INSmode);
    SetTT (t_HLmode,		HLmode);
    SetTT (t_inslines,		inslines);
    SetTT (t_dellines,		dellines);
    SetTT (t_blanks,		blanks);
    SetTT (t_wipeline,		wipeline);
    SetTT (t_wipescreen,	wipescreen);
    SetTT (t_delchars,		delchars);
    SetTT (t_writechars,	writechars);

    TTICov = TTDCov		= 2;
    TTILov = TTDLov		= 4;

    return (SUCCEED);
}


