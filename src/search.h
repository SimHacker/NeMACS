/* search.h	definition of a compiled search string
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Files that must be included before this file:
 *	"config.h"
 *	"defs.h"
 *	<undetermined>
 */

#define FULL_SEARCH	FULL_EMACS  /* TRUE for RE, casefold, replace-case */

#if	SMALL
#   define	ESIZE	200	    /* the maximum size of an RE */
#else
#   define	ESIZE	500
#endif

#define MAXSEARCHSIZE	200	/* maximum size of search string */
#define	MAXREPLACESIZE	200	/* maximum size of replacement string */

#define	NBRA	5		/* the maximum number of meta-brackets in */
				/*   an RE -- \( \) */
#define NALTS	20		/* the maximum number of \|'s */


/* meta characters in the "compiled" form of a regular expression
 * Note: the left bit shifts below coincide with the number of
 * `magic' bits held in the meta characters. Currently, we
 * use the lower 2 bits -- thus the <<2's
 */
#define	CCHR	(2<<2)		/* a vanilla character */
#undef CEOF
#define	CEOF	(7<<2)		/* The end of the pattern */
#if	FULL_SEARCH
#define	CBRA	(1<<2)		/* \( -- begin bracket */
#define	CDOT	(3<<2)		/* . -- match anything except a newline */
#define	CCL	(4<<2)		/* [...] -- character class */
#define	NCCL	(5<<2)		/* [^...] -- negated character class */
#define	CDOL	(6<<2)		/* $ -- matches the end of a line */
#define	CKET	(8<<2)		/* \) -- close bracket */
#define	CBACK	(9<<2)		/* \N -- backreference to the Nth */
				/*   bracketed string */
#define CIRC	(10<<2)		/* ^ matches the beginning of a line */
#define BBUF	(11<<2)		/* beginning of buffer \` */
#define EBUF	(12<<2)		/* end of buffer \' */
#define BDOT	(13<<2)		/* matches before dot \< */
#define EDOT	(14<<2)		/* matches at dot \= */
#define ADOT	(15<<2)		/* matches after dot \> */
#define WORD	(16<<2)		/* matches word character \w */
#define NWORD	(17<<2)		/* matches non-word characer \W */
#define WBOUND	(18<<2)		/* matches word boundary \b */
#define NWBOUND	(19<<2)		/* matches non-(word boundary) \B */

#if KANJI
#define KCHR	(20<<2)		/* a vanilla KANJI character */
#endif

#define	STAR	(01)
				/* -- Kleene star, repeats the previous REas
				 * many times as possible; the value ORs with
				 * the other operator types
				 */
#define PLUS    (02)
				/* -- Kleene plus, repeats the previous RE
                                 * one or more times. the value ORs with
                                 * other operator types.
                                 */
#endif	/* FULL_SEARCH */

struct search_globals {
    char	expbuf[ESIZE + 4];	/* most recently compiled search string */
    bufpos	loc1;			/* The buffer position of the first
					 * character of the most recently found
					 * string
					 */
    bufpos	loc2;			/* The buffer position of the character
					 * following the most recently found
					 * string
					 */
#if	FULL_SEARCH
    char       *alternatives[NALTS];	/* The list of \| seperated
					 * alternatives */
    bufpos	braslist[NBRA];		/* RE meta-bracket start list */
    bufpos	braelist[NBRA];		/* RE meta-bracket end list */
    int		nbra;			/* The number of meta-brackets in the
					 * most recently compiled RE
					 */
    char       *TRT;			/* The current translation table */
    char	asciibuf[MAXSEARCHSIZE+1]; /* The last search string in ascii
					  * format
					  */
#endif
};

struct replace_globals {
    char	asciibuf[MAXREPLACESIZE+1];
					/* The replacement string set by
					 * SetReplacementString and used by
					 * ReplaceTarget.
					 */
};

extern struct search_globals ThisSearch;    /* Info used by most recent search */
extern struct replace_globals ThisReplace;  /* info on most recent replace */


