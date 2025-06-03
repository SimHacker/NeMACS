/* exobexec.c	    the general "executable object"
 *
 *            Copyright(c) 1984      Unipress Software, Inc.
 *            Copyright(c) 1981,1980      James Gosling
 *
 * Functions defined by exobexec.c
 * -----------------------------
 * ExecuteBound
 * Autoload	    Marks a boundname to load a file when that
 *		    boundname is invoked.
 * 
 * HISTORY
 * {1}	27-Jan-85  Mike Gallaher (mg) at unipress
 *	Created.    Moved   functions  from   options.c  to  exobexec.c.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"

#include "DspTextFrame.h"	/* SetDot */
#include "keyboard.h"	    /* for SetNextKeymap, ArgState */

#include "exob.h"
#include "mlgen.h"	    /* for Generate */
#include "mldebug.h"

struct exob      *NothingNode;	/* The non-procedure */

struct exob     **NewNames;	/* points into the list of bound macro names;
				 * used for initialization
				 */

struct ExecutionStack  ExecutionRoot;
				/* The root of the execution stack.  As
				 * extension-language functions are executed
				 * their environment info (an ExecutionStack
				 * struct) is built here after copying its
				 * parents information into a local struct.
				 */

struct ExecutionInformation  EI;
				/* holds info on the currently executing exob,
				 * including its name and its
				 * extension-language arguments.
				 */

SysIntVar       StackLimit;	/* max. depth of extlang execution stack */

hidden int      StackDepth;	/* current depth of extlang execution stack */

/* ExecuteBound	    Execute the struct exob p.
 */
visible int
ExecuteBound (p)
register struct exob *p;
{
    register int    rv = 0;

    if (!p) {
	error (Err_undefproc);
	return (rv);
    }
    if (ArgState == NoArg)
	PrefixArg = 1;
    if (ArgState == PreparedArg)
	ArgState = HaveArg;

    VoidResult ();
    SetResultRefCnt (99);

#   if EXOBSTATS
    p->b_ExecCount++;
#   endif

#   if GENERATE
    if (Generate)
	GenFunc (p->b_name);
#   endif

    switch (p->b_type) {
    case MacroBound:
	{
	    register bufpos larg = PrefixArg;

	    SaveInteractive();
	    FakeInteractive();

	    /* ExecStr checks the prefix arg and tries to execute the first
	     * command in the str PrefixArg times.
	     */
	    PrefixArg = 1;
	    do {
		(void) ExecStr (p->b_body.b_macro.bm_body,
				p->b_body.b_macro.bm_len);
	    } while (!Emacs_Err && --larg > 0);
	    RestoreInteractive();
	}
	break;
#if	FULL_EMACS
    case MLispBound:
	{
	    if (StackDepth++ > StackLimit)
		error (Err_stackoverflow);
	    else {
		struct ExecutionStack  parent;
		int             LSingleStep;

		parent = ExecutionRoot;
		ExecutionRoot.DynParent = &parent;
		ExecutionRoot.PrefixArgument = PrefixArg;   /* was larg */
		ExecutionRoot.PrefixArgumentProvided = (ArgState != NoArg);
		ExecutionRoot.EI = EI;

		SetPfxArg (1, NoArg);		/*was ArgState = NoArg;*/
		LSingleStep = (int) SingleStep;
		if (p->b_StepThrough)
		    SingleStep = TRUE;
		if (EI.Arg1 = EI.ArgN = p->b_body.b_code.bc_start) {
		    EI.ArgMax = p->b_body.b_code.bc_end;
		    EI.Nis = 1;
		    EI.FuncName = p->b_name;
		    rv = WProgN ();
		} else {
		    error2 (Err_options1, p->b_name);
		}
		EI = ExecutionRoot.EI;
		ExecutionRoot = parent;
		SingleStep = LSingleStep;
	    }
	    StackDepth--;
	    break;
	}
    case AutoLoadBound:
	/* We force the file to be freshly loaded even if it had been
	 * loaded before, on the assumption that it wasn't defined the
	 * first time it was loaded (or we wouldn't be here now), so
	 * we may as well give it another chance.
	 */
	PushPfxArg (1, NoArg);
	(void) ExecuteMLispFile (p->b_body.b_autoload, FALSE, TRUE);
	PopPfxArg ();
	if (!Emacs_Err) {
	    if (p->b_type == AutoLoadBound) {
		error3 (Err_noautoload, p->b_name, p->b_body.b_autoload);
	    } else
		rv = ExecuteBound (p);
	}
	break;
#endif	/* FULL_EMACS */
    case KeyBound:
	{
	    register struct keymap *k;

	    SetNextKeymap (k = p->b_body.b_keymap);
	    if (k && k->k_hook)
	        ExecuteHook (&(k->k_hook), (bufpos) 1, NoArg);
	    break;
	}
    case WiredBound:
	rv = (*p->b_body.b_proc) (-1);
	if (dot < FirstCharacter)
	    SetDot (FirstCharacter);
	if (dot > NumCharacters)
	    SetDot (NumCharacters + 1);
    }	/* switch */
    if (p->b_type != KeyBound && ArgState != PreparedArg) {
	SetPfxArg (1, NoArg);
#	if	GENERATE
	if (Generate)
	    GenClose ();
#	endif
    }
    return (rv);
}				/* ExecuteBound */


