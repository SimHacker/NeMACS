/* mlcompile.c	compiles a file of MLisp expressions to a byte stream
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 */

#include <ctype.h>

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "portfile.h"

#include "buffer.h"

#include "DspTextFrame.h"

#include "exob.h"
#include "mlcompile.h"

#include "meta.h"
#include "states.h"

#if SYS_V7
/*
 * Unfortunately, isxdigit is not defined in the V7 library.
 */
isxdigit (c)
int c;
{
    return ((c >= '0' && c <= '9') ||
	    (c >= 'A' && c <= 'F') ||
	    (c >= 'a' && c <= 'f'));
}
#endif /* SYS_V7 */


/***************************************************************************\
*									    *
* 		    Cray BandAids (brand adhesive bandages)		    *
*									    *
\***************************************************************************/

/* These functions are invoked by macros defined in mlcompile.h.  See the
 * comments in mlcompile.h about misbehaved arithmetic on cast char pointers
 * on the Cray.  BandAid is a trademark of Johnson and Johnson, Inc.
 */

#if MACH_CRAY

char *
_StringAfter (l)
char *l;
{
    return (l + sizeof (struct LinkPrefix));
}

struct LinkPrefix *
_LinkPrefixOf (is)
char *is;
{
    int lsize;

    if (((struct i_statement *)(is))->ophere)
	lsize = sizeof (struct i_statement);
    else
	lsize = ((struct i_remotestr *)(is))->linkoffset;
    is += lsize;
    return ((struct LinkPrefix *) is);
}

struct i_statement *
_IStatementAfter (is, l)
char *is;
struct LinkPrefix *l;
{
    int lsize;

    if (((struct i_statement *)(is))->ophere)
	lsize = sizeof (struct i_herestr) + AlignedObject (l->len);
    else
	lsize = sizeof (struct i_remotestr);
    is += lsize;
    return ((struct i_statement *) is);
}

struct i_statement *
_NextIStatement (pc)
char *pc;
{
    pc += ((struct i_statement *)(pc))->next;
    return ((struct i_statement *) pc);
}

_SetIStatementNext(is)
char *is;
{
    ((I_STATEMENT *) is)->next = pc - is;
}

code_offset
_PtoCO (p)
char *p;
{
    return ( p - code);
}

#endif	/* MACH_CRAY */


/*******************************************************************\
* 								    *
* 			The compiler/lexer guts			    *
* 								    *
\*******************************************************************/

/* This is the lowest-level compiled MLisp code generator.  It translates a
 * stream of MLisp source into a compiled bytestream in a code block.  It is
 * called upon by ExecuteMLispString and ExecuteMLispFile in the next section,
 * via the following "top-level" functions/macros:
 *
 *  SetSrcString
 *  SetSrcFile
 *  NewCodeBlock
 *  FileCodeBlock
 *  CompileCodeBlock
 *  ExecCodeBlock
 *
 * This section is divided into the following subsections:
 *
 *  string/file input stream	supply MLisp source characters from an
 *				in-core string or a from a file
 *
 *  the lexer			tokenize raw source stream
 *
 *  code block management	allocate, fill with code, execute code
 *				from and destroy blocks of compiled code.
 *
 *  i-statement transcription	writes code items (i-statements) generated
 *				by the compiler into the code block.
 *				Performs link-prefix sharing.
 *
 *  the compiler itself		converts tokens from the lexer into code
 *				items, which it passes to the transcriber
 *				which writes them to the code block
 *
 */

/*****************    String/File input stream   *********************
 *
 * This implements the "source" input stream used by yylex to read the MLisp
 * source code.
 *
 * The following macros enable code to get characters from an
 * "input stream", which is either a string or a file, without worrying
 * about which the stream actually is.
 * The calling code declares a struct source which stores the state of the
 * input stream and uses macros to set up the stream as a file or a string,
 * and to get characters from the stream.  The macros accept pointers to
 * these structures.
 * These macros do nothing about opening or closing files.
 * The file pointer argument to SetSrcFile must be an already open file.
 *
 *	SetSrcString	sets up source pointer to read characters from
 *			the given string.  If the length is given as zero,
 *			strlen(string) is used for its length.
 *	SetSrcFile	sets up the source pointer to read from the file
 *			open on the given BufferedFile pointer.
 * 	SrcGetC	    	returns the next character from the string or file,
 *			or EOF if there are no more characters.
 *	SrcUnGetC	puts the given character back into the file or
 *			string so that the next GETC will return that
 *			character.  Returns the character given, or EOF if
 *			already at the beginning of the string or file.
 *			If invoked after EOF has been read by SrcGetC, will
 *			replace the last character in the string with its
 *			argument (this is bogus, but that's the way it is).
 *
 */
struct source {
    int             strflg;	/* TRUE if stream is string, FALSE if file */
    char           *ssp;	/* source string pointer */
    bufpos          slen;	/* length of string */
    bufpos          snc;	/* number of characters read */

    BufferedFile   *sfp;	/* source file pointer */
};

#define SOURCE struct source

#define	SetSrcString( src, s, len )	{ (src)->strflg = TRUE;\
				  (src)->ssp = (s);\
				  (src)->slen = len ? len : strlen(s);\
				  (src)->snc = 0;}

#define	SetSrcFile( src, fp )	{ (src)->strflg = FALSE;\
				  (src)->sfp = (fp);}

#define	SrcGetC(src)	((src)->strflg \
				? (src)->snc >= (src)->slen \
					? EOF \
					: ((src)->snc++, *((src)->ssp)++)\
				: BufGetC ((src)->sfp)\
			)

#define	SrcUnGetC(c, src)	if (!(src)->strflg) \
				    BufUnGetC (c, (src)->sfp); \
				else if ((src)->snc && c != EOF) { \
					(src)->snc--; \
					*--((src)->ssp) = c; \
				}


/*****************   compiled code block management   ********************
 *
 * This subsection contains the "top-level" interface to the compiler/lexer
 * (this first section of this file), which are the only things directly
 * invoked by ExeuteMLispString and ExecuteMLisp (in the second section of
 * this file).
 *
 *  NewCodeBlock
 *  CompileCodeBlock
 *	compile
 *	    dumpcode
 *		HashSlot
 *	    dumpbytes
 *	    FreeCodeBlock
 *  FileCodeBlock
 *  ExecCodeBlock
 */

/* Variables used to pass info into the lexer/compiler
 */
hidden char    *InputFile;	/* The name of the file being compiled */
hidden SOURCE  *src;		/* Compilation input */
hidden int      lineno;		/* The current line within that file */
hidden bufpos   charno;		/* and the current character position */

/* Code block variables
 */
hidden char    *code;		/* buffer into which code is being compiled */
hidden char    *pc;		/* Where next byte is to go in that buffer */
hidden code_offset codesize;	/* number of bytes allocated to that buffer */

/********************* internal code block functions ***************
 *
 * These are used by other things in this section but are not called
 * elsewhere.
 */

/* CodeBlockStart gives the starting address, as char *, of the code block
 * last allocated by NewCodeBlock or FileCodeBlock.
 *
 * NextCodeOffset gives the number of bytes of compiled code that have been
 * written into the block by dumpbytes or dumpcode since the block was created
 * (by NewCodeBlock or FileCodeBlock).  It is also the index within the code
 * block of the next byte to be written by dumpbytes.
 */
#define CodeBlockStart	    code
#define NextCodeOffset	    (code_offset) (pc - code)


