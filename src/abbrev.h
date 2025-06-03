/* abbrev.h	definitions for Unix Emacs abbrev mode
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 *
 * Files that must be included before this file:
 *	"config.h"
 *	"defs.h"
 *	"exob.h"	for struct exob
 *	<undetermined>
 */
/* +++ CONFIG +++ */

#define KEYPADABBREV	TRUE
				/* TRUE to use a special abbrev table for
				 * the keytop label to key-sequence map.
				 * See KeyName.c.
				 */
#if SMALL
#   define AbbrevSize 30	/* number of abbrevs in each abbrev table */
#else
#   define AbbrevSize 100	/* number of abbrevs in each abbrev table */
#endif

/* --- CONFIG --- */
/*
 * An  abbrev  table contains  an array  of pointers  to abbrev entries.
 * When a word is to be looked up in a  abbrev table  it is  hashed to a
 * long value and that value is taken mod the array size to get the head
 * of the appropriate chain.  The  chain is  scanned for  an entry whose
 * hash matches (comparing hash values is faster than comparing strings)
 * and whose string matches.
 */

/* AbbrevEnt	trigger/expansion pair in an abbrev table
 *  a_next	    the next pair in the chain.
 *  a_trigger	    a pointer to the trigger abbreviation
 *  a_expansion	    a pointer to the expansion phrase
 *  a_hash	    the hash value of the abbreviation string.
 *  a_ExpansionHook the command that will be executed when
 *		    this abbrev is expanded.
 */
typedef unsigned int AbbrevHash;    /* type given to hash values */

typedef struct AbbrevEnt {
    struct AbbrevEnt   *a_next;
    char	       *a_trigger;
    char	       *a_expansion;
    AbbrevHash		a_hash;
    struct exob	       *a_ExpansionHook;
} ABBREVENT;

#define NULLABBRENT ((struct AbbrevEnt *) NULL)

/* AbbrevTable	    table of trigger phrases and their expansions
 *  a_name		The name of this abbrev table
 *  a_NumberDefined	The number of abbrevs defined in this table
 *  a_table		The array of pointers to chains of name pairs
 */
typedef struct AbbrevTable {
    char           *a_name;
    int             a_NumberDefined;
    ABBREVENT      *a_table[AbbrevSize];
} ABBREVTABLE;

#define NULLABBRTABLE	((struct AbbrevTable *) NULL)

extern ABBREVTABLE GlobalAbbrev;    /* The root of the abbrev tree */
#if KEYPADABBREV
extern ABBREVTABLE KeyPadAbbrev;    /* The keytop-label key-sequence map */
#endif

/* AbbrevsActive returns nonzero if any global abbreviations have been
   defined */
#define AbbrevsActive()	    (GlobalAbbrev.a_NumberDefined > 0)
