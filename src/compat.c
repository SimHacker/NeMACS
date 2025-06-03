/* compat.c	obsolete commands for compatibility with older versions
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This file has the obsolete functions that are being retained for
 * compatibility with previous versions of Emacs.
 * Note that at present everything in this file is compiled only in full
 * emacs.
 * 
 * IndentCProcedure
 * SyncCompileIt
 *
 * HISTORY
 * {2}	 4-Mar-85  David Medinets (dm) at unipress
 *	For  people  using  the  old  CompileIt  it  is  annoying for the
 *	ParseErb routine not to display because of the refresh cycle.  So
 *	an explicit redisplay is done.
 *
 * {1}	 3-Feb-85  Mike Gallaher (mg) at unipress
 *	Created.    Moved   IndentCProcedure  and   CompileIt  here  from
 *	subproc.c.
 *
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#if	FULL_EMACS
#include "portfile.h"

#include "buffer.h"

#include "DspTextFrame.h"	/* SetDot */

#include "exob.h"		/* for DefOperator */
#include "keyboard.h"		/* ArgState, HaveArg */

#include "search.h"		/* for extern of search */


/* IndentCProcedure, SyncCompileIt
 *
 * These functions are obsolete, and have been retained only for
 * compatibility with old versions of Emacs.
 */
hidden WiredFunction
WIndentCProcedure ()
{
    register bufpos pos = search ("^}", 1, (bufpos) (dot - 3), TRUE);
    register bufpos spos;
    register int    nest = 0;

    if (pos <= 0) {
	error (Err_noprocbound);
	return (0);
    }
    spos = pos;
    pos = ScanLine (pos, 1);
    while (spos > 1) {
	register char   c = CharAt (spos);

	if (c == '}')
	    nest++;
	if (c == '{') {
	    nest--;
	    if (nest <= 0)
		break;
	}
	spos--;
    }
    if (nest == 0) {
	char           *command[3];

	SetDot (ScanLine (spos, -1));
	command[0] = "indent";
	command[1] = "-st";
	command[2] = NULL;
	FilterThroughp ((bufpos) (pos - dot), command);
    } else
	error (Err_noprocbound);
    return (0);
}

hidden WiredFunction
WSyncCompileIt ()
{
    register char  *com = NULL;
    register BUFFER *old = bf_cur;
    static char     CompileCommand[MAXSHCOMLEN + 1];
    char           *command[4];
    extern char    *NonIntShellName (), *NonIntShellOpts ();

    if (ModWrite () == SUCCEED) {
	/* this test really shouldn't be done this way, all the prefix
	   numeric argument stuff needs to be rationalized */
	if (ArgState == HaveArg || !interactive) {
	    com = getstr (FALSE, "Compilation command: ");
	    if (STRNULL (com))
		return (0);
	    Strcpy (CompileCommand, com);
	    command[0] = NonIntShellName ();
	    command[1] = NonIntShellOpts ();
	    command[2] = CompileCommand;
	    command[3] = NULL;
	} else {
	    command[0] = "make";
	    command[1] = "-k";
	    command[2] = NULL;
	}
	(void) SetBfn ("Error log");
	MD_NEEDSCKP = FALSE;
	ExecBfp ("Error log", 1, NullDev, 1, command);
	modified_buffer_cache = FALSE;
	if (!Emacs_Err) {
	    (void) ParseErb ((bufpos) 1, NumCharacters);
	    /* after parsing then update the display */
	    DoDsp (TRUE);	/* {2} */
	}
	SetBfp (old);
    }
    return (0);
}

visible
SymsOfCompat ()
{
    DefOperator ("sync-compile-it",	WSyncCompileIt);
    DefOperator ("indent-C-procedure",	WIndentCProcedure);
}

#endif	/* FULL_EMACS */