/* FreeCodeBlock releases the storage allocated to last block created by
 * NewCodeBlock.  The code in that block is thereafter inaccessible, so do
 * not use this on blocks containing code that must stay around, such as
 * defuns.
 */

#define FreeCodeBlock(cb)	if (cb) DoFree (cb, "FreeCodeBlock")

#define GrowCodeBlock(n, fail, tag) \
	if (pc + (n) >= code + codesize) { \
	    register int    pco = pc - code; \
	    codesize = codesize * 2 + (n); \
	    DoRealloc (code, (char *), codesize, fail, tag); \
	    pc = code + pco; } else


/* dumpbytes appends the block of bytes pointed to by p and of length n
 * (called the source block) to the compiled code storage block.  code
 * points to the start of the compiled code storage block, while pc points
 * to the position in that block where the next byte should be written.  If
 * the compiled code storage block grows larger than the area previously
 * allocated for it (given by codesize), it will be realloc'ed to a larger
 * area.
 *
 * Implicit inputs:
 *   pc		    pointer to next byte to be placed in compiled code
 *   code	    pointer to beginning of block in which compiled code
 *		    is now being stored.  pc points to somewhere in here.
 *   codesize	    size of compiled code storage block.  If the new
 *		    code to be copied causes the block to overflow this
 *		    size, the block will be realloc'ed to be twice its
 *		    present size plus the length of the new code stream
 *		    being copied.
 */
hidden success
dumpbytes (p, n)
register char  *p;		/* pointer to source byte stream */
register unsigned long n;	/* length of source byte stream */
{
    GrowCodeBlock (n, return (FAIL), "dumpbytes");
    while (n--)
	*pc++ = *p++;
    return (SUCCEED);
}



/**************** top-level compiler/lexer interface ***********************
 *
 * These are called by ExecuteMLispString and ExecuteMLispFile, in the next
 * section. 
 */

/* NewCodeBlock allocates a fresh code block into which subsequent calls to
 * dumpcode and dumpbytes will write.  The block will initially be initsize
 * bytes long.  If the block cannot be allocated, the statement given by fail
 * is executed.  The tag is a string that identifies the caller in error
 * messages reporting failure.
 *
 * FileCodeBlock assumes that mofd is open on an MLisp object file, which is
 * positioned at the first byte of compiled object code (i.e., past any magic
 * identification header), and is mofilesize bytes long.  It allocates a new
 * code block and reads the file into it.
 *
 * CompileCodeBlock compiles the code from the current input stream,
 * previously set up in src, into the current code block, previously set up by
 * NewCodeBlock.  Leaves Emacs_Err set if an error occurred while compiling,
 * including running out of memory.
 *
 * ExecCodeBlock executes the code in the currently allocated code block,
 * which must have had code compiled into it via NewCodeBlock/CompileCodeBlock
 * or read in from a file via FileCodeBlock.  If that code did not do any
 * defuns, it then frees the block.  The value returned by the interpreter
 * (ExecCode) is assigned to the lvalue given by the rv parameter.
 */

#if 0 && LOGMALLOC
#   define BeginLog()    { int llog = LogMallocs; LogMallocs = TRUE;
#   define EndLog()	    LogMallocs = llog; }
#else
#   define BeginLog()
#   define EndLog()
#endif

#define NewCodeBlock(initsize, fail, tag)   if (NLINT) { \
	codesize = initsize; \
	DoMalloc (code, (char *), codesize, fail, tag); \
	pc = code; } else

#define CompileCodeBlock(name, ch, line)	if (NLINT) { \
	register int    token; \
	register LinkOffset *p; \
	for (p = LinkHash + LinkHashSize; p > LinkHash;) \
	    *--p = 0; \
	lineno = line; \
	charno = ch - 1; \
	InputFile = name; \
	while ((token = compile (FALSE)) == SUCCEED) continue; \
	if (token == ')') \
	    error2 (Err_cmpl3, lineno); } else

#define FileCodeBlock(mofd, mofilesize, fail, tag)    if (NLINT) { \
	codesize = mofilesize; \
	DoMalloc (code, (char *), codesize, fail, tag); \
	(void) file_read (mofd, code, (bufpos) codesize); \
	pc = code + codesize; } else


int             ExecutedDefun;	/* This is used in lieu of a real garbage
				 * collector for compiled code.
				 * mlprims.c$DefineFunction, which implements
				 * defun, sets this TRUE when it defines a new
				 * function.  If a compiled chunk executes
				 * without doing any defuns, then its space
				 * will be released.  This is so that
				 * execute-mlisp-buffer's can be done more
				 * freely.
				 */

/* We save code and ExecutedDefun because the executed code itself may change
 * them if it causes MLisp code to be compiled.  We needn't restore code
 * because this is the only thing that uses the old value, but we do have to
 * restore ExecutedDefun because we may have been (indirectly) called within
 * an outer instance of ExecCodeBlock.  In other words, code is of interest
 * only to this instance of ExecCodeBlock, whereas ExecutedDefun is also of
 * interest to outer instances.
 */
hidden int
ExecCodeBlock ()
{
    boolean saveED = ExecutedDefun;
    char *savecode = code;
    int rv;

    ExecutedDefun = FALSE;
    FreeResult ();
    rv = ExecCode (code, pc);
    if (!ExecutedDefun) {
	BeginLog ();
	FreeCodeBlock (savecode);
	EndLog ();
    }
    ExecutedDefun = saveED;
    return (rv);
}

/***********************    The lexer   ******************************/

#define	    MAXTOKENLEN	    300	    /* maximum length of string token */

/*
 * Globals shared by yylex, compile
 */
hidden bufpos   ival;		/* The last number parsed. Set by yylex. */
hidden char     sval[MAXTOKENLEN];	/* The last string token parsed by
					 * yylex
					 */


/* yylex parses a single lexeme from the input stream given by src.
 *
 * Returns one of the following integer values:
 *
 *	EOF	    if reached end of source stream
 *
 *	STRING	    if token was a quoted string constant
 *			<quoted string constant> :== "<string>"
 *			<string> :== <null>
 *				   | <char constant><string>
 *		    The string will be returned, zero terminated, in sval.
 *		    A newline cannot occur within string constants
 *		    unless preceded by \ to quote it.
 *		    The character used to quote the string may be placed
 *		    inside the string by using two of them.
 *
 *	NUMBER	    if token was number.  Interpreted number will be in ival.
 *		      <number>		:==  [-]<digit string>
 *					  |  '<char constant>'
 *					  |  '^<char constant>'
 *		      <digit string> 	:==  0<octal digit string>
 *					  |  0x<hex digit string>
 *		      <char constant>	:==  <ascii char>
 *					  |  \<octal digit string>
 *					  |  \^<ascii char>
 *					  |  \\  |  \n  |  \t  |  \b |
 *					     \r  |  \e  |  \m
 *
 *		    The \^c notation denotes the control character ^c
 *		       (c & 0x1f).
 *		    '\m' is the current meta-prefix character.
 *		    '\e' is ascii escape (ESC).
 *		    A number cannot follow an open paren '('.
 *		    No whitespace can separate the negative sign from
 *		    the digit string.  A negative sign by itself is
 *		    taken as zero.
 *		    The '^<char constant>' form evaluates to the controlified
 *		    <char constant>.
 *
 *	'('	    if token was open paren
 *	')'	    if token was close paren
 *
 *	WORD	    if token was none of the above, assume it is a word.
 *		    A word is taken to be a sequence of non-whitespace
 *		    characters up to the next whitespace, comment, open or
 *		    close paren, or end-of-file.  The word will be
 *		    returned in sval.
 *	
 * Implicit inputs:
 *	src	    Source pointer structure of MLisp source code.
 *		    Must have been previously initialized with SetSrcString
 *		    or SetSrcFile.
 *
 * Errors:
 *	newline in string constant
 *	string constant too long
 *
 * Implicit outputs:
 *	Emacs_Err
 *	sval	    string constants,  words
 *	ival	    interpreted integer value
 *
 * Modified to accept 0xnnn for hex.  Also, a negative
 * number may have any base. (friedl at kentvax)
 */
