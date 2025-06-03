/* mldebug.c	routines for debugging and singlestepping mlisp code
 *
 *		Copyright(c) 1984, 1985	Unipress Software, Inc.
 *
 * StackTraceOnError	When TRUE, errors generate a stack trace.
 *
 *  
 *
 * SingleStep	    When SingleStep is TRUE, functions that execute MLisp code
 *		    invoke the single-step handler before executing each
 *		    statement.
 *
 * The following functions use SingleStep:
 *  ExecuteBound    sets SingleStep if StepThrough field in boundname is
 *		    true.  Resets to previous value after executing
 *		    statement if handlers sets it < 0.
 *  Error	    resets SingleStep to FALSE.
 *  StepThroughArg1 sets SingleStep, executes its argument, resets SingleStep.
 *  ExecCode	    if SingleStep
 *			{reset SingleStep, call handler, set SingleStep}.
 *  ErrorOccured
 */

#include "config.h"
#include "defs.h"

#include "buffer.h"	    /* for InsStr */

#include "exob.h"

/* MLisp debugging information */

SysIntVar       SingleStep;	/* True if single-stepping has been enabled. */

SysIntVar       StackTraceOnError;	/* If true, whenever an error is
					   encountered a stack trace will be
					   dumped to the stack trace buffer */


/* The file from which the currently traced piece of code comes from and 
 * its character position within the file.
 */
char           *CurrentFile;
bufpos          CurrentChar;

/*
 * StepFile and StepChar are the values CurrentFile and CurrentChar
 * had at the time the last single-stepped function was started.  
 */
char           *StepFile;
bufpos          StepChar;


hidden WiredFunction
WStepThroughArg1 ()
{
    register int    rv;

    if (interactive)
	return (0);		    /* quietly do nothing (avoid coredump) */

    SingleStep = TRUE;
#if 1
    InheritCallersEI ();
	rv = EvalArg (1);
    RevertEI ();
#else
    {
	struct ExecutionStack  old;

	old = ExecutionRoot;
	EI = ExecutionRoot.EI;
    /*  ExecutionRoot = *ExecutionRoot.DynParent;	*/
	ExecutionRoot = *old.DynParent;	/* optimizer bug write-around */
	rv = EvalArg (1);
	ExecutionRoot = old;
    }
#endif
    SingleStep = FALSE;
    return (rv);
}

hidden WiredFunction
WStepThrough ()
{
    register struct exob *b = ProcArg (": step-through function ");

    if (b && b->b_type != WiredBound)
	b->b_StepThrough = TRUE;
    return (FALSE);
}

hidden WiredFunction
WDontStepThrough ()
{
    register struct exob *b = ProcArg (": don't-step-through function ");

    if (b && b->b_type != WiredBound)
	b->b_StepThrough = FALSE;
    return (FALSE);
}

hidden WiredFunction
WBreakFileName ()
{
    SetResultString (StepFile ? StepFile : "", NOFREE);
    return (0);
}

hidden WiredFunction
WBreakCharacterPosition ()
{
    SetResultInteger (StepChar);
    return (0);
}


/* InsertStackTrace inserts a trace of the exob execution stack to the current
 * buffer, handling recursive calls (eg.  from error()).  This is given by
 * dump-stack-trace to UseTypeoutWindow.
 */
hidden int
InsertStackTrace ()
{
    static int      DumpDepth;
    register struct ExecutionStack *p;

    DumpDepth++;
    if (DumpDepth > 1)
	return (0);

    /* Insert the error message (previously set by error) into the stack-trace
     * buffer.
     */
    if (Emacs_Err) {
	(void) InsCStr ("Message:   ", (bufpos) 11);
	InsStr (Err_buf);
	(void) InsCStr ("\n", (bufpos) 1);
    }
    for (p = &ExecutionRoot; p->DynParent && DumpDepth <= 1; p = p->DynParent) {
	InsStr (p->EI.FuncName ? p->EI.FuncName : "---keyboard---");
	(void) InsCStr ("\n", (bufpos) 1);
    }
    InsStr ((DumpDepth > 1) ? "** error during stack trace **\n"
			    : "--- bottom of stack ---\n");
    DumpDepth = 0;
    return (0);
}				/* DumpStackTrace */

/* dump-stack-trace dumps a trace of the extension-language execution stack
 * into the buffer *stack-trace* when invoked non-interactively (i.e., by a
 * program).  When invoked interactively, it displays in a typeout window the
 * stack trace generated most recently (either by a non-interactive
 * dump-stack-trace or by an error when stack-trace-on-error is set to 1).
 */
hidden WiredFunction
WDumpStackTrace ()
{
    struct buffer *oldb = bf_cur;

    if (interactive)
	return ( UseTypeoutWindow ("*stack-trace*", NULLFUNC) );

    if (SetBfn ("*stack-trace*"))   /* if newly created */
	MD_NEEDSCKP = FALSE;	    /* then don't checkpoint */
    EraseBf (bf_cur);
    InsertStackTrace ();
    SetBfp (oldb);
    return (0);
}

/* MLDebugError is invoked by error
 */
visible int
MLDebugError ()
{
    extern char    *StepFile, *CurrentFile;
    extern bufpos   StepChar, CurrentChar;

    StepFile = CurrentFile;
    StepChar = CurrentChar;

    SingleStep = FALSE;

    if (StackTraceOnError && EI.FuncName)
	WDumpStackTrace ();
}

visible
SymsOfMLdebug ()
{
    StackTraceOnError = FALSE;

    DefIntVar ("stack-trace-on-error",		&StackTraceOnError);
    DefIntVar ("single-step",			&SingleStep);

    DefOperator ("break-file-name",	WBreakFileName);
    DefOperator ("break-character-position", WBreakCharacterPosition);
    DefOperator ("don't-step-through",	WDontStepThrough);
    DefOperator ("step-through",	WStepThrough);
    DefOperator ("&step-through-arg-1", WStepThroughArg1);
    DefOperator ("dump-stack-trace",	WDumpStackTrace);
}
