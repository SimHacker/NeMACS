/* typein.c	reads words, numbers, strings, keys, etc. as typein
 *
 *		Copyright(c) 1987,1986	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module reads various items from keyboard using the typein
 * mechanism.  The default typein method is to display a prompt in the
 * minibuffer and read the typed characters into it.  See minibuf.c.
 *
 * StrToInt	    converts a string to a number (octal or decimal)
 * shrink	    chops trailing whitespace from strings
 * getnum	    get a number from keyboard or arg list
 * getstr	    get a string from keyboard or arg list
 * GetCStr	    get a counted string
 * yes		    asks a yes or no question of user
 * getword	    get a word (with help) from keyboard or arg list
 */

/* +++ CONFIG +++ */

#define GETTTYDEFAULT	TRUE	    
				    /* If TRUE, the get-tty-xxx functions
				     * accept a default typein string as
				     * their second argument.
				     *
				     * If FALSE, the get-tty-xxx functions
				     * concat all their arguments and use
				     * them as the prompt.  Use this for
				     * compatibility with old MLisp
				     * libraries, or better yet, fix the
				     * old libraries!
				     */
/* --- CONFIG --- */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"

#include "exob.h"
#include "mlgen.h"		/* for Generate */
#include "mldebug.h"

#include "window.h"

#include "keyboard.h"		/* for PushInputSource, MAPglobal */

#include "meta.h"
#include "states.h"



SysIntVar       AutoHelp;	/* True iff ambiguous or misspelled words
				 * should create a help window (DJH)
				 */
SysIntVar	AutoFileHelp;	/* True iff ambiguous or misspelled file names
				 * should create help window
				 */
visible char   *TypeinClient;	/* holds the name of the function that most
				 * recently invoked a typein command.  This is
				 * returned by the &typein-client function.
				 * Each typein mechanism is supposed to set
				 * this.
				 */

SysIntVar   DefaultsSimulateTypein;
				/* If defaults-simulate-typein is nonzero,
				 * then functions that read typein from the
				 * user will offer their default by acting as
				 * if the user had just typed the default; the
				 * user can accept it by typing RETURN, or
				 * they can edit it, or even remove it
				 * completely with ^U.
				 * 
				 * If defaults-simulate-typein is zero, then
				 * functions that read typein will offer
				 * their default by displaying it in
				 * square brackets after the prompt.  The
				 * user can accept it by typing RETURN, or
				 * SPACE to fill in the default as if they
				 * had typed it, so they can then edit it.
				 */


/*******************************************************************\
* 								    *
* 			 Miscellaneous functions		    *
* 								    *
\*******************************************************************/


/* StrToInt 
 */
visible bufpos
StrToInt (answer)
char           *answer;
{
    register char  *p = answer;
    register bufpos n = 0;
    register int    neg = 0, base = 10;

    if (STRNULL (p))
	return (0);
    while (isspace (*p))	/* Skip leading spaces */
	p++;
    /* {4} convert the string to lower case. */
    {
	char           *p2;

	for (p2 = p; *p2; p2++)
	    if (isupper (*p2))
		*p2 = tolower (*p2);
    }
    if (*p >= 'a') {		/* {4} */
	register int    len = strlen (answer);

	if (strncmp (answer, "on", len) == SAME || strncmp (answer, "true", len) == SAME)
	    return (TRUE);
	if (strncmp (answer, "off", len) == SAME || strncmp (answer, "false", len) == SAME)
	    return (FALSE);
    }
    while (isspace (*p) || *p == '+' || *p == '-')
	if (*p++ == '-')
	    neg = !neg;
    if (*p == '0')
	base = 8;

    while (isdigit (*p))
	n = n * base + *p++ - '0';
    if (*p && (*p != ' ') && (*p != '\t'))	/* {4} */
	error2 (Err_notanumber, answer);
    return (neg ? -n : n);
}				/* StrToInt */


/* StripTrailingBlanks strips the trailing blanks from the end 
 * of the given string. This function needs the file ctype.h.
 */
hidden char   *
StripTrailingBlanks (str)
char           *str;
{
    short           le;

    if (!STRNULL (str)) {
	le = strlen (str) - 1;
	while (isspace (str[le]))
	    le--;
	str[++le] = '\0';
    }
    return (str);
}



/***********************************************************************\
* 								        *
* 		 Reading strings, numbers, yes/no			*
* 								        *
\***********************************************************************/


