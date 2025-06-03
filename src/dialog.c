/* dialog.c		system-independent "wired" dialog boxes
 *
 * This module provides to the Emacs kernel a set of special purpose
 * dialog boxes.  These are distinct from the user-definable dialogs.
 */
#include "config.h"
#include "defs.h"

#include "exob.h"

hidden WiredFunction
WConfirmDialog ()
{
    char prompt[MAXDSPLINELEN];
    register char *p;
    register int  dfl;
    
    p = getstr (FALSE, ": confirm-dialog ");
    if (Emacs_Err)
    	return (0);
    Strncpy (prompt, p, sizeof prompt - 1);
    prompt[sizeof prompt-1] = '\0';
    dfl = getnum (":_default: ");
    if (Emacs_Err)
    	return (0);
    
    SetResultInteger (ConfirmDialog (prompt, dfl));
    return (0); 
}

hidden WiredFunction
WGetFileDialog ()
{
    char prompt[MAXDSPLINELEN];
    register char *p;
    register int  mustexist;
    extern char *GetFileDialog ();
    
    p = getstr (FALSE, ": get-file-dialog ");
    if (Emacs_Err)
    	return (0);
    Strncpy (prompt, p, sizeof prompt - 1);
    prompt[sizeof prompt-1] = '\0';
    mustexist = getnum (":_must exist: ");
    if (Emacs_Err)
    	return (0);
    
    SetResultString (GetFileDialog (prompt, mustexist), NOFREE);
    return (0); 
}

/* SymsOfDialog is called once per session
 */
SymsOfDialog ()
{
    DefOperator ("confirm-dialog",	WConfirmDialog);
    DefOperator ("get-file-dialog",	WGetFileDialog);
}
