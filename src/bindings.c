/* bindings.c	    default key bindings for Emacs
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *
 * HISTORY
 * {1}	18-Mar-85  David Medinets (dm) at unipress
 * 	The '-' key was not being bound correctly so I  moved the binding
 * 	call to the end of the Init function.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "keyboard.h"	    /* for the global keymaps */
#include "exob.h"
#include "meta.h"

/* DefKeyMap is analogous to DefOperator but uses DefMac instead of stuffing
 * things into MacNames/MacBodies
 */
#define DefKeyMap(mp, n)	(void) DefMac (n, (char *) mp, KeyBound, NULL);
#if MACH_MASSCOMP
#define CopyGlobalBinding(mp, mc, gc) if (NLINT) {\
	struct exob **sp = (mp)->k_binding, **dp = MAPglobal.k_binding; \
	sp[mc] = dp[gc]; \
	} else
#else
#define CopyGlobalBinding(mp, mc, gc) \
		    (mp)->k_binding[mc] = MAPglobal.k_binding[gc]
#endif

/* Choose to implement defaultbind as either a macro or a function. */
#if 1
#   define defaultbind(n, mp, c) (mp)->k_binding[c] = ExobOf (n)
#else

hidden
defaultbind (name, map, key)
char           *name;
KEYMAP         *map;
char            key;
{
    if ((map->k_binding[key] = ExobOf (name)) == NULL)
	error (Err_undefproc);
}

#endif

