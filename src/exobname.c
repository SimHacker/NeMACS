/* exobname.c	manages namespace for executable objects
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module manages the table of executable objects, sometimes known as
 * "macros" for historical reasons.  They are more properly called
 * "exob" to avoid confusion with keyboard macros.  "exob"
 * refers to any object that can be executed internally by ExecuteBound, or
 * externally by execute-extended-command or by binding it to a key.  Thus,
 * the term "exob" encompasses
 *
 *	-   wired functions
 * 	-   keyboard macros
 *	-   MLisp-defined functions
 *	-   keymaps
 *
 */

#define RENAMEFUNCTION	FALSE
				/* TRUE to define the rename-function
				 * function.  This function is untested.  I am
				 * reluctant to support this function because
				 * of the enormous possibilities for confusion
				 * that it promises.  It can make it very
				 * difficult to untangle what is going on in
				 * someone else's Emacs, or your own for that
				 * matter.  Also, this will have
				 * unpredictable effects because links in
				 * compiled mlisp that has already been
				 * executed before the rename will refer to
				 * a different function than links snapped
				 * after the function is renamed! -mg
				 */

#include <ctype.h>		/* {2} */
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "buffer.h"

#include "exob.h"
#include "exobname.h"

#include "meta.h"
#include "keyboard.h"


/* NEW_MACS is defined in exobname.h.  It is a half-baked scheme for
 * allocating the macro table dynamically.  If it is turned off, which it
 * should be at this point, MacNames and MacBodies are simple arrays of
 * pointers.
 */
#if	NEW_MACS
#   define	    MAC_INCR	64
    int             NMacAlloc;		    /* # of slots allocated */
#endif

#if	MALLOC_MACRO_TABLE
    char	    **MacNames;
    struct exob     **MacBodies;
#else
    char	    *MacNames[maxmacs + 1];	/* The names of the exobs */
    struct exob     *MacBodies[maxmacs];	/* their bodies */
#endif

int             NMacs;		/* the number of macros defined */

/***************************************************************************\
* 									    *
* 		      Macro name table functions			    *
* 									    *
\***************************************************************************/

/* The macro name table is a pair of parallel arrays, MacNames and MacBodies,
 * which hold the names and descriptors, respectively, of each Emacs macro
 * (executable object).  It is similar to the variable name table (see
 * mlvars.c).  Each module that defines symbols has a function SymsOfXxx which
 * does a DefOperator for each function name.  (It may also do DefIntVar and
 * DefStrVar but we don't care about that here.)  The function InitSymbols
 * calls the SymsOfXxx function for each of the subsystem modules, and is
 * guaranteed to be the only time that DefOperator's are done.
 *
 * AllocMacroTable  allocates storage for macro name table.  This must
 *		    be called before any DefOperator's are done, and only upon
 *		    cold-starting (i.e., it is never called in a dumped
 *		    image).
 *
 * DefOperator	    makes an internal function available as a "wired" Emacs
 *		    function.  This is actually a macro defined in exob.h.
 *
 * UnCapMacroTable  prepares the macro table to have names added to it by
 *		    DefOperator.
 *
 * CapMacroTable    called after all DefOperator's have been
 *		    done.  This digests the names that This prepares the
 *		    tables for use by Lookup/Define.
 *
 * Find		    looks up the entry for a macro whose name is given,
 *		    returns the number of its slot in the table.
 *
 * DefMac	    creates a slot in the table for a new macro with the
 *		    given name and fills it in with the given descriptor.
 */

/* AllocMacroTable is called once before any DefOperators are done.  It sets
 * things up so that DefOperator may be used to create string-name/struct exob
 * associations for the "wired" Emacs functions.  After all the DefOperators
 * have been done, CapMacroTable must be called to sort the table and prepare
 * it for use by the DefMac, Find, et al.
 *
 * Returns FAIL if memory allocation failed, SUCCEED otherwise.
 */
visible
AllocMacroTable ()
{
    if (NewNames)	    /* if already init'ed (warm start) */
	return (SUCCEED);

#if MALLOC_MACRO_TABLE
    DoMalloc (MacNames, (char **), maxmacs * sizeof (char *),
	      return (FAIL), "main:MacNames");
    DoMalloc (MacBodies, (struct exob **), maxmacs * sizeof (struct exob *),
	      return (FAIL), "main:MacBodies");
#if SYS_MAC
    Bzero (MacBodies, (unsigned) (maxmacs * sizeof (struct exob *)));
#endif

#endif

#if NEW_MACS
    NMacAlloc = maxmacs - 1;	/* give a little room */
#endif

    NMacs = 0;
    return (SUCCEED);
}

