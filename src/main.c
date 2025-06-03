/* main.c	main program, command line interface
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *
 * This module contains the definition of the main function, and some
 * functions that call upon various modules to initialize themselves.
 * These are kept here so that only this file need be recompiled to enable
 * or disable optional features, or to add new modules.
 * 
 */
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "2malloc.h"	    /* for MSTATS */
#include "mlgen.h"	    /* for GENERATE */
#include "ChanDefs.h"	    /* for ASYNCPROCESSES, EIPC */

/* +++ CONFIG +++ */

#define MORSE	FALSE
				/* TRUE to compile internally the commands for
				 * sending strings as morse code.
				 */
/* --- CONFIG --- */

/***************************************************************************\
*                                                                           *
* 			       Main function                                *
*                                                                           *
\***************************************************************************/

visible
main (argc, argv)
int	argc;
char	*argv[];
{
    return (emacs (argc, argv));
}

/***************************************************************************\
*                                                                           *
* 			   Module initialization			    *
*                                                                           *
\***************************************************************************/


/* InitSession invokes initialization functions for subsystem modules.
 */
visible
InitSession ()
{
    /* The next few statements must be done in this order. */

    InitBf ();			/* buffer primitives.  must precede InitWin
				 * and InitTextFrame.  This creates the two
				 * buffers "main" and " Minibuf", so it must
				 * be called after the wired symbols have been
				 * defined (DefWiredSyms) to ensure that the
				 * buffer-specific variables have been
				 * associated with their defaults.
				 */
    InitEvents ();		/* event-dispatcher subsystem.  Before
				 * InitTrm, InitChan, and InitEIPC.
				 */
    InitCmdDispatch ();		/* create first zombie cmd dispatcher, so
				 * there will always be one even if there is
				 * no active terminal on this session.
				 */
    InitFont ();		/* create the default font for use by new
				 * frames
				 */
    InitTextFrame ();		/* create first zombie text frame, so there
				 * will always be one even if there is no
				 * active terminal on this session.  After
				 * InitBf, so that "main" and "Minibuf" will
				 * have been created, before InitTrm creates
				 * the first terminal (and the first real live
				 * textframe).
				 */
    InitTrm ();			/* create the first Trm. */
#   if ASYNCPROCESSES		/* AFTER InitEvents and InitTrm */
	InitChan ();		/* system-level async & foreign process I/O */
#   endif
#   if EIPC		    	/* AFTER InitEvents and InitTrm */
	InitEIPC ();		/* foreign-process communication facility.
				 * This must be done after InitTrm because the
				 * EIPC port address may depend on the
				 * session's controlling tty.
				 */
#   endif

    /* The order of the rest of these statements probably does not matter. */

    InitFIO ();			/* the system-dependent file IO system */
    InitSrch ();		/* the search commands */
    InitProc ();		/* commands that deal with subprocs */
    InitExobExec ();		/* MLisp boundname exector */
    InitMLcompile ();		/* the MLisp compiler */
    InitModeLine ();		/* buffer modeline generator */
#if MORSE
    InitMorse ();		/* morse code presentation */
#endif
#if    FULL_EMACS
    InitAbbrev ();		/* the abbrev system */
    InitSyntax ();		/* the syntax table system */
    InitUndo ();		/* the undo facility */
#endif
    InitSysDep ();		/* system dependent functions */
    InitFName ();		/* the current directory name */
    InitSig ();			/* set up signal handlers */
}

/***************************************************************************\
*                                                                           *
* 			  Module symbol definition                          *
*                                                                           *
\***************************************************************************/

/* SymsOfSubSystems calls the functions in each subsystem module that define
 * that module's symbols (function and variable names).  The order in which
 * the calls are made does not matter.  This is done exactly once per session
 * -- dumped sessions do not call this, only fresh ones do.
 */
visible
SymsOfSubSystems ()
{
#if ASYNCPROCESSES
    SymsOfAsyncProc ();
#endif
    SymsOfBf ();		/* the buffer primitives */
    SymsOfBfCmd ();		/* the buffer commands */
    SymsOfExob ();		/* the executable objects */
    SymsOfCol ();		/* column-related editing, motion functions */
    SymsOfTextFrame ();		/* text view of buffer contents */
    SymsOfTrm ();		/* the user's terminal */
    SymsOfErrlog ();		/* {3} next-error and friends */
    SymsOfFIO ();		/* the system-dependent file IO system */
    SymsOfFileCmds ();		/* the file IO commands */
    SymsOfFrame ();		/* the frame manager */
    SymsOfKeyDispatch ();	/* input dispatcher */
    SymsOfKbd ();		/* keyboard input device */
    SymsOfKeyMem ();		/* input stream memory */
    SymsOfKeyEcho ();		/* keystroke echoing */
    SymsOfKbdMac ();		/* keyboard macros */
    SymsOfKymap ();		/* commands that deal with keymaps */
    SymsOfMain ();		/* symbols in emacs.c */
#if MSTATS
    SymsOfMemCmd ();		/* the memory allocator */
#endif
    SymsOfModeLine ();		/* the buffer mode line generator */
#if MORSE
    SymsOfMorse ();		/* morse code presentation */
#endif
    SymsOfApropos ();		/* the apropos commands */
    SymsOfMiniBuf ();		/* the minibuffer system (DJH) */
    SymsOfKeyName ();		/* keytop label map */
    SymsOfProc ();		/* commands that deal with subprocs */
    SymsOfEditCmd ();		/* the basic editing commands */
    SymsOfPfxArg ();		/* the prefix argument mechanism */
    SymsOfSrchCmd ();		/* the search commands */
    SymsOfTypein ();		/* the typein mechanism */
    SymsOfVScreen ();		/* the virtual screen manager */
    SymsOfWaitCmd ();		/* the timer functions */
    SymsOfWin ();		/* the window system */
#if    FULL_EMACS
    SymsOfAbbrev ();		/* the abbrev system */
    SymsOfAutoMode ();		/* the auto-mode-from-file-name mechanism */
    SymsOfCase ();		/* the case manipulation commands */
    SymsOfCompat ();		/* the obsolete compatibility functions */
    SymsOfDb ();		/* the data base manager */
    SymsOfFName ();		/* the current directory name */
    SymsOfHook ();		/* the hook functions */
    SymsOfKeyBind ();		/* the key binding functions */
    SymsOfExobName ();		/* the macro name functions */
    SymsOfMLarith ();		/* the MLisp arithmetic ops */
    SymsOfMLcompile ();		/* the compiler */
    SymsOfMLfuncs ();		/* lisp environment functions */
#if GENERATE
    SymsOfMLgenerate ();
#endif
    SymsOfMLdebug ();		/* the MLisp debugging stuff */
    SymsOfMLprims ();
    SymsOfMLvars ();		/* the variable sub-system. */
    SymsOfSyntax ();		/* the syntax table system */
    SymsOfSysDep ();		/* system dependent functions */
    SymsOfUndo ();		/* the undo facility */
#if KANJI
    SymsOfKanji ();
#endif
#endif /* FULL_EMACS */
#ifdef lint
    SymsOfMemCmd ();		/* the memory allocator */
#endif
}

