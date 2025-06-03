/* wordlist.c	reads a typed-in word from a list of choices
 *
 *		Copyright(c) 1987,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module provides a mechanism for reading a word from a list of
 * allowable choices.
 *
 * At the moment, this contains two mechanisms (one for file names, one for
 * other types of word lists) which will eventually be merged.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "buffer.h"

#include "exob.h"
#include "mlgen.h"		/* for Generate */

#include "DspTextFrame.h"	/* for EOLchar */
#include "window.h"

#include "keyboard.h"		/* for CMDlastKeyStruck */

#include "meta.h"
#include "states.h"


/***************************************************************************\
*									    *
* 		     Variable definitions and declarations		    *
*									    *
\***************************************************************************/

extern SysIntVar AutoFileHelp;	/* TRUE if the file name list should be
				 * displayed automatically when the user tries
				 * to use auto-completion when the name typed
				 * so far is ambiguous.
				 */

extern SysIntVar AutoHelp;	/* TRUE if the word list should be displayed
				 * automatically when the user tries to use
				 * auto-completion when the word typed so far
				 * is ambiguous.
				 */
extern SysIntVar   DefaultsSimulateTypein;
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


/* If SPACES_IN_FILENAMES is TRUE, then filenames are allowed to contain
 * spaces, and the user must type ESCAPE to complete the name and RETURN to
 * terminate it.  If SPACES_IN_FILENAMES is FALSE, then filenames won't have
 * spaces, so space acts to complete the name, as does ESCAPE.
 */
#define SPACES_IN_FILENAMES	SYS_MAC


/***************************************************************************\
*									    *
* 			      Word lists				    *
*									    *
\***************************************************************************/

/* This section maintains the list of words.
 */

hidden int	BytesUsed;	/* number of bytes currently allocated to the
				 * word strings
				 */
static int      ColumnWidth;	/* width of a column of printed words.  This
				 * is set to the width of the longest word by
				 * EnterName, and is used by ShowMatches to
				 * format the display of words.
				 */
static int      WordsInTable;	/* Number of entries in table */
static int      WordsSorted;	/* True iff the word list has been sorted */

static char   **WordEntries;	/* the first entry */




/********************  Constructing the word list  *************************/


/* OpenWordList is called to empty the word list and prepare it so that
 * EnterWord can add words to it.
 */
visible
OpenWordList ()
{
    BytesUsed	    = 0;
    WordsInTable    = 0;
    ColumnWidth	    = 0;
}

/* CloseWordList is called to cap the word list after EnterWord has been
 * called as many times as necessary to build the list.
 */
visible
CloseWordList ()
{
    ColumnWidth += 2;
    WordsSorted = FALSE;
}

/* EnterWord adds the given word to the word list.  It must be called after
 * OpenWordList.  After it has been called as many times as necessary to build
 * the table, CloseWordList must be called to cap the table.  Returns SUCCEED
 * if the word was entered successfully, or FAIL if memory could not be
 * allocated to hold the table.
 */
