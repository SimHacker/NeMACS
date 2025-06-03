/* exobexec.h	definitions related to the execution of exobs
 *
 *		Copyright(c) 1985	Unipress Software, Inc.
 *
 * Language primitives that inquire about the execution environment (those
 * involving argument passing, prefix arguments, and interactiveness) are
 * written in C code because it allows them to examine the boundname
 * execution stack and call other wired functions without creating a new
 * frame of their own.
 *
 * A wired function is initially invoked because something (key, hook,
 * etc.)  executed some exob that points to it.  Like any other exob, it
 * has its own execution frame (EI), which is created and linked into the
 * execution frame stack (ExecutionRoot).  The wired function is free to
 * call any function it can from within C code.  It may even call a C
 * function that also happens to be a wired function (that is, it is
 * accessible through some exob and hence is MLisp-accessible).  When it
 * does, that wired function will be executed in the same exob execution
 * frame given to the one that called it.  It doesn't get its own frame
 * because it was called by the first wired function rather than by the
 * exob dispatcher.
 *
 * The following macros may be used by wired functions to inquire about
 * their execution environment and to (temporarily) modify it.
 *
 *   FakeInteractive 	causes the environment to look as if the current MLisp
 * 			function was invoked interactively -- interactive will
 * 			return TRUE should anything call it thereafter.
 *
 *   SaveInteractive 	remembers the interactiveness of the current execution
 * 			frame.
 *
 *   RestoreInteractive	restores the environment as it was when SaveInteractive
 * 			was called.  NOTE:  SaveInteractive must be called as
 * 			the first executable statment in a block, since it
 * 			declares a local variable.  RestoreInteractive must be
 * 			called in that same block since it reads that variable.
 *
 *   interactive	returns TRUE if the currently executing exob was
 *			invoked interactively.
 *
 *   CallerIsInteractive returns TRUE if the exob that called the
 *			currently executing exob.
 */

/***************************************************************************\
* 									    *
* 			      Prefix arguments				    *
* 									    *
\***************************************************************************/


/******************  extension language arguments  ********************/

/* ExecutionInformation	    stack frame for currently executing exob
 *
 * Holds extension-language arguments for an active exob.
 */
struct ExecutionInformation {
    char           *Arg1;	/* pointer to first argument code object */
    char           *ArgN;	/* pointer to argument n code object */
    int             Nis;	/* ordinal of next arg to evaluate */
    char           *ArgMax;	/* pointer to byte after last arg object */
    char           *FuncName;	/* name of currently executing function */
};

extern struct ExecutionInformation EI;	/* info on currently executing exob */

/* ExecutionStack	exob evaluation stack
 *
 * Holds extension-language arguments (ExecutionInformation) and prefix
 * arguments for currently executing exob.
 */
struct ExecutionStack {
    struct ExecutionStack  *DynParent;	/* the dynamically enclosing parent of
					 * this execution frame
					 */
    bufpos	PrefixArgument;		/* the argument prefixed to this
					 * invocation.  The default value is
					 * one (1).  This is set by
					 * ExecuteBound from the value
					 * accumulated by the command
					 * dispatcher (PrefixArg and
					 * PrefixArgState) when the exob is
					 * invoked.
					 */
    int		PrefixArgumentProvided; /* TRUE iff there really was an
					 * argument to this invocation.
					 */
    struct ExecutionInformation	EI;
					/* the information about the execution
					 * environment
					 */
};

extern struct ExecutionStack ExecutionRoot; 
					/* root of info on all active exobs */


/***************************************************************************\
* 									    *
* 	    macros for inquiring about execution environment		    *
* 									    *
\***************************************************************************/


/* InheritCallersArgs is used by an extension-language function to examine the
 * arguments that were passed to its caller.  After invoking it, the current
 * extenstion-language execution information frame will refer to the calling
 * (parent) frame's own arguments.  StepToArgN, etc.  will thus work on those
 * arguments.
 */
#define    InheritCallersArgs()	    if (NLINT) { \
    EI.Arg1 = EI.ArgN = ExecutionRoot.EI.Arg1; \
    EI.ArgMax = ExecutionRoot.EI.ArgMax; \
    EI.Nis = 1; } else

/* InheritCallersPfxArg sets the command dispatcher argument state to the
 * state it had when the current exob was invoked.  Thereafter PrefixArg and
 * ArgState will reflect the caller's prefix argument rather than the
 * function's own prefix argument.
 */
#define InheritCallersPfxArg() \
    SetPfxArg (ExecutionRoot.PrefixArgument, \
	       ExecutionRoot.PrefixArgumentProvided ? PreparedArg : NoArg)

/* InheritCallersEI allows a wired function to access its caller's execution
 * environment, including its extension language arguments, its prefix
 * argument, and whether it was invoked interactively or not.  RevertEI
 * restores the previous execution environment, and must be invoked in the
 * same block as the InheritCallersEI since it refers to the local variable.
 */
#define	    InheritCallersEI()	{   struct ExecutionStack  saveES; \
				    struct ExecutionInformation  saveEI; \
				    saveEI = EI; \
				    saveES = ExecutionRoot; \
				    EI = ExecutionRoot.EI; \
				    ExecutionRoot = *saveES.DynParent;

#define	    RevertEI()		    ExecutionRoot = saveES; \
				    EI = saveEI; \
				}

#define	    CallersPfxArg	(ExecutionRoot.PrefixArgument)
#define	    CallerHasPfxArg	(ExecutionRoot.PrefixArgumentProvided)
#define	    CallerIsInteractive	(ExecutionRoot.EI.FuncName == NULL)


/* KMmemPtr == NULL causes being inside of keyboard macros to be considered
 * being non-interactive; if you turn this on beware that minibuffer
 * completion won't work when replaying a macro as it did when defining it.
 */
#define interactive       (/*KMmemPtr == NULL &&*/ EI.FuncName == NULL)

#define	    SaveInteractive()	    {	char *LCurExec = EI.FuncName
#define	    FakeInteractive()		EI.FuncName = NULL
#define	    RestoreInteractive()	EI.FuncName = LCurExec; }