#define		NUMBER		0
#define 	STRING 		1
#define 	WORD 		2

#define GETC(s)	    	(charno++, SrcGetC(s))
#define UNGETC(c, s)	if (NLINT) {charno--; SrcUnGetC(c, s);} else

hidden char     lastc;	    /* First character of last non-NUMBER token.
			     * Guaranteed to start off as zero.  Used only by
			     * yylex.
			     */

hidden int
yylex ()
{
    register SOURCE *f = src;
    register int    c;

top:
    while (isspace (c = GETC (f)))	/* skip leading whitespace */
	if (EndsTextLine (c))
	    lineno++;
    if (c < 0)			/* return EOF if we reached */
	return (EOF);		/* end of source stream */
/*
 * The first character to be parsed is in c.
 * First, see if token is a number.  Assume it is not if the last token
 * parsed was an '('.  (This allows function names to start with numerals.)
 */
    if ((isdigit (c) || c == '-') && lastc != '(') {
	register bufpos y = 0;
	register int    base;
	register int    neg = 0;

/*
 * first see if there is a minus sign.  If so, then mark
 * the negative sign.  Then look at the next character.
 * If it is not a digit, then push it back and return
 * the number zero.
 */
	if (c == '-') {
	    neg++;
	    c = GETC (f);
	    if (!isdigit (c)) {
		ival = 0;
		UNGETC (c, f);
		return (NUMBER);
	    }
	}
/*
 * By now we have determined the sign, so now look to see if we
 * have octal or hex.  If the character after the zero is an 'X'
 * (either case), it's hex, so crunch on it specially.
 */
	if (c == '0') {		/* octal or hex */
	    if (c = GETC (f), c == 'x' || c == 'X') {	/* hex? */
		y = 0;
		while (c = GETC (f), isxdigit (c))
		    y = (y * 16) + (
				    isdigit (c) ? (c - '0') :
				    islower (c) ? ((c - 'a') + 10) :
				    ((c - 'A') + 10));
		ival = neg ? -y : y;
		UNGETC (c, f);
		return (NUMBER);
	    } else if (!isdigit (c)) {	/* just a zero? */
		ival = 0;
		UNGETC (c, f);
		return (NUMBER);
	    } else		/* must be octal */
		base = 8;
	} else			/* must be decimal */
	    base = 10;
	do {
	    y = y * base + c - '0';
	} while (isdigit (c = GETC (f)));
	ival = neg ? -y : y;
	UNGETC (c, f);
	return (NUMBER);
    }				/* token is number */
    /* See if token is string. */
    lastc = c;
    if (c == '\'' || c == '"') {
	register char   quote = c;
	register char  *p = sval;
#if KANJI
	register int	kstate = FALSE;
#endif

	while ((c = GETC (f)) != EOF) {
	    if (EndsTextLine (c))
		break;
	    if (p >= sval + sizeof (sval) - 10) {
		error2 (Err_strcontoolong, lineno);
		p = sval;
	    }
	    /* doubled quote char => one quote char in the string */
	    if (c == quote && (c = GETC (f)) != quote) {
		UNGETC (c, f);
		c = quote;
		break;		/* this was ending quote */
	    }
#if KANJI
	    if (kstate) {
		*p++ = c;
		kstate = FALSE;
		continue;
	    } else
		kstate = IsKanji (c);
#endif /* KANJI */
	    if (c == '\\') {	/* process escape sequence */
		switch (c = GETC (f)) {
		default:
		    if (isdigit (c)) {
			register int   nc;
			register int    n = 2;

			c = c - '0';
			while (isdigit (nc = GETC (f)) && --n >= 0)
			    c = c * 8 + (nc - '0');
			UNGETC (nc, f);
		    }
		    *p++ = c;
		    break;

		case 'n':
		    *p++ = '\n';
		    break;

		case 't':
		    *p++ = '\t';
		    break;

		case '\n':
		    lineno++;
		    break;

		case 'b':
		    *p++ = '\b';
		    break;

		case 'r':
		    *p++ = '\r';
		    break;

		case 'e':
		    *p++ = '\033';
		    break;

		case '^':
		    {
			char            ck = GETC (f);

			*p++ = (ck == '?') ? 0x7f : ck & 0x1f;
		    }
		    break;
#if    NEW_META
		case 'm':	/* friedl at kentvax */
		    *p++ = KBDmetaPrefixChar;
		    break;
#endif
		}		/* switch */
	    }
	     /* process escape sequence */ 
	    else
		*p++ = c;	/* otherwise copy the character */
	}			/* while */
	ival = p - sval;
	*p++ = 0;		/* terminate the string in sval */
	if (EndsTextLine (c)) {
	    error2 (Err_newlineincon, lineno);
	    lineno++;
	    return (FAIL);
	}
/*
 * If the string was enclosed in single-quotes, return its first character
 * as an integer.  If the first character is a '^' and there is more than one
 * character in the string, return the controlified second character.
 */
	if (quote == '\'') {
	    if (sval[0] == '^' && ival >= 2)
		ival = sval[1] == '?' ? DEL : sval[1] & 037;
	    else
		ival = CharMask (sval[0]);
	    return (NUMBER);
	}
	return (STRING);
    }				/* process string constant */
    /* If token is a comment, skip to the end of line (or end of file,
     * whichever comes first) and call yylex recursively to parse the next
     * token.  Presumably this implies that a file with enough consecutive
     * comments will grow the stack until it overflows.
     */
    if (c == ';') {
	while ((c = GETC (f)) != EOF && !EndsTextLine (c))
	    continue;
	lineno++;
	goto top;
    } else
/*
 * The token was not a number and not a quoted string.  The first unparsed
 * character is still in c.
 */
    {
	register char  *p = sval;

	if (c == '(' || c == ')')	/* return '(' or ')' */
	    return (c);

/*
 * Since the token is none of the above, assume it is a word.
 * Read the next sequence of nonblank characters (up to the next
 * comment, '(', ')', or end of file) into sval and return WORD.
 * The word will be truncated to ten less than the size of sval.
 */
	*p++ = c;
	while (!isspace (c = GETC (f)) && c != ')'
	       && c != '(' && c != ';' && c != EOF
	       && p < sval + sizeof (sval) - 10)
	    *p++ = c;
	ival = p - sval;
	*p++ = 0;
	UNGETC (c, f);
	return (WORD);
    }
}				/* yylex */


/******   i-statement transcription and LinkPrefix optimization   *********
 *
 * This section actually writes bytes into the code block.  It is called
 * upon by the compiler as it generates code items to transcribe the items
 * into the code block.  It performs linkprefix optimization, wherein
 * strings (linkprefixes) associated with code items are shared whenever
 * possible.  This is done by using a hash table to keep track of
 * linkprefixes that have already been written and by re-using those that
 * can be reached by relative pointers.
 *
 * HashSlot
 * dumpcode
 * dumpbytes
 *
 * Variables common to HashSlot, dumpcode, CompileCodeBlock
 */