visible success
EnterWord (word, len)
register char *word;
register int len;
{
    static int      EntryNameSize;  /* number of bytes currently allocated to
				     * the word strings
				     */
    static char    *EntryNames;	    /* A pointer to a string which contains
				     * the text of the words themselves
				     */
    static int      WordSlotsAllocated;	/* Number of word slots allocated */

    if (BytesUsed + len + 6 >= EntryNameSize) {
	EntryNameSize = (BytesUsed + len) * 3 / 2;
	if (EntryNameSize < 1000)
	    EntryNameSize = 1000;

	if (!EntryNames) {
	    DoMalloc (EntryNames, (char *), EntryNameSize,
		      return (FAIL), "EnterWord:EntryNames");
	} else {
	    char           *OldEntryNames = EntryNames;
	    register int    bias, i;

	    DoRealloc (EntryNames, (char *), EntryNameSize,
		       return (FAIL), "EnterWord:EntryNames");
	    /* Adjust WordEntries to point into EntryName's new home. */
	    bias = EntryNames - OldEntryNames;
	    for (i = WordsInTable; i;)
		WordEntries[--i] += bias;
	}
    }
    if (WordsInTable + 2 >= WordSlotsAllocated) {
	WordSlotsAllocated = WordsInTable + 50;
	if (!WordEntries)
	    DoMalloc (WordEntries, (char **),
		      WordSlotsAllocated * sizeof (char *),
		      return (FAIL), "EnterWord:WordEntries");
	else
	    DoRealloc (WordEntries, (char **),
		       WordSlotsAllocated * sizeof(char *),
		       return (FAIL), "EnterWord:WordEntries");
    }

    if (len > ColumnWidth)
	ColumnWidth = len;

    {
	register char *p = EntryNames + BytesUsed;

	*p++ = '\0';				/* zero byte before word */
	*(p + len) = '\0';			/* zero byte after word */
	BytesUsed += len + 2;
	WordEntries[WordsInTable] = p;
	WordsInTable++;

	while (len--)
	    *p++ = *word++;
    }
    return (SUCCEED);
}

/* WordCompare compares two table entries (for qsort)
 */
hidden int
WordCompare (p1, p2)
register char  **p1, **p2;
{
    return (strcmp (*p1, *p2));
}

hidden
SortWordList ()
{
    if (WordsInTable > 1 && !WordsSorted) {
	qsort ((char *) WordEntries, WordsInTable, 
		sizeof (char**), WordCompare);
	WordsSorted = TRUE;
    }
}


/*********************  displaying word list  ***********************/

#define MAXWIDTH    (curWin->w_width - 2)

/* The following are used to pass things between ShowMatches and
 * DoShowMatches.
 */
hidden char    *ShowChoiceMessage;
hidden boolean	ShowChoiceFull;

/* DoShowMatches is passed by ShowMatches as the second argument to
 * UseTypeoutWindow.
 */
hidden
DoShowMatches ()
{
    register char **p;
    register int    col = 0;
    register int    i;
    char            buf[23];

    MD_TABSIZE = ColumnWidth;
    InsStr (ShowChoiceMessage);
    for (p = WordEntries, i = WordsInTable; --i >= 0; p++) {
	if (!(*p)[-1] || (ShowChoiceFull && (*p)[0] == '.'))
	    continue;
	if ((col += ColumnWidth) + ColumnWidth >= MAXWIDTH) {
	    col = 0;
	    Sprintf (buf, "%.21s\n", *p);
	} else
	    Sprintf (buf, "%.21s\t", *p);
	InsStr (buf);
    }
}

/* ShowMatches writes all the matched entries into "Help" buffer and calls
 * UseTypeoutWindow.  Sorts first if needed.  If full is true, does not
 * display words that begin with '.', as is appropriate when the list is of
 * all words not specifically asked for.
 */
hidden
ShowMatches (msg, prompt, prefix, full)
char           *msg, *prompt, *prefix;
boolean		full;
{
    SortWordList ();

    ShowChoiceMessage = msg;
    ShowChoiceFull = full;

    SetTypeOutPromptString (prompt, prefix);

    (void) UseTypeoutWindow ("Help", DoShowMatches);
}


/*******************  Finding matching words in list  **********************/

/* The following are set by MarkMatches to reflect the entries in the word
 * list that match the given word.
 */

struct matchstate {
    int	    count;	/* Number of entries in the word list that matched the
			 * string given to MarkMatches.
			 */
    char    **first;	/* first list entry that matches given word */
    int	    index;	/* index in table of match */
    int	    size;	/* Number of initial characters matched */
    boolean exact;	/* TRUE iff the match is exact */
};

#define MatchState  struct matchstate

hidden MatchState MatchGlobals;

#define MatchCount  MatchGlobals.count
#define FirstMatch  MatchGlobals.first
#define MatchIndex  MatchGlobals.index
#define MatchSize   MatchGlobals.size
#define ExactMatch  MatchGlobals.exact


