/* abbrev.c	definition and expansion of abbreviations
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * The following functions are available for use by other modules:
 *
 *  AbbrevExpansion	Returns the expansion of a given trigger string, or
 *			NULL if there is none.
 *
 *  CheckAbbrev		If the word preceding dot has an expansion,
 *			replaces it with it.
 *
 * The following are available to the user as wired functions:
 *
 *  DefineGlobalAbbrev	Defines a global abbreviation.
 *  DefineLocalAbbrev	Defines a local abbreviation.
 *  DefineHookedGlobalAbbrev	Define a global abbreviation with an
 *				associated function.
 *  DefineHookedLocalAbbrev	Define a local abbreviation with an
 *				associated function.
 *
 *  UseAbbrevTable	Selects the named abbrev table for the buffer.
 *  ReadAbbrevs		Reads and defines abbrev tables from a file.
 *  WriteAbbrevs	Writes an abbrev table to a file.
 *  WriteAbbrFile	Writes out all the abbrev tables to the named file.
 *  WriteAbbrFileCommand User interface to Write-Abbrev-File.
 *
 * The following functions are internal to this module:
 *
 *  hash		Hash an abbrev string.
 *  lookup		Search for the abbrev in the table.
 *  define		Defines the expansion of an abbrev trigger.
 *
 *  DefineAbbrev	does the dirty work of setting up the abbrev.
 *  locate_abbrev	Find, or allocate if not there, an abbrev table.
 *
 * HISTORY
 * {9}	26-Apr-85  David Medinets (dm) at unipress
 * 	I   created  a   worker  function   for  TestAbbrevExpand  called
 * 	TxtAbrExp2 this enables a  normal C  routine to  test for abbrevs
 * 	without headache;  Just pass  it a  char *  and it  will return a
 * 	pointer to the expanded phrase or NULL if there is none.
 * 
 * {4}	 5-Feb-85  David Medinets (dm) at unipress
 *	I commented  out all  the places  where the  buffer structure was
 *	updated.  This file should only touch the cache values.
 */


#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "buffer.h"

#include "exob.h"
#include "keyboard.h"	    /* ArgState */

#include "DspTextFrame.h"   /* only for EOLchar */

#include "abbrev.h"
#include "syntax.h"

#include "portfile.h"		/* for BufferedFile */

#define MaxAbbrevTables	    40	/* the maximum number of abbrev tables */
#define MaxAbvNameLen	    200	/* maximum length of abbrev name       */
#define MaxAbvFileLineLen   500	/* maximum length of abbreved phase    */

ABBREVTABLE     GlobalAbbrev;
#if KEYPADABBREV
ABBREVTABLE     KeyPadAbbrev;
#endif

hidden int      NumberOfAbbrevTables;

hidden boolean  AbbrevsUsed;	/* TRUE if abbrev defined in this session */
hidden char    *LastPhrase;	/* the phrase an abbrev expands into, for use
				 * by the abbrev hook (via abbrev-expansion)
				 * Set by AbbrevExpand.
				 */

char            AutoWrAbFilename[PATHLEN + 1];


/***************************************************************************\
* 									    *
* 		Functions internal to this abbrev module		    *
* 									    *
\***************************************************************************/

/* This section embodies the mechanism used to enter trigger/expansion pairs
 * into an abbrev table, and to find an expansion phrase given a trigger
 * phrase.  It is the only section that knows about the hash number, for
 * instance.
 *
 * Abbrev tables use a "hash number" computed from each trigger phrase to
 * speed up searching.  The hash number computed from each trigger phrase is
 * stored in that phrase's entry in the abbrev table.  A given trigger phrase
 * may be sought quickly by checking its hash value against that of each
 * phrase in the table.  The hash value is not unique -- different strings may
 * have the same hash value.  The strings themselves must still be compared
 * once a matching hash value is found.  Comparing hash values is much cheaper
 * than comparing the strings.  Thus, the hash value provides a way to find
 * quickly possible matches in the table, reserving the number of expensive
 * (and accurate) string comparisons.
 */

/* hash returns a number computed from the given string.
 */
hidden AbbrevHash
hash (s)
register char  *s;
{
    register int    num = 31;
    register unsigned int h = 0;

    while (*s)
	h = h * num + *s++;
    return (h);
}