/* QSortN and QSortA are used by CapMacroTable */
hidden
QSortN (l, h)
struct exob     **l;
register struct exob **h;
{
    register struct exob **i, **j;
    register char  *s1, *s2;

    if ((i = l) >= h)
	return;
    j = h;
partition:
    /* move i to first entry that is not less than the last entry */
    /* while (strcmp ((*i) -> b_name, (*h) -> b_name) < 0) i++; */
    for (;;) {
	s1 = (*i)->b_name;
	s2 = (*h)->b_name;
	while (*s1 == *s2++)
	    if (*s1++ == 0)
		goto out1;
	if (*s1 > *--s2)
	    break;
	i++;
    }
out1:
    /* move j to first entry that is greater than the last entry */
    /* while (--j > i && strcmp ((*j) -> b_name, (*h) -> b_name) > 0); */
    while (--j > i) {
	s1 = (*j)->b_name;
	s2 = (*h)->b_name;
	while (*s1 == *s2++)
	    if (*s1++ == 0)
		goto out2;
	if (*s1 < *--s2)
	    break;
    }
out2:
    if (i < j) {
	register struct exob *t;

	t = *i, *i = *j, *j = t;
	goto partition;
    }
    if (i < h) {
	register struct exob *t;

	t = *i, *i = *h, *h = t;
	QSortN (i + 1, h);
    }
    QSortN (l, i - 1);
}

hidden
QSortA (l, h)
struct exob     **l;
register struct exob **h;
{
    register struct exob **i, **j;

    if ((i = l) >= h)
	return;
    j = h;
partition:
    while (*i < *h)
	i++;
    while (--j > i && *j > *h);
    if (i < j) {
	register struct exob *t;

	t = *i, *i = *j, *j = t;
	goto partition;
    }
    if (i < h) {
	register struct exob *t;

	t = *i, *i = *h, *h = t;
	QSortA (i + 1, h);
    }
    QSortA (l, i - 1);
}

#define MAPUPPERCASE	FALSE

#if MAPUPPERCASE
/* ScanMacroMap is used by CapMacroTable.  It scans a given keymap and
 * binds all the uppercase characters to whatever their corresponding
 * lowercase character is bound to.  This should really be in keymap.c.
 */
hidden
ScanMacroMap (map)
register KEYMAP *map;
{
    register struct exob *p;
    register int    c;

    for (c = 0; c <= LAST_CHAR; c++)
	if (p = map->k_binding[c]) {
	    int             lo = 0, hi = NMacs - 1;
	    register struct exob **m;

	    while (lo <= hi) {
		register int    mid = (lo + hi) >> 1;

		m = &MacBodies[mid];
		if (*m == p)
		    goto SkipIt;
		if (*m > p)
		    hi = mid - 1;
		else
		    lo = mid + 1;
	    }
	    m = &MacBodies[lo];
	    {
		register struct exob **j = NewNames++;

		while (j > m) {
		    j[0] = j[-1];
		    j--;
		}
	    }
	    *m = p;
	    NMacs++;

    SkipIt:
	    /*
	     * By now, there is an entry in MacBodies for the exob
	     * (which may have just been created) pointed to by p, and c is
	     * the character whose keymap entry we're doing.  Bind the
	     * uppercase character to whatever the corresponding lowercase
	     * character is bound to.
	     */
	    if (islower (c))
		map->k_binding[toupper (c)] = p;
	}
}
#else
#   define ScanMacroMap(map)
#endif

visible
UnCapMacroTable ()
{
#if SYS_SCO
    register int i = NMacs;
    NewNames = &MacBodies[i];
#else
    NewNames = &MacBodies[NMacs];
#endif
}

/* CapMacroTable must be called after InitSymbols has been called to define
 * the symbols for all the subsystem modules.  It "caps off" the macro table
 * and sorts it so that Find, DefMac, et al can work on it.  Upon entry, the
 * names appear in the table in the order in which they were DefOperator'ed.
 *
 * I am repulsed by the knowledge of the global keymaps built into this
 * function. -mg
 */