visible
DefaultKeyBindings ()
{
    register KEYMAP *global = &MAPglobal;
    register KEYMAP *meta   = &MAPmeta;
    register KEYMAP *ctlx   = &MAPctlx;

    defaultbind ("argument-prefix",		 global,    Ctl ('u'));
    defaultbind ("backward-character",		 global,    Ctl ('b'));
    defaultbind ("backward-word",		 meta,	    'b');
    defaultbind ("beginning-of-line",		 global,    Ctl ('a'));
    defaultbind ("beginning-of-file",		 meta,	    '<');
    defaultbind ("beginning-of-window",		 meta,	    ',');
    defaultbind ("case-region-invert",		 meta,	    Ctl ('^'));
    defaultbind ("case-word-capitalize",	 meta,	    'c');
    defaultbind ("case-word-invert",		 meta,	    '^');
    defaultbind ("case-word-lower",		 meta,	    'l');
    defaultbind ("case-word-upper",		 meta,	    'u');
    defaultbind ("delete-next-character",	 global,    Ctl ('d'));
    defaultbind ("delete-next-word",		 meta,	    'd');
    defaultbind ("delete-other-windows",	 ctlx,	    '1');
    defaultbind ("delete-previous-character",	 global,    Ctl ('h'));
    defaultbind ("delete-previous-character",	 global,    DEL);
    defaultbind ("delete-previous-word",	 meta,	    'h');
    defaultbind ("delete-previous-word",	 meta,	    DEL);
    defaultbind ("delete-region-to-buffer",	 meta,	    Ctl ('w'));
    defaultbind ("delete-to-killbuffer",	 global,    Ctl ('w'));
    defaultbind ("delete-window",		 ctlx,	    'd');
    defaultbind ("end-of-file",			 meta,	    '>');
    defaultbind ("end-of-line",			 global,    Ctl ('e'));
    defaultbind ("end-of-window",		 meta,	    '.');
    defaultbind ("enlarge-window",		 ctlx,	    'z');
    defaultbind ("exchange-dot-and-mark",	 ctlx,	    Ctl ('x'));
    defaultbind ("execute-extended-command",	 meta,	    'x');
    defaultbind ("execute-keyboard-macro",	 ctlx,	    'e');
    defaultbind ("execute-mlisp-line",		 meta,	    '\033');
    defaultbind ("exit-emacs",			 global,    Ctl ('c'));
    defaultbind ("exit-emacs",			 ctlx,	    Ctl ('c'));
    defaultbind ("forward-character",		 global,    Ctl ('f'));
    defaultbind ("forward-word",		 meta,	    'f');
    defaultbind ("goto-line",			 ctlx,	    'l');
    defaultbind ("illegal-operation",		 global,    Ctl ('g'));
    defaultbind ("indent-C-procedure",		 meta,	    'j');
    defaultbind ("insert-file",			 ctlx,	    Ctl ('i'));
    defaultbind ("kill-to-end-of-line",		 global,    Ctl ('k'));
    defaultbind ("current-line-number",		 ctlx,	    Ctl ('l'));
    defaultbind ("line-to-top-of-window",	 meta,	    '!');
    defaultbind ("list-buffers",		 ctlx,	    Ctl ('b'));
    defaultbind ("newline",			 global,    Ctl ('m'));
    defaultbind ("newline-and-backup",		 global,    Ctl ('o'));
    defaultbind ("newline-and-indent",		 global,    Ctl ('j'));
    defaultbind ("next-error",			 ctlx,	    Ctl ('n'));
    defaultbind ("next-line",			 global,    Ctl ('n'));
    defaultbind ("next-page",			 global,    Ctl ('v'));
    defaultbind ("next-window",			 ctlx,	    'n');
    defaultbind ("page-next-window",		 meta,	    Ctl ('v'));
    defaultbind ("previous-error",		 ctlx,	    Ctl ('p'));
    defaultbind ("previous-line",		 global,    Ctl ('p'));
    defaultbind ("previous-page",		 meta,	    'v');
    defaultbind ("previous-window",		 ctlx,	    'p');
    defaultbind ("query-replace-string",	 meta,	    'q');
    defaultbind ("quote-character",		 global,    Ctl ('q'));
    defaultbind ("read-file",			 ctlx,	    Ctl ('r'));
    defaultbind ("redraw-display",		 global,    Ctl ('l'));
    defaultbind ("replace-string",		 meta,	    'r');
    defaultbind ("return-to-shell",		 global,    Ctl ('_'));
    defaultbind ("scroll-one-line-down",	 meta,	    'z');
    defaultbind ("scroll-one-line-up",		 global,    Ctl ('z'));
    defaultbind ("search-forward",		 global,    Ctl ('s'));
    defaultbind ("search-reverse",		 global,    Ctl ('r'));
    defaultbind ("self-insert",			 global,    Ctl ('i'));
    defaultbind ("set-mark",			 global,    Ctl ('@'));
    defaultbind ("set-mark",			 meta,	    ' ');
    defaultbind ("shrink-window",		 ctlx,	    Ctl ('z'));
    defaultbind ("split-current-window",	 ctlx,	    '2');
    defaultbind ("start-remembering",		 ctlx,	    '(');
    defaultbind ("stop-remembering",		 ctlx,	    ')');
    defaultbind ("switch-to-buffer",		 ctlx,	    'b');
    defaultbind ("transpose-characters",	 global,    Ctl ('t'));
    defaultbind ("top-window",			 ctlx,	    't');
    defaultbind ("use-old-buffer",		 ctlx,	    Ctl ('o'));
    defaultbind ("visit-file",			 ctlx,	    Ctl ('v'));
    defaultbind ("write-current-file",		 ctlx,	    Ctl ('s'));
    defaultbind ("write-file-exit",		 ctlx,	    Ctl ('f'));
    defaultbind ("write-modified-files",	 ctlx,	    Ctl ('m'));
    defaultbind ("write-named-file",		 ctlx,	    Ctl ('w'));
    defaultbind ("yank-buffer",			 meta,	    Ctl ('y'));
    defaultbind ("yank-from-killbuffer",	 global,    Ctl ('y'));

    {
	register int             n;

	for (n = 040; n <= LAST_CHAR; n++)	   /* self-insert */
	    if (n != DEL)
		MAPglobal.k_binding[n] = MAPglobal.k_binding[Ctl ('i')];

	defaultbind ("minus",		global,	    '-');
	defaultbind ("digit",		global,	    '0');
	for (n = '1'; n <= '9'; n++)
	    MAPglobal.k_binding[n] = MAPglobal.k_binding['0'];

	defaultbind ("meta-minus",	meta,	    '-');
	defaultbind ("meta-digit",	meta,	    '0');
	for (n = '1'; n <= '9'; n++)
	    MAPmeta.k_binding[n] = MAPmeta.k_binding['0'];
    }

    /* set up the wired keymaps */

    DefKeyMap (global,			"default-global-keymap");
    DefKeyMap (global,			"@normal-mode-keymap");
    DefKeyMap (meta,			MetaKeyMapName);
    DefKeyMap (ctlx,			"^X-prefix");
    DefKeyMap (&MAPmbLocal,		"Minibuf-local-map");
    DefKeyMap (&MAPmbLocalNS,		"Minibuf-local-NS-map");
    DefKeyMap (&MAPqueryReplace,	"@query-replace-keymap");

    defaultbind (MetaKeyMapName,	global,		KBDmetaPrefixChar);
    defaultbind ("^X-prefix",		global,		Ctl ('X'));

    defaultbind ("quote-character",	&MAPmbLocal,	Ctl ('Q'));
    defaultbind ("error-and-exit",	&MAPmbLocal,	Ctl ('G'));
    defaultbind ("delete-previous-character", &MAPmbLocal, Ctl ('H'));
    defaultbind ("redraw-display",	&MAPmbLocal,	Ctl ('L'));
    defaultbind ("_kill-input",		&MAPmbLocal,	Ctl ('U'));

    CopyGlobalBinding (&MAPmbLocal,	'\n',		Ctl ('C'));
    CopyGlobalBinding (&MAPmbLocal,	'\r',		Ctl ('C'));
    CopyGlobalBinding (&MAPmbLocal,	KBDmetaPrefixChar, Ctl ('C'));

    MAPmbLocalNS = MAPmbLocal;

    CopyGlobalBinding (&MAPmbLocalNS,	' ',		Ctl ('C'));
    CopyGlobalBinding (&MAPmbLocalNS,	'\t',		Ctl ('C'));
    defaultbind ("self-insert-and-exit", &MAPmbLocalNS,	  '?');
    {
	register KEYMAP *qr	    = &MAPqueryReplace;

	defaultbind ("#QR-replace-all",			qr,	'!');
	defaultbind ("#QR-replace-revert-stop",		qr,	'.');
	defaultbind ("#QR-noreplace-stay-stop",		qr,	'=');
	defaultbind ("#QR-noreplace-revert-stop2",	qr,	ESC);
	defaultbind ("#QR-noreplace-revert-stop",	qr,	'q');
	defaultbind ("#QR-noreplace-revert-stop",	qr,	Ctl ('G'));
	defaultbind ("#QR-replace-move",		qr,	' ');
	defaultbind ("#QR-noreplace-move",		qr,	'n');
	defaultbind ("#QR-noreplace-move",		qr,	DEL);
	defaultbind ("#QR-noreplace-recurse",		qr,	'r');
	defaultbind ("#QR-noreplace-recurse",		qr,	Ctl ('r'));
	defaultbind ("#QR-replace-stay",		qr,	',');
	defaultbind ("#QR-noreplace-help",		qr,	'?');
    }
}