/* MarkMatches marks all the entries that match 'string' in the table of entry
 * words built by BuildFileList.  It sets MatchCount to the number of entries
 * that matched.  Returns the number of entries matched.
 */
hidden int
MarkMatches (string)
char           *string;
{
    register char **p;
    register char  *s = string;

    while (*s++)
	continue;

    MatchSize	= s - string - 1;
    MatchCount	= 0;
    ExactMatch	= FALSE;

    if (WordsInTable == 0)
	return(0);

    for (p = &WordEntries[WordsInTable - 1]; p >= WordEntries; p--) {
	if (MatchSize == 0 
	    || (*p)[0] == string[0] 
	       && strncmp (*p, string, MatchSize) == SAME) {
	    MatchCount++;
	    (*p)[-1] = 1;
	    FirstMatch = p;
	    if ((*p)[MatchSize] == '\0')
		ExactMatch = TRUE;
	} else
	    (*p)[-1] = '\0';
    }
    return (MatchCount);
}

/***************************************************************************\
*									    *
*		    reading a word from a list of choices		    *
*									    *
\***************************************************************************/

#define BuildWordList	BuildFileList
#define IsTerminal	IsExistingLeaf

/* IGetFileName gets a file name interactively, with '?' lists and completion.
 * Returns pointer to the file name, or NULL if the typein was aborted (^G)
 * or an error occurred (such as out of memory).
 */
hidden char *
IGetFileName (result, prompt, dflinput, mustexist)
char *result;
char *prompt;
char *dflinput;
boolean mustexist;
{
    char	    promptbuf[MAXPROMPTLEN + 1];

#ifdef lint
    mustexist = mustexist;
#endif

    /* If we are not to simulate typein, and there is a default,
     * tack it onto the end of the prompt inside brackets.
     */
    if (!DefaultsSimulateTypein && dflinput && *dflinput) {
	Sprintf (promptbuf, "%s[%s] ", prompt, dflinput);
	prompt = promptbuf;
    }
    
    /* If we are to simulate typein, and there is a default, set the
     * accumulated result string to the default input.
     */
    if (DefaultsSimulateTypein && dflinput && *dflinput)
	Strncpy (result, dflinput, MAXMBUFINLEN);
    else
	result[0] = '\0';

    for (;;) {
	char		word[MAXDSPLINELEN + 1];
	char	       *typein;
	boolean		WantsHelp	= FALSE;
	boolean		WantsCompletion = FALSE;

	typein = BrGetstr (!SPACES_IN_FILENAMES, result, prompt);
	if (typein == NULL)			/* error or (^G) abort */
	    return (NULL);

	if (CMDlastKeyStruck == ' ' || CMDlastKeyStruck == ESC) {
	    WantsCompletion = TRUE;
	    if (result[0] == '\0' && dflinput && *dflinput) {
		Strncpy (result, dflinput, MAXMBUFINLEN);
		continue;
	    }
	}
	{
	    register int    len = strlen (typein);

	    if (len && typein[--len] == '?') {
		typein[len] = '\0';	/* strip off question mark. */
		WantsHelp = TRUE;
	    }
	}
	if (typein[0] == '\0' && dflinput)
	    typein = dflinput;
	else if (!WantsCompletion && !WantsHelp)
	    return (typein);

	if (BuildWordList (result, word, typein, WantsHelp) == FAIL)
	    continue;
	if (Emacs_Err)			    /* if out of memory */
	    return (NULL);

	(void) MarkMatches (word);

	if (WantsHelp) {
	    ShowMatches ("Choose one of these:\n",
			 prompt, result, !MatchSize);
	    continue;
	}

	if (MatchCount == 0) {
	    while (MatchSize) {		/* back up until match, if possible */
		word[--MatchSize] = 0;
		if (MarkMatches (word) != 0)
		    break;
	    }
	    continue;
	}
	if (MatchCount > 1) {
	    int		oMatchCount = MatchCount;
	    int		extended = FALSE;

	    MatchSize++;
	    word[MatchSize] = '\0';
	    if (MarkMatches (word) < oMatchCount) {
		word[--MatchSize] = '\0';
		break;
	    }
	    while (word[MatchSize] = (*FirstMatch)[MatchSize]) {
		MatchSize++;
		word[MatchSize] = '\0';
		if (MarkMatches (word) < oMatchCount) {
		    word[--MatchSize] = '\0';
		    break;
		}
		extended = TRUE;
	    }
	    if (!extended && AutoFileHelp) {
		(void) MarkMatches (word);
		ShowMatches ("Ambiguous, choose one of these:\n",
			     prompt, result, !MatchSize);
	    }
	    (void) IsTerminal (result, word);
	    continue;
	}
	/* There is exactly one match (MatchCount == 1)
	 */
	Strcpy (word, *FirstMatch);
	MatchSize = strlen (word);
	if (IsTerminal (result, word) && ExactMatch)
	    break;
    }			/* for */
    return (result);
}