visible
CapMacroTable ()
{
    register int    i;
    register struct exob *p;

    NMacs = NewNames - MacBodies;
    QSortA (MacBodies, &MacBodies[NMacs - 1]);

    ScanMacroMap (&MAPglobal);
    ScanMacroMap (&MAPmeta);
    ScanMacroMap (&MAPctlx);

    QSortN (MacBodies, &MacBodies[NMacs - 1]);	/* {1} */
    for (i = 0; p = MacBodies[i]; i++)
	MacNames[i] = p->b_name;
    NMacs = i;
}

/* Find uses a binary search to find the given name in the array nametable.
 * If there is a match then it returns the value of its index.  If there is
 * no match then it returns the negative of the index of where the name
 * should have been minus one.
 */
visible int
Find (nametable, s, num_of_entries)
char          **nametable, *s;
{
    register int    hi, lo, mid;
    register char  *s1, *s2;

    lo = 0;
    hi = num_of_entries - 1;
    while (lo <= hi) {
	mid = (lo + hi) >> 1;
	s1 = s;
	s2 = nametable[mid];
	/* This does a string comparision */
	while (*s1 == *s2++)
	    if (*s1++ == 0)
		return (mid);
	if (*s1 < *--s2)
	    hi = mid - 1;
	else
	    lo = mid + 1;
    }
    return ((-lo) - 1);
}



/* DefMac defines the named macro to have the given body (or mlisp proc).
 * This procedure occupies a lot of time when loading mlisp packages
 * and/or .emacs_pro's, so it's been tweaked.	{2}
 *
 * Returns pointer to the struct exob alloted to the given name.
 * Returns NULL if given AutoLoadBound for a name that is already defined.
 * Returns NULL with Emacs_Err set if the name was already bound to a wired
 * function.
 *
 * If the name is a new one, creates a slot for it in the tables and
 * allocates a new struct exob for it (unless given SynBound; see below).  If
 * the name already exists in the table, its existing exob will be
 * emptied (i.e., its "contents" deallocated).
 *
 * SynBound is a "dummy" type; no struct exob actually has this type.
 * SynFunc passes a MacroType of SynBound to indicate that it is only
 * interested in placing the synonym name in the table if it is not already
 * there.  If the name already exists, its struct exob will be emptied but
 * left around.  Thus upon return from DefMac, the slot in MacBodies
 * corresponding to the new synonym name is either NULL if the name was
 * new, or points to an empty struct exob that may be re-used.
 */

/* IsUndefMLisp is TRUE if the given name has been marked as an MLisp
 * function but has not yet been given a body (e.g. by DefineFunction).
 */
#define IsUndefMLisp(p) \
    ((p)->b_type == MLispBound && (p)->b_body.b_code.bc_start == NULL)