/* lookup searches for an abbreviation with the given trigger in the given
 * table.  The hash value is passed as h.
 */
hidden ABBREVENT *
lookup (table, trigger, h)
ABBREVTABLE    *table;
char           *trigger;
register AbbrevHash h;
{
    register ABBREVENT *p;

    if (table) {
	p = table->a_table[h % AbbrevSize];
	while (p && (p->a_hash != h || strcmp (trigger, p->a_trigger) != SUCCEED))
	    p = p->a_next;
	return (p);
    } else
	return (NULLABBRENT);
}


/* define enters a (trigger,expansion) pair into the given abbrev table.
 * If the proc is not NULL, it is installed as the expansion hook that will
 * be executed when the abbrev is expanded.
 */
hidden
define (table, trigger, expansion, proc)
ABBREVTABLE    *table;
char           *trigger, *expansion;
struct exob    *proc;
{
    register ABBREVENT *p, **root;
    register AbbrevHash h = hash (trigger);

    /* Are we specifying a new expansion for an old abbreviation? */
    if (p = lookup (table, trigger, (unsigned) h))
	DoFree (p->a_expansion, "define");
    else {
	/* We're specifying a new abbreviation */
	DoMalloc (p, (ABBREVENT *), sizeof (ABBREVENT), return, "define");
	p->a_hash = h;
	p->a_trigger = savestr (trigger);

#if 0	/* to make this work, have AbbrevExpansion lowercase its arg */
	/* Store the trigger as all lower case.
	 */
	{
	    register char c, *s;

	    for (s = p->a_trigger; c = *s; s++) {
		if (isupper (c))
		    *s = tolower (c);
	    }
	}
#endif
	root = &table->a_table[h % AbbrevSize];
	p->a_next = *root;
	table->a_NumberDefined++;
	*root = p;
    }
    p->a_expansion = expansion;
    p->a_ExpansionHook = proc;
}

/***********************************************************************\
* 								        *
* 			      Defining abbrevs			        *
* 								        *
\***********************************************************************/


/* DefineAbbrev gets from MLisp (or prompts if interactive) an abbrev
 * trigger phrase and expansion phrase, and enters the pair into the given
 * abbrev table.  s is the string "local" or "global" used in interactive
 * prompts.  If EProc is TRUE then asks for a function name to install as
 * the expansion hook.
 */
hidden
DefineAbbrev (table, s, EProc)
ABBREVTABLE    *table;
char           *s;
boolean         EProc;
{
    register char  *abbrev, *expansion;
    char            s_abbrev[MaxAbvNameLen];
    char            msg_buf[MAXDSPLINELEN + 1];

    Sprintf (msg_buf, ": define-%s%s-abbrev ", EProc ? "hooked-" : "", s);
    if ((abbrev = getstr (TRUE, msg_buf)) == NULL)
	return;
    (void) strncpy (s_abbrev, abbrev, sizeof (s_abbrev));
    Sprintf (msg_buf, ": define-%s%s-abbrev %s expansion: ",
		    EProc ? "hooked-" : "", s, s_abbrev);
    if ((expansion = getstr (FALSE, msg_buf)) == NULL)
	return;
    expansion = savestr (expansion);
    {
	extern struct exob *NothingNode;
	register struct exob *b = NULLEXOB;

	if (EProc) {
	    b = ProcArg (":_hooked to procedure: ");
	    if (b == NULLEXOB)
		return;
	}
	if (b == NothingNode)
	    b = NULLEXOB;
	AbbrevsUsed = TRUE;
	define (table, s_abbrev, expansion, b);
    }
}

hidden WiredFunction
WDefineGlobalAbbrev ()
{
    DefineAbbrev (&GlobalAbbrev, "global", FALSE);
    mode_cache.md_AbbrevOn = TRUE;
    return (0);
}

hidden WiredFunction
WDefineLocalAbbrev ()
{
    if (mode_cache.md_abbrev == NULLABBRTABLE)
	error (Err_noabrtable);
    else
	DefineAbbrev (mode_cache.md_abbrev, "local", FALSE);
    mode_cache.md_AbbrevOn = TRUE;
    return (0);
}

hidden WiredFunction
WDefineHookedGlobalAbbrev ()
{
    DefineAbbrev (&GlobalAbbrev, "global", TRUE);
    return (0);
}