/* getnum   reads a number from the terminal with prompt string s.
 */
visible bufpos
getnum (s)
char           *s;
{
    register bufpos n;

#if FULL_EMACS
    if (!interactive) {
	/* We are being called from an Mlisp-called function.  Instead of
	 * prompting for a string we evaluate it from the argument list.
	 */
	PushPfxArg (1, NoArg);
	    n = NumericArg (EI.Nis);
	PopPfxArg ();
	return (n);
    }
#endif
    n = StrToInt (StripTrailingBlanks (BrGetstr (TRUE, "", s)));
#if GENERATE
    if (Generate)
	GenIntC ((long) n);	/* add number to generated MLisp */
#endif
    return (n);
}				/* getnum */

/* getnumDefault reads a number from the terminal with prompt string s.  If
 * NULL is returned, then default value d is used.  interactive use only.
 */
visible bufpos
getnumDefault (s, d)
char           *s;
register bufpos d;
{
    register bufpos n;

#if FULL_EMACS
    if (!interactive) {
	/* We are being called from an Mlisp-called function.  Instead of
	 * prompting for a string we evaluate it from the argument list.
	 */
	PushPfxArg (1, NoArg);
	    n = NumericArg (EI.Nis);
	PopPfxArg ();
	return (n);
    }
#endif
    s = (StripTrailingBlanks (BrGetstr (TRUE, "", s)));
    if (!STRNULL(s))
	n = StrToInt (s);
    else 
	n = d;	/* set n to default value */
	
#if GENERATE
    if (Generate)
	GenIntC ((long) n);	/* add number to generated MLisp */
#endif
    return (n);
}				/* getnumDefault */
		    

/* getstr reads a string from the terminal with prompt If whitespace should
 * terminate the string then breakonspace is TRUE.
 * 
 * Routines called
 *	    - BrGetstr
 *	    - GenStrC
 */
visible char   *
getstr (breakonspace, prompt)
int             breakonspace;
char           *prompt;
{
    char           *ret;

    ret = BrGetstr (breakonspace, "", prompt);
#if	GENERATE
    if (Generate)
	GenStrC (ret);
#endif
    return (ret);
}


/* GetCStr reads a string via the typein mechanism, returns a pointer to the
 * string as the function return value, with the length of the string in the
 * integer pointed at by len.  The string may contain spaces (i.e., BrGetStr
 * is called with the break-on-space argument FALSE).
 */
visible char   *
GetCStr (len, prompt)
bufpos         *len;
char           *prompt;
{
    register char       *s;

    if (!interactive) {
	if (StringArg (EI.Nis) == FAIL) {
	    error (Err_stringexpected);
	    return (NULL);
	}
	*len = ResultLength;
	s = ResultString;
    } else {
	s = BrGetstr (FALSE, "", prompt);
	*len = s ? strlen (s) : 0;
#if GENERATE
	if (Generate && s)
	    GenStrC (s);
#endif
    }
    return (s);
}


char *ConfirmPrompt;		    /* passed between yes and WConfirmPrompt,
				     * making the confirmer prompt accessible
				     * to the confirm-hook.
				     */

int   ConfirmDefault;		    /* passed between yes and WConfirmDefault,
				     * making the confirmer default value
				     * accessible to the confirm-hook.
				     */

/* yes  returns true if the user answers "yes" to the prompt
 */
visible int
yes (Default, prompt)
int             Default;
char           *prompt;
{
    static char    *words[] = {"NO", "YES", "no", "yes", "", 0};
    char **wordsp = words;
    int             numwords = sizeof (words) / sizeof (words[0]) - 2;
    register int    answer = -1;

    /* force interactiveness so getword will prompt and read from typein */
    SaveInteractive ();
    FakeInteractive ();
    {
	extern struct exob *ConfirmHook;

	PushInputSource (NULLCHARP, 0);

	/* The confirm-hook may get the prompt string via the function
	 * &confirm-prompt and the default value via &confirm-default.  The
	 * hook may return 1 to indicate "yes" (confirm), 0 to indicate "no"
	 * (cancel), or -1 to indicate that an error occurred and the default
	 * mechanism should be used.
	 */
	if (ConfirmHook) {
	    register int	rv;

	    SuspendGeneration ();	/* don't record this as MLisp */
	    ConfirmDefault = Default;
	    ConfirmPrompt = prompt;
	    rv = ExecuteBound (ConfirmHook);
	    ConfirmPrompt = "";
	    if (rv == SUCCEED && ResultIsInteger)
		answer = ResultInteger;
	    ResumeGeneration ();
	}

	/* if answer is still less than zero then the hook was either never
	 * invoked or it incurred some error.  Ask the question from the
	 * default typein area.
	 */
	if (!Emacs_Err && answer < 0)
	    /* no default, don't allow spaces, don't allow new */
	    answer = getword (&wordsp, YesP, prompt, 
			      NULLCHARP, NULLCHARP, FALSE);

	PopInputSource ();
    }
    RestoreInteractive ();

    return (answer >= 0 && answer < numwords ? answer & 1 : Default);
}

