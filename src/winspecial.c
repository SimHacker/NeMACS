/* winspecial.c	    special-purpose presentation windows
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"

#include "DspTextFrame.h"
#include "window.h"

#include "exob.h"		/* for DefOperator */

/*******************************************************************\
* 								    *
* 		    Displaying typeout buffers			    *
* 								    *
\*******************************************************************/


hidden char     TypeOutPromptString[MAXDSPLINELEN + 1];
				/* minibuffer contents used by typeout
				 * hooks.  Set by ShowTypeOut.  Accessible
				 * to MLisp as _typeout-prompt.
				 */

/* SetTypeOutPromptString may be invoked just before calling UseTypeoutWindow
 * to set the prompt string that will be displayed with the typeout window to
 * the concatenation of the two arguments.
 */
visible
SetTypeOutPromptString (prompt, prefix)
char *prompt, *prefix;
{
    Sprintf (TypeOutPromptString, "%s%s",
		    prompt ? prompt : "",
		    prefix ? prefix : "");
}


/* ShowTypeOut is invoked by internal functions after they have generated help
 * output into the current buffer.  prompt and prefix are concatenated and
 * placed in TypeOutPromptString.  When called from things like getword and
 * GetFileName that interactively get input from the user, prompt is an
 * internally generated prompt, prefix is the string typed so far by the user.
 * Either can be null, or both can be, as when called from things that do not
 * solicit input, such as describe-bindings.
 */
visible
ShowTypeOut (prompt, prefix)
char           *prompt, *prefix;
{
    extern struct exob *HelpTypeoutHook;

    if (HelpTypeoutHook) {
	if (prompt || prefix)
	    SetTypeOutPromptString (prompt, prefix);
	(void) ExecuteBound (HelpTypeoutHook);
	TypeOutPromptString[0] = '\0';
    } else
	WindowOn (bf_cur, TRUE);
}



/* UseTypeoutWindow executes func with buf as the current buffer, after
 * widening and clearing the buffer.  The function given by the func argument
 * is expected to generate help text in the current buffer, which will be buf.
 * If func is NULL, the buffer is not changed, and its existing contents are
 * shown in the typeout window.  After the output has been generated, moves
 * dot to the beginning of the buffer and turns off checkpointing for that
 * buffer.  If HelpTypeOutHook is not NULL, invokes that.  Otherwise, pops up
 * a window looking at the buffer.
 */
visible int
UseTypeoutWindow( buf, func )
char *buf;
int (*func)();
{
    register BUFFER *old = bf_cur;
    register int rv;

    if (interactive) {
	(void) SetBfn (buf);
	if (func) {
	    WIDENREGION ();
	    EraseBf (bf_cur);
	}
    }

    if (func)
	rv = (*func)();

    if (interactive) {
	SetDot (1);
	MD_NEEDSCKP = FALSE;
	modified_buffer_cache = FALSE;
	ShowTypeOut ((char *) NULL, (char *) NULL);
	SetBfp (old);
	WindowOn (bf_cur, FALSE);
    }
    return (rv);
}

SymsOfWinSpecial ()
{
    DefStrVar ("_typeout-prompt",		TypeOutPromptString);
}