hidden WiredFunction
WDefineHookedLocalAbbrev ()
{
    if (mode_cache.md_abbrev == NULLABBRTABLE)
	error (Err_noabrtable);
    else
	DefineAbbrev (mode_cache.md_abbrev, "local", TRUE);
    return (0);
}


/***********************************************************************\
* 								        *
* 			     Expanding abbrevs			        *
* 								        *
\***********************************************************************/

/* AbbrevExpansion returns the expansion phrase associated with the given
 * trigger phrase, or NULL if there was no matching entry.  It searches the
 * local abbrev table and the global abbrev table, in that order.
 */
visible char   *
AbbrevExpansion (trigger)
char           *trigger;
{
    if (!STRNULL (trigger)) {
	register ABBREVENT *p;
	register AbbrevHash h = hash (trigger);

	if ((p = lookup (mode_cache.md_abbrev, trigger, h)) == NULLABBRENT &&
	    (p = lookup (&GlobalAbbrev, trigger, h)) == NULLABBRENT)
	    return (NULL);
	else {
	    return (p->a_expansion);
	}
    }
    return (NULL);
}


hidden WiredFunction
WAbbrevExpansion ()
{
    char	  *trig;    /* trigger phrase */
    register char *exp;	    /* expansion phrase */

    if (interactive || HasArg (1)) {
	trig = getstr (TRUE, ": abbrev-expansion (trigger phrase) ");
	exp = AbbrevExpansion (trig);
    } else {
	/* we were called with no argument inside of an abbrev hook.  Return
	 * the expansion of the phrase that triggered the hook.
	 */
	exp = LastPhrase;
    }
    if (exp == NULL)
	exp =  "";
    
    SetResultString (exp, NOFREE);
    return (0);
}

#define DEBUG FALSE
#if DEBUG
/* TestAbbrevExpand reads a trigger phrase as an string from MLisp, and
 * returns the expansion phrase as an MLisp string.
 */
hidden WiredFunction
WTestAbbrevExpand ()
{
    register char  *trigger = getstr (TRUE, ": test-abbrev-expand ");
    register char  *p;

    if (!STRNULL (trigger)) {
	if ((p = AbbrevExpansion (trigger))) {
	    if (!interactive) {
		SetResultString (savestr (p), FREE);
	    } else
		Sprintf (Msg_buf, Msg_abrvdefined, trigger, p,
				(int) hash (trigger));
	} else if (!interactive) {
	    SetResultCString ("", 0, NOFREE);
	} else
	    Sprintf (Msg_buf, Msg_abrvnotdefined, trigger);
	if (interactive)
	    message (FALSE, Msg_buf);
    } else if (!interactive) {
	SetResultString ("", NOFREE);
    }
    return (0);
}
#endif


/* AbbrevExpand called from CheckAbbrev to expand, if appropriate, the abbrev
 * that precedes dot.  Returns TRUE if the abbrev had an associated hook, and
 * that hook returned a zero integer value; returns FALSE otherwise.
 */
hidden int
AbbrevExpand ()
{
    register ABBREVENT *a;
    register char  *p, c;
    register bufpos n;
    int             rv = FALSE;
    int             uccount = 0;
    char            buf[MaxAbvNameLen + 1];

    n = dot;
    /* p winds up pointing to the end of the buf.  go back one and terminate
     * our string.
     */
    p = buf + sizeof (buf) / sizeof (char);
    *--p = '\0';

    /* While moving back from dot (not straying past the beginning) stop when
     * we reach a non-word character as defined by the syntax tables.
     */
    while (p > buf && --n >= 1 && CharIs (c = CharAt (n), WordChar)) {
	*--p = c;		/* while non-word store a copy of abbrev in
				 * buf.
				 */
	if (isupper (c)) {
	    uccount++;
	    *p = tolower (c);
	}
    }

    /* p now contains a lower-cased copy of the word before dot (the trigger
     * phrase).  uccount contains the number of upper case characters in that
     * word.
     */
    {
	register AbbrevHash h = hash (p);

	if ((a = lookup (mode_cache.md_abbrev, p, h)) == NULLABBRENT &&
	    (a = lookup (&GlobalAbbrev, p, h)) == NULLABBRENT)
	    return (FALSE);
    }
    /* Temporarily turn off abbrev mode so we won't get called recursively
     * should we cause WSelfInsert to be called here.
     */
    mode_cache.md_AbbrevOn = FALSE;
    if (a->a_ExpansionHook) {
	LastPhrase = a->a_expansion;
	/* ExecuteHook has no noticable effect here for some reason!
	 */
#if 1
	(void) ExecuteBound (a->a_ExpansionHook);
	rv = ResultIsInteger && ResultInteger == 0;
#else
	rv = ExecuteHook (a->a_ExpansionHook, 1, NoArg);
#endif
	LastPhrase = NULL;
    } else {
	register bufpos k = sizeof (buf) / sizeof (char);

	k += buf - p - 1;
	DelBack (dot, k);
	DotLeft (k);
	for (p = a->a_expansion; *p; p++) {
	    register int ac = *p;

	    /* Uppercase this char if 
	     *	    1) it is the first in the expansion, and the trigger
	     *		contained at least one uppercase letter
	     *	 or 2) it is at the beginning of a word (in the expansion)
	     *		and the trigger contained multiple upper case letters
	     */
	    if (islower (ac) && uccount &&
		    (p == a->a_expansion || uccount > 1 && isspace (*(p - 1))))
		ac = toupper (ac);
	    (void) WSelfInsert (ac);
	}
    }
    mode_cache.md_AbbrevOn = TRUE;
    return (rv);
}

