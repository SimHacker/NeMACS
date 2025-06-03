/* KeyName.c	random assortment of functions
 *
 *            Copyright(c) 1984,1985      Unipress Software, Inc.
 *            Copyright(c) 1981,1980      James Gosling
 *
 * KeyToStr	Convert a set of characters into a human-readable string.
 * InitOpt	Sets up any functions and defaults needed.
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "buffer.h"
#include "exob.h"

#include "meta.h"
#include "abbrev.h"		/* for KEYPADABBREV */
#include "Trm.h"		/* FNcharWidths (used by IsGraphic) */
#include "DspTextFrame.h"	/* IsGraphic */


SysIntVar       ExpandKeypadAbbrevs;	/* If TRUE, keytop labels of keypad
					 * keys will be displayed by KeyToStr.
					 * If FALSE, they will be displayed as
					 * their raw key sequence.
					 */

/***************************************************************************\
* 									    *
* 			    KeyTop Labels				    *
* 									    *
\***************************************************************************/

/* keypadexpand
 * 
 * This function will check to see if the human readable string of keystrokes
 * has any abbreviations inside it.  At the moment this is used for terminals
 * that have function keys that send bunches of control characters; thus you
 * can set up abbrevs so that 'ESC-[-f' will be seen as 'F11' when doing a
 * (describe-bindings)
 */
hidden char    *
keypadexpand (buf)
char           *buf;
{
    extern char    *AbbrevExpansion ();
    char           *p, *sp = buf;
    int             llen, i = 0;

#if KEYPADABBREV	    /* see abbrev.h */
    {
	ABBREVTABLE *a	= mode_cache.md_abbrev;
	boolean am	= mode_cache.md_AbbrevOn;

	mode_cache.md_abbrev = &KeyPadAbbrev;
	mode_cache.md_AbbrevOn	= TRUE;
	p = AbbrevExpansion (buf);

	mode_cache.md_abbrev	= a;
	mode_cache.md_AbbrevOn	= am;
    }
#else
    p = AbbrevExpansion (buf);
#endif

    if (p == NULL) {
	llen = strlen (buf);
	while (i < llen) {
	    while (i < llen && buf[i] != '-')
		i++;
	    buf[i] = '\0';
	    if (p = AbbrevExpansion (sp)) {
		char            rest[201];

		if (i == llen)
		    Strcpy (sp, p);
		else {		/* replace the abbrev with the phrase */
		    Strcpy (rest, &buf[i + 1]);
		    Sprintf (sp, "%s-%s", p, rest);
		    i = strlen (buf) - strlen (rest);
		    sp = buf + i;
		    llen = strlen (buf);
		}
	    } else if (i != llen)
		buf[i++] = '-';
	}
    } else
	Strcpy (buf, p);
    return (buf);
}


/* KeyToStr
 *
 * Given a set of characters, This function will expand them to 
 * a human-readable string.  Any control characters will be 
 * returned as a caret (^) and then the ascii character.  For 
 * example a control-A will be returned as ^A.  Also esc or meta
 * characters will be expanded to ESC or META.  There will be a 
 * dash (-) between keymaps.  For instance, META-^X-^T means that
 * starting at the META keymap look for the ^X keymap, then execute
 * the function bound to the control T.
 */
visible char   *
KeyToStr (keys, len)
register char  *keys;
register int    len;
{
    static char     buf[MAXKEYSEQLEN + 1];
    register char  *p = buf;

    if (len == 0)
	return ("[null key sequence]");

    while (--len >= 0) {
	register int c = *keys;
	
	if (p > &buf[sizeof (buf) - 5])
	    return ("[long key sequence]");

	if (c == '\n') {
	    *p++ = 'N';
	    *p++ = 'E';
	    *p++ = 'W';
	    *p++ = 'L';
	    *p++ = 'I';
	    *p++ = 'N';
	    *p++ = 'E';
	} else
	if (c == '\r') {
	    *p++ = 'R';
	    *p++ = 'E';
	    *p++ = 'T';
	    *p++ = 'U';
	    *p++ = 'R';
	    *p++ = 'N';
	} else
	if (c == ' ') {
	    *p++ = 'S';
	    *p++ = 'P';
	    *p++ = 'A';
	    *p++ = 'C';
	    *p++ = 'E';
	} else
#if	NEW_META
	if (c == KBDmetaPrefixChar) {
	    *p++ = 'M';
	    *p++ = 'E';
	    *p++ = 'T';
	    *p++ = 'A';
	}
#else	/* NEW_META */
	if (c == 033) {
	    *p++ = 'E';
	    *p++ = 'S';
	    *p++ = 'C';
	}
#endif	/* NEW_META */
#if KANJI
	else if (IsKanji (c)) {
	    if (len == 0) {
		*p++ = '\\';
		*p++ = ((c >> 6) & 3) + '0';
		*p++ = ((c >> 3) & 7) + '0';
		*p++ = (c & 7) + '0';
	    } else {
		*p++ = c;
		*p++ = *keys++;
		len--;
	    }
	}
	else if (IsKana(c))
	    *p++ = c;
#endif /* KANJI */
	else if (! IsGraphic (c)) {
	    if (c > 0177) {
		*p++ = '\\';
		*p++ = ((c >> 6) & 3) + '0';
		*p++ = ((c >> 3) & 7) + '0';
		*p++ = (c & 7) + '0';
	    } else {
		*p++ = '^';
		*p++ = (c == DEL) ? '?' : (c | 0100);
	    }
	} else
	    *p++ = c;
	keys++;
	if (len > 0)
	    *p++ = '-';
    }
    *p = '\0';
    return (ExpandKeypadAbbrevs ? keypadexpand (buf) : buf);	/* {12} */
}

hidden WiredFunction
WKeyToStr ()
{
    register char  *s, *ps;

    if (StringArg (1) == FAIL)
	return (0);
    s = KeyToStr (ResultString, (int) ResultLength);
    DoMalloc (ps, (char *), strlen (s)+1, return (0), "WKeyToStr:s");
    Strcpy (ps, s);
    SetResultString (ps, FREE);
    return (0);
}



visible
SymsOfKeyName ()
{
    ExpandKeypadAbbrevs = TRUE;

    DefIntVar ("expand-keypad-abbrevs",		&ExpandKeypadAbbrevs);

    DefOperator ("keys-to-string",	WKeyToStr);
}