WConfirmPrompt ()
{
    SetResultString (ConfirmPrompt, NOFREE);
    return (0);
}

WConfirmDefault ()
{
    SetResultInteger (ConfirmDefault);
    return (0);
}



hidden WiredFunction
WTypeinClient ()
{
    SetResultString (TypeinClient ? TypeinClient : "", NOFREE);
    return (0);
}


/****************************************************************************\
* 									     *
* 			Specialized input functions			     *
* 									     *
\****************************************************************************/

/* The following wired functions read various types of specialized input via
 * the typein device.
 */

#define GETSTRING   1
#define GETCOMMAND  2
#define GETVARIABLE 3
#define GETBUFFER   4
#define GETFILE     5
#define GETKEYS     6

/* GetTtySomething is the helper function for get-tty-string, -command,
 * -variable, and -keys.
 */
hidden int
GetTtySomething (something)
int             something;
{
    char            prompt[MAXMBUFINLEN + 1];
    char	    dflinput[MAXMBUFINLEN + 1];
    register char  *answer;

#if GETTTYDEFAULT
    if (StringArg (ArgNum) != SUCCEED)
	return (0);
    Strncpy (prompt, ResultString, sizeof (prompt));
    prompt[sizeof (prompt) - 1] = '\0';
    if (HasArg (ArgNum)) {
	if (StringArg (ArgNum) != SUCCEED)
	    return (0);
	Strncpy (dflinput, ResultString, sizeof (dflinput));
	dflinput[sizeof (dflinput) - 1] = '\0';
    } else
	dflinput[0] = '\0';

#else
    (void) WConcat ();
    if (Emacs_Err) 
	return (0);
    Strncpy (prompt, ResultString, sizeof (prompt));
    prompt[sizeof (prompt) - 1] = '\0';
    dflinput[0] = '\0';
#endif

    SaveInteractive ();	/* remember interactiveness */
    FakeInteractive ();	/* pretend we're interactive */

    FreeResult ();
    switch (something) {
    case GETSTRING:
	answer = getstr (FALSE, prompt);
	break;
    case GETBUFFER:
	answer = getbufname (prompt, dflinput, TRUE);
	break;
    case GETFILE:
	answer = GetFileName (prompt, dflinput, FALSE);
	break;
    case GETKEYS:
	answer = getkey (CMDcurGlobalMap, prompt);
	break;
    case GETCOMMAND:
	{
	    register struct exob *b = ProcArg (prompt);

	    answer = b ? b->b_name : "<?>";
	}
	break;
    case GETVARIABLE:
	{
	    register VARIABLENAME *v = getvarname (prompt);
	    answer = v ? v->v_name : "<?>";
	    break;
	}
    }
    RestoreInteractive ();
    if (answer) {
	SetResultString (savestr (answer), FREE);
    } else
	SetResultVoid ();

    return (0);
}

/* WGetTtyString gets a string from the typein device.
 */
visible WiredFunction
WGetTtyString ()
{
    return (GetTtySomething (GETSTRING));
}

/* WGetTtyCommand gets an Emacs command name from the typein device.
 */
hidden WiredFunction
WGetTtyCommand ()
{
    return (GetTtySomething (GETCOMMAND));
}


/* WGetTtyVariable gets a variable name from the typein device.
 */
hidden WiredFunction
WGetTtyVariable ()
{
    return (GetTtySomething (GETVARIABLE));
}

/* WGetTtyBuffer gets a buffer name from the typein device.
 */
hidden WiredFunction
WGetTtyBuffer ()
{
    return (GetTtySomething (GETBUFFER));
}

