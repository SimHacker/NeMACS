/* keymap.c	routines to manipulate keymaps
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *
 * Files that depend on the current definition of KEYMAP:
 *    keyboard.c keymap.c macros.c minibuf.c rebind.c
 *    exob.h buffer.h defs.h 
 *
 * hidden functions:
 * DefineKeymap	    Allocate and give a name to a new keymap.  It will
 *		    have no bindings.
 *
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "buffer.h"
#include "DspTextFrame.h"	/* SetDot */

#include "exob.h"
#include "exobname.h"		/* to walk macro name table */

#include "keyboard.h"


visible WiredMaps   curWiredMaps;	/* the set of all predefined keymaps */

/***************************************************************************\
*									    *
* 			 Creating, destroying keymaps			    *
*									    *
\***************************************************************************/

/* AllocMap allocates and gives a name to a new keymap.  The new map will have
 * no bindings.  If the given name is nonnull, the new keymap is entered into
 * the macro/function namespace under that name.
 */
KEYMAP *
AllocMap (name, fillwith)
char	   *name;
register struct exob  *fillwith;    /* bind everything in new map to this */
{
    register KEYMAP	*m;

    DoMalloc (m, (KEYMAP *), sizeof (KEYMAP), return (NULLKEYMAP), "AllocMap");

    /*
     * Register the keymap and fill in its name.
     */
    if (name)
	(void) DefMac (name, (char *) m, KeyBound, 0);
    else
	m->name = NULLCHARP;

    m->k_hook = NULL;		    /* Default is not to do anything special
				     * when this keymap is executed as a
				     * function.
				     */

    /*
     * Bind everything in the map to the given exob.
     */
    {
	register struct exob **kmbp = m->k_binding;
	register int	     i = LAST_CHAR + 1;

	while (i-- > 0)
	    *kmbp++ = fillwith;
    }
    return (m);
}

/* DeAllocMap convinces things that the keymap no longer exists and frees its
 * storage.  Note that the keymap name (m->name) is not freed, on the
 * assumption that some struct exob still points at it.
 */
visible
DeAllocMap (m)
register KEYMAP *m;
{
    register BUFFER *b;

    /* Find all buffers that use this keymap locally and set their
       local keymaps to NULL. */
    for (b = buffers; b; b = b->b_next)
	if (b->b_mode.md_keys == m)
	    b->b_mode.md_keys = NULLKEYMAP;

    /* Take care of the global and current-local keymaps. */

    if (CMDcurGlobalMap == m)
	CMDcurGlobalMap = &MAPglobal;

    if (MD_KEYS == m) {
	MD_KEYS = NULLKEYMAP;
	ResetKeyboardCommand ();    /* this used to be outside the if */
    }
    DoFree ((char *) m, "DeAllocMap");
}



/****************************************************************************\
*									     *
* 	     ScanMap - apply function to all elements in a keymap	     *
*									     *
\****************************************************************************/

typedef struct hist {		/* Used only by ScanMap and ScanMapInner */
    struct hist	   *prev;
    KEYMAP	   *this;
} HIST;

visible
ScanMap (map, proc, FoldCase)
register KEYMAP *map;
int             (*proc) ();
boolean         FoldCase;

{
    char            keys[MAXKEYSEQLEN + 1];

    if (map)
	ScanMapInner (map, proc, (HIST *) NULL, keys, 0, FoldCase);
}

/* ScanMapInner recursively scans a keymap tree.  It gets passed a pointer to
 * a map and a function.  For each Exob the function (proc) is called with
 * these parameters:  (1) the Exob, (2) the keystrokes leading to it, (3) the
 * number of keystrokes in the string leading to it, and (4) and a count of
 * the number of consecutive keys that are bound to the same Exob, including
 * the sequence given as the second argument.  A run of equal Exobs in a
 * keymap is only passed to the procedure once.
 */