/***************************************************************************\
*									    *
* 				GetFileName				    *
*									    *
\***************************************************************************/


/* GetFileName returns a file name string.  If executing non-interactively,
 * gets the name from the next extension-language argument.  If executing
 * interactively, asks the user to select or type in the name via the typein
 * mechanism.  Returns a pointer to the name, or NULL if the typein was
 * aborted (^G) or an error occurred.
 */
visible char   *
GetFileName (prompt, dflinput, mustexist)
char           *prompt;
char	       *dflinput;	/* default typein */
boolean		mustexist;	/* true if file must already exist */
{
    char	       *final;
    static char		result[PATHLEN + 1];
    extern struct exob   *GetFileNameHook;

    if (!interactive)
	final = BrGetstr (FALSE, "", prompt);
    else if (GetFileNameHook) {
	/* The get-file-name-hook may get the prompt string via the function
	 * &confirm-prompt and the mustexist flag via &confirm-default.  These
	 * are really intended for use by typein.c$yes which uses them for the
	 * confirm-hook; they should really be called something else since
	 * they are handy for passing things to hooks.
	 */
	register int	rv;
	extern char    *ConfirmPrompt;
	extern int      ConfirmDefault;

	ConfirmDefault = mustexist;
	ConfirmPrompt = prompt;
	rv = ExecuteBound (GetFileNameHook);
	ConfirmPrompt = "";
	if (rv == SUCCEED && !Emacs_Err && ResultIsString)
	    Strncpy (result, ResultString, PATHLEN);
	FreeResult ();	    /* free the MLisp string, if appropriate */
	return (result);
    } else {
	final = IGetFileName (result, prompt, dflinput, mustexist);
    }
    if (Generate)
	GenStrC (final);
    return (final);
}



/***************************************************************************\
* 									    *
* 	      getword: reads a word from a list of choices		    *
* 									    *
\***************************************************************************/



/* CountMatches counts the number of entries in the table that match the
 * typein string.  Sets result to the largest prefix common to all the
 * matches.  Sets MatchCount to the number of entries that matched, and sets
 * ExactMatch TRUE if the word matched some entry exactly.  Sets MatchIndex to
 * the index of the last entry that matched.
 */
#define CountMatches(table, filter, result, typein, len) if (NLINT) { \
	register int    p; \
	register char *wp; \
 \
	ExactMatch = FALSE; \
	for (p = 0; (wp = table[p]); p++) { \
	    if (!*wp) /* don't match on bogus null strings */ \
		continue; \
	    if (*wp != *typein) \
		continue; \
	    if (filter && (*filter) (p) == FALSE) \
		continue; \
	    if (strncmp (wp, typein, len) != SAME) \
		continue; \
	    MatchCount++; \
	    if (MatchCount == 1) \
		Strncpy (result, wp, MAXPROMPTLEN); \
	    else { \
		/* if matches > 1, shorten result to a common prefix */ \
		register char  *pfx = result, *w = wp; \
 \
		while (*pfx++ == *w++) \
		    continue; \
		*--pfx = '\0'; \
	    } \
	    MatchIndex = p; \
	    if (wp[len] == '\0') {	    /* if exact match */ \
		MatchCount = 1; \
		ExactMatch = TRUE; \
		break; \
	    } \
	} \
    } else