hidden LinkOffset   *LinkHash;	/* Hash table of pointers to linkprefixes */
hidden int      LinkHashSize;	/* present size of link hash table */
hidden int      LinkHashLimit;
hidden int      LinkHashUsed;

/* HashSlot
 *
 * This is used by dumpcode to keep track of linkprefixes that have already
 * been generated.  Accepts a pointer to a string.  Returns a pointer to
 * the slot in the hash table (LinkHash) that was assigned to the string,
 * or a pointer to an empty slot if there was no entry for the string.  The
 * hash slot contains the offset of the linkprefix within the code block
 * (pointed to by code).
 *
 * The hash value is computed from the contents of the string to
 * yield an pointer into the hash table.  The table is searched
 * from that slot downward (wrapping around from bottom to top).
 * For each slot, the string following the linkprefix is compared to
 * the given string.  If the string matches, a pointer to that slot is
 * returned.  The search stops when the first empty slot is
 * found, and that slot is returned.
 *
 * Returns:	Pointer to hash slot for string.
 *		If slot is empty (zero), the string was not already in the
 *		table and the slot can be filled in.
 */
hidden LinkOffset *
HashSlot (s, len)
register char  *s;
register int    len;
{
    register LinkOffset *p;
    {
	register char  *hp = s;
	register int    hash = 0;
	register int    hlen = len;

	while (--hlen >= 0)
	    hash = hash * 31 + *hp++;
	hash %= LinkHashSize;
	if (hash < 0)
	    hash += LinkHashSize;
	p = LinkHash + hash;
    }
    while (*p) {
	register char  *l = COtoP (*p);

	if (((struct LinkPrefix *) l)->len == len) {
	    l += sizeof (struct LinkPrefix);
	    if (*l == *s && bcmp (l, s, len) == SAME)
		break;
	}
	p--;
	if (p < LinkHash)
	    p = LinkHash + LinkHashSize - 1;
    }
#define DONTSHARELINKPFX (SYS_XNX86 || MACH_CRAY)   /* for debugging */

#if DONTSHARELINKPFX
if (p < LinkHash || p >= LinkHash + LinkHashSize) {
    char rpt[150];
    LinkOffset *upper = LinkHash+LinkHashSize-1;
    Sprintf (rpt, "HashSlot out of bounds: %lx not within %lx, %lx\r\n",
	     (long) p, (long) LinkHash, (long) upper);
    ReportException (rpt);
}
{
    static LinkOffset fake;

    fake = 0;
    p = &fake;		/* fake it so the linkprefix is never reused */
}
#endif
    return (p);
}


/* dumpcode is called by the compiler to transcribe all i-statements that
 * have associated linkprefixes (i.e., strings):  op_call, op_string, and
 * op_word, but not op_number.  It writes the given code item (i-statement)
 * to the output bytestream (i.e., the code block) followed by its
 * linkprefix if it is a new linkprefix.  Grows the link hash table if
 * necessary.  If there is no linkprefix for the given name (tag), creates
 * an entry for it.  If there is one, uses the linkprefix already in the
 * code stream.
 *
 * Implicit inputs/outputs:
 *	LinkHash	link hash table
 *	LinkHashSize	number of available slots in the link hash table
 *	LinkHashUsed	number of link hash slots currently being used
 *	LinkHashLimit	Maximum number of used hash slots allowed
 *			before hash table will be grown.  Set to 1/3
 *			the size of the link hash table (LinkHashSize).
 *
 */
hidden success
dumpcode (op, tag, len)
int             op;
char           *tag;
int	        len;
{
    register LinkOffset *p;
    register long linkoffset;

    if (LinkHashSize == 0) {
	if (LinkHash)
	    DoFree ((char *) LinkHash, "dumpcode");
	LinkHashSize = 200;
	LinkHashLimit = LinkHashSize / 3;
	DoMalloc (LinkHash, (LinkOffset *), LinkHashSize * sizeof (*LinkHash),
		  return (FAIL), "dumpcode:1");
	for (p = LinkHash + LinkHashSize; p > LinkHash;)
	    *--p = 0;
    } else if (LinkHashUsed >= LinkHashLimit) {
	/* Grow the hash table to a new area, fill it with zeros, and
	 * recompute it.  (We can't just realloc the area because the hash
	 * function depends on the value of LinkHashSize, which is now
	 * different.)
	 */
	register LinkOffset	*oldLH;
	int		 oldLHS = LinkHashSize;

	oldLH = LinkHash;
	LinkHashSize = LinkHashSize * 2;
	LinkHashLimit = LinkHashSize / 3;
	DoMalloc (LinkHash, (LinkOffset *), LinkHashSize * sizeof (*LinkHash),
		  return (FAIL), "dumpcode:2");
	for (p = LinkHash + LinkHashSize; p > LinkHash;)
	    *--p = 0;
	for (p = oldLH + oldLHS; p > oldLH;)
	    if (*--p) {
#if SYS_XNX86 || MACH_MASSCOMP || MACH_CRAY
	    	register struct LinkPrefix *lp;
		register int	taglen;
		LinkOffset	*lo;

		lp = (struct LinkPrefix *) COtoP (*p);
		taglen = lp->len;
		lo = HashSlot (StringAfter (lp), taglen);
		*lo = *p;
#else
		*HashSlot (COtoP (*p) + sizeof (struct LinkPrefix),
		    (int) (((struct LinkPrefix *) (COtoP (*p)))->len)) = *p;
#endif
	    }
	DoFree ((char *) oldLH, "dumpcode");
    }
    /* Hash the given tag into the table.  If it is not already there, add it.
     */
    p = HashSlot (tag, len);

    /* Dump the i-statement, followed by the link prefix if it is new or the
     * previously compiled one is unreachable (i.e., outside the range that
     * can be specified by a LinkOffset).
     */

#   define IsReachable(o)	    (o >= MINSHORT && o <= MAXSHORT)

#if !DONTSHARELINKPFX
    if (*p)
	linkoffset = *p - NextCodeOffset;
    else
	LinkHashUsed++;		/* we'll be creating a new one */
#endif

    if (*p && IsReachable (linkoffset)) {
	I_REMOTESTR     i;

	/* Use the linkprefix that already exists for the name, and dump only
	 * the i-statement into the code block.
	 */
	i.i_s.op	= op;
	i.i_s.next	= 0;		/* filled in by compile */
	i.i_s.ophere	= FALSE;	/* use a remotestr */
	i.linkoffset	= linkoffset;	/* always short (IsReachable) */
	if (dumpbytes ((char *) &i, (unsigned long) sizeof (i)) != SUCCEED)
	    return (FAIL);
    } else {
	I_HERESTR       i;
	register int n;
	static char pad[64];	/* initialized to zeros */

	/* There is no linkprefix for this name already, or the existing one
	 * is unreachable.  Set one up and put a pointer to it in the hash
	 * slot.  Dump the i-statement followed by the new linkprefix into the
	 * code block.
	 */

	*p = PtoCO ( &((I_HERESTR *) pc)->link );

	i.i_s.op	= op;
	i.i_s.next	= 0;	    /* filled in by compile */
	i.i_s.ophere	= TRUE;
	i.link.func	= NULLFUNC;
	i.link.blink	= NULLEXOB;
	i.link.vlink	= NULLVARNAME;
	i.link.len	= strlen (tag);
	if (dumpbytes ((char *) &i, (unsigned long) sizeof (i)) != SUCCEED)
	    return (FAIL);
	if (dumpbytes (tag, (unsigned long) (i.link.len + 1)) != SUCCEED)
	    return (FAIL);
	if (n = AlignObject (pc))
	    if (dumpbytes (pad, (unsigned long) n) != SUCCEED)
		return (FAIL);
    }
    return (SUCCEED);
}				/* dumpcode */
#undef IsReachable


