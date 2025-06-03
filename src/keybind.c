/* keybind.c	    Routines to bind struct exobs to keys.
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 * 
 * DescribeKey
 * LocalBindingOf
 * GlobalBindingOf
 * Describe1
 * DescribeBindings
 * BindToKey
 * LocalRebind
 * GlobalRebind
 * LocalBindToKey
 * RemoveBinding
 * RemoveLocalBinding
 * RemoveAllLocalBindings
 * RebindRun
 * Rebind
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "keyboard.h"		/* for struct keymap, KeyToStr */

#include "buffer.h"

#include "exob.h"


/***************************************************************************\
*									    *
*		      Find keys bound to given function			    *
*									    *
\***************************************************************************/

/*
 * These statics are used to get information to WIBhelper.
 */
static struct exob *oldboundname;
static int      minkeylen;
static char     keybuf[MAXKEYSEQLEN + 1];
static unsigned	keylen;		    /* length of sequence now in keybuf */
static boolean	wibraw;		    /* true if WIB1 should return raw
				       keystroke sequences */

/* This function is called by ScanMapInner and is called with a
 * boundname.  We check to see if the calling keystroke is shorter.
 */
/*ARGSUSED*/
hidden
WIB1 (thing, keys, len, count)
struct exob      *thing;
char           *keys;
int             len, count;
{
    if (thing == oldboundname) {
	if (len < minkeylen) {
	    minkeylen = len;
	    if (wibraw) {
		keylen = len;
	    } else {
		keys = KeyToStr (keys, len);
		keylen = strlen (keys);
	    }
	    Bcopy (keys, keybuf, keylen);
	}
    }
}

/* This function will return the least number of keystrokes needed
 * to invoke any given boundname from the keyboard.  If there is no
 * binding, returns null string.
 *
 * n = 1 : only look at local  bindings.
 * n = 2 : only look at global bindings.
 * n = 3 : look at all bindings.
 */
visible
WIB2 (n, s, raw)
int             n;
char           *s;
boolean		raw;
{
    struct exob      *b;

    if (b = ProcArg (s)) {
	oldboundname = b;
	minkeylen = 999;
	keylen = 0;
	wibraw = raw;
	if (n & 1)
	    (void) ScanMap (MD_KEYS, WIB1, FALSE);
	if (n & 2)
	    (void) ScanMap (CMDcurGlobalMap, WIB1, FALSE);
	if (999 == minkeylen)
	    keylen = 0;
	keybuf[keylen] = '\0';
	FreeResult ();
	SetResultCString (keybuf, keylen, NOFREE);
    }
    return;
}


hidden WiredFunction
WhereIsBound ()
{
    WIB2 (3, ": where-is-bound ", FALSE);
    return (0);
}

hidden WiredFunction
WWhereIsGloballyBound ()
{
    WIB2 (2, ": where-is-globally-bound ", FALSE);
    return (0);
}

hidden WiredFunction
WWhereIsLocallyBound ()
{
    WIB2 (1, ": where-is-locally-bound ", FALSE);
    return (0);
}

hidden WiredFunction
WRawWhereIsBound ()
{
    WIB2 (3, ": raw-where-is-bound ", TRUE);
    return (0);
}

hidden WiredFunction
WRawWhereIsGloballyBound ()
{
    WIB2 (2, ": raw-where-is-globally-bound ", TRUE);
    return (0);
}

hidden WiredFunction
WRawWhereIsLocallyBound ()
{
    WIB2 (1, ": raw-where-is-locally-bound ", TRUE);
    return (0);
}



/***************************************************************************\
*									    *
*			    Make new bindings				    *
*									    *
\***************************************************************************/

/* BindToKey
 *
 * Accepts a name of a macro or function and a series of keys
 * and binds them.
 */
hidden WiredFunction
WBindToKey ()
{
    register struct exob *b = ProcArg (": bind-to-key name: ");

    if (b == NULLEXOB)
	return (0);

    if (interactive) {
	char            msg_buf[MAXDSPLINELEN + 1];

	Sprintf (msg_buf, ": bind-to-key name: %.30s key: ",
			b->b_name);

	if (getkey (CMDcurGlobalMap, msg_buf) != NULL)
	    PerformBind (&CMDcurGlobalMap, b);
    } else if (b)
	while (ArgsAreLeft()) {
	    FreeResult ();	/* 24-Sep-88 mg */
	    if (getkey (CMDcurGlobalMap, "") == NULL || Emacs_Err)
		break;
	    PerformBind (&CMDcurGlobalMap, b);
	}
    return (0);
}


#if	FULL_EMACS
/* LocalBindToKey
 *
 */
