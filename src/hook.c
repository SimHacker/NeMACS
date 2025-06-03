/* hook.c	general hook function support
 *
 *		Copyright(c) 1985	Unipress Software, Inc.
 *
 * Emacs support for Hook functions. Hook functions are invoked after a
 * certain action is performed.
 *
 * Generally, a set-hook function accepts a string argument that names a
 * function and installs that function as the hook.  It then
 * returns the name of the function that had been installed previously.
 * The caller could use the returned value to reset the hook to its previous
 * value.  If given arguments, the set-hook function executes those
 * arguments, binding local variables as does progn, with the hook function
 * temporarily set to the given function.  After evaluating the arguments,
 * the set-hook function restores the previous hook setting and returns the
 * name of that function.  Note that the set-hook function always returns
 * the name of the hook that was in effect when it was called.  In
 * particular, (set-hook-xxx) returns the name of the installed hook without
 * changing it.
 *
 * A hook can be set to the function "nothing" to specify that the hook is
 * never to be called.
 *
 * HISTORY
 */

#define OLDHOOKS    FALSE	/* TRUE to compile obsolete hooks */

#include "config.h"
#include "defs.h"

#if    FULL_EMACS
#include "buffer.h"
#include "exob.h"
#include "mlgen.h"
#include "keyboard.h"	    /* ArgState */

/* Interpreter hooks
 */
struct exob      *ErrorHook;
struct exob      *SingleStepHook;

/* Buffer create and destroy
 */
struct exob      *BufferCreationHook;
struct exob      *BufferDeletionHook;

/* Command dispatcher
 */
struct exob      *EnterEmacsHook;
struct exob      *ExitEmacsHook;
struct exob      *AttachHook;
struct exob      *DetachHook;

/* File operation hooks
 */
struct exob      *WriteFileHook;
struct exob      *VisitFileHook;

/* Apropos enumeration hooks
 */
struct exob      *FuncAproposHook;
struct exob      *VarAproposHook;
struct exob      *BufAproposHook;

/* User input event hooks
 */
struct exob      *MouseDragHook;
struct exob      *MouseUpHook;

struct exob      *CommandReadHook;
struct exob	 *KeyUpdateHook;
struct exob      *KeyTimeOutHook;
struct exob      *CheckpointHook;

/* Dialog hooks
 */
struct exob      *AnnounceHook;
struct exob      *ConfirmHook;
struct exob      *MinibufEntryHook;
struct exob      *GetFileNameHook;
struct exob	 *WindowPopupHook;
struct exob      *HelpTypeoutHook;
struct exob	 *TypeInHook;

#if OLDHOOKS
/* obsolete -- will go away
 */
struct exob      *AmbiguousCommandHook;
struct exob      *IncompleteCommandHook;
struct exob      *InvalidCommandHook;
#endif

/* SetHook does the real work of setting hooks and evaluating args.  It sets
 * the global result value to the (string) name of the hook that was in effect
 * when it was invoked
 */
visible int
SetHook (bp, prompt)
struct exob     **bp;		/* pointer to exob pointer to be set/read
				 */
char           *prompt;		/* prompt used to read arg if interactive */
{
    struct exob      *hook = *bp;	/* remember previous setting */
    int		    rv = 0;

    if (interactive || HasArg (ArgNum))	/* if no arg given, leave previous */
	*bp = ProcArg (prompt);
    if (*bp == NothingNode)
	*bp = NULL;
    if (HasArg (ArgNum)) {  /* assume that next arg becomes "current arg" */
	FreeResult ();	    /* 24-Sep-88 mg */
	rv = WProgN ();	    /* as far as WProgN knows */
	*bp = hook;
    } else {
	FreeResult ();	    /* 24-Sep-88 mg */
	SetResultString (hook ? hook->b_name : "nothing", NOFREE);
    }
    return (rv);
}

/* apropos hooks */
hidden WiredFunction
WSetFuncAproposHook ()
{
    return (SetHook (&FuncAproposHook, ": set-function-apropos-hook "));
}

hidden WiredFunction
WSetVarAproposHook ()
{
    return (SetHook (&VarAproposHook, ": set-variable-apropos-hook "));
}

hidden WiredFunction
WSetBufAproposHook ()
{
    return (SetHook (&BufAproposHook, ": set-buffer-apropos-hook "));
}


/* Hooks invoked while reading commands */