visible struct exob *
DefMac (macname, body, MacroType, macrolength)
char           *macname, *body;
int             MacroType;
MacroLength     macrolength;
{
    register struct exob *p;
    register int    i;

    /* First check to see if the macname exists.  If not create a space for it
     * in the MacNames array.  Find returns an index if the macname exists, or
     * the negative of where it should go minus one if macname does not exist.
     *
     */
    if ((i = Find (MacNames, macname, NMacs)) < 0) {
	register struct exob **bp, **be;
	register char **np;

	if (NMacs >= maxmacs) {
	    error2 (Err_max, "macro definitions");
	    return (NULL);
	}
	np = &MacNames[NMacs];
	bp = &MacBodies[NMacs++];
	/* negate i to get the true position in the array */
	be = &MacBodies[-i - 1];
	np[1] = NULL;		/* sneaky! */
	/* shuffle the array to open up a space at the correct location */
	while (bp > be) {
	    np[0] = np[-1];
	    bp[0] = bp[-1];
	    --np, --bp;
	}
	/* If the slot is to be used for a synonym, copy the body pointer
	 * into the slot and return it.  Otherwise, create a new struct
	 * exob in the slot, which we will fill in below according
	 * to the type of exob we are creating.
	 */
	*np = savestr (macname);
	if (MacroType == SynBound) {
	    *bp = (struct exob *) body;
	    return ((struct exob *) body);
	} else {
	    DoMalloc (p, (struct exob *), sizeof (struct exob),
		      return (0), "DefMac:p");
	    p->b_name = *np;
#if EXOBSTATS
	    p->b_ExecCount = 0;
#endif
	    p->b_StepThrough = FALSE;
	    *bp = p;
	}
    } else {
	/* The macname was found in the macro list.  i is the index.  First,
	 * check to see if it is bound.  If we are declaring a synonym,
	 * we don't mind if the definition is already bound, because the
	 * synonym might already have been defined.  In that case, we
	 * will return without generating an error, below.
	 */
	if ((p = MacBodies[i])->b_type == WiredBound 
				    && MacroType != SynBound) {
	    error2 (Err_alreadybound, macname);
	    return (NULL);
	}
	/* If we are being asked to create an autoload definition or a
 	 * synonym for an existing name, only do so
	 * if the existing definition is an undefined MLisp function or
	 * another autoload definition.
	 */
	if (MacroType == AutoLoadBound || MacroType == SynBound) {
	    if (!IsUndefMLisp (p) && p->b_type != AutoLoadBound)
		return (NULL);
	}
	/* If we are being asked to create a synonym that has already
	 * been created, return without doing anything.
	 */
	if (MacroType == SynBound && p == (struct exob *) body)
	    return (NULL);
	ReleaseExob (p);
	if (MacroType == SynBound) {
	    DoFree (p, "DefMac:SynBound");
	    MacBodies[i] = (struct exob *) body;
	    return ((struct exob *) body);
	}
    }

    /* Now p points at a newly created or freshly emptied Exob associated with
     * the given name.  Fill that exob in as directed by our arguments.
     * If we were called to define a synonym, we will have exited up above,
     * and will not have gotten this far.
     */
    switch (MacroType) {
	case AutoLoadBound:
	    p->b_type = AutoLoadBound;
	    p->b_body.b_autoload = savestr (body);	/* {11} */
	    break;
	case KeyBound:
	    p->b_type = KeyBound;
	    p->b_body.b_keymap = (KEYMAP *) body;
	    ((KEYMAP *) body)->name = p->b_name;	/* {12} */
	    break;
	case MLispBound:
	    p->b_type = MLispBound;
	    p->b_body.b_code.bc_start = body;    /* mark it as unfilled */
	    /* our caller is expected to fill in the rest of the exob */
	    break;
	case MacroBound:
	    {
		/*  allocate memory to save the macro body */
		char           *t;
		char           *q = body;

		DoMalloc (t, (char *), macrolength+1, return (0), "DefMac:t");
		p->b_type = MacroBound;
		p->b_body.b_macro.bm_body = t;			/* {11} */
		p->b_body.b_macro.bm_len = macrolength;		/* {11} */

		while (macrolength--)	/* {14} */
		    *t++ = *q++;	/* {14} */
		*t = '\0';		/* {14} */
		break;
	    }
    }
    return (p);
}

/***********************************************************************\
* 								        *
* 			 Internally used functions		        *
* 								        *
\***********************************************************************/


/* ExobOf returns the exob associated with the given macro name, or NULL
 * if none exists.
 */
visible struct exob *
ExobOf (name)
char           *name;
{
    int             i = Find (MacNames, name, NMacs);

    return ((i >= 0) ? MacBodies[i] : NULL);
}

/* NewOrUsedExob returns the existing exob associated with the given
 * name if the name is defined, or creates a new (empty) one and returns that.
 * Returns NULL if error occurred.
 */
#if 1
visible struct exob *
NewOrUsedExob (name)
char *name;
{
    int n = Find (MacNames, name, NMacs);

    if (n >= 0)
	return (MacBodies[n]);

    /* DefMac will create a new exob for us.  Giving it MLispBound here
     * causes it to mark it as MLispBound, but leaves it empty.
     */
    return ( DefMac (name, (char *) NULL, MLispBound, (MacroLength) 0) );
}

#else
visible struct exob *
NewOrUsedExob (name)
char *name;
{
    int n = Find (MacNames, name, NMacs);

    if (n < SUCCEED) {
	/* DefMac will create a new exob for us.  Giving it MLispBound
	 * here causes it to mark it as MLispBound, but leaves it empty.
	 */
	(void) DefMac (name, (char *) NULL, MLispBound, (MacroLength) 0);
	if ((n = Find (MacNames, name, NMacs)) < SUCCEED) {
	    error2 (Err_macros1, name);
	    return (NULL);
	}
    }
    return (MacBodies[n]);
}
#endif

/* ExobTypeName returns a string that names the type of the given exob.
 * This is the string returned by the function-type command and the
 * where-is-bound functions.
 */
visible char *
ExobTypeName (exob)
struct exob *exob;
{
    register char  *p;