hidden WiredFunction
WLocalBindToKey ()
{
    extern KEYMAP  *AllocMap ();
    register struct exob *b = ProcArg (": local-bind-to-key name: ");

    if (b == NULLEXOB)
	return (0);

    if (!MD_KEYS) {
	char            name[MAXDSPLINELEN + 1];

	Sprintf (name, "@%s-local-keymap", bf_cur->b_name);
	MD_KEYS = bf_cur->b_mode.md_keys = AllocMap (name, NULLEXOB);
	/*ResetKeyboardCommand ();*/
    }
/*  InitializeLocalMap(); */
    if (interactive) {
	char            msg_buf[MAXDSPLINELEN + 1];

	Sprintf (msg_buf, ": local-bind-to-key name: %.30s key: ",
			b->b_name);
	if (getkey (MD_KEYS, msg_buf) != NULL)
	    PerformBind (&MD_KEYS, b);
    } else {
	while (ArgsAreLeft ()) {
	    FreeResult ();	/* 24-Sep-88 mg */
	    if (getkey (MD_KEYS, "") == NULL || Emacs_Err)
		break;
	    PerformBind (&MD_KEYS, b);
	}
    }
    return (0);
}


/* InitializeLocalMap
 *
 * The following procedure is a horrible compatibility hack.  It
 * is called by LocalBindToKey to ensure that the local map exists
 * and that the ESC and ^X slots in it are non-empty.  If they are
 * empty, then they are forced to be bound to keymaps.
 */
hidden int
InitializeLocalMap ()
{
    if (MD_KEYS == NULLKEYMAP ||
	MD_KEYS->k_binding[KBDmetaPrefixChar] == NULLEXOB ||
	MD_KEYS->k_binding[Ctl ('X')] == NULLEXOB) {
	static char            HorribleHack[2];

	HorribleHack[0] = KBDmetaPrefixChar;
	HorribleHack[1] = '\0';
	FreeResult ();
	SetResultCString (HorribleHack, 2, NOFREE);

	if (MD_KEYS == NULLKEYMAP || 
		    MD_KEYS->k_binding[KBDmetaPrefixChar] == NULLEXOB)
	    PerformBind (&MD_KEYS, NULLEXOB);

	HorribleHack[0] = Ctl ('X');

	if (MD_KEYS == NULLKEYMAP || MD_KEYS->k_binding[Ctl ('X')] == NULLEXOB)
	    PerformBind (&MD_KEYS, NULLEXOB);
    }
}

#endif	/* FULL_EMACS */


/***************************************************************************\
*									    *
*			Rebind analogous functions			    *
*									    *
\***************************************************************************/

/* The global-rebind and local-rebind functions. These search the current
 * global keymap for every occurrence of the function named by the second
 * argument.  Each key-sequence pointing to this function (in the current
 * global and current local keymaps respectively) gets the function named
 * by the first argument bound to it. The number of key-sequences rebound
 * is returned. If this count is zero (i.e., the old function had no key-
 * strokes bound to it) the functions will look for a  key-sequence third
 * argument to bind the new function to and raise an error if none can be
 * found.
 *
 * This facility can be used to decrease the terminal-dependence of major
 * modes by replacing (local-)bind-to-key commands  with rebinds that use
 * functions known to be defined in the default global keymap, or in some
 * global map set up by a single terminal-keyboard customization package.
 *
 *
 */

/* Use these to pass things in and out of RebindRun */
static struct exob *oldthing;	/* pass the old name in */
static struct exob *newthing;	/* pass the new name in */
static KEYMAP   **adrnew;	/* the address of the map to rebind into */
static int      rebcount;	/* pass out total # of keysequences rebound */


/* RebindRun
 *
 * We use ScanMap to apply the following function, which does the real work...
 */
hidden int
RebindRun (thing, keys, klen, count)
struct exob      *thing;	/* function to be tested for equality */
char           *keys;		/* current keystroke sequence */
int             klen;		/* length of key sequence */
int             count;		/* count of following keys bound to same */
{
    if (thing == oldthing) {
	SetResultCString (keys, klen, NOFREE);

	rebcount += count;
	while (count--) {
	    PerformBind (adrnew, newthing);
	    keys[klen - 1]++;
	}
    }
    return (0);
}


/* Rebind
 *
 * set globals to pass info to RebindRun and call ScanMap on it
 */
hidden int
Rebind (oldmap, newmap)
KEYMAP         *oldmap, **newmap;
{

    if ((newthing = ProcArg (":_new function: ")) == NULLEXOB)
	return (0);
    if ((oldthing = ProcArg (":_old function: ")) == NULLEXOB)
	return (0);

    adrnew = newmap;		/* these are read and set by RebindRun */
    rebcount = 0;

    (void) ScanMap (oldmap, RebindRun, FALSE);

    if (!rebcount && (HasArg (3) || interactive)) {
	char           *s = getkey (*newmap, ":_alternate binding: ");

	if (s != NULLCHARP) {
	    SetResultString (s, NOFREE);
	    PerformBind (adrnew, newthing);
	}
    }
    SetResultInteger (rebcount);
    return (0);
}