/* CheckAbbrev expands the abbrev before dot, if appropriate.  Returns
 * TRUE if the expansion hook succeeded (returned a zero integer),
 * indicating that the triggering character should not be inserted.
 * Returns FALSE otherwise.
 */
visible boolean
CheckAbbrev (c)
int c;
{
    if (mode_cache.md_AbbrevOn && ! CharIs(c, WordChar)) {
	bufpos p = dot - 1;

	if (p >= FirstCharacter && CharIs (CharAt (p), WordChar))
	    if (AbbrevExpand())
		return (TRUE);
    }
    return (FALSE);
}


/***********************************************************************\
* 								        *
*		    Manipulating entire abbrev tables		        *
* 								        *
\***********************************************************************/

/* This section deals with entire abbrev tables, rather than with individual
 * entries within them.  It contains the following subsections:
 *
 *  abbrev table namespace
 *    
 *  selecting abbrev tables
 *
 *  writing abbrev tables to files
 *
 *  reading abbrev tables from files
 *
 *  displaying abbrev tables
 */

/****************  abbrev table namespace  *************************/

hidden ABBREVTABLE *AbbrevTables[MaxAbbrevTables];
hidden char    *AbbrevTableNames[MaxAbbrevTables];

/* locate_abbrev returns a pointer to an abbrev table whose name is given
 *  as a string.  If the table doesn't exist already, it is created.
 *
 */
hidden ABBREVTABLE *
locate_abbrev (name)
register char  *name;
{
    register ABBREVTABLE *p;
    register char  *s1, *s2;
    register int    i = 0;

    if (!STRNULL (name)) {
	while (i < NumberOfAbbrevTables) {
	    s1 = AbbrevTableNames[i];
	    s2 = name;
	    while (*s1 == *s2++)
		if (*s1++ == '\0')
		    return (AbbrevTables[i]);
	    i++;
	}
	if (NumberOfAbbrevTables < MaxAbbrevTables) {
	    DoMalloc (p, (ABBREVTABLE *), sizeof (ABBREVTABLE),
		      return (0), "locate_abbrev");
	    AbbrevTables[NumberOfAbbrevTables] = p;
	    AbbrevTableNames[NumberOfAbbrevTables]
					    = p->a_name = savestr (name);
	    NumberOfAbbrevTables++;
	    p->a_NumberDefined = 0;
	    for (i = 0; i < AbbrevSize; i++)
		p->a_table[i] = NULLABBRENT;
	    return (p);
	} else {
	    error2 (Err_max, "abbrev tables");
	}
    }
    return (NULLABBRTABLE);
}

/****************  selecting abbrev tables  ************************/


/* use-abbrev-table selects a named abbrev table for this buffer and turn on
 * abbrev mode if it or the global abbrev table is non-empty.
 */