/********************	 The compiler itself ****************************/


/* compile compiles a single expression starting at the current
 * position in the input stream.  It may call itself recursively.
 *
 * Inputs:
 *   CompilingDefunBody	If TRUE, prevents debugging information from being
 *			placed into the MLisp object stream for the very
 *			next function-call token, even if DebugMLisp is TRUE.
 *
 * Implicit inputs:
 *   implicit inputs used by yylex()	(c.f.)
 *   InputFile		contains name of file being compiled.
 *   DebugMLisp		If TRUE, causes MLisp debugging information to
 *			be placed in the MLisp object stream.  This
 *			trace info is an op_debugtrace and consists of the
 *			name of the MLisp source file defining the statement
 *			and the character position within that file where the
 *			statement is.
 *
 * Returns:
 *   SUCCEED    if successful
 *   FAIL	if error occurred (while parsing, or out of memory).
 *   ')'	if the last token parsed was a ')'
 */

SysIntVar       DebugMLisp;	/* True if compiled MLisp objects should
				   include debugging info. */


#define FUNCTAGS FALSE

#if FUNCTAGS
#   define CompileDebugging    (DebugMLisp || CompilingDefunBody)
#else
#   define CompileDebugging    (DebugMLisp && !CompilingDefunBody)
#endif

/*VARARGS*/
hidden int
compile (CompilingDefunBody)
boolean CompilingDefunBody;	/* TRUE if compiling body of defun */
{
    register code_offset start = NextCodeOffset; /* offset into code block
						  * that the pc started out in
						  * this invocation of compile
						  */
    register int    token;

    if (Emacs_Err)		/* return FAIL if error occurred */
	return (FAIL);
    switch (token = yylex ()) {	/* parse the next token from input */
    default:
	return (token);		/* either ')' or FAIL */

    case NUMBER:
	/* ophere is meaningless for integers, and is ignored by the
	 * interpreter, but we force it to zero to avoid differences between
	 * code blocks that would be the same except for random values in this
	 * field.
	 */
	{
	    I_NUMBER        n;

	    n.val	    = ival;
	    n.i_s.op	    = op_number;
	    n.i_s.ophere    = 0;
	    if (dumpbytes ((char *) &n, (unsigned long) sizeof (n)) != SUCCEED)
		return (FAIL);
	}
	break;

    case STRING:
	/* If dumpcode runs out of memory it will set Emacs_Err, so we will
	 * return FAIL when we break out of the switch
	 */
	(void) dumpcode (op_string, sval, (int) ival);
	break;

    case WORD:
	/* If dumpcode runs out of memory it will set Emacs_Err, so we will
	 * return FAIL when we break out of the switch
	 */
	(void) dumpcode (op_word, sval, (int) ival);
	break;

    case '(':				    /* function call */
	{
	    register code_offset start2;    /* If debugging is on, points at
					     * the function call i-statement,
					     * which is preceded by a
					     * debugtrace and followed by the
					     * character position as an
					     * i-number.
					     */
	    I_NUMBER        n;

	    if (CompileDebugging) {
		n.val = charno;
		n.i_s.next = sizeof (n);
		n.i_s.op = op_number;
		if (dumpcode (op_debugtrace, InputFile, strlen (InputFile)) != SUCCEED)
		    return (FAIL);
		start2 = NextCodeOffset;
	    }
	    if (yylex () != WORD) {
		error2 (Err_cmpl1, lineno);
		return (FAIL);
	    }

	    if (dumpcode (op_call, sval, (int) ival) != SUCCEED)
		return (FAIL);
	    {
		register boolean IsDefun = (strcmp (sval, "defun") == SAME);

		while ((token = compile (IsDefun)) == SUCCEED)
		    continue;
	    }
	    if (Emacs_Err)
		return (FAIL);
	    if (CompileDebugging) {
		SetIStatementNext (COtoP (start2));
		if (dumpbytes ((char *) &n, (unsigned long) sizeof (n)) != SUCCEED)
		    return (FAIL);
	    }
	    if (token != ')')
		error2 (Err_cmpl2, lineno);
	}			/* case '(' (function call) */
	break;
    }				/* switch (token) */
    if (Emacs_Err)
	return (FAIL);
    
    SetIStatementNext (COtoP (start));
    return (SUCCEED);
}				/* compile */




/***********************************************************************\
* 								        *
* 		Compile and execute strings and files		        *
* 								        *
\***********************************************************************/

/* ExecuteMLispString
 * ExecuteMLispFile
 */

/* ExecuteMLispString executes the string pointed to by str, len characters
 * long.  Statements in the compiled block will be tagged with the "file" name
 * given by name.  The first statement is assumed to start at character charpos
 * in the source file.
 *
 * Returns:	0	if error still extant when this function entered
 *			if error occurred during execution of string
 *			if given string is null.
 *		value returned by ExecCode resulting from execution
 *		of the string
 */
visible int
ExecuteMLispString (str, len, name, charpos)
register char  *str;
bufpos          len;
char	       *name;
bufpos		charpos;
{
    SOURCE          strbuf;
    int             rv = 0;

    if (STRNULL (str) || Emacs_Err)
	return (0);

    /* Allocate the code block where the compiled byte stream will be dumped.
     * Set up the compiler source stream to be the string given, and compile
     * the block.  Tag the statements with the "file" name and starting source
     * file character position we were given as args.  (The latter information
     * is used by the MLisp debugger.
     */
    BeginLog ();
    NewCodeBlock (100, return (0), "ExecuteMLispString");
    EndLog ();
    
    src = &strbuf;
    SetSrcString (src, str, len);
    CompileCodeBlock (name, charpos, 1);    /* args are name, char, line */
    if (!Emacs_Err)
	rv = ExecCodeBlock ();
    return (rv);
}



/* ExecuteMLispFile executes the contents of the given file as a sequence of
 * MLisp expressions.  If the given filename has no .ml extension, one will be
 * added.  If the name is longer than the maximum allowed pathname length
 * (PATHLEN), the name will be truncated so that the name plus extension fits
 * within the maximum size.
 * 
 * If DebugMLisp is off, then ExecuteMLispFile looks for a <name>.mo file,
 * where <name> is the given filename without a .ml extension.  The .mo
 * file is assumed to have been created by a previous invocation of
 * ExecuteMLispFile.  If the .ml file has been modified since the .mo file
 * was created, the .ml file will be compiled.  If DebugMLisp is off, then
 * the compiled byte stream will be written into a new <name>.mo file.
 * The compiled code is then executed.
 *
 * The compiled code is stored in an area that is malloc'ed.  If the code
 * did not do any defuns, then that area is free'ed after the code is
 * executed.
 *
 *    Returns:	FAIL	    if null file name given, or file could not be
 *			    found, or execution of code raised an error, or
 *			    execution of code returned FAIL (strictly, the
 *			    latter indicates that Emacs should exit, but
 *			    not all callers of ExecuteMLispFile interpret
 *			    it that way)
 *
 *		SUCCEED	    if file was found and execution of the code
 *			    returned SUCCEED and no errors occurred while
 *			    executing it.
 *
 *		n > 0	    A positive number is the error code of the
 *			    error that occurred while executing the code
 *			    (see messages.h).
 *
 * Implicit inputs:
 *   DebugMLisp	    If TRUE the .mo file will be ignored, so the .ml file will
 *		    always be recompiled and no new .mo file will be created.
 * Implicit outputs:
 *   .mo file	If DebugMLisp is off, and no .mo file newer than the .ml file
 *		already exists, a new .mo file will be created containing the
 *		MLisp byte stream compiled from the .ml	file.
 *   code,pc	are modified by this function.  Note that ExecutedDefun
 *		is preserved, however.
 * 
 * If MissingOK is TRUE, then a missing filename will not raise an error
 */