hidden WiredFunction
WGlobalRebind ()
{
    (void) Rebind (CMDcurGlobalMap, &CMDcurGlobalMap);	/* {4} */
    return (0);
}

hidden WiredFunction
WLocalRebind ()
{
    (void) Rebind (CMDcurGlobalMap, &MD_KEYS);	/* {4} */
    return (0);
}


/***************************************************************************\
*									    *
*				 Remove bindings			    *
*									    *
\***************************************************************************/

hidden WiredFunction
WRemoveBinding ()
{
    register struct exob **b;
    register char *ks;

    ks = getkey (CMDcurGlobalMap, ": remove-binding ");
    if (ks != NULLCHARP && !Emacs_Err) {
	b = LookupKeys (CMDcurGlobalMap, ResultString, (int) ResultLength);
	if (b)
	    *b = NULLEXOB;
    }
    VoidResult ();
    return (0);
}

#if	FULL_EMACS
hidden WiredFunction
WRemoveLocalBinding ()
{
    register struct exob **b;
    register char	*ks;

    InitializeLocalMap ();
    ks = getkey (MD_KEYS, ": remove-local-binding ");
    if (ks != NULLCHARP && !Emacs_Err) {
	b = LookupKeys (MD_KEYS, ResultString, (int) ResultLength);
	if (b)
	    *b = NULLEXOB;
    }
    VoidResult ();
    return (0);
}

hidden WiredFunction
WRemoveAllLocalBindings ()
{
    register int    c;
    register KEYMAP *m;

    if (m = MD_KEYS)
	for (c = 0; c <= LAST_CHAR; c++)
	    m->k_binding[c] = NULLEXOB;
    return (0);
}

#endif	/* FULL_EMACS */


/***************************************************************************\
*									    *
* 			   Describe particular bindings			    *
*									    *
\***************************************************************************/

/* BindingOf
 *
 * Tells what macro is bound to a specific set of keys.  Returns local
 * binding if there is one, else global binding.
 */
hidden WiredFunction
WBindingOf ()
{
    register struct exob **p;
    register char  *key = getkey (CMDcurGlobalMap, ": binding-of-key ");
    register char  *WhereBound;
    char           *q;

    if (key == NULLCHARP || Emacs_Err)
	return (0);
    p = LookupKeys (MD_KEYS, ResultString, (int) ResultLength);
    if (p && !*p)
	p = (struct exob **) NULL;
#if	FULL_EMACS
    if (p)
	WhereBound = "locally";
    else
#endif
	WhereBound = "";
    q = KeyToStr (ResultString, (int) ResultLength);	/* {5} */
    if (p == (struct exob **) NULL || *p == NULLEXOB)
	p = LookupKeys (CMDcurGlobalMap, ResultString, (int) ResultLength);
    if (interactive) {
	if (p == (struct exob **) NULL || *p == NULLEXOB) {
	    Sprintf (Msg_buf, Msg_notbound, q);
	} else {
	    Sprintf (Msg_buf, Msg_isbound, q, WhereBound,
			    ExobTypeName (*p), (*p)->b_name);
	}
	message (FALSE, Msg_buf);
	VoidResult ();
    } else {
	register char *name;

	if (p == (struct exob **) NULL || *p == NULLEXOB)
	    name =  "nothing";
	else
	    name = (*p)->b_name;
	SetResultString (name, NOFREE);
    }
    return (0);
}


#if	FULL_EMACS
/* LocalBindingOf
 *
 */
hidden WiredFunction
WLocalBindingOf ()
{
    register struct exob **p;
    register char  *key;

    key = getkey (CMDcurGlobalMap, ": local-binding-of-key ");
    if (key == NULLCHARP || Emacs_Err)
	return (0);
    p = LookupKeys (MD_KEYS, ResultString, (int) ResultLength);

    if (p == (struct exob **) NULL || *p == NULLEXOB)
	key = "nothing";
    else
	key = (*p)->b_name;
    SetResultString (key, NOFREE);
    return (0);
}

/* GlobalBindingOf
 *
 * Returns the global binding of a set of keys.
 */