hidden WiredFunction
WUseAbbrevTable ()
{
    register ABBREVTABLE *p;
    register ABBREVTABLE *a = mode_cache.md_abbrev;
    register boolean am = mode_cache.md_AbbrevOn;

    p = locate_abbrev (getstr (TRUE, ": use-abbrev-table "));
    if (p == NULLABBRTABLE)
	return (0);
    mode_cache.md_abbrev = p;
    if (p->a_NumberDefined > 0 || GlobalAbbrev.a_NumberDefined > 0)
	mode_cache.md_AbbrevOn = TRUE;
    if (HasArg (2)) {
	int rv = WProgN ();
	mode_cache.md_abbrev = a;
	mode_cache.md_AbbrevOn = am;
	return (rv);
    }
    return (0);
}

hidden WiredFunction
WCurrentLocalAbbrevTable ()
{
    SetResultString (mode_cache.md_abbrev
			? mode_cache.md_abbrev->a_name : "", NOFREE);
    return (0);
}

hidden WiredFunction
WRemoveLocalAbbrevTable ()
{
    mode_cache.md_abbrev = NULLABBRTABLE;
    return (0);
}




/****************** writing abbrev tables to files **********************/

/* WriteAbbrevs writes the given abbrev table to file f
 */
hidden
WriteAbbrevs (f, table)
register BufferedFile  *f;
register ABBREVTABLE *table;
{
    register int    i;


    BufPutS (table->a_name, f);
    BufPutC (EOLchar, f);

    for (i = 0; i < AbbrevSize; i++) {
	register ABBREVENT *p;

	for (p = table->a_table[i]; p; p = p->a_next) {
	    BufPutC (' ', f);
	    BufPutS (p->a_trigger, f);
	    BufPutC ('\t', f);
	    BufPutS (p->a_expansion, f);
	    BufPutC (EOLchar, f);
	}
    }
}

/* WriteAbbrFile writes out all abbrev tables to the given file.  [KSU]
 */
hidden WiredFunction
WWriteAbbrFile (fn)
register char  *fn;
{
    register BufferedFile  *f;
    register int i;

    f = BufOpen (SaveAbs (fn), "w");
    if (f == NULLFILE) {
/*	error2 (Err_cantwritefile, fn);*/
	return (0);
    }

    for (i = 0; i < NumberOfAbbrevTables; i++)
	WriteAbbrevs (f, AbbrevTables[i]);

    BufClose (f);
    return (0);
}

hidden WiredFunction
WWriteAbbrFileCommand ()
{
    register char  *fn = getstr (FALSE, ": write-abbrev-file ");

    if (fn)
	(void) WWriteAbbrFile (fn);
    return (0);
}

/* see if we have to auto-write an abbrev file.  Do so only if abbrevs have
 * been touched so far.  This is called upon exit from the session.  [KSU]
 */
visible
CheckAbbrevWrite ()
{
    if (*AutoWrAbFilename && AbbrevsUsed)
	(void) WWriteAbbrFile (AutoWrAbFilename);
}

/******************  reading abbrev tables from files  ******************/
/*
 * s is either ":read-abbrev-file " or ":quietly-read-abbrev-file "
 */
hidden int
ReadAbbrevs (prompt)
char           *prompt;
{
    register ABBREVTABLE *table = NULLABBRTABLE;
    register BufferedFile  *f;
    register char  *p, *expansion, *name;
    char            buf[MaxAbvFileLineLen];

    if ((name = getstr (FALSE, prompt)) == NULLCHARP)
	return (0);

    if ((f = BufOpen (SaveAbs (name), "r")) == NULLFILE)
	return (0);

    while (BufGetS (buf, sizeof (buf), f) && !Emacs_Err) {

	/* if the line is a table name rather than an abbrev */
	if (*buf != ' ') {
	    for (p = buf; *p;) {
	        register char c = *p++;

		if (EndsTextLine (c))
		    *--p = '\0';
	    }
	    table = locate_abbrev (buf);
	    continue;
	}
	/* the line is an abbrev definition (' abbrev\texpansion\n')*/
	if (table) {
	    p = buf + 1;
	    while (*p && *p != '\t')
		p++;
	    if (*p == 0) {
		error (Err_improperformat);
		break;
	    }
	    *p++ = 0;
	    expansion = p;
	    while (*p && !EndsTextLine (*p))
		p++;
	    *p = 0;
	    define (table, buf + 1, savestr (expansion), NULLEXOB);
	}
    }
    (void) BufClose (f);
    return (0);
}