/* WGetTtyFile get a file name from the typein device.
 */
hidden WiredFunction
WGetTtyFile ()
{
    return (GetTtySomething (GETFILE));
}

/* WGetTtyKeys get a key command sequence from the typeing device.
 */
hidden WiredFunction
WGetTtyKeys ()
{
    return (GetTtySomething (GETKEYS));
}

/* WGetTtyCharacter gets a character from the typein device.
 */
hidden WiredFunction
WGetTtyCharacter ()
{
    SaveInteractive ();
    FakeInteractive ();

    ProcessKeys (FALSE, DS_GetChar);
    RestoreInteractive ();

    SetResultInteger (CMDlastKeyStruck);
    return (SUCCEED);
}


/* get-tty-word <prompt> <buffer> [<default>] [<allow-new>] [<allow-spaces>]
 *
 * Reads a word from the tty, constraining it to be one of the words listed
 * in the given buffer.  The buffer is expected to contain a list of words,
 * each terminated by a newline or by a NULL character.  If <default> is
 * given, then that string is offered as the default that may be taken by
 * typing RETURN.  If <allow-new> is nonzero, then the user will be allowed
 * to type words that are not in the list.  If <allow-spaces> is nonzero,
 * then typing SPACE will insert a space in the name; if it is zero, then
 * typing SPACE will attempt to complete the word typed so far.
 */
hidden WiredFunction
WGetTtyWord ()
{
    char	    prompt[MAXMBUFINLEN + 1];
    char	    bufname[MAXMBUFINLEN + 1];
    char	    dflinputbuf[MAXMBUFINLEN + 1];
    char	    newwordbuf[MAXMBUFINLEN + 1];
    char	   *dflinput, *newword;
    boolean	    allowspaces = FALSE;
    register char  *s;
    extern char	   *getbufword ();

    s = getstr (TRUE, ": get-tty-word ");
    if (!s)
	return (0);
    Strncpy (prompt, s, MAXMBUFINLEN);

    s = getstr (TRUE, ":_buffer: ");
    if (!s)
	return (0);
    Strncpy (bufname, s, MAXMBUFINLEN);

    if (HasArg (3)) {
	s = getstr (TRUE, ":_default: ");
	if (!s)
	    return (0);
	Strncpy (dflinputbuf, s, MAXMBUFINLEN);
	dflinput = dflinputbuf;
    } else
	dflinput = NULL;

    if (HasArg (4) && getnum (":_allow new: "))
	newword = newwordbuf;
    else
	newword = NULL;

    if (Emacs_Err)	/* in case getnum failed */
	return (0);

    if (HasArg (5))
	allowspaces = getnum (":_allow spaces: ");
    
    if (Emacs_Err)	/* in case getnum failed */
	return (0);
    
    /* force interactiveness so getword will prompt and read from typein */
    SaveInteractive ();
    FakeInteractive ();

    s = getbufword (bufname, prompt, dflinput, newword, allowspaces);

    RestoreInteractive ();

    SetResultString (s ? s : "", NOFREE);
    return (0);
}

/***************************************************************************\
* 									    *
* 			  Module initialization				    *
* 									    *
\***************************************************************************/

visible
SymsOfTypein ()
{
    AutoHelp	    = FALSE;
    AutoFileHelp    = TRUE;

    DefIntVar ("help-on-command-completion-error",  &AutoHelp);
    DefIntVar ("help-on-file-completion-error",	    &AutoFileHelp);
    DefIntVar ("defaults-simulate-typein",	    &DefaultsSimulateTypein);

    DefOperator ("&typein-client",	WTypeinClient)
    DefOperator ("&confirm-prompt",	WConfirmPrompt)
    DefOperator ("&confirm-default",	WConfirmDefault)

    /* input-reading functions */

    DefOperator ("get-tty-buffer",	WGetTtyBuffer);
    DefOperator ("get-tty-command",	WGetTtyCommand);
    DefOperator ("get-tty-file",	WGetTtyFile);
    DefOperator ("get-tty-keys",	WGetTtyKeys);
    DefOperator ("get-tty-character",	WGetTtyCharacter);
    DefOperator ("get-tty-string",	WGetTtyString);
    DefOperator ("get-tty-variable",	WGetTtyVariable);
    DefOperator ("get-tty-word",	WGetTtyWord);
}
