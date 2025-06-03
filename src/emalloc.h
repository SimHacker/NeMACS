/* emalloc.h	wrappers for malloc package
 *
 *		Copyright(c) 1987	Unipress Software, Inc.
 *
 * This file defines some "wrapper" macros for the malloc and realloc
 * functions which check for memory allocation errors (which almost always
 * mean "out of memory").  They also allow for logging of malloc and
 * realloc calls.  Each call to malloc is assigned a "tag", which is just a
 * string that uniquely identifies the place that called it or describes
 * what is being malloced.  This tag is given in error messages and in log
 * entries.
 *
 */

/* +++ CONFIG +++ */

#define LOGMALLOC	FALSE	/* FALSE to generate log file of malloc calls */

#define MALLOCLOGNAME	"/tmp/emalloc"	    /* name of log file */

/* --- CONFIG --- */

/* LMALLOC is TRUE if the standard malloc cannot handle blocks > 64k (because
 * its size argument is an int, which on some machines is only 16 bits wide).
 * This forces the use of alternate variations of the standard
 * malloc/realloc/free functions that accept unsigned long size arguments, and
 * can allocate blocks larger than 64k.  All the user code should be written
 * in terms of the capitalized-name Malloc, Realloc, and Free, or better yet
 * in terms of DoMalloc, DoRealloc, and DoFree.  The latter additionally
 * maintain logging information and do allocation failure checking. */ 

#define LMALLOC	    (MACH_8086 || MACH_80286 || SYS_MAC)

/************************  malloc wrappers ********************************/

#if LMALLOC
#   define Malloc(sz)		lmalloc ((unsigned long) sz)
#   define Realloc(cp, sz)	lrealloc ((char *) cp, (unsigned long) sz)
#   define Free(cp)		lfree ((char *) cp)
    extern char *lmalloc (), *lrealloc ();
#else
#   define Malloc(sz)		malloc ((unsigned) sz)
#   define Realloc(cp, sz)	realloc ((char *) cp, (unsigned) sz)
#   define Free(cp)		free ((char *) cp)
    extern char *malloc (), *realloc ();
#endif


/* The following macros call malloc and realloc and check for errors.
 * The value returned by {re,m}alloc is assigned to the lvalue.
 * If this value is NULL, signifying failure, an error will be signaled
 * (via the function error) and the statement given by the fail parameter
 * will be executed.
 *
 *  cp	    an lvalue to which the value returned will be assigned
 *  type    the malloc call will be cast to this type
 *  sz	    an unsigned int giving the size of the desired block
 *  fail    a statement that will be executed after error is signaled
 *  sp	    a string identifying the spot in the code in the error message
 */

#if LOGMALLOC
extern SysIntVar LogMallocs;

#   define DoLogMalloc(tag, addr, sz, name) if (LogMallocs) { \
	LogMalloc(tag, (char *) (addr), (unsigned long) (sz), "name"); \
    } else
#else
#   define DoLogMalloc(tag, addr, sz, name)
#endif

#define DoMalloc(cp, type, sz, fail, tag) 	if (NLINT) { \
	if ((cp = type Malloc(sz)) == type NULL) {\
	    errorstr2 ("malloc: Out of memory @ %s", tag); \
	    fail ;\
	} else  DoLogMalloc (tag, cp, sz, malloc); \
    } else

#define DoRealloc(cp, type, sz, fail, tag) 	if (NLINT) { \
	if ((cp = type Realloc((cp), sz)) == type NULL) { \
	    errorstr2 ("realloc: Out of memory @ %s", tag); \
	    fail ;\
	} else  DoLogMalloc (tag, cp, sz, realloc); \
    } else

#define DoFree(cp,tag) 				if (NLINT) { \
	Free (cp); \
	DoLogMalloc (tag, cp, NULL, free); \
    } else