/* getword reads a word from the terminal using prompt string s and
 * expecting the word to be one of those in the given table.  Filter must be
 * a function that, given a table index, returns nonzero if the word at that
 * position is acceptable.  (The main use of this argument is to restrict
 * consideration of variables only to those that are currently bound.)  If
 * filter is NULL, it is treated as one that always returns TRUE -- all
 * possibilities will be considered.
 *	   
 * If newword is not NULL, then the user will be allowed to type a word that
 * is not in the list.  If they do, the word will be copied into the char
 * buffer pointed at by newword, and getword will return -2.
 * (This is awful... a better way would be to change getword to return the
 * string typed, and to fill in an integer pointer with the index of the
 * word in the table, or -1 if the word was new.)
 *
 * Pointers passed to getword:
 *	BufNames MacNames SyntaxTableNames VarNames words
 * 
 * 
 * Returns the index of the word in the table.
 * Returns -1 on failure.
 *
 * eg.	static char **words = { "command1", "command2", 0 };
 *	static YesP (n) { return (TRUE); };
 *      switch (getword(&words, YesP, "prompt", "default", FALSE, FALSE)) {}
 *
 * LATER: When simtypein == FALSE, typing SPACE with no input should
 * fill in the default so it may be edited.
 */
visible int
getword (tablep, filter, prompt, dflinput, newword, allowspaces)
char	     ***tablep;
int             (*filter) ();
char           *prompt;
char	       *dflinput;
char	       *newword;
boolean		allowspaces;
{
    register char  *typein;
    char            result[MAXPROMPTLEN + 1];
    MatchState	    oldMatch;
    register char  **table = *tablep;
    char	    promptbuf[MAXPROMPTLEN + 1];

    oldMatch = MatchGlobals;
    MatchIndex = FAIL;

    /* If we are not to simulate typein, and there is a default,
     * tack it onto the end of the prompt inside brackets.
     */
    if (!DefaultsSimulateTypein && dflinput && *dflinput) {
	Sprintf (promptbuf, "%s[%s] ", prompt, dflinput);
	prompt = promptbuf;
    }
    
    /* If we are to simulate typein, and there is a default, set the
     * accumulated result string to the default input.
     */
    if (DefaultsSimulateTypein && dflinput)
	Strncpy (result, dflinput, MAXPROMPTLEN);
    else
	result[0] = '\0';

    while (typein = BrGetstr (!allowspaces, result, prompt)) {
	register int	len;
	boolean		WantsHelp	= FALSE;
	boolean		WantsCompletion	= FALSE;

	if (interactive 
		&& (CMDlastKeyStruck == SPACE || CMDlastKeyStruck == ESC)) {
	    WantsCompletion = TRUE;
	    if (typein[0] == '\0' && result[0] == '\0' && dflinput) {
		Strncpy (result, dflinput, MAXPROMPTLEN);
		continue;
	    }
	} else if (typein[0] == '\0' && dflinput && !DefaultsSimulateTypein)
	    typein = dflinput;

	len = strlen (typein);	/* example word = "pause" , len = 5 */
	if (len && typein[len - 1] == '?') {
	    typein[--len] = '\0';	/* strip off question mark. */
	    WantsHelp = TRUE;
	}

	table = *tablep;	/* point at list of choices */
	MatchCount = 0;		/* reset the number of matches */
	result[0] = '\0';	/* zero out the result */

	if (len == 0 || !WantsHelp) { /* The user has not asked for help. */
	    CountMatches (table, filter, result, typein, len);
	    if (ExactMatch && !WantsCompletion)
		break;
	}

	/* If we are allowed to accept words that are not in the list,
	 * and such a word was just typed, copy it into the given pointer
	 * and return -2.  If the user typed SPACE, then don't return here.
	 */
	if (newword && MatchCount <= 1 && !WantsHelp && !WantsCompletion) {
	    Strncpy (newword, typein, MAXMBUFINLEN);
	    return (-2);
	}
	
	/* If the user's input admits exactly one legal extension, we can
	 * accept it as is.
	 */
	if (interactive && MatchCount == 1) {
	    break;
	}

	if (!interactive) {
	    /* In the noninteractive case, we act very cautiously, accepting
	     * only exact matches.  At this point, we've failed in one of
	     * three ways.  There were no possibilities at all, there were
	     * many, or there was a unique nontrivial extension of what we
	     * got.  It's arguable that we should be more liberal in the last
	     * of these cases, and go ahead and do the extension.
	     */
	    error2 ((MatchCount > 1) ? Err_ambiguous : Err_nonsense, typein);
	    MatchIndex = FAIL;
	    break;
	}
	/* If there are many possible matches, and the accumulated result is
	 * not what the user has just typed in, go ask for more typein.
	 */
	if (MatchCount > 1 && strncmp (result, typein, MAXPROMPTLEN) != SAME)
	    continue;

	/* Assert: no possibilities or weren't able to extend.
	 *  interactive && (MatchCount == 0 || strcmp (result, typein) == 0)
	 */
	if (len > 0 && !WantsHelp) {
	    /* The user hasn't asked for help and we have nonnull input.
	     * Furthermore, we will have to go another round in collecting
	     * input.  There's no reason not to throw away suffix characters
	     * that don't admit a successful completion.  (If the user had
	     * asked for help, it would behoove us to leave the input alone;
	     * it's quite confusing to have one's input disappear in that
	     * case.)  Pull back to the maximal legal result.
	     */
	    Strncpy (result, typein, MAXPROMPTLEN);
	    result[len] = '\0';
	    if (MatchCount == 0) {
		register int    maxlegal = 0;
		register int    p;

		for (p = 0; table[p]; p++) {
		    if (filter && !(*filter) (p))
			continue;
		    while (strncmp (table[p], typein, maxlegal + 1) == SAME)
			maxlegal++;
		}
		result[maxlegal] = '\0';
		len = maxlegal;
	    }
	}
	if (WantsHelp || AutoHelp) {
	    char           *msg;

	    /* Provide a list of possibilities.
	     */
	    if (len > 0 || WantsHelp) {
		Strncpy (result, typein, MAXPROMPTLEN);
		result[len] = '\0';
		msg = "Choose one of the following:";
	    } else if (MatchCount > 1)
		msg = "Ambiguous, choose one of the following:";
	    else {
		len = 0;
		msg = "Rubbish!  Please use one of the following words:";
	    }
	    ShowTable (msg, table, filter, typein, len, prompt, result);
	    continue;
	}

	if (len != 0)
	    continue;

	/* The user doesn't want help or else there are no legal
	 * extensions from what we have.
	 */
	(void) WBeep ();	    /* DJH -- Don't pop up help window */

    }				/* while (typein = BrGetstr ...) */

#if GENERATE
    if (Generate)
	GenStrC (table[MatchIndex]);
#endif
    if (MatchIndex != FAIL)
	message (TRUE, table[MatchIndex]);  /* print out the final match. */
    {
	int i = MatchIndex;
	MatchGlobals = oldMatch;
	return (i);
    }
}