    switch (exob->b_type) {
	case MacroBound:	p = "macro";			break;
	case AutoLoadBound:	p = "autoloaded function";	break;
	case MLispBound:	p = "MLisp function";		break;
	case KeyBound:		p = "keymap";			break;
	case WiredBound:	p = "wired procedure";		break;
    }
    return (p);
}


/***************************************************************************\
* 									    *
* 		   Externally available "wired" functions		    *
* 									    *
\***************************************************************************/


/* DoLstAutoloaded is invoked by WListAutoloadFunctions
 */
hidden int
DoLstAutoloaded ()
{
    register int    i;
    char            lbuf[MAXDSPLINELEN + 1];

    for (i = 0; i < NMacs; i++) {
	if (MacBodies[i]->b_type == AutoLoadBound) {
	    Sprintf (lbuf, "%-50.50s %-25.25s\n",
			    MacNames[i],
			    MacBodies[i]->b_body.b_autoload);
	    InsStr (lbuf);
	}
    }
    return (0);
}

/* &list-autoload-functions lists all of the exob that have been
 * autoloaded
 */
hidden WiredFunction
WListAutoloadFunctions ()
{
    return ( UseTypeoutWindow ("*autoloaded-functions*", DoLstAutoloaded));
}

#if	FULL_EMACS

#if RENAMEFUNCTION
/* rename-function looks up the binding of old function, creates a new body
 * for the new function name, fills the body with the contents of the old
 * body, and unbinds the old body.
 *
 * NOTE: wired procedures cannot be renamed.
 */
hidden WiredFunction
WRenameFunction ()
{
    struct exob      *From_Body, *To_Body;
    char           *To_Name;

    From_Body = ProcArg (": rename-function (old name) ");
    if (From_Body == NULL)
	return (0);
    {
	char            msg_buf[MAXDSPLINELEN];

	Sprintf (msg_buf,
		": rename-function (old name) %s to (new name) ",
		From_Body->b_name);
	if ((To_Name = getstr (FALSE, msg_buf)) == NULL)
	    return (0);
    }
    /* Open up a space in the macro array for the new name. */
    To_Body = DefMac (To_Name, (char *) NULL, MLispBound, (MacroLength) 0);

   if (To_Body == NULL) {
	error2 (Err_macros1, To_Name);
	return (0);
    }

    /* Now copy the binding information */
    To_Body->b_body = From_Body->b_bound;
    To_Body->b_type = From_Body->b_binding;
    To_Body->b_StepThrough = From_Body->b_StepThrough;

    /* Declare the From body to be unbound */
    From_Body->b_type = MLispBound;
    From_Body->b_body.b_proc = NULL;
    From_Body->b_StepThrough = FALSE;

    return (0);
}
#endif /* RENAMEFUNCTION */


/* synonym-function creates a new name that points to an existing exob
 * that already has another name.
 */
hidden WiredFunction
WSynonymFunction ()
{
    register struct exob *From_Body;
    char           *To_Name;

    if ((From_Body = ProcArg (": synonym-function (existing name) ")) == NULL)
	return (0);
    {
	char            msg_buf[MAXDSPLINELEN];

	Sprintf (msg_buf,
			": synonym-function (existing name) %s (new name) ",
			From_Body->b_name);
	if ((To_Name = getstr (FALSE, msg_buf)) == NULL)
	    return (0);
    }
    (void) DefMac (To_Name, (char *) From_Body, SynBound, (MacroLength) 0);
    return (0);
}
#endif	/* FULL_EMACS */

/* function-type return the kind of critter that our (MLisp) argument is
 */
hidden WiredFunction
WFunctionType ()
{
    register struct exob *exob;

    FreeResult ();
    exob = ProcArg (": function-type ");

    if (exob)
	SetResultString (ExobTypeName (exob), NOFREE);
    return (0);
}



/***********************************************************************\
* 								        *
*  			  Initialization functions		        *
* 								        *
\***********************************************************************/


visible
SymsOfExobName ()
{
#if	FULL_EMACS
    DefOperator ("&list-autoloaded-functions", WListAutoloadFunctions);
    DefOperator ("synonym-function",	WSynonymFunction);
    DefOperator ("function-type",	WFunctionType);

#if RENAMEFUNCTION
    DefOperator ("rename-function",	WRenameFunction);	/* {1} */
#endif
#endif	/* FULL_EMACS */
}