/* Return TRUE if given file is MLisp object.
 *	fd	fildes of alleged MLisp object, rewound to beginning
 * If the file turns out  to be an MLisp object file, leaves fd positioned
 * past the magic structure.
 */
visible int
IsMLObject (fd, size)
int             fd;
long		size;
{
    MLObjHeader     MagicBuf;

    if (size < sizeof (MLObjHeader))
	return (FALSE);
    (void) file_read (fd, (char *) &MagicBuf, (bufpos) sizeof (MagicBuf));
    if (!IsMLMagic (MagicBuf))
	return (FALSE);
    return (TRUE);
}

#if 0
/* Convert the given mlisp source filename (".ml"), in place, to the
   corresponding mlisp object file name (".mo"). */

#define MLtoMOname(fn)  MXname (fn, 'o')

hidden
MXname (filename, sufchar)
register char *filename;
int sufchar;
{
    register char  *sp;
    register int len;

	filename = file_leaf_name (filename);
    len = strlen (filename);
    if (strcmp (".ml", filename + len - 3) != SAME) {
	Strcpy (filename + len, ".ml");
	len += 3;
    }
    if (len > PATHLEN) {
	Strcpy (filename + PATHLEN - 3, ".ml");
	len = PATHLEN;
    }
    filename[len - 1] = sufchar;
}
#endif


/* IsMLname is TRUE if the given name ends with .ml.
 * IsMOname is TRUE if the given name ends with .mo.
 * MLname gives the file a .ml suffix, if necessary.
 * MOname gives the file a .mo suffix, if necessary.
 */
#define IsMLname(fn)	(strlen (fn) >= 3 \
			    && strcmp (".ml", fn + strlen(fn) - 3) == SAME)
#define IsMOname(fn)	(strlen (fn) >= 3 \
			    && strcmp (".mo", fn + strlen(fn) - 3) == SAME)

hidden
MLname (s, d)
register char *s, *d;
{
    Strncpy (d, s, PATHLEN);
    d[PATHLEN] = '\0';

    if (IsMLname (d))
	return;

    if (IsMOname (d)) {
	d[strlen (d) - 1] = 'l';
	return;
    }
}
hidden
MOname (s, d)
register char *s, *d;
{
    Strncpy (d, s, PATHLEN);
    d[PATHLEN] = '\0';

    if (IsMOname (d))
	return;

    if (IsMLname (d)) {
	d[strlen (d) - 1] = 'o';
	return;
    }
    Strcat (d, ".mo");
}

#define UseMOfile   !DebugMLisp	    /* must be TRUE to use existing .mo file */
#define WriteMOfile !DebugMLisp	    /* must be TRUE to write new .mo file */

/*#define DEBUGLOG TRUE		    /* uncomment to enable debugging */
#include "debuglog.h"


/* LoadML compiles and executes the given MLisp source file.  The compiled
 * compiled binary code is written to the file given by mofn.  The status
 * returned by the execution of the code is left in the int pointed to by rvp.
 * Upon return, Emacs_Err will be set if an error occurred while compiling or
 * executing.  No error is raised if the compiled binary file (mofn) could not
 * be written, as long as the source file (mlfn) otherwise yielded no error.
 *
 * Returns: SUCCEED	if the file was successfully compiled and executed
 *	    FAIL	if the file could not be read
 */
hidden success
LoadML (mlfn, mofn, exec, rvp)
char   *mlfn, *mofn;
boolean exec;
int    *rvp;
{
    BufferedFile    *mlfp;

    DEBUG2 ("trying to open %s\n", mlfn);
    mlfp = BufOpen (mlfn, "r");

    Emacs_Err = FALSE;
    if (mlfp == NULLFILE)
	return (FAIL);
    DEBUG2 ("compiling %s\n", mlfn);
    BeginLog ();
    NewCodeBlock (1000, return (FAIL), "ExecuteMLispFile:pc");
    EndLog ();
    {
	SOURCE          fsrc;

	src = &fsrc;
	SetSrcFile (src, mlfp);
	CompileCodeBlock (mlfn, 1, 1);   /* args are name, char, line */
	(void) BufClose (mlfp);
    }
    /* Write the compiled code block to the .mo file, if possible.
     */
    if (WriteMOfile && !Emacs_Err) {
	fileperms perm;
	int mofd;

	setperm (perm, PublicPerms);
	mofd = file_create (mofn, &perm);
	if (mofd >= 0) {
	    MLObjHeader Magic = EmacsMagic;

	    DEBUG2 ("  creating %s\n", mofn);
	    /* note we ignore write errors here */
	    (void) file_write (mofd, (char *) &Magic, (bufpos) sizeof (Magic));
	    (void) file_write (mofd, CodeBlockStart, (bufpos) NextCodeOffset);
	    file_close (mofd);
	} else {
	    /* couldn't write compiled .mo -- warn */
	    DEBUG2 ("  couldn't write %s\n", mofn);
	}
    } else {
	DEBUG3 ("  %s, not writing %s\n", 
		WriteMOfile ? "compilation error"
			    : ".mo generation disabled", mofn);
    }
    if (exec && !Emacs_Err)
	*rvp = ExecCodeBlock ();

    return (SUCCEED);
}

/* LoadMO loads and executes the given MLisp object file, which had been
 * previously compiled from an MLisp source file by LoadML.  The status
 * returned by the execution of the code is left in the int pointed to by rvp.
 * Upon return, Emacs_Err will be set if an error occurred while executing.
 *
 * Returns: SUCCEED	if the file was successfully executed
 *	    FAIL	if the file could not be read or was not an MLisp
 *			object file
 */
hidden success
LoadMO (mofn, mofilesize, rvp)
char    *mofn;
long	mofilesize;
int    *rvp;
{
    int	mofd = file_open (mofn, O_RDONLY);

    if (mofd == FAIL)
	return (FAIL);
    if (!IsMLObject (mofd, mofilesize)) {
	file_close (mofd);
	return (FAIL);
    }
    DEBUG2 ("loading %s\n", mofn);
    /* IsMLObject will have positioned the file past the magic number */
    mofilesize -= sizeof (MLObjHeader);
    BeginLog ();
    FileCodeBlock (mofd, mofilesize, return (0), "ExecuteMLispFile");
    EndLog ();
    file_close (mofd);
    *rvp = ExecCodeBlock ();
    return (SUCCEED);
}