/************************************************************************/

/* The following are used to pass things between ShowTable and DoShowTable.
 */
hidden char *ShowTableMsg;
hidden char **ShowTableTable;
hidden boolean (*ShowTableFilter) ();
hidden char *ShowTableWord;
hidden int ShowTableLen;

#define FIELDQUANTUM  24   /* the column width quantum for the printed list */

#define MAXCOL	    curWin->w_width

/* DoShowTable inserts into the current buffer a list of the words in the
 * given table which match the given word in the first ShowTableLen
 * characters.  ShowTableFilter is used as it is in getword, to restrict
 * possibilities.  The list will be started on a new line.  This function is
 * given by ShowTable as the "fill-buffer" function argument to
 * UseTypeoutWindow.
 */
hidden
DoShowTable ()
{
    int	    screencol = 9999;		/* current screen column. */
					/* This forces an initial newline. */
    int	    p;

    InsStr (ShowTableMsg);
    for (p = 0; ShowTableTable[p]; p++) {

	if (ShowTableFilter && (*ShowTableFilter) (p) == FALSE)
	    continue;

	if (ShowTableLen <= 0 || strncmp (ShowTableTable[p], 
					  ShowTableWord,
					  ShowTableLen) == SAME) {
	    char            buf[MAXMACNAMELEN + 5];
	    char           *dp = buf;
	    char           *sp = ShowTableTable[p];
	    int             wordlen = strlen (sp);
	    int             fldlen;

	    /* fldlen = wordlen rounded up to nearest quantum */
	    fldlen = ((wordlen / FIELDQUANTUM) + 1) * FIELDQUANTUM;
	    if (fldlen + screencol > MAXCOL) {
		screencol = 1;
		*dp++ = EOLchar;
	    }
	    screencol += fldlen % MAXCOL;
	    fldlen -= wordlen;	/* number of padding chars */
	    while (wordlen--)	/* copy the word */
		*dp++ = *sp++;
	    while (fldlen--)	/* pad on the right with spaces */
		*dp++ = ' ';
	    *dp = '\0';
	    InsStr (buf);
	}			/* if */
    }				/* for */
}				/* DoShowTable */


