/* syntax.h	declarations having to do with Emacs syntax tables
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 *
 * A syntax table contains an array of information, one entry per ASCII
 * character.
 *
 * Files that must be included before this file:
 *	"config.h"
 *	"defs.h"
 *	<undetermined>
 * HISTORY
 * {1}	13-Jan-85  Mike Gallaher (mg) at unipress
 *	Removed bit field  use from  the SyntaxEntry  structure.  The
 *	System V compiler handles them incorrectly.  The fields that
 *	had been single-bit fields are now unsigned chars.
 *
 */

#define EXTENDEDSYNTAX      FALSE
				    /* if TRUE then extra code will be
				       compiled so that the
				       modify-syntax-entry command can
				       handle continuation comment
				       characters.  This is the wrong way
				       to do it because it makes the MLisp
				       code incompatible. */
#define SYNTAXKINDS	int
#define DullChar	1	/* a dull (punctuation) character */
#define WordChar	2	/* a word character for ESC-F and friends */
#define BeginParen	3	/* a begin paren: (<[{ */
#define EndParen	4	/* an end paren: )>]} */
#define PairedQuote	5	/* like " or ' in C */
#define PrefixQuote	6	/* like \ in C */

/* 
 * s_kind = tells what kind of char this is -- see above list
 * Matching paren = contains the matching paren if this is a
 *	beginning or ending parenthesis.
 * BeginComment   = true iff this character begins a comment
 * EndComment     = true iff this character ends a comment
 * CommentAux     = the second char in a two-char sequence 
 */

typedef struct SyntaxEntry {
    SYNTAXKINDS		s_kind;
    char		MatchingParen;
    unsigned char	BeginComment;	/* {1} */
#if EXTENDEDSYNTAX
    unsigned char	ContComment;	/* {1} */
#endif
    unsigned char	EndComment;	/* {1} */
    char        CommentAux;
} SYNTAXENTRY;

typedef struct SyntaxTable {
    SYNTAXENTRY	    s_table[LAST_CHAR + 1];
    char	   *s_name;
} SYNTAXTABLE;

#define NULLSYNTAXTABLE	((struct SyntaxTable *) NULL)

#define MAXPARENNEST	    	200	/* Maximum parenthesis nesting */
					/* level - see ParenScan. */


#if SMALL
#   define MaxSyntaxTables 	 12
#else
#   define MaxSyntaxTables 	 20
#endif

extern SYNTAXTABLE GlobalSyntaxTable;	/* This structure is filled in
					 * by the InitSyntax function.
					 * Thereafter every new buffer
					 * starts out with this structure
					 * as its default syntax table.
					 * Also, whenever a new syntax
					 * table is defined (use-syntax-
					 * table "foo") the new table
					 * will take a copy of everything
					 * in GlobalSyntaxTable.
					 */

#define CharIs(c, prop) (mode_cache.md_syntax->s_table[c].s_kind == (prop))