hidden WiredFunction
WReadAbbrevFile ()
{
    if (ReadAbbrevs (": read-abbrev-file "))
	error (Err_noabrfile);
    return (0);
}

hidden WiredFunction
WQuietlyReadAbbrevFile ()
{
    (void) ReadAbbrevs (": quietly-read-abbrev-file ");
    Emacs_Err = FALSE;
    return (0);
}

/*********************  displaying abbrev table contents  ******************/

hidden BUFFER *LABuf;	/* passed between ListAbbrevs and DoListAbbrevs */

/* DoListAbbrevs shows abbrevs currently in effect, or all tables if 
 * MLisp arg is given.  For compatibility, also lists all tables if prefix
 * arg is given.
 */
hidden int
DoListAbbrevs ()
{
    register int    i;

    if (ArgState == HaveArg || HasArg (1))
	for (i = 0; i < NumberOfAbbrevTables; i++)
	    ListTable (AbbrevTables[i]);
    else
	if (LABuf->b_mode.md_AbbrevOn) {
	    if (LABuf->b_mode.md_abbrev != &GlobalAbbrev)
	        ListTable(LABuf->b_mode.md_abbrev);
	    ListTable(&GlobalAbbrev);
	}
    return (0);
}

/* ListTable inserts list of abbrevs in table in current buffer
 */
hidden
ListTable ( table )
register ABBREVTABLE *table;
{
    register	    ABBREVENT *p;
    register	    int j;
    char            lbuf[MAXDSPLINELEN + 1];

    if (!table)
	return;
    Sprintf (lbuf, "%s\n", table->a_name);
    InsStr (lbuf);
    for (j = 0; j < AbbrevSize; j++)
	for (p = table->a_table[j]; p; p = p->a_next) {
	    Sprintf (lbuf, " %s\t%s\n", p->a_trigger, p->a_expansion);
	    InsStr (lbuf);
	}
}

/* WListAbbrevs is the MLisp-callable list-abbrevs
 */
hidden WiredFunction
WListAbbrevs ()
{
    LABuf = bf_cur;
    return ( UseTypeoutWindow ("*help*", DoListAbbrevs) );
}


/***************************************************************************\
* 									    *
* 		   Abbrev table subsystem initialization		    *
* 									    *
\***************************************************************************/

/* InitAbbrev creates the wired abbrev tables.
 */
visible
InitAbbrev ()
{
    GlobalAbbrev.a_name = AbbrevTableNames[0] = "global";
    AbbrevTables[0] = &GlobalAbbrev;
    NumberOfAbbrevTables = 1;

#if KEYPADABBREV
    KeyPadAbbrev.a_name = AbbrevTableNames[1] = "keytop";
    AbbrevTables[1] = &KeyPadAbbrev;
    NumberOfAbbrevTables = 2;
#endif

    *AutoWrAbFilename = '\0';
    AbbrevsUsed = FALSE;		/* KSU */
}

visible
SymsOfAbbrev ()
{
    DefStrVar ("auto-write-abbrev-file",	AutoWrAbFilename);

#if    FULL_EMACS
    DefIntVar ("abbrev-mode",			&mode_cache.md_AbbrevOn);
#endif

    DefOperator ("abbrev-expansion",	WAbbrevExpansion);
    DefOperator ("define-global-abbrev", WDefineGlobalAbbrev);
    DefOperator ("define-hooked-global-abbrev", WDefineHookedGlobalAbbrev);
    DefOperator ("&list-abbrevs",	WListAbbrevs);
    DefOperator ("write-abbrev-file",	WWriteAbbrFileCommand);
    DefOperator ("read-abbrev-file",	WReadAbbrevFile);
    DefOperator ("quietly-read-abbrev-file", WQuietlyReadAbbrevFile);
    DefOperator ("use-abbrev-table",	WUseAbbrevTable);
#if FULL_EMACS
    DefOperator ("current-local-abbrev-table", WCurrentLocalAbbrevTable);
    DefOperator ("define-local-abbrev", WDefineLocalAbbrev);
    DefOperator ("define-hooked-local-abbrev", WDefineHookedLocalAbbrev);
    DefOperator ("remove-local-abbrev-table", WRemoveLocalAbbrevTable);
#endif
#if DEBUG
    DefOperator ("test-abbrev-expand",	WTestAbbrevExpand);
#endif
}
