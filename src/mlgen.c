/* mlgen.c	generates MLisp code equivalent to typed keystrokes
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * The generation (or "generate") facility enables Emacs to generate MLisp
 * code equivalent to the operations that it executes.  The generated code
 * appears as MLisp source text in the "generate" buffer (the buffer that
 * was current when StartGenerating was invoked).  This "raw" internal
 * mechanism merely generates calls to the Emacs functions as they are
 * executed; it is typically "wrapped in" higher-level MLisp functions that
 * actually do things with the generated code, such as enclosing it in a
 * defun so it can be re-executed, or saving it to a file.
 *
 * The executable-object dispatcher (exobexec.c$ExecuteBound) calls GenFunc
 * just before executing an Emacs function to generate the call to that
 * function.  Emacs functions that read arguments as typein (such as
 * getnum) call GenStrC or GenIntC to generate the typein as arguments to
 * the function.  After executing the Emacs function, ExecuteBound calls
 * GenClose to generate the close of the function (close parens).
 * 
 * Self-inserting characters do not generate calls to the functions to
 * which they are bound, but rather a call to insert string (a "pseudo
 * insert-string").  More specifically, functions that insert the last key
 * struck (such as self-insert) are handled specially by GenFunc.  Since
 * these do not accept their arguments in the normal way (they use
 * CMDlastKeyStruck rather than, say, getnum), GenFunc has to generate their
 * arguments specially.  In order to avoid lots of consecutive calls to
 * them with single-character arguments, GenFunc collects the "arguments"
 * to each consecutive call in an internal buffer.  Upon the next call to a
 * function that is *not* self-inserting, GenFunc generates a call to
 * "insert-string" with the collected characters as a string.  (This is the
 * only case where the generate facility has knowledge of how any Emacs
 * function operates, and what it expects as an argument.)
 *
 * Some Emacs functions want to prevent boundnames that they execute from
 * generating equivalent MLisp code.  For instance, the auto-execute action
 * triggered by reading a file does not want to generate a call to that
 * action; similarly, invocations of hook functions, such as the visit-file
 * hook and process filters, do not want to generate calls to the hooks.
 * Such code can invoke the SuspendGeneration and ResumeGeneration macros
 * to keep any boundnames executed in between from generating MLisp code.
 *
 * The following functions may be called by other modules:
 *
 *  GenFunc		generate a call to the function whose name is
 *			given, with the proper prefix argument.
 *
 *  GenStrC		generate a string constant from the given string,
 *			setting it off with a leading space, enclosing it
 *			in doublequotes, and encoding control characters
 *			into a printable format and quoting those characters
 *			that need to be.  This is called by things that
 *			read strings as typein.  It must be called after
 *			a GenFunc but before a GenClose.
 *
 *  GenIntC		generate an integer constant from the given long,
 *			setting it off with a leading space.  This is
 *			called by things that read integers as typein
 *			(typein.c$getnum).  It must be called after a
 *			GenFunc but before a GenClose.
 *
 *  GenClose		close MLisp statement currently being executed,
 *			inserting the proper number of close parens.
 *
 * The following are macros (defined in mlgen.h) that may be called by
 * other modules:
 *
 *  SuspendGeneration temporarily suspends generation of MLisp code until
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
 *  ResumeGeneration  resumes generation of MLisp code after it has been
 *		     suspended by  SuspendGeneration.  THIS MUST BE IN THE
 *		     SAME BLOCK AS ITS CORRESPONDING SuspendGeneration.
 *
 *
 * The following are user-accessible functions that enable and disable the
 * generation of equivalent code.
 *
 *	StartGenerating	    user-accessible; enable MLisp generation into
 *			    the current buffer
 *
 *	StopGenerating	    user-accessible; disable MLisp generation
 *
 * The following function is internal to the generate facility:
 *
 *	generate	insert the given string into the generate buffer
 *
 */

#define MAXGENBUFLEN        200	/* max. length of generated mlisp statement */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"

#include "keyboard.h"		/* for CMDlastKeyStruck, ArgState */

#include "exob.h"
#include "mlgen.h"


#if	GENERATE

/* AddStringChar encodes the given character into a format suitable for
 * inclusion in a string constant, and enters it onto the string pointed at by
 * p.  It returns the next location after the encoded string (i.e., it
 * advances p).  This is generally useful, and is not specific to the generate
 * facility.
 */
hidden char *
AddStringChar (p, c)
char *p;
int c;
{
    if (c < 040) {
	*p++ = '\\';
	*p++ = '^';
	*p++ = c + 0100;
    } else {
	if (c == '"' || c == '\\')
	    *p++ = '\\';
	*p++ = c;
    }
    return (p);
}


BUFFER         *Generate;	/* The buffer we're generating MLisp code
				 * into.
				 */

hidden boolean  GenHaveArg;	/* TRUE if the currently open generated
				 * function was given a prefix argument.
				 * GenFunc will have generated a
				 * "(provide-prefix-argument", and GenClose
				 * will generate the proper number of close
				 * parens to match it.
				 */

hidden boolean  GeningChars;	/* TRUE if GenFunc is currently collecting
				 * self-inserting characters.  Used by GenFunc
				 * and GenClose.
				 */
hidden int      GenedChars;	/* TRUE if GenFunc had collected
				 * self-inserting chars in the function being
				 * closed by GenClose (which is really a
				 * pseudo insert-string).  This makes GenClose
				 * generate a closing quote for the string
				 * constant.
				 */
				  