/* SetHelpTypeoutHook
 *
 * This sets up the hook invoked after getword generates help output
 * See minibuf$getword.
 */
hidden WiredFunction
WSetHelpTypeoutHook ()
{
    return (SetHook (&HelpTypeoutHook, ": set-help-typeout-hook "));
}

/* SetExitEmacsHook
 *
 *
 * This sets up the hook to be invoked when Emacs is exited.
 * This is implemented in the function exit-emacs.
 */
hidden WiredFunction
WSetExitEmacsHook ()
{
    return (SetHook (&ExitEmacsHook, ": set-exit-emacs-hook "));
}

/* SetEnterEmacsHook
 *
 * This sets up the hook to be invoked when Emacs is entered.
 */
hidden WiredFunction
WSetEnterEmacsHook ()
{
    return (SetHook (&EnterEmacsHook, ": set-enter-emacs-hook "));
}

/* SetMinibufEntryHook
 *
 * This sets up the hook to be invoked when a minibuffer is entered.
 */
hidden WiredFunction
WSetMinibufEntryHook ()
{
    return (SetHook (&MinibufEntryHook, ": set-minibuf-entry-hook "));
}

/* SetErrorHook
 *
 * This sets up the hook to be invoked when an error occurs.
 * This is implemented in the function error.
 */
hidden WiredFunction
WSetErrorHook ()
{
    return (SetHook (&ErrorHook, ": set-error-hook "));
}

/* SetAutoFillHook
 *
 * This sets up the hook to be invoked when the right-margin is passed, 
 * which is implemented in the function WSelfInsert.
 */
hidden WiredFunction
WSetAutoFillHook ()
{
    return (SetHook (&bf_cur->b_AutoFillHook, ": set-auto-fill-hook "));
}


/* SetBufferCreationHook
 *
 * This sets up the hook to be invoked just before a new buffer is created.
 * This is implemented in the function NewBf.
 */
hidden WiredFunction
WSetBufferCreationHook ()
{
    return (SetHook (&BufferCreationHook, ": set-buffer-creation-hook "));
}

/* SetBufferDeletionHook
 *
 * This sets up the hook to be invoked just before a new buffer is created.
 * This is implemented in the function NewBf.
 */
hidden WiredFunction
WSetBufferDeletionHook ()
{
    return (SetHook (&BufferDeletionHook, ": set-buffer-deletion-hook "));
}

/* SetCheckpointHook
 *
 * This sets up the hook to be invoked just before Checkpointing is done.
 * This is implemented in the function WCheckpointEverything.
 */
hidden WiredFunction
WSetCheckpointHook ()
{
    return (SetHook (&CheckpointHook, ": set-checkpoint-hook "));
}

/* SetVisitFileHook
 *
 * This sets up the hook to be invoked whenever a file is written.
 * This is implemented in the function VisitFile.
 */
hidden WiredFunction
WSetVisitFileHook ()
{
    return (SetHook (&VisitFileHook, ": set-visit-file-hook "));
}

/* SetWriteFileHook
 *
 * This sets up the hook to be invoked whenever a file is written.
 * This is implemented in the function WriteFile.
 */
hidden WiredFunction
WSetWriteFileHook ()
{
    return (SetHook (&WriteFileHook, ": set-write-file-hook "));
}


hidden WiredFunction
WSetKeyTimeOutHook ()
{
    return (SetHook (&KeyTimeOutHook, ": set-key-timeout-hook "));
}

hidden WiredFunction
WSetMouseDragHook ()
{
    return (SetHook (&MouseDragHook, ": set-mouse-drag-hook "));
}

hidden WiredFunction
WSetMouseUpHook ()
{
    return (SetHook (&MouseUpHook, ": set-mouse-button-up-hook "));
}

hidden WiredFunction
WSetCommandReadHook ()
{
    return (SetHook (&CommandReadHook, ": set-command-read-hook "));
}

hidden WiredFunction
WSetSingleStepHook ()
{
    return (SetHook (&SingleStepHook, ": set-single-step-hook "));
}

hidden WiredFunction
WSetAnnounceHook ()
{
    return (SetHook (&AnnounceHook, ": set-announce-hook "));
}

hidden WiredFunction
WSetConfirmHook ()
{
    return (SetHook (&ConfirmHook, ": set-confirm-hook "));
}

hidden WiredFunction
WSetGetFileNameHook ()
{
    return (SetHook (&GetFileNameHook, ": set-get-file-name-hook "));
}

