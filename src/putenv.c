/* putenv.c	add a variable to the environment
 * 
 * Author:	Spencer W. Thomas
 * 		Computer Science Dept.
 * 		University of Utah
 * Date:	Mon Jul 18 1983
 * Copyright (c) 1983 Spencer W. Thomas
 * 
 * $Header: putenv.c,v 1.2 83/08/20 02:57:33 thomas Exp $
 * $Log:	putenv.c,v $
 * Revision 1.3	 86/04/16  15:13:05  mg
 * Make interface compatible with System V putenv.
 *
 * Revision 1.2  83/08/20  02:57:33  thomas
 * Fix bcopy bug - copy smaller of two sizes.
 * 
 * Revision 1.1  83/08/10  22:11:38  thomas
 * Initial revision
 * 
 */
#if 0
static char rcs_ident[] =
		"$Header: putenv.c,v 1.2 83/08/20 02:57:33 thomas Exp $";
#endif

#define	    NULL    0

#include "config.h"		/* for system type, and bcopy */
#include "defs.h"
#include "stringdefs.h"		/* for index */

extern char **environ;


/*****************************************************************
 * TAG( putenv )
 * 
 * Put or replace a value in the environment.
 * Inputs:
 * 	name:	    environment variable name.
 *	value:	    String value to set variable to.
 * Outputs:
 * 	Returns new environment pointer.
 * Assumptions:
 * 	The external variable environ points to the environment, and
 * it is ok to change it.  This routine will only work on a VAX or
 * similar machine where the stack grows down, the environment is
 * originally allocated at the top of the stack, and bss is below the
 * stack.
 * 
 * Algorithm:
 * 	Look for a string starting "name=" in the environment.  If
 * found, and the new value is a shorter string, just replace it in
 * place.  If the new value is longer, allocate new space and change
 * the pointer.  If the variable is not already in the environment,
 * expand the environment list and add it to the end
 */

#define SYS_V_COMPAT	1
#if !SYS_V_COMPAT
char **
putenv( name, value )
char *name;
char *value ;
{
    unsigned int namlen = strlen(name);
    unsigned int pairlen = namlen + 2 + strlen(value);
#else

char **
putenv( pair )
char *pair;
{
#   define name pair	       /* point to same thing, but save stack space */
    char *value = index (pair, '=') + 1;
    unsigned int namlen = value - pair - 1;
    unsigned int pairsize = strlen (pair) + 1;
#endif

    register char **scan;
    char *prealloc();

    for (scan=environ; *scan; scan++)
    {
	if (strncmp(name, *scan, namlen) == 0 && (*scan)[namlen] == '=')
	{
	    if (strlen(&(*scan)[namlen+1]) < strlen(value))
		*scan = prealloc(*scan, pairsize, (unsigned) strlen(*scan)+1);
	    Strcpy (*scan + namlen+1, value);
	    return environ;
	}
    }
    /* If we get here, then not found */
    {
	int envpos = scan - environ;	/* index into environment table */
	char *malloc ();
	char **newenv = (char **) prealloc ((char *) environ,
				     (unsigned) sizeof(char *)*(2+envpos),
				     (unsigned) sizeof(char *)*(1+envpos) );
	scan = newenv + envpos;
	*scan = malloc( pairsize );
#if !SYS_V_COMPAT
	Sprintf(*scan, "%s=%s", name, value);
#else
	Strcpy (*scan, pair);
#endif
	*++scan = NULL;
	environ = newenv;
    }
    return environ;
}

/*****************************************************************
 * TAG( prealloc )
 * 
 * Reallocate a block of memory.  If the block was on the stack or in
 * data space, just call malloc and bcopy, otherwise call realloc.
 * 
 * Inputs:
 * 	ptr:	    Pointer to the area to be reallocated.
 *	size:	    New size to make it.
 *	oldsize:    Old size for bcopy if not already malloced area.
 * Outputs:
 * 	Returns pointer to new area.
 * Assumptions:
 * 	See above.
 * Algorithm:
 * 	If on stack or in data, malloc and bcopy.  Otherwise call
 * realloc.
 */

char *
prealloc( ptr, size, oldsize )
char *ptr;
unsigned int  size, oldsize;
{
    extern char end;
    char *newptr, *realloc(), *malloc();

    if ( ptr > (char *)&size || ptr < &end )
    {
	newptr = malloc( size );
	Bcopy ( ptr, newptr, (oldsize>size) ? size : oldsize );
	return newptr;
    }
    else
	return realloc( ptr, size );
}
