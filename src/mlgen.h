/* mlgen.h	generates MLisp code equivalent to typed keystrokes
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * SuspendGeneration temporarily suspends generation of MLisp code until
 *		     the next ResumeGeneration. This is invoked by things
 *		     that execute boundames that should have code generated for
 *		     them.  For instance, DoAuto suspends MLisp generation
 *		     before calling the auto-execute action to avoid having a
 *		     call to that action be generated.  THIS MUST BE CODED
 *		     AS THE FIRST EXECUTABLE STATEMENT AT THE BEGINNING OF A
 *		     BLOCK, AFTER THE DECLARATIONS (since it declares a local
 *		     variable *and* compiles and an executable statement).  IT
 *		     MUST BE ACCOMPANIED BY A MATCHING ResumeGeneration LATER
 *		     IN THAT SAME BLOCK.
 *
 * ResumeGeneration  resumes generation of MLisp code after it has been
 *		     suspended by  SuspendGeneration.  THIS MUST BE IN THE
 *		     SAME BLOCK AS ITS CORRESPONDING SuspendGeneration.
 *
 * Files that must be included before this file:
 *      <stdio.h>
 *	"config.h"
 *	"defs.h"
 *
 * This file uses pointers to structures defined in:
 *	"buffer.h"	BUFFER
 *
 */

/* +++ CONFIG +++ */
#define GENERATE	    TRUE    /* TRUE for MLisp generation */
/* --- CONFIG --- */

#if	GENERATE
    extern struct buffer *Generate;	/* collects generated MLisp code */
#   define SuspendGeneration()	{ BUFFER *oldg = Generate; Generate = NULLBUFFER
#   define ResumeGeneration()	Generate = oldg; }
#else
#   define SuspendGeneration()
#   define ResumeGeneration()
#endif