visible
ScanMapInner (map, proc, history, keys, len, FoldCase)
register KEYMAP *map;
int             (*proc) ();
HIST           *history;
register char  *keys;
boolean         FoldCase;
{
    register struct exob *b;
    register int    c, c2;
    HIST            hist;

    hist.prev = history;
    hist.this = map;
    for (c = 0; c <= LAST_CHAR; c = c2) {
	c2 = c + 1;
	b = map->k_binding[c];
	if (b && (!FoldCase || !isupper (c) ||
			b != map->k_binding[tolower (c)])) {
	    keys[len] = c;
	    for (; c2 <= LAST_CHAR && map->k_binding[c2] == b; c2++)
		continue;
	    (*proc) (b, keys, len + 1, c2 - c);
	    if (b->b_type == KeyBound && b->b_body.b_keymap) {
		register HIST  *h;

		for (h = history; h && h->this != map; h = h->prev)
		    continue;
		if (!h)
		    ScanMapInner (b->b_body.b_keymap, proc, (HIST *) &hist,
				  keys, len + 1, FoldCase);
	    }
	}
    }
}


/* PerformBind binds the exob into the keymap on the string given by the
 * global result value, which was set up by getkey.  If the given exob is
 * "NothingNode" then the slot will be set to NULL.
 */
visible
PerformBind (tbl, exob)
register KEYMAP **tbl;
register struct exob *exob;
{
    register char  *p = ResultString;
    register struct exob **b, **kba;
    register int    level = (int) ResultLength;

    while (--level >= 0) {
	if (*tbl == NULLKEYMAP) {
	    /*
	     * We've fallen off the end of world and must allocate
	     * a new keymap and hook it into place here.
	     */
	    char		nbuf[MAXDSPLINELEN + 1];
	    register char	*name = NULL;

#	    if FULL_EMACS
	    /*
	     * If the new keymap will be the top level local map,
	     * make sure that it's registered in the function/macro
	     * name space.
	     */
	    if (tbl == &MD_KEYS) {
		Sprintf (nbuf, "@%s-local-keymap", bf_cur->b_name);
		name = nbuf;
	    }
#	    endif

	    if (!(*tbl = AllocMap (name, NULLEXOB)))
		return;
	}
	kba = (*tbl)->k_binding;
	b = &kba[CharMask (*p)];
	if (level > 0 && (*b == NULLEXOB || (*b)->b_type != KeyBound)) {
	    register struct exob *nm;

	    DoMalloc (nm, (struct exob *), sizeof (struct exob),
		      return, "PerformBind:nm");
	    nm->b_name		= IntKeyMapName;
	    nm->b_type		= KeyBound;
	    nm->b_body.b_keymap	= NULLKEYMAP;
	    *b = nm;
	}
	if (level > 0) {
	    tbl = &((*b)->b_body.b_keymap);
	    p++;
	}
    }
    kba = (*tbl)->k_binding;
    kba[CharMask (*p)] = (exob == NothingNode) ? NULLEXOB : exob;
    VoidResult ();
}


/* LookupKeys looks up the exob bound to a given sequence of keys.
 */
visible struct exob **
LookupKeys (map, keys, len)
register KEYMAP *map;
register char  *keys;
register int    len;
{
    register struct exob *b;

    while (map && --len >= 0) {
	b = map->k_binding[CharMask (*keys)];
	if (len == 0)
	    return (&map->k_binding[CharMask (*keys)]);
	keys++;
	/* If we have reached the end of the keymap list, leave. */
	if (b == NULLEXOB || b->b_type != KeyBound)
	    break;
	map = b->b_body.b_keymap;
    }
    return ((struct exob **) NULL);
}


/***************************************************************************\
*									    *
* 				Wired functions				    *
*									    *
\***************************************************************************/

/* WDefineKeymap allocates and give a name to a new keymap.  It has no
 * bindings.
 */
hidden WiredFunction
WDefineKeymap ()
{
    register char  *mapname;
    register struct exob *fill = NULLEXOB;

    if ((mapname = getstr (TRUE, ": define-keymap ")) == NULL)
	return (0);
    if (HasArg (2)) {
	fill = ProcArg (":_fill with function: ");
    }
    /* Define the new map, filling it with the given exob.  If we were
       given no second arg, this will be NULL, so the map will be initially
       empty. */
    (void) AllocMap (mapname, fill);
    SetResultString (mapname, NOFREE);
    return (0);
}

/* WDeleteKeymap deletes the given keymap.  It will refuse to delete one of
 * the pre-defined "wired" maps, raising a "cantdeldefmap" error.  If it is
 * the current local map, it will simply remove it.  If it is the current
 * global map, it will replace it with the default.
 */