hidden
ShowTable (msg, table, filter, word, len, prompt, result)
char *msg;
char **table;
boolean (*filter) ();
char *word;
int len;
char *prompt;
char *result;
{
    ShowTableMsg	= msg;
    ShowTableTable	= table;
    ShowTableFilter	= filter;
    ShowTableWord	= word;
    ShowTableLen	= len;

    SetTypeOutPromptString (prompt, result);
    UseTypeoutWindow ("Help", DoShowTable);
}

/* getbufword reads a word from the tty, constraining it to be one of the
 * words listed in the given buffer.  The buffer is expected to contain a list
 * of words, each terminated by a newline.
 */
char *
getbufword (bufname, prompt, dflinput, newword, allowspaces)
char *bufname;
char *prompt;
char *dflinput;
char *newword;
boolean allowspaces;
{
    struct buffer *oldb = bf_cur;
    register char *s, *end, *word;
    int i;
    char **tablep;

    SetBfn (bufname);
    
    /* Move the gap to the end of the buffer so the buffer will be a
     * contiguous string of bytes.
     */
    GapTo ((bufpos)(s1_cache + s2_cache + 1));

    s = bf_cur->b_base;
    end = bf_cur->b_base + s1_cache;	/* it's all before the gap */
    word = s;
    OpenWordList ();
    while (s < end) {
	if (*s++ == '\n') {
	    if (EnterWord (word, s-word-1) < 0)
		return (NULL);	/* out of memory */
	    word = s;
	}
    }
    /* Doing this just to ensure room for NULL at the end */
    EnterWord ("", 0);
    WordEntries[WordsInTable--] = NULL;
    CloseWordList ();
    SortWordList ();

    SetBfp (oldb);

    tablep = WordEntries;

    /* pass our arguments on to getword
     */
    i = getword (&tablep, YesP, prompt, dflinput, newword, allowspaces);

    /* if the user typed a new word, return it
     */
    if (i == -2)
	return (newword);

    return ( (i < 0) ? NULL : WordEntries[i]);
} 