hidden char     GenBuf[MAXGENBUFLEN];
hidden char    *GenP;

/* generate If MLisp generation is turned on, inserts the given text string
 * into the buffer pointed to by Generate.  This is called by the internals
 * of the generate facility, GenFunc, GenIntC and GenClose.
 */
hidden
generate (m)
char           *m;
{
    if (!interactive || Generate == NULLBUFFER || GenP == NULLCHARP)
	return;
    Strcpy (GenP, m);
    GenP += strlen (GenP);
}



/* GenStrC adds the given string to the generated MLisp code, setting it
 * off with a leading space, enclosing it in doublequotes, and encoding
 * control characters in printable form, and quoting any characters that
 * need to be.  This must be called after a GenFunc but before a GenClose.
 */
visible
GenStrC (s)
register char  *s;
{
    if (!s || GenP == NULL || !interactive)
	return;
    *GenP++ = ' ';
    *GenP++ = '"';
    /* Convert all control characters to string-constant format (with caret)
     */
    while (*s) {
	GenP = AddStringChar (GenP, *s);
	s++;
    }
    *GenP++ = '"';
    *GenP = '\0';
}

/* GenIntC adds the given integer to the generated MLisp code, setting it
 * off with a leading space.  This must be called after a GenFunc but
 * before a GenClose.
 */
visible
GenIntC (n)
long	n;
{
    char            msg_buf[MAXDSPLINELEN + 1];

    Sprintf (msg_buf, " %ld", (long) n);
    generate (msg_buf);
}


/* GenFunc generates a call to the function whose name is given.  It is
 * called (in exobexec.c$ExecuteBound) for each boundname executed while
 * Generate is TRUE.
 */
visible
GenFunc (s)
char           *s;
{
    char            lbuf[MAXDSPLINELEN + 1];

    if (Generate == NULLBUFFER || !interactive)
	return;

    /* We handle "self-insert" and "digit" specially here (in general, this
     * tries to handle any function that is known to operate by inserting the
     * last key struck).  Upon the first such command, we generate a call to
     * "insert-string", and collect the invoking key in the generate buffer
     * (at GenP).  For each subsequent "self-inserting" command, we just add
     * the invoking character to the collection.  Upon the first command that
     * is *not* self-inserting, we close the generated command, creating a
     * call to insert string with the chain of self-inserted characters as its
     * string argument.
     */
    if (*s == 's' && strcmp (s, "self-insert") == SUCCEED ||
	*s == 'd' && ArgState == NoArg && strcmp (s, "digit") == SUCCEED ||
	*s == 'm' && ArgState == NoArg && strcmp (s, "minus")== SUCCEED
    ) {
	PushPfxArg (1, NoArg);
	    do {
		if (GenP && GenP > GenBuf + sizeof (GenBuf) - 10) {
		    GeningChars = FALSE;
		    GenClose ();
		}
		if (!GeningChars)
		    GenFunc ("insert-string \"");
		GeningChars = TRUE;
		GenedChars = TRUE;
		GenP = AddStringChar (GenP, CMDlastKeyStruck);
	    } while (--larg > 0);
	PopPfxArg ();
	return;
    }
    if (GeningChars) {
	GeningChars = FALSE;
	GenClose ();
    }
    GenP = GenBuf;
    GenHaveArg = ArgState == HaveArg;
    if (GenHaveArg) {
	Sprintf (lbuf, "(provide-prefix-argument %ld ", (long) PrefixArg);
	generate (lbuf);
    }
    Sprintf (lbuf, "(%.100s", s);
    generate (lbuf);
    return;
}


/* GenClose ends the MLisp statement currently being generated by inserting
 * the proper terminating sequence (close parens) and resetting the
 * generate-related pointers and flags to null.  This is called by
 * exobexec.c$ExecuteBound after the boundname has been executed.
 */
visible
GenClose ()
{
    if (GeningChars)	/* if we're collecting self-inserted chars */
	return;		/* pretend we're still in a function
			   (the pseudo insert-string) */

    if (interactive && GenP && Generate && !Emacs_Err) {
	register BUFFER *old = bf_cur;

	if (GenedChars)
	    generate ("\"");
	generate (GenHaveArg ? "))\n" : ")\n");
	SetBfp (Generate);
	(void) InsCStr ("\t", (bufpos) 1);
	InsStr (GenBuf);
	SetBfp (old);
    }
    GenP = NULL;
    GenedChars = FALSE;
    GenHaveArg = FALSE;
    return;
}

/*********************  user-accessible functions  ********************/

/* start-generating-mlisp arranges that subsequently executed exobs shall
 * cause their equivalent MLisp code to be generated into the buffer that is
 * current when it is invoked.
 */
visible WiredFunction
WStartGenerating ()
{
    Generate = bf_cur;
    GenP = NULL;
    return (0);
}

/* stop-generating-mlisp
 */
visible WiredFunction
WStopGenerating ()
{
    Generate = NULLBUFFER;
    GenP = NULLCHARP;
    return (0);
}


SymsOfMLgenerate ()
{
    DefOperator ("stop-generating-mlisp",	WStopGenerating);
    DefOperator ("start-generating-mlisp",	WStartGenerating);
}
#endif	/* GENERATE */