hidden WiredFunction
WSetAttachHook ()
{
    return (SetHook (&AttachHook, ": set-attach-hook "));
}

hidden WiredFunction
WSetDetachHook ()
{
    return (SetHook (&DetachHook, ": set-detach-hook "));
}

hidden WiredFunction
WSetWindowPopupHook ()
{
    return (SetHook (&WindowPopupHook, ": window-popup-hook "));
}

hidden WiredFunction
WSetKeyUpdateHook ()
{
    return (SetHook (&KeyUpdateHook, ": set-key-update-hook "));
}

hidden WiredFunction
WSetTypeInHook ()
{
    return (SetHook (&TypeInHook, ": set-typein-hook "));
}

#if OLDHOOKS
/* SetAmbiguousHook
 *
 * This sets up the hook invoked when an ambiguous command is typed
 * interactively.
 * It is implemented in the function getword.
 */
hidden WiredFunction
WSetAmbiguousHook ()
{
    return (SetHook (&AmbiguousCommandHook, ": set-ambiguous-hook "));
}

/* SetIncompleteHook
 *
 * This sets up the hook to be invoked when an incomplete command is
 * typed interactively.
 * This is implemented in the function getword.
 */
hidden WiredFunction
WSetIncompleteHook ()
{
    return (SetHook (&IncompleteCommandHook, ": set-incomplete-hook "));
}

/* SetInvalidHook
 *
 * This sets up the hook to be invoked when an invalid command is
 * typed interactively.
 * This is implemented in the function getword.
 */
hidden WiredFunction
WSetInvalidHook ()
{
    return (SetHook (&InvalidCommandHook, ": set-invalid-hook "));
}
#endif	/* OLDHOOKS */

/*******************  Hook module initialization  **********************/

visible
SymsOfHook ()
{
    DefOperator ("set-function-apropos-hook",	    WSetFuncAproposHook);
    DefOperator ("set-variable-apropos-hook",	    WSetVarAproposHook);
    DefOperator ("set-buffer-apropos-hook",	    WSetBufAproposHook);
    DefOperator ("set-enter-emacs-hook",	    WSetEnterEmacsHook);
    DefOperator ("set-minibuf-entry-hook",	    WSetMinibufEntryHook);
    DefOperator ("set-exit-emacs-hook",		    WSetExitEmacsHook);
    DefOperator ("set-help-typeout-hook",	    WSetHelpTypeoutHook);
    DefOperator ("set-key-timeout-hook",	    WSetKeyTimeOutHook);
    DefOperator ("set-error-hook",		    WSetErrorHook);
    DefOperator ("set-auto-fill-hook",		    WSetAutoFillHook);
    DefOperator ("set-buffer-creation-hook",	    WSetBufferCreationHook);
    DefOperator ("set-buffer-deletion-hook",	    WSetBufferDeletionHook);
    DefOperator ("set-checkpoint-hook",		    WSetCheckpointHook);
    DefOperator ("set-write-file-hook",		    WSetWriteFileHook);
    DefOperator ("set-visit-file-hook",		    WSetVisitFileHook);
    DefOperator ("set-mouse-drag-hook",		    WSetMouseDragHook);
    DefOperator ("set-mouse-button-up-hook",	    WSetMouseUpHook);
    DefOperator ("set-single-step-hook",	    WSetSingleStepHook);
    DefOperator ("set-command-read-hook",	    WSetCommandReadHook);
    DefOperator ("set-announce-hook",		    WSetAnnounceHook);
    DefOperator ("set-confirm-hook",		    WSetConfirmHook);
    DefOperator ("set-get-file-name-hook",	    WSetGetFileNameHook);
    DefOperator ("set-attach-hook",		    WSetAttachHook);
    DefOperator ("set-detach-hook",		    WSetDetachHook);
    DefOperator ("set-window-popup-hook",	    WSetWindowPopupHook);
    DefOperator ("set-key-update-hook",		    WSetKeyUpdateHook);
    DefOperator ("set-typein-hook",		    WSetTypeInHook);

#if OLDHOOKS
    DefOperator ("set-ambiguous-hook",		    WSetAmbiguousHook);
    DefOperator ("set-incomplete-hook",		    WSetIncompleteHook);
    DefOperator ("set-invalid-hook",		    WSetInvalidHook);
#endif
}

#endif /* FULL_EMACS */
