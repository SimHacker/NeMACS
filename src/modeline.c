/* modeline.c		buffer modeline construction
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module is responsible for generating the modeline for each window,
 * based on the global state of the session and on characteristics of the
 * window's buffer.
 *
 *  ModeLine	generates the modeline for the given window, which is assumed
 *		to be associated with the current buffer.
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "SysTty.h"	    /* TTYslowTerminal */
#include "emalloc.h"
#include "buffer.h"
#include "keyboard.h"	    /* CMDrecurseDepth, MinbufDepth, KMremembering */
#include "DspTextFrame.h"   /* TFfirstVisible, TFlastVisible */
#include "window.h"
#include "exob.h"	    /* DefOperator */

#include "states.h"


#define SHOWMAIL 0 && SYS_UNIX	/* TRUE to display "mail" in modeline */
				/* This will soon die the death it deserves. */
#if SHOWMAIL
#   include "portfile.h"	/* includes <sys/stat.h> */

#   if SYS_III || SYS_V
#	define USERMBOX    "/usr/mail/"
#   else
#	define USERMBOX    "/usr/spool/mail/"
#   endif
    hidden char mbox[20];
#endif


SysIntVar       DisplayFilePercentage;	/* TRUE if the file % should be in
					   the mode line. (SJF) */

SysIntVar       ShowFilenameInModeLine;	/* -1 for full path name, 0 for no
					   name, 1 for relative pathname */
SysIntVar       ShowLineNumberInModeLine;   /* TRUE to show line numbers */
SysIntVar       ShowTimeInModeLine;	/* TRUE if time should be displayed */

hidden char     GlobalModeString[MAXGMODESTRLEN + 1];
				/* The global-mode-string variable */

extern char *ModeTime ();	/* defined in system.c */

/*********************  auxiliary modeline functions  *********************/

/* These are used by ModeLine to generate pieces of the modeline.
 */

hidden int
ModeIf (w, c)
struct window  *w;
char            c;
{
    switch (c) {
    default:
	return (FAIL);
    case 'a':
	return ((int) mode_cache.md_AbbrevOn);	/* abbrev mode */
    case 'b':
	return (WinIsBottom (w));		/* bottom window */
    case 'c':
	return ((int) mode_cache.md_FoldCase);	/* case-fold-search */
    case 'd':
	return (KMremembering);			/* defining keyboard macro */
    case 'e':
	return (CMDrecurseDepth > CMDminibufDepth); /* inside recursive edit */
    case 'f':
	return (TFfirstVisible);		/* first character is */
    case 'l':
	return (TFlastVisible);			/* last character is */
    case 'm':
	return ((int) modified_buffer_cache);	/* buffer-is-modified */
    case 'n':					/* narrowed */
	return ((int) (mode_cache.md_HeadClip > 1 || MD_TAILCLIP)); 
    case 'o':
	return ((int) mode_cache.md_Overwrite);	/* overwrite-mode */
    case 'r':
	return ((int) mode_cache.md_ReadOnly);	/* read-only */
    case 's':
	return (ShowFilenameInModeLine != 0);	/* guess */
    case 't':
	return (WinIsTop (w));			/* top window */
    }
}

hidden char    *
ModePercent (w)
struct window *w;
{
    static char     lbuf[20];
    register bufpos n = s1_cache + s2_cache;
    register bufpos d = (w == curWin) ? dot : ToMark (w->w_dot);

    if (d <= 1)
	Sprintf (lbuf, "Top");
    else if (d > n)
	Sprintf (lbuf, "Bottom");
    else
	Sprintf (lbuf, "%2d%%", (int) ((d - 1) * 100 / n));
    return (lbuf);
}

hidden char    *
ModeLineNumber ()
{
    static char     lbuf[10];

    Sprintf (lbuf, "%d", (int) CalcLineNumber (dot));
    return (lbuf);
}

/***********************************************************************\
* 								        *
*			Modeline generation				*
* 								        *
\***********************************************************************/


/* ModeLine constructs the modeline for the current buffer, which is assumed
 * to be associated with the window w.  The modeline will be left in the
 * buffer lbuf, and will be a maximum of buflen characters long.  It is
 * guaranteed to be zero-terminated even if it won't all fit in the given
 * buffer.
 */