hidden WiredFunction
WDeleteKeymap ()
{
    register struct exob *bn = ProcArg (": delete-keymap ");
    register KEYMAP    *k;

    if (bn == NULLEXOB) {
	error (Err_badkeymapnm);
	return (0);
    }
    if (bn->b_type != KeyBound) {
	error2 (Err_notakeymap, bn->b_name);
	return (0);
    }
    k = bn->b_body.b_keymap;
    if (IsWiredMap (k)) {
	error (Err_cantdeldefmap);
	return (0);
    }    
    /* if we're deleting the current global map, replace it */
    if (k == CMDcurGlobalMap)
	CMDcurGlobalMap = &MAPglobal;
    DeAllocMap (k);
    return (0);
}

/* WCopyKeymap copies the given keymap to another already existing keymap.
 * LATER:  This will not recursively copy keymap entries in the keymap --
 * it will leave the destination map entries pointing at the same keymap
 * that the corresponding entry in the source map does.
 */
hidden WiredFunction
WCopyKeymap ()
{

    register struct exob *srcmap = ProcArg (": copy-keymap ");
    register struct exob *dstmap;

    if (srcmap == NULLEXOB) {
	error (Err_badkeymapnm);
	return (0);
    }
    if (srcmap->b_type != KeyBound) {
	error2 (Err_notakeymap, srcmap->b_name);
	return (0);
    }
    dstmap = ProcArg (":_to keymap ");
    if (dstmap == NULLEXOB) {
	error (Err_badkeymapnm);
	return (0);
    }
    if (dstmap->b_type != KeyBound) {
	error2 (Err_notakeymap, srcmap->b_name);
	return (0);
    }
    {
	register KEYMAP    *ks = srcmap->b_body.b_keymap;
	register KEYMAP	   *kd = dstmap->b_body.b_keymap;
	register struct exob **dstp = kd->k_binding;
	register struct exob **srcp = ks->k_binding;
	register int	     i = LAST_CHAR + 1;

	while (i-- > 0)
	    *dstp++ = *srcp++;
    }
    return (0);
}

/***********************  Generating list of keymaps **********************/

/* DoListKeymaps is a helper function for WListKeymaps.  It generates a list
 * of the currently defined keymaps into the current buffer.
 */
hidden KEYMAP *LocalMap;	/* passed between ListKeymaps and
				 * DoListKeymaps
				 */
hidden int
DoListKeymaps ()
{
    char            lbuf[MAXDSPLINELEN + 1];
    int             i;

    for (i = 0; i <= NMacs; i++) {
	register struct exob *b = MacBodies[i];
	if (b) {
	    if (b->b_type == KeyBound) {
		Sprintf (lbuf, "%.*s ", MAXDSPLINELEN, b->b_name);
		InsStr (lbuf);
		if (b->b_body.b_keymap == LocalMap)
		    InsStr ("-- current local  keymap");
		if (b->b_body.b_keymap == CMDcurGlobalMap)
		    InsStr ("-- current global keymap");
		InsStr ("\n");
	    }
	}
    }
    SetDot (1);
    return (0);
}

hidden WiredFunction
WListKeymaps ()
{
    LocalMap = MD_KEYS;		/* save local keymap for DoListKeymaps */
    return ( UseTypeoutWindow ("*keymap-list*", DoListKeymaps) );
}

/********************  Installing global and local maps  ********************/

/* UseMap is a "helper" function for WUseLocalMap and WUseGlobalMap.  It sets
 * the local or global map to "function" given by MLisp argument.  Sets local
 * map if local is TRUE, sets the global map if FALSE.  Reads name from first
 * MLisp arg.
 * 
 * If given no arguments, returns the name of the currently installed keymap.
 *
 * If given only one argument, installs that map and returns the name of the
 * map that was installed before it.
 * 
 * If given more arguments, evaluates them via ProgN with that map installed,
 * re-installs the previous map, and returns the MLisp value returned by the
 * last MLisp argument.
 * 
 * Returns to its C caller the value returned by the ProgN.  If the function
 * name is null or is "nothing", returns without doing anything.  If the
 * previous function name was null, returns (to MLisp) "nothing".  The
 * progn-style semantics for use-local-map allow MLisp code such as
 *
 *	(use-local-map	newmap
 *		...
 *	)
 *
 * If the keymap or its name is null, remove the local map rather than
 * treating it as an error condition.  This is a slight change from previous
 * behavior, which did nothing when the keymap was null.  We do it this way to
 * allow sequences of the form:
 *
 *	(setq oldmap (current-local-keymap))
 *	(use-local-map newmap)
 *		...
 *	(error-occurred (use-local-map oldmap))
 *
 * to work correctly even when there was no local map in effect in the first
 * place.  (Oldmap will have the null string as value, so ProcArg will return
 * NULL.)  The error-occurred is necessary because ProcArg isn't happy about
 * returning NULL, but first generates an error -- ugh!
 *
 * The check against NothingNode corresponds to the value returned when
 * there's no local map in effect.  Using NothingNode this way is a bit of a
 * perversion (since it's not a keymap), but it avoids truly horrible problems
 * that would otherwise ensue from trying to get from the null string to the
 * null keymap.
 */