/***************************************************************************\
* 									    *
* 			user-accessible functions			    *
* 									    *
\***************************************************************************/


/* Wautoloadbind sets up a boundname so that when it is executed, the given
 * file will be loaded.  If that file caused the boundname to take on a real
 * definition (body), that definition is then executed.
 * 
 * MLisp  function :
 *  (autoload <procname> <filename> [binding_1] [binding_...] [binding_n])
 */
hidden WiredFunction
Wautoloadbind ()
{
    char            funcname[MAXMACNAMELEN + 1];
    char            filename[PATHLEN + 1];
    register struct exob *b;

    if (StringArg (ArgNum) != SUCCEED)
	return (0);
    Bcopy (ResultString, funcname, ResultLength);
    funcname[ResultLength] = '\0';
    FreeResult ();

    if (StringArg (ArgNum) != SUCCEED)
    	return (0);
    Bcopy (ResultString, filename, ResultLength);
    filename[ResultLength] = '\0';

    if ((b = DefMac (funcname, filename, AutoLoadBound, NULL)) == NULL)
	return (0);

    while (ArgsAreLeft () && !Emacs_Err) {
        FreeResult ();
	if (StringArg (ArgNum) != SUCCEED)
	    break;
	PerformBind (&CMDcurGlobalMap, b);
    }
    return (0);
}

/* Wautoload accepts a single file name and one or more function names.  All
 * the functions will be autoloaded from the file.
 */
hidden WiredFunction
Wautoload ()
{
    char            funcname[MAXMACNAMELEN + 1];
    char            filename[PATHLEN + 1];

    if (StringArg (ArgNum) != SUCCEED)
    	return (0);
    Bcopy (ResultString, filename, ResultLength);
    filename[ResultLength] = '\0';

    while (ArgsAreLeft () && !Emacs_Err) {
	FreeResult ();
	if (StringArg (ArgNum) != SUCCEED)
	    break;
	Bcopy (ResultString, funcname, ResultLength);
	funcname[ResultLength] = '\0';

	if (DefMac (funcname, filename, AutoLoadBound, NULL) == NULL)
	    break;
    }
    return (0);
}

#if EXOBSTATS
hidden WiredFunction
WFunctionExecCount ()
{
    struct exob *p = ProcArg (": function-exec-count ");

    SetResultInteger (p ? p->b_ExecCount : -1);
    return (0);
}
#endif

/*******************  Hook execution by C code  **********************/

