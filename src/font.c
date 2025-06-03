/* font.c	high-level font selection
 *
 *		Copyright(c) 1986	Unipress Software, Inc.
 *
 * This file selects the font to use for the Emacs session.  It will
 * eventually be extended to manage more than one font.
 */
#include <ctype.h>	    /* isdigit */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"	    /* DoFree only */
#include "stringdefs.h"	    /* rindex */

#include "Trm.h"	/* EmacsFont TTSetFont, DFscreenGarbaged, IsGraphic */

#include "exob.h"



/***************************************************************************\
* 									    *
*		  Create and destroy EmacsFont objects			    *
* 									    *
\***************************************************************************/


FontIndex  curFontIndex;
EmacsFont *curFont;

hidden	EmacsFont  *rootFont;
hidden	boolean	    rootIsZombie;   /* TRUE if rootFont is now a zombie */

#define IsValidFontIndex(trm, fi) \
	(trm && (fi) >= 0 && (fi) < MAXFONTS && ((trm)->t_fonts)[(fi)] != NULL)


/* NewFont creates a new EmacsFont object as implied by the given full font
 * name.  Our convention for font names is to use a string of the form
 * "font.ps", where font names a font family, such as the default "Courier",
 * and ps names the desired point size.  Either part of the name may be
 * missing (along with the separating "."), in which case the most recent (or
 * a default) value is used for the omitted piece.
 *
 * When invoked for the first time with a parentTrm of -1 (this is done by
 * InitFont), creates a "zombie root" font and makes it current.  This font is
 * for use before the first Trm is created.  When the first Trm is created,
 * NewTrm will call NewFont to create the default font on that Trm.  This will
 * take over the zombie root font and turn it into a real font.
 */
FontIndex
NewFont (givenname, parentTrm)
char *givenname;
{
    register FontIndex	fi = 0;
    register char      *name;
    register EmacsFont *fn;
    register char      *cp;
    register Trm       *trm;

    trm = (parentTrm != FAIL) ? Trms[parentTrm] : NULL;

    if (trm) {
	/* Find an unused slot in the font table and take it over, or raise an
	 * error and return if there are no slots left.
	 */
	for (fi = 0; fi < MAXFONTS; fi++)
	    if (!trm->t_fonts[fi])
		break;
	if (fi == MAXFONTS) {
	    errorstr ("Too many fonts (max MAXFONTS )");
	    return (FAIL);
	}
    }

    /* If we have created a root previously and it is still a zombie, then
     * take it over and turn it into a real live font.  Otherwise, allocate a
     * new font and enter it into the table.
     */
    if (rootFont && rootIsZombie) {
	fn = rootFont;
	fi = 0;
    } else {
	DoMalloc (fn, (EmacsFont *), sizeof (EmacsFont), return (FAIL),
		  "NewFont");

	fn->fn_fontIndex = fi;
	if (fi == 0) {
	    rootFont = curFont = fn;	/* we just created the rootFont */
	    rootIsZombie = TRUE;	/* which is initially a zombie */
	    curFontIndex = 0;
	}
    }
    name = fn->fn_fullName;

    name[0] = '\0';
    strncpy (name, givenname ? givenname : "DefaultFont.0", MaxFontNameLen);

    fn->fn_familyName[0] = '\0';
    fn->fn_pointSize = 0;

    /* Dissect the argument into name and point size pieces.
     */
    if (cp = rindex (name, '.')) {	/* We've been given both pieces. */
	int famlen = cp - name;

	if (strlen (cp))
	    fn->fn_pointSize = atoi (cp + 1);
	Bcopy (name, fn->fn_familyName,famlen);
	fn->fn_familyName[famlen] = '\0';

    } else {			    /* One or the other piece is missing. */

	if (isdigit (*name) || (*name >= '0' && *name <= '9')) {
	    /* Assume pointsize -- rules out numeric font names. */
	    fn->fn_pointSize = atoi (name);
	} else {
	    /* Assume font name, but watch out for null string. */
	    if (*name)
		Strcpy (fn->fn_familyName, name);
	}
    }

    /* Set default set of displayable characters to the traditional ASCII set
     * of printing characters, and set the line-ending characters to RETURN
     * and NEWLINE.  If the font has different attributes, the Trm's
     * OpenFont function will fill the table in itself, below.
     */
    {
	register i;
	Bzero (fn->fn_charWidths, sizeof (fn->fn_charWidths));
	for (i = 0x20; i < 0x7f; ) (fn->fn_charWidths)[i++] = 1;
    }
    fn->fn_parentTrm = parentTrm;	/* -1 if zombie root */

    /* If we're creating a non-zombie font, associate it with the parent
     * terminal.
     */
    if (trm) {
	if ((*trm->t_OpenFont) (fn) != SUCCEED) {
    	    DoFree (fn,"FontOpenFailed");
	    return (FAIL);
	}

	trm->t_fonts[fi] = fn;
	trm->t_numFonts++;
	rootIsZombie = FALSE;
    }

    Sprintf (fn->fn_fullName, "%s.%d", fn->fn_familyName, fn->fn_pointSize);

    return (fi);
}