hidden int
UseMap ( prompt, local )
char  *prompt;
boolean local;
{
    register struct exob	*b;
    register KEYMAP	*k = local ? MD_KEYS : CMDcurGlobalMap;
    int	 rv = 0;
    boolean didBody = FALSE;

    if (interactive || HasArg (1)) {
	b = ProcArg (prompt);
	/* Check the proposed new map's validity. */
	if (b == NULLEXOB || STRNULL (b->b_name) || b == NothingNode) {
	    if (local) {
		/* Force to the canonical representation for the null map. */
		b = NULLEXOB;
	    } else {
		errorstr ("Can't remove the global keymap.");
		return (0);
	    }
	} else if (b->b_type != KeyBound) {			/* {1} */
	    error2 (Err_notakeymap, b->b_name);
	    return(0);
	}
/*	ResetKeyboardCommand ();*/

	/* Switch over to the new keymap. */
	if (local)
	    MD_KEYS = bf_cur->b_mode.md_keys =
			b ? b->b_body.b_keymap : (KEYMAP *) NULL;
	else
	    CMDcurGlobalMap = b->b_body.b_keymap;

	FreeResult ();		/* 24-Sep-88 mg */
	if (HasArg (2)) {
	    struct buffer *oldb = bf_cur;
	    /* Evaluate expressions in environment with new map in effect. */
	    rv = WProgN ();
	    /* Restore old keymap, making sure we're in the right buffer. */
	    SetBfp (oldb);
	    if (local)
		MD_KEYS = bf_cur->b_mode.md_keys = k;
	    else
		CMDcurGlobalMap = k;
	    didBody = TRUE;   /* so we will not return keymap name below */
	}
    }
    /* If we were not given "body" args, return the name of the previous
     * keymap.  Otherwise, leave the return value set to whatever the last
     * body arg left.  This might imply that errors in the body will cause us
     * to return the keymap name here.
     */
    if (!didBody) {
	FreeResult ();		/* 24-Sep-88 mg, 25-May-89 rehmi */
	SetResultString (k && k->name ? k->name : "nothing", NOFREE);
    }
    return (rv);
}

hidden WiredFunction
WUseLocalMap ()
{
    return ( UseMap (": use-local-map ", TRUE) );
}

hidden WiredFunction
WUseGlobalMap ()
{
    return ( UseMap (": use-global-map ", FALSE) );
}

/* set-local-keymap-hook sets the hook associated with the current local
 * keymap to the given function and returns the previously installed hook.  If
 * given args beyond the first, it executes them progn-style with the hook
 * installed, then reverts the keymap's hook to the previous value and returns
 * the last expression evaulated in the body.  The keymap's hook function is
 * invoked whenever the keymap is executed, which happens when an input key
 * sequence triggers the keymap.  The reading of the input key sequence will
 * continue normally after the hook is executed.
 */
hidden WiredFunction
WSetLocalKeymapHook ()
{
    if (!MD_KEYS)
	return (0);
    return (SetHook (&MD_KEYS->k_hook, ": set-local-keymap-hook "));
}


/***************************************************************************\
*									    *
* 			  Module initialization				    *
*									    *
\***************************************************************************/

visible
SymsOfKymap ()
{
    DefOperator ("define-keymap",	WDefineKeymap);
    DefOperator ("delete-keymap",	WDeleteKeymap);
    DefOperator ("copy-keymap",		WCopyKeymap);
    DefOperator ("&list-keymaps",	WListKeymaps);
    DefOperator ("use-global-map",	WUseGlobalMap);
    DefOperator ("use-local-map",	WUseLocalMap);
    DefOperator ("set-local-keymap-hook", WSetLocalKeymapHook);
}