/* The following are for use by modules that want to use the search or replace
 * functions themselves without changing Emacs' idea of what the last search
 * string or most recently found target is.  Such code should be bracketed by
 * one of the following Save/Restore pairs below.  For example,
 *
 *	FastSaveSearch ();
 *	    ... code that may call search () ...
 *	FastRestoreSearch ();
 *
 * The difference between these two pairs is that XxxSearchGlobals not only
 * reserves space to stash away the search_globals, but also copies it there.
 * FastXxxSearch only reserves space for the stash, leaving the actual copying
 * to the search function (should it be called).  Thus, the XxxSearchGlobals
 * pair should be used when speed is not critical (it generates smaller code),
 * and the FastXxxSearch should be used when speed is critical (as in a loop),
 * since the copying is only done when necessary.
 * 
 * SaveSearchGlobals	saves the search globals in a local variable.
 *			It must be matched by RestoreSearchGlobals.
 * RestoreSearchGlobals	restores the search globals saved by the last
 *			SaveSearchGlobals.
 *
 * FastSaveSearch	saves the previous search cache pointer in a local
 *			variable and sets up a new search cache.  Should a
 *			search be done before the matching FastRestoreSearch,
 *			the search_globals ThisSearch will be copied into
 *			this cache and SavedSearch will be set to NULL.

 * FastRestoreSearch	If a search was done since the last FastSaveSearch,
 *			then the previous search_globals will have been stored
 *			in our search cache, so we put them back into ThisSearch.
 *			Then we restore the search cache pointer that may have
 *			been set up by an outer invocation of FastSaveSearch.
 *
 * StashSearch		should be called by anything that clobbers ThisSearch
 *			(currently only the search function does this).  This
 *			is what does the actual copying to the stash if one was
 *			set up by FastSaveSearch.  If SavedSearch is not NULL,
 *			then FastSaveSearch has set it to the address of a
 *			search_globals where it wants us to stash ThisSearch
 *			before we clobber it.  Then we set SavedSearch to NULL
 *			to let FastRestoreSearch know that we have stashed the
 *			old ThisSearch in its search_globals.
 */

extern struct search_globals *SavedSearch;  /* This points to a save area for a
					     * search descriptor block.  If
					     * it's non-null when a string is
					     * compiled then the old search
					     * descriptor is copied into
					     * *SavedSearch.  This is for use
					     * by folks like SaveSearch, so
					     * that they don't need to do any
					     * redundant copying.
					     */
extern struct replace_globals *SavedReplace; /* analogous to SavedSearch */


#define SaveSearchGlobals()	    {	struct search_globals lglobals; \
					lglobals = ThisSearch

#define RestoreSearchGlobals()		ThisSearch = lglobals; }

#define FastSaveSearch()	    {   struct search_globals	lglobals;\
					struct search_globals	*oldsave;\
					oldsave = SavedSearch;\
					SavedSearch = &lglobals

#define FastRestoreSearch()		if (SavedSearch ==  NULL) \
					    ThisSearch = lglobals; \
					SavedSearch = oldsave; }

#define StashSearch()		    if (SavedSearch) { \
					*SavedSearch = ThisSearch; \
					SavedSearch = NULL; }


/* The following save and restore the replace_globals analagously to the way
 * the FastXxxSearch macros work for the search_globals.
 */
#define FastSaveReplace()	    {   struct replace_globals	lglobals;\
					struct replace_globals	*oldsave;\
					oldsave = SavedReplace;\
					SavedReplace = &lglobals

#define FastRestoreReplace()		if (SavedReplace ==  NULL) \
					    ThisReplace = lglobals; \
					SavedReplace = oldsave; }

#define StashReplace()		    if (SavedReplace) { \
					*SavedReplace = ThisReplace; \
					SavedReplace = NULL; }



/* The following are for use by other modules that need to know things about
 * the most recent search string and most recently found target (match).
 *
 * SearchTargetFirst gives the buffer position of the first character of the
 * string most recently sought by search.
 *
 * SearchTargetFollowing gives the buffer position of the character following
 * the string most recently found by search.
 *
 * SearchTargetString returns a pointer to the string most recently found by
 * search as a null-terminated ASCII string.
 *
 * TargetBracketCount gives the number of meta-bracketed sub-RE's that were
 * found in the last search.
 *
 * TargetBracketStart returns the position within the buffer of the start of the n'th
 * meta-bracket match.
 *
 * TargetBracketEnd returns the position within the buffer of the end of the n'th
 * meta-bracket match.
 */
#define ReplacementString	(ThisReplace.asciibuf)
#define SearchTargetString	(ThisSearch.asciibuf)
#define SearchTargetFirst	(ThisSearch.loc1)
#define SearchTargetFollowing	(ThisSearch.loc2)
#define TargetBracketCount	(ThisSearch.nbra)
#define TargetBracketStart(n)	(ThisSearch.braslist[(n) - 1])
#define TargetBracketEnd(n)	(ThisSearch.braelist[(n) - 1])

/* SetReplacementString sets the string with which ReplaceTarget will replace
 * the last target found by search.  It calls StashReplace before clobbering
 * the replace_globals in case it is invoked inside a
 * FastSaveReplace/FastRestoreReplace.
 */
#define SetReplacementString(s)	    if (NLINT) { \
	    StashReplace (); \
	    Strncpy (ReplacementString, s, MAXREPLACESIZE); \
	    ReplacementString[MAXREPLACESIZE] = 0; } else


extern bufpos   search ();