/* SetFrameFont makes current the font whose index is given.
 */
visible
SetFrameFont (fi)
FontIndex fi;
{
    if (!IsValidFontIndex (curTrm, fi))
	return;

    if (rootIsZombie) {
	curFontIndex = 0;
	curFont = rootFont;
	return;
    } 
    curFontIndex = fi;
    curFont = TTfonts[fi];
    
    if (fi == curFrame->df_curFontIndex 
	    && curFont->fn_parentTrm == curTrmIndex)
	return;
    TTSetFrameFont (curFont);
    curFrame->df_curFontIndex = fi;
}

visible
DestroyFont (fi)
FontIndex fi;
{
    register Trm *trm = curTrm;

    if (fi == 0 && rootIsZombie)
	return;

    if (IsValidFontIndex (trm, fi)) {
	register EmacsFont *fn;

	(*trm->t_CloseFont) (fn = trm->t_fonts[fi]);
	if (fi != 0)
	    DoFree (fn, "DestroyFont");
	trm->t_fonts[fi] = NULL;
	trm->t_numFonts--;
    }
    if (fi == 0) {
	rootIsZombie = TRUE;
	rootFont->fn_parentTrm = FAIL;
    }
}



/***************************************************************************\
*									    *
* 			    Wired functions				    *
*									    *
\***************************************************************************/

#if CHANGEFONT

/* open-font creates a new font object based on the given name, makes it
 * current, and returns the font index assigned to the new font.
 */
hidden WiredFunction
WOpenFont ()
{
    register char *name = getstr (FALSE, ": open-font (family.size) ");

    if (!Emacs_Err) {
	register EmacsFont *fn;
	register FontIndex fi = MAXFONTS;

	while (fi-- > 0) {
	    if (fn = TTfonts[fi]) {
		if (strcmp (fn->fn_fullName, name) == SAME) {
		    SetResultInteger (fi);
		    return (0);		/* font is already open! */
		}
	    }
	}
	SetResultInteger (NewFont (name, curTrmIndex));
    }
    return (0);
}

hidden WiredFunction
WCloseFont ()
{
    register FontIndex fi = getnum (": close-font (index) ");

    if (!Emacs_Err)
	DestroyFont (fi);
    return (0);
}

hidden WiredFunction
WSwitchToFont ()
{
    register FontIndex fi = getnum (": switch-to-font (index) ");

    if (!Emacs_Err)
	SetFrameFont (fi);
    return (0);
}

hidden WiredFunction
WNextFont ()
{
    FontIndex fi = curFontIndex;
    int i = MAXFONTS;

    while (i--) {
	if (++fi >= MAXFONTS)
	    fi = 0;
	if (TTfonts[fi])
	    break;
    }
    SetFrameFont (fi);
    SetResultInteger (curFontIndex);
    return (0);
}

hidden WiredFunction
WFontName ()
{
    int fi = getnum (": font-name (index) ");

    if (!Emacs_Err && IsValidFontIndex (curTrm, fi)) {
	EmacsFont *fn = TTfonts[fi];

	SetResultString (fn->fn_fullName, NOFREE);
    }
    return (0);
}

IntFunc (WCurrentFont,	    curFontIndex);
IntFunc (WNumberOfFonts,    TTnumFonts);

#endif  /* CHANGEFONT */

/* WCharIsGraphic allows extension language programs to inquire whether a
 * given character has a graphic rendition in the current font, and to force
 * it to be used or unused.
 */
hidden WiredFunction
WCharIsGraphic ()
{
    register unsigned int c = ((unsigned int) NumericArg (1)) & 0xff;
    int rv;

    if (Emacs_Err || c > 0xff)
	return (0);
    rv = FNcharWidths[c];
    if (HasArg (2)) {
	int isgraphic = (int) NumericArg (2);
	if (!Emacs_Err)
	    FNcharWidths[c] = isgraphic;
    }
    SetResultInteger (rv);
    return (0);
}


/***************************************************************************\
* 									    *
*		    Init, Suspend, Resume, and Quit			    *
* 									    *
\***************************************************************************/

/* InitFont creates a "zombie root" font and makes it current.  This font is
 * for use before the first Trm is created.  When the first Trm is created,
 * NewTrm will call NewFont to create the default font on that Trm.  This will
 * take over the zombie root font and turn it into a real font.
 */
InitFont ()
{
    extern char *ForcedFontName;

    (void) NewFont (ForcedFontName, FAIL);
}

visible
SymsOfFont ()
{
#if CHANGEFONT
    DefOperator ("open-font",		WOpenFont);
    DefOperator ("close-font",		WCloseFont);
    DefOperator ("current-font",	WCurrentFont);
    DefOperator ("font-name",		WFontName);
    DefOperator ("number-of-fonts",	WNumberOfFonts);
    DefOperator ("next-font",		WNextFont);
    DefOperator ("switch-to-font",	WSwitchToFont);
#endif
    DefOperator ("char-is-graphic",	WCharIsGraphic);
}

