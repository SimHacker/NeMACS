/* morse.c		Morse code sending
 *
 *  MorseSpeed (wpm)	set sending speed in words per minute.
 *			This must be called before MorseSendString
 *			or MorseSendChar.
 *  MorseSendString (s)	send the given zero-terminated string
 *  MorseSendChar (c)	send the given single character
 */

#include "config.h"
#include "defs.h"
#include "Trm.h"	/* TTtone */

/**************   system-specific parts  *************************/

/* A morse element is the atomic time unit that makes up Morse characters.  A
 * dot is one time element long, a dash is three elements long.  The actual
 * length of the timing element is derived from the Morse speed in words per
 * minute.  The element length is recorded in the variable ticks_per_element,
 * in terms of the system clock frequency, which is itself given by
 * ticks_per_second.
 *
 * For each system that is to support the Morse code sender, the following
 * functions must be implemented for use by the portable parts:
 *
 * 	Mark		sound the tone for the given number of Morse elements
 *	Space		be silent for the given number of Morse elements
 */

extern	int ticks_per_morse_element;

/* The following are specific to the Macintosh, and must be
 * implemented differently for other systems.
  */
 
#define ticks_per_second	1000

hidden
Mark (n)
int n;
{
    TTtone (TRUE);
    WaitMS ((int) (ticks_per_morse_element * n));
    TTtone (FALSE);
}

hidden
Space (n)
int n;
{
    WaitMS ((int) (ticks_per_morse_element * n));
}


/**************   portable parts  *************************/

/* The following is supposed to work on all systems.
 */
 

#define elements_per_word	70	/* used in speed calculation */


/* The encoding used here tries to use as few bytes as possible.
 * The following table maps a subrange of the ASCII characters from
 * ',' to 'Z' into their morse representation, encoded as a single byte.
 * The morse representation has the number of elements in the upper three
 * bits of the byte, with the elements themselves in the lower bits.
 * The first element is represented by the lowest-order bit (bit 0),
 * with 0 representing dot and 1 representing dash.  Characters with six
 * elements thus have their last (highest-order) bit overlap the lowest-order
 * count bit.  To accomodate these characters, the count is restricted to
 * be six or less.  That is, if the high-order three bits are all 1's, so
 * that the count would be seven, the count is set to six.
 * Because of this overlap, this scheme cannot encode
 * certain Morse patterns, but fortunately none of the unrepresentable
 * patterns are valid Morse characters.
 *
 * If you add more chars at the front of the table, set FIRST_MAPPED_ASCII
 * to the ASCII code of the character that will then be represented by the
 * first entry in the table.
 */
#define dc(n, p)	(((n) << 5) | p)
#define FIRST_MAPPED_ASCII	','

char
morse_table[] = {
/* ',' */	dc(6, 0x33),	dc(5, 0x11),	dc(6, 0xaa),	dc(5, 0x09),
/* '0' */	dc(5, 0x1f),	dc(5, 0x1e),	dc(5, 0x1c),	dc(5, 0x18),
/* '4' */	dc(5, 0x10),	dc(5, 0x00),	dc(5, 0x01),	dc(5, 0x03),
/* '8' */	dc(5, 0x07),	dc(5, 0x0f),	0,		0,
/* '<' */	0,		0,		0,		dc(6, 0x0c),
/* '@' */	0,		dc(2, 0x02),	dc(4, 0x01),	dc(4, 0x05),
/* 'D' */	dc(3, 0x01),	dc(1, 0x00),	dc(4, 0x04),	dc(3, 0x03),
/* 'H' */	dc(4, 0x00),	dc(2, 0x00),	dc(4, 0x0e),	dc(3, 0x05),
/* 'L' */	dc(4, 0x02),	dc(2, 0x03),	dc(2, 0x01),	dc(3, 0x07),
/* 'P' */	dc(4, 0x06),	dc(4, 0x0b),	dc(3, 0x02),	dc(3, 0x00),
/* 'T' */	dc(1, 0x01),	dc(3, 0x04),	dc(4, 0x08),	dc(3, 0x06),
/* 'X' */	dc(4, 0x09),	dc(4, 0x0d),	dc(4, 0x03),
};

#define Dot()		Mark (1)
#define Dash()		Mark (3)
#define ESpace()	Space (1)		/* inter-element space */
#define CSpace()	Space (3)		/* inter-character space */
#define WSpace()	Space (4)		/* inter-word space */

MorseSendChar (c)
char c;
{
    int	ec, count;

    if (c < FIRST_MAPPED_ASCII) {
	WSpace ();
	return;
    }
    if (c >= 0x60)		/* fold lowercase into uppercase */
	c -= 0x20;
    ec = morse_table[(c - FIRST_MAPPED_ASCII) & 0x7f];
    count = (ec & 0xe0) >> 5;
    if (count == 7)
	count--;
    while (count--) {
	if (ec & 1)
		Dash ();
	else
		Dot ();
	ESpace ();
	ec >>= 1;
    }
    CSpace ();
}

MorseSendString (s)
char *s;
{
    while (*s)
	MorseSendChar (*s++);
}

int ticks_per_morse_element;	    /* clock ticks (sec/60) per element, set
				     * by MorseSpeed based on the system-
				     * specific value ticks_per_second.
				     */

MorseSpeed (wpm)
int wpm;			/* words per minute */
{
    /* ticks/elmnt = (ticks/s * s/min * words/elmnt) / (words/min)  */

    ticks_per_morse_element = ((ticks_per_second*60)/elements_per_word)/wpm;
}