visible success
ExecuteMLispFile (givenfn, MissingOK, ForceLoad)
register char  *givenfn;	/* filename as specified by the user */
boolean         MissingOK;	/* don't complain if library not found */
boolean		ForceLoad;	/* load it even if we already have */
{
    char	    mlfn[PATHLEN + 1];
    char	    mofn[PATHLEN + 1];
    success         rv = FAIL /*SUCCEED*/;
    boolean	    mogiven;	    /* TRUE if given .mo name explicitly */
/*  boolean	    mowritable;	    /* TRUE if .mo exists and is writable */
    long	    mofilesize;	    /* number of bytes in .mo file */
    time_t          mlmodtime = 0;  /* last write time of .ml file,0 if none */
    time_t          momodtime = 0;  /* last write time of .mo file,0 if none */

    char	   *libname = NULL; /* name of library file actually used */
    time_t	    libmodtime;	    /* modtime of library file actually used */
    boolean	    usedmo = FALSE; /* TRUE if we loaded precompiled .mo */
    extern char	   *findlibfile (); /* finds file in path */

    if (STRNULL (givenfn) || Emacs_Err) {
	return (FAIL);
    }
    mogiven = IsMOname (givenfn);   /* TRUE if we were given .mo explicitly */

    /* We could go ahead and try to find the .ml file even if mogiven is TRUE.
     * We could then detect when a .mo file is being forcefully loaded (by
     * explicitly giving its .mo form) even if the .ml file is newer.  If we
     * don't, though, we can guarantee that explicitly specifying .mo names
     * will be slightly faster than using the .ml form.
     */
    if (mogiven) {
	/* We were explicitly told to load the .mo file.  We assume that the
	 * corresponding mlisp source file has a .ml extension, but this may
	 * not be true (e.g.  .emacs_pro).
	 */
	MLname (givenfn, mlfn);	    /* save its .ml form in mlfn */
    } else {
	/* The given name is not explicitly a .mo file.  Look for the file in
	 * library search path.  If not found, tack ".ml" onto the given name
	 * and look for that confection.
	 */
	boolean mlexists = findlibfile (givenfn, mlfn) != NULL;

	if (!mlexists) {
	    char buf[PATHLEN+1];

	    Strcpy (buf, givenfn);
	    Strcat (buf, ".ml");
	    mlexists = findlibfile (buf, mlfn) != NULL;
	}
	if (mlexists) {
	    file_clear_cache ();
	    mlmodtime = file_modtime (mlfn);
	}
    }

    /* If we are to consider .mo files (i.e., if we're not compiling debugging
     * information), set up the name of the .mo file that corresponds to the
     * name we were given.  If we were to set up the name always (i.e., even
     * if debugging were on), then we could load pre-compiled .mo files, which
     * have no debugging information.  This would allow us to explicitly load
     * a .mo file if we don't want to single-step it, even while debugging is
     * on.
     */
    if (UseMOfile) {
	boolean	    moexists;
	char	    tmofn[PATHLEN + 1];

	/* If the ml file exists, look for the mo file in the same directory
	 * as the ml file.  Otherwise, use the .mo form of the name actually
	 * given.
	 */
	if (mlmodtime != 0)
	    MOname (mlfn, tmofn);
	else
	    MOname (givenfn, tmofn);
	moexists = findlibfile (tmofn, mofn) != NULL;

	if (moexists) {
	    /* mo file exists, and we should consider it. */
	    file_clear_cache ();
	    momodtime = file_modtime (mofn);
/*	    mowritable = file_writable (mofn);*/
	    mofilesize = file_size (mofn);
	} else {
	    /* the mo file does not already exist.  We set the name here so
	     * that the mo file will be in the same directory as the ml file,
	     * when we create the mo later on.
	     */
	    Strcpy (mofn, tmofn);
	}
    }

    /* now mlfn has .ml name, mofn has .mo name, mogiven is TRUE if we were
     * explicitly given a .mo name.  momodtime gives the last modification
     * date of .mo file, or zero if it doesn't exist or should not be
     * considered; similarly, mlmodtime gives the last modification date of
     * the .ml file.
     */
    Sprintf (Msg_buf, "Loading library %s ...", mlfn);
    status_message (2, Msg_buf);

    /* Try opening the .mo file if it exists and is newer than the .ml.  If we
     * can't open the .mo file, or it turns out to be unusable (e.g., it's not
     * really a .mo file), leave usedmo set to FALSE.  Otherwise, load the
     * file into memory and execute it.
     */
    if (momodtime > mlmodtime) {
	if (!ForceLoad && LibLoaded (mofn, momodtime))
	    usedmo = TRUE;
	else if (LoadMO (mofn, mofilesize, &rv) == SUCCEED) {
	    libname	= mofn;
	    libmodtime	= momodtime;
	    usedmo	= TRUE;
	}
    }
    if (!usedmo) {
	/* .mo doesn't exist, or we couldn't open it or it was unusable. */
	if (UseMOfile && mogiven) {
	    /* we were explicitly asked for .mo, so it's an error */
	    if (!MissingOK)
		file_error (mofn, "couldn't read");
	} else if (ForceLoad || !LibLoaded (mlfn, mlmodtime)) {
	    /* We can get away without the .mo file.  If we can open the .ml
	     * file, compile it and write the .mo file.
	     */
	    if (LoadML (mlfn, mofn, TRUE, &rv) == SUCCEED) {
		libname		= mlfn;
		libmodtime	= mlmodtime;
	    } else {
		if (!MissingOK)
		    file_error (mlfn, "couldn't read");
	    }
	}
    }

    STATE_AND_DISPLAY (STATE_NORMAL);	/* {8} */

    if (libname) {
	if (Emacs_Err) {
	    ReportError ("Error executing %s\n", libname);
	    errorstr2 ("Error executing %s\n", libname);
	} else
	    (void) RecordLibInfo (libname, libmodtime);
    }

    return (rv /*| Emacs_Err*/);
}				/* ExecuteMLispFile */



/***********************************************************************\
* 								        *
* 		User-callable (MLisp-accessible) functions	        *
* 								        *
\***********************************************************************/

/* ExecuteMLispLine
 * ExecuteMLispBuffer
 * Load
 */

/* execute-mlisp-string is a wired function that executes a given string as an
 * MLisp expression.  Reads the string, calls ExecuteMLispString to execute
 * it, and prints the result in the minibuffer.  The result is printed as
 *
 *	<given mlisp string> => <returned MLisp value>
 *
 * <given mlisp string> is the argument string, and may be truncated so
 * that the entire returned value will be visible in the minibuffer.
 *
 * Returns 0 always, indicating success.  Error may still be raised by
 * ExecuteMLispString as it executes the argument string.
 */
hidden WiredFunction
WExecuteMLispString ()
{
    register char      *func;
    register char      *p;
    bufpos		len;
    int			rv;

    if ((func = GetCStr (&len, ": execute-mlisp-string ")) == NULL)
	return (0);

    rv = ExecuteMLispString (func, (bufpos) len, "", (bufpos) 1);

    if (interactive && !ResultIsVoid) {
	p = (len >= (MAXDSPLINELEN / 4) ? Msg_longmlret : Msg_mlret);
	Sprintf (Msg_buf, p, func);
	message (FALSE, Msg_buf);
	PrintResult ();
    }
    return (rv);
}


/* execute-mlisp-buffer calls ExecutMLispString to executes the current buffer
 * as a set of MLisp expressions.  Sets InputFile to the name of the current
 * buffer, or to a pointer to a NULL string, if the buffer has no name.
 *
 * Implicit outputs:
 *	InputFile
 *	charno
 *
 * Returns the status returned by ExecuteMLispString.
 */
hidden WiredFunction
WExecuteMLispBuffer ()
{
    register char  *name = bf_cur->b_name ? bf_cur->b_name : "";

    /* Make the buffer into a contiguous block of characters by moving the
     *  gap to the end.
     */
    GapTo ((bufpos) (NumCharacters + 1));

    return (ExecuteMLispString (&CharAt (FirstCharacter), (bufpos) BufVisChars,
				 name, (bufpos) FirstCharacter));
}

/* load executes the contents of a given file as a sequence of MLisp
 * expressions.
 *
 * Returns 0 always, but ExecuteMLispFile may raise errors as it executes the
 * file.
 */