visible
ModeLine (dbuf, buflen, w)
register char *dbuf;
int buflen;
register struct window *w;
{
    char	    tbuf[20];
    register char  *buflim;		/* last char in buffer we can fill */
    register char  *s;
    register char  *str;
    register char   c;
    int             width;
    int		    negative = FALSE;


#define ModeC(c) if (dbuf > buflim) goto out; else *dbuf++= c

    s = mode_cache.md_ModeFormat;
    buflim = dbuf + buflen - 1;
    while (c = *s++)
	if (c == '%') {
	    str = NULL;
	    width = 0;
	    if (*s == '-') {
		negative = TRUE;
		s++;
	    }
	    while (isdigit (c = *s++))
		width = width * 10 + (c - '0');
	    switch (c) {
	    default:
		ModeC (c);
		break;
	    case 0:
		goto out;
	    case 'b':
		str = bf_cur->b_name;
		break;
	    case 'f':
		{
		    extern char    *RelativeFN ();

		    str = ShowFilenameInModeLine ? BufferFileName (bf_cur)
			: "";
		    if (ShowFilenameInModeLine > 0)
			str = RelativeFN (str);
		    if (str == NULL)
			str = "[None]";
		}
		break;
	    case 'L':
		str = ShowLineNumberInModeLine ? ModeLineNumber () : "";
		break;
	    case 'S':		/* {9} */
		{
		    /* expand only in bottom window */
		    tbuf[0] = WinIsBottom (w) ? GlobalState : ' ';
		    tbuf[1] = '\000';
		    str = tbuf;
		    break;
		}
	    case 't':
		str = ShowTimeInModeLine ? ModeTime () : "";
		break;
	    case '*':
		str = modified_buffer_cache ? "*" : "";
		break;
	    case 'p':
		str = DisplayFilePercentage ? ModePercent (w) : "";
		break;
	    case 'm':
		str = mode_cache.md_ModeString;
		break;
	    case 'M':
		str = GlobalModeString;
		break;
	    case 'D':
		Sprintf (tbuf, "%d", CMDrecurseDepth - CMDminibufDepth);
		str = tbuf;
		break;
	    case '[':
		{
		    int depth = CMDrecurseDepth - CMDminibufDepth;
		    str = depth > 10 ? "*[" : ("[[[[[[[[[[" + 10) - depth;
		    break;
		}
	    case ']':
		{
		    int depth = CMDrecurseDepth - CMDminibufDepth;
		    str = depth > 10 ? "*]" : ("]]]]]]]]]]" + 10) - depth;
		    break;
		}
#if SHOWMAIL
	    case 'P':
		{
		    struct	    stat sbuf;

		    str = (*mbox && !stat (mbox, &sbuf) && sbuf.st_size &&
					    sbuf.st_atime <= sbuf.st_mtime ) ?
					"Mail" : "";
		}
		break;
#endif
	    case '<':
		{
		    register int    doit;

		    doit = ModeIf (w, (c = *s++) | 040);
		    if (doit == FAIL)
			str = "[bogus format]";
		    if (c == (c | 040) ? !doit : doit)
			goto SkipCode;
		    break;
		}
	    case '|':
	SkipCode:
		{
		    register int    depth = 0;

		    while (c = *s++)
			if (c == '%') {
			    switch (*s++) {
			    case '<':
				depth++;
				if (*s)
				    s++;
				break;
			    case '>':
				depth--;
				break;
			    case '|':
				if (!depth)
				    depth--;
				break;
			    }
			    if (depth < 0)
				break;
			}
		}
		if (c == 0)
		    s--;
		break;
	    case '>':
		break;
	    }
	    if (str) {
		if (negative && width) {
		    if ((negative = strlen (str)) > width)
			str += negative - width;
		    else {
			while (width > negative) {
			    width--;
			    ModeC (' ');
			}
		    }
		}
		while (*str) {
		    ModeC (*str++);
		    if (--width == 0)
			break;
		}
		while (--width >= 0)
		    ModeC (' ');
	    }
	} else
	    ModeC (c);
out:
    *dbuf++ = '\0';
}

/* This returns as an extension language string the expansion of the current
 * window's modeline.  Note that because this is not called from within
 * DumpWin, TFfirstVisible and TFlastVisible may not be set properly so the
 * %<f...> and %<l...> conditional formats may not be expanded to reflect the
 * way the window really looks.
 */
WCurrentModeline ()
{
    struct buffer *oldb = bf_cur;
    char *p;

    DoMalloc (p, (char *) , MAXDSPLINELEN, return (0), "WCurrentModeline");
    SetBfp (curWin->w_buf);
    ModeLine (p, MAXDSPLINELEN, curWin);
    SetResultString (p, FREE);
    SetBfp (oldb);
    return (0);
}

/***********************************************************************\
* 								        *
*			Module initialization				*
* 								        *
\***********************************************************************/

InitModeLine ()
{
#if SHOWMAIL
    extern char *getlogin ();
    char *p;

    if (p = getlogin()) {
	Strcat (strcpy (mbox, USERMBOX), p);
    } else
	*mbox = '\0';
#endif
}

SymsOfModeLine ()
{
    DisplayFilePercentage = !TTYslowTerminal;
    ShowFilenameInModeLine = TRUE;
    ShowLineNumberInModeLine = FALSE;
    ShowTimeInModeLine = FALSE;

    DefIntVar ("display-file-percentage",	&DisplayFilePercentage);
    DefIntVar ("show-filename-in-mode-line",	&ShowFilenameInModeLine);
    DefIntVar ("show-line-number-in-mode-line",	&ShowLineNumberInModeLine);
    DefIntVar ("show-time-in-mode-line",	&ShowTimeInModeLine);

    GlobalModeString[0]	= '\0';
    DefStrVar ("global-mode-string",		GlobalModeString);

    DefOperator ("current-mode-line-string", WCurrentModeline);
}