hidden WiredFunction
WGlobalBindingOf ()
{
    register struct exob **p;
    register char  *key;

    key = getkey (CMDcurGlobalMap, ": global-binding-of-key ");
    if (key == NULLCHARP || Emacs_Err)
	return (0);
    p = LookupKeys (CMDcurGlobalMap, ResultString, (int) ResultLength);

    if (p == (struct exob **) NULL || *p == NULLEXOB)
	key = "nothing";
    else
	key = (*p)->b_name;
    SetResultString (key, NOFREE);
    return (0);
}

#endif	/* FULL_EMACS */

/***************************************************************************\
*									    *
* 			   Describe existing bindings			    *
*									    *
\***************************************************************************/

/*
 * Helper for DescribeBindings,  inserts one line of info for a boundname.
 *
 * Routines called
 *	-- KeyToStr
 *	-- InCStr
 *	-- InsStr
 */
hidden int
Describe1 (b, keys, len, range)
register struct exob *b;
register char  *keys;
register int    len, range;	/* don't think these should be bufpos */
{
    register char  *s = KeyToStr (keys, len);
    register bufpos k, indent;

    if (!strncmp (b->b_name, IntKeyMapName, sizeof(IntKeyMapName) - 1))
	return;						    /* {5} */

    indent = strlen (s);
    (void) InsCStr (s, indent);
    if (range > 1) {
	keys[len - 1] += range - 1;
	(void) InsCStr ("..", (bufpos) 2);
	s = KeyToStr (keys, len);
	k = strlen (s);
	(void) InsCStr (s, k);
	indent += k + 2;
	keys[len - 1] -= range - 1;
    }
    k = indent < 20 ? 20 - indent : 1;
		 /* |<------- 25 spaces ----->| */
    (void) InsCStr ("                         ", k);
    InsStr (b->b_name);
    (void) InsCStr ("\n", (bufpos) 1);
}


hidden KEYMAP *DscLocalMap;	/* passed between DescribeBindings and
				 * DoDescribeBindings
				 */
hidden KEYMAP *DscGlobalMap;

hidden int
DoDescribeBindings ()
{
    if (DscLocalMap) {
	InsStr ("Local Bindings:\n");
	ScanMap (DscLocalMap, Describe1, FALSE);	/* don't fold case */
    }
    if (DscGlobalMap) {
	InsStr ("\nGlobal Bindings:\n");
	ScanMap (DscGlobalMap, Describe1, TRUE);	/* fold case */
    }
    return (0);
}

hidden int
ListBindings (prompt, globaltoo)
char *prompt;
boolean globaltoo;
{
    struct buffer *oldb = bf_cur;

    if (interactive || HasArg (1)) {
	char *bfn = getstr (FALSE, prompt);
	if (!bfn)
	    return (0);		/* aborted by ^G */
	if (*bfn)
	    SetBfn (bfn);
    }
    DscLocalMap = MD_KEYS;
    SetBfp (oldb);
    DscGlobalMap = globaltoo ? CMDcurGlobalMap : NULLKEYMAP;
    return ( UseTypeoutWindow ("*help*", DoDescribeBindings) );
}

hidden WiredFunction
WListAllBindings ()
{
    return (ListBindings (": &list-all-bindings (of buffer) ", TRUE));
}

hidden WiredFunction
WListLocalBindings ()
{
    return (ListBindings (": &list-local-bindings (of buffer) ", FALSE));
}

/***************************************************************************\
*									    *
* 			   Module Initialization			    *
*									    *
\***************************************************************************/


visible
SymsOfKeyBind ()
{
#if	FULL_EMACS
    DefOperator ("local-binding-of-key", WLocalBindingOf);
    DefOperator ("global-binding-of-key", WGlobalBindingOf);
    DefOperator ("binding-of-key",	WBindingOf);
    DefOperator ("local-bind-to-key",	WLocalBindToKey);
    DefOperator ("remove-local-binding", WRemoveLocalBinding);
    DefOperator ("remove-all-local-bindings", WRemoveAllLocalBindings);
#endif
    DefOperator ("bind-to-key",		WBindToKey);
    DefOperator ("&list-all-bindings",	WListAllBindings);
    DefOperator ("&list-local-bindings", WListLocalBindings);
    DefOperator ("remove-binding",	WRemoveBinding);
    DefOperator ("global-rebind",	WGlobalRebind);
    DefOperator ("local-rebind",	WLocalRebind);
    DefOperator ("where-is-bound",	WhereIsBound);
    DefOperator ("where-is-globally-bound", WWhereIsGloballyBound);
    DefOperator ("where-is-locally-bound", WWhereIsLocallyBound);
    DefOperator ("raw-where-is-bound",	WRawWhereIsBound);
    DefOperator ("raw-where-is-globally-bound", WRawWhereIsGloballyBound);
    DefOperator ("raw-where-is-locally-bound", WRawWhereIsLocallyBound);
}
