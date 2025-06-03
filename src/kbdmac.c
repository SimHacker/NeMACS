/* kbdmac.c	define and modify keyboard macros
 *
 *		Copyright(c) 1984,1986	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"	    /* DoFree only */

#include "DspTextFrame.h"   /* DotRight */

#include "buffer.h"

#include "keyboard.h"	    /* KMremembering, KMmemUsed, KMkeyMem */

#include "exob.h"

/***************************************************************************\
* 									    *
*			keyboard macro functions			    *
* 									    *
\***************************************************************************/


hidden WiredFunction
WEditMacro ()
{
    register struct exob *p = ProcArg (": edit-macro ");
    register char  *s;
    register int    i;

    if (p == NULLEXOB)
	return (0);
    if (p->b_type != MacroBound) {
	error2 (Err_procnotmacro, p->b_name);
    } else {
	(void) SetBfn ("Macro-edit");
	EraseBf (bf_cur);

	SetBufFile (bf_cur, p->b_name);

	bf_cur->b_kind = MacroBuffer;
	WindowOn (bf_cur, TRUE);
	s = p->b_body.b_macro.bm_body;
	i = p->b_body.b_macro.bm_len;
	while (i--) {
	    InsertAt (dot, *s++);
	    DotRight (1);
	}
	modified_buffer_cache = FALSE;
	bf_cur->b_kind = MacroBuffer;
	(void) WBeginningOfFile ();
    }
    return (0);
}

/* define-buffer-macro takes the current buffer and defines it as a macro
 * using the name of the buffer's file as the name of the macro.
 */
hidden WiredFunction
WDefineBufferMacro ()
{
    if (/*bf_cur->b_kind != MacroBuffer ||*/ STRNULL (BufferFileName (bf_cur)))
	error (Err_nonamedmacro);
    else {
	/* Move the gap to end of the buffer so that macro is in contiguous
	   memory. */
	GapTo ((bufpos) (s1_cache + s2_cache + 1));
	/* sets the contents of the buffer up as a macro. */
	(void) DefMac (BufferFileName (bf_cur), (char *) (p1_cache + 1),
		       MacroBound, (MacroLength) s1_cache);
	modified_buffer_cache = FALSE;
    }
    return (0);
}

hidden WiredFunction
WDefineKeyboardMacro ()
{
    register char  *name;
    register int    p = 0;

    if (KMremembering)
	p = Err_macros2;
    else if (KMmemUsed <= 0)
	p = Err_nokeyboardmacro;
    if (p)
	error (p);
    else if ((name = getstr (TRUE, ": define-keyboard-macro ")) != NULL) {
	/* KMmemBuf points to the contents of the Keyboard macro. */
	(void) DefMac (name, (char *) KMmemBuf, MacroBound, KMmemUsed);
	if (!Emacs_Err)
	    KMmemUsed = 0;	/* {7} */
    }
    return (0);
}



#if	FULL_EMACS
hidden WiredFunction
WDefineStringMacro ()
{
    register char  *p;
    bufpos	    len;
    char            name[MAXMACNAMELEN + 1];

    if (KMremembering) {
	error (Err_macros2);
	return (0);
    }
    p = getstr (TRUE, ": define-string-macro ");
    if (STRNULL (p))
	return (0);
    Strncpy (name, p, MAXMACNAMELEN);
    {
	char            msg_buf[MAXDSPLINELEN];

	Sprintf (msg_buf, ": define-string-macro %s body: ", name);
	if ((p = GetCStr (&len, msg_buf)) == NULL)
	    return (0);
    }
    /* p points to the body of a macro and name is what to call it. */
    (void) DefMac (name, (char *) p, MacroBound, (MacroLength) len);
    return (0);
}

hidden WiredFunction
WMacroToString ()
{
    register struct exob *p = ProcArg (": macro-to-string (macro) ");

    if (p == NULLEXOB)
	return (0);
    if (p->b_type != MacroBound) {
	error2 (Err_procnotmacro, p->b_name);
    } else {
	register char		*s,*d;
	register MacroLength     i;

	s = p->b_body.b_macro.bm_body;
	i = p->b_body.b_macro.bm_len;
	DoMalloc (d, (char *), i, return (0), "macro-to-string");
	Bcopy (s, d, i);
	SetResultCString (s, i, FREE);
    }
    return (0);
}
#endif	/* FULL_EMACS */

/***********************************************************************\
* 								        *
*  			  Initialization functions		        *
* 								        *
\***********************************************************************/

visible
SymsOfKbdMac ()
{
    DefOperator ("define-buffer-macro", WDefineBufferMacro);
    DefOperator ("edit-macro",		WEditMacro);
    DefOperator ("define-keyboard-macro", WDefineKeyboardMacro);
#if FULL_EMACS
    DefOperator ("define-string-macro", WDefineStringMacro);
    DefOperator ("macro-to-string",	WMacroToString);
#endif
}