hidden WiredFunction
WLoad ()
{
    (void) ExecuteMLispFile (getstr (FALSE, ": load "), FALSE, interactive);
    return (0);
}

hidden WiredFunction
WForceLoad ()
{
    (void) ExecuteMLispFile (getstr (FALSE, ": force-load "), FALSE, TRUE);
    return (0);
}

/* compile-library compiles the given .ml file into a .mo file without
 * executing the library.  The library is compiled even if the .mo file
 * already exists and is newer than the .ml file.  You can specify the library
 * name with or without the .ml extension.  This is useful for pre-compiling
 * a set of libraries when installing Emacs.
 */
hidden WiredFunction
WCompileLibrary ()
{
    char *givenfn = getstr (FALSE, ": compile-library ");

    if (givenfn) {
	char   mofn[PATHLEN + 1];
	char   mlfn[PATHLEN + 1];

	/* Look for the file in library search path.  If not found, tack ".ml"
	 * onto the given name and look for that confection.
	 */
	if (findlibfile (givenfn, mlfn) == NULL) {
	    Strncat (givenfn, ".ml", MAXMBUFINLEN);
	    (void) findlibfile (givenfn, mlfn);
	}

	/* Put the library name with the .mo extension info mofn.
	 */
	MOname (mlfn, mofn);
	(void) LoadML (mlfn, mofn, FALSE, (int *) NULL);
    }
    return (0);
}


/***********************************************************************\
* 								        *
* 		       loaded library maintenance		        *
* 								        *
\***********************************************************************/

#define LIBNAMES    TRUE    /* TRUE to maintain info on loaded libraries */

#if LIBNAMES

/**************  loaded library name  space management  *********************/
/*  InitLibNameSpace
 *  DefLibName
 *  LibIndexOf
 *  UnDefLibName
 *  LibDescOf
 *  RecordLibInfo
 */

#define INITLIBSLOTS	10
				/* number of library name slots to allocate
				   initially */
struct libdesc {		/* Structure to hold info on a library */
    time_t          l_modtime;
    char	   *l_codeblock;    /* address of codeblock */
};

char		**LibNames;
struct libdesc	**LibDescs;
int             NLibs;		/* number of entries in library namespace */
int		LibNameFree;	/* number of empty entry slots available */


/* InitLibNameSpace sets up the library namespace for future DefLibName's
 */
hidden
InitLibNameSpace ()
{
    if (LibNames)	    /* if already init'ed (warm start) */
	return (SUCCEED);
    DoMalloc (LibNames, (char **), INITLIBSLOTS * sizeof (LibNames[0]),
	      return (FAIL), "main:MacNames");
    DoMalloc (LibDescs,
	      (struct libdesc **), INITLIBSLOTS * sizeof (LibDescs[0]),
	      return (FAIL), "main:MacBodies");
    NLibs = 0;
    LibNameFree = INITLIBSLOTS;
    return (SUCCEED);
}

/* DefLibName stores given name in the library name space (LibNames).
 * Reallocs namespace if necessary.  Returns table index of slot assigned to
 * the library, or -1 if memory could not be allocated.
 */
hidden int
DefLibName (name, desc)
char		*name;
struct libdesc	*desc;
{
    LibDescs[NLibs]    = desc;
    LibNames[NLibs++]  = name;
    if (--LibNameFree == 0) {
	DoRealloc (LibNames, (char **), 2 * NLibs * sizeof (char *),
		   return (FAIL), "DefLibName:LibNames");
	DoRealloc (LibDescs,
		    (struct libdesc **), 2 * NLibs * sizeof (struct libdesc *),
		    return (FAIL), "DefLibName:LibDescs");
	LibNameFree = NLibs;
    }
    LibNames[NLibs] = NULLCHARP;
    LibDescs[NLibs] = (struct libdesc *) NULL;
    return (NLibs - 1);
}

/* LibIndexOf returns the index within the namespace tables of the library
 * whose name is given, or -1 if no entry for that library exists.
 */

#define NamesEqual(a, b)    ((*(a) == *(b)) && strcmp ((a), (b)) == SAME)

hidden int
LibIndexOf (name)
register char *name;
{
    register int i;

    for (i = 0; i < NLibs; i++) {
	register char *tname = LibNames[i];

	if (NamesEqual (name, tname))
	    return (i);
    }
    return (FAIL);
}

#if 0
/* UnDefLibName removes the given name from the library namespace.
 */
hidden
UnDefLibName (name)
register char *name;
{
    register int    i = LibIndexOf (name);

    if (i >= 0) {
	--NLibs;
	LibDescs[i] = LibDescs[NLibs];
	LibNames[i] = LibNames[NLibs];
	LibNames[NLibs] = NULL;
	LibDescs[NLibs] = NULL;
    }
}
#endif

/* LibDescOf returns a pointer to the descriptor of the library whose name is
 * given, or NULL if no entry for that library exists.
 */
visible struct libdesc *
LibDescOf (name)
char           *name;
{
    register int    i = LibIndexOf (name);

    if (i >= 0)
	return (LibDescs[i]);
    return ((struct libdesc *) NULL);
}

hidden success
RecordLibInfo (name, modtime)
char *name;
time_t modtime;
{
    char	   *sn = savestr (name);
    struct libdesc *desc;
    
    DoMalloc (desc, (struct libdesc *), sizeof (struct libdesc),
	      return (FAIL), "RecordLibInfo:desc");
    desc->l_modtime = modtime;

    return (DefLibName (sn, desc) == FAIL ? FAIL : SUCCEED);
}

/* LibLoaded returns TRUE if the given library has already been loaded
 * and is at least as recent as the given time.
 */
hidden boolean
LibLoaded (name, modtime)
char *name;
time_t modtime;
{
    struct libdesc *l = LibDescOf (name);

    if (l != (struct libdesc *) NULL) {
	if (l->l_modtime >= modtime)
	    return (TRUE);
    }
    return (FALSE);
}

hidden
InsInt (i)
long i;
{
    char buf[MAXDSPLINELEN];

    Sprintf (buf, "%ld", i);
    InsStr (buf);
}

hidden int
DoListLibs ()
{
    int	    i;

    for (i = 0; i < NLibs; i++) {
	InsStr (LibNames[i]);
	InsCStr ("\t", (bufpos) 1);
	InsInt (LibDescs[i]->l_modtime);
	InsCStr ("\n", (bufpos) 1);
    }
    return(0);
}

hidden WiredFunction
WListLibs ()
{
    return (UseTypeoutWindow ("*loaded-libraries*", DoListLibs));
}
#endif /* LIBNAMES */


/***************************************************************************\
*									    *
* 			     Module initialization			    *
*									    *
\***************************************************************************/

visible
InitMLcompile ()
{
#if LIBNAMES
    if (InitLibNameSpace () != SUCCEED) {
	quit (1, "Couldn't allocate memory for library tables.\n");
	/*NOTREACHED*/
    }
#endif
}

visible
SymsOfMLcompile ()
{
    DebugMLisp = FALSE;
    DefIntVar ("compile-mlisp-debugging-hooks",	&DebugMLisp);

    DefOperator ("execute-mlisp-buffer", WExecuteMLispBuffer);
    DefOperator ("execute-mlisp-string", WExecuteMLispString);
    DefOperator ("load",		WLoad);
    DefOperator ("compile-library",	WCompileLibrary);
    DefOperator ("force-load",		WForceLoad);
#if LIBNAMES
    DefOperator ("&list-loaded-libraries", WListLibs);
#endif
}