/* ExecuteHook invokes the exob whose address is given, if it is not NULL.
 * Preserves the prefix argument across the hook, i.e., the execution of the
 * hook does not affect the prefix argument of the exob that caused it to be
 * invoked.  The hook itself is given the prefix argument as specified by the
 * pfxarg and pfxargstate arguments.  The most commonly used combinations of
 * these are:
 *
 *	to give an explicit prefix arg: ExecuteHook (h, arg,	    HaveArg);
 *	to give no prefix arg:		ExecuteHook (h, 1,	    NoArg);
 *	to give existing prefix arg:	ExecuteHook (h, PrefixArg,  ArgState);
 *
 * Returns to its C caller the value returned by ExecuteBound, which is -1 if
 * Emacs should exit.  If the hook "succeeds" by returning an extension
 * language value of 0, ExecuteHook will return 1.  If the hook returns any
 * other extension language value, or none at all, ExecuteHook returns 0 to
 * its C caller.
 *
 * The hook is zeroed while the hook exob is executing, so that the hook
 * function will not be invoked recursively.  If it wants to allow itself to
 * be invoked recursively, it must install itself as the hook from within
 * itself, using the set-hook-xxx function.
 */
visible WiredFunction
ExecuteHook (hookp, pfxarg, pfxargstate)
struct exob **hookp;
bufpos	    pfxarg;
ARGSTATES   pfxargstate;
{
    register int	rv = 0;

    /* NOTE: this will fail if hook itself is NULL */
    if (*hookp) {
	struct exob	*holdhook   = *hookp;
	Expression	saveGlobal;

	*hookp = NULL;		    /* disable the hook while executing it */
	saveGlobal  = GlobalValue;
	ResultType = IsVoid;		/* so ExecuteBound will not DoFree */
	SuspendGeneration ();

	if (StackDepth++ > StackLimit)
	    error (Err_stackoverflow);
	else {
	    struct ExecutionStack  parent;
	    int             LSingleStep = (int) SingleStep;

	    if (holdhook->b_StepThrough)
		SingleStep = TRUE;

	    parent = ExecutionRoot;
	    ExecutionRoot.DynParent = &parent;
	    ExecutionRoot.PrefixArgument = PrefixArg;   /* was larg */
	    ExecutionRoot.PrefixArgumentProvided = (ArgState != NoArg);
	    ExecutionRoot.EI = EI;

	    PushPfxArg (pfxarg, pfxargstate);

	    EI.Arg1 = EI.ArgN = EI.ArgMax = NULLCHARP;
	    EI.Nis = 0;
	    EI.FuncName = holdhook->b_name;

	    rv = ExecuteBound (holdhook);

	    EI = ExecutionRoot.EI;

	    PopPfxArg ();

	    SingleStep = LSingleStep;
	    ExecutionRoot = parent;
	}
	StackDepth--;

	ResumeGeneration ();
	*hookp = holdhook;

	if (ResultIsInteger && ResultInteger == 0)
	    rv = 1;
	FreeResult ();		/* 24-Sep-88 mg */
	GlobalValue = saveGlobal;
    }
    return (rv);
}

/***************************************************************************\
*                                                                           *
* 			Module Initialization                               *
*                                                                           *
\***************************************************************************/

visible
InitExobExec ()
{
    EI.FuncName = NULLCHARP;
}

visible
SymsOfExob ()
{
    StackLimit = 50;
    DefIntVar ("stack-limit",			&StackLimit);

    DefIntVar ("prefix-argument",	&ExecutionRoot.PrefixArgument);
    DefIntVar ("prefix-argument-provided",
				&ExecutionRoot.PrefixArgumentProvided);

    DefOperator ("autoload",		Wautoloadbind);
    DefOperator ("auto-load",		Wautoload);
#if EXOBSTATS
    DefOperator ("function-exec-count",	WFunctionExecCount);
#endif
}
