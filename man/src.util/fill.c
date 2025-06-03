/* fill.c	fill in template with fields from field definition file
 *
 * Accepts name of template file as an argument.  Reads field definitions
 * from standard input.
 *
 * OPTIONS
 *	-f file	    Read field definitions from file
 *	-t file	    Read template from file
 *	-d str	    Use given string as field name delimiters in
 *		    the template file instead of the default
 *		    delimiter string.
 *
 * This source file is logically divided into the following sections:
 *	pattern matching and substitution
 *	field description manipulation
 *	raw field description file manipulation
 *	main line function
 *
 * 26-Jul-89	mg
 *	Now ignores the resource page in the field definition file.
 *	This actually ignores everything from the line containing a formfeed
 *	up to the end of the file.  See ReadFieldDefs.
 */
#include <stdio.h>
#include <ctype.h>
#include "config.h"
#include "stringdefs.h"

#define	    FIELDNAMEDELIM  "_|_"
#define	    MAXFNDLEN	    10
#define	    FIELDDEFLEN	    20000
#define	    FIELDNAMELEN    255

#ifndef TRUE
#   define	    TRUE    1
#   define	    FALSE   0
#endif

struct FieldDescription {
    char *name;
    char *contents;
};

extern InitFieldDefs();
extern struct FieldDescription *GetMatchingField();

int DebugSwitch;	    /* global debugging value, set by -x command line
			       switch. */



/*************************************************************************
 * Section that does all the work
 *************************************************************************
 *
 * fill		    scans template file, replaces field templates
 *		    with substituted field values
 *    
 *
 * Local to this module:
 * cache	    used by fill.  called when first character of
 *		    template escape sequence detected.  Reads chars
 *		    from tfp, returns TRUE if matched escape sequence.
 *		    Otherwise returns FALSE with characters that had
 *		    been read saved in buffer.
 * TranslateField   interprets field name, writes result to standard
 *		    output.
 */


/* fill(tfp, ffp, fndstr)
 *
 * Assumes tfp is open template file, ffp is open field definitions file.
 */
fill(tfp, ffp, fndstr)
FILE *tfp;	/* already open template file */
FILE *ffp;	/* already open field definitions file */
char *fndstr;	/* field name delimiter in template file */
{
    int fndlen = strlen(fndstr);
    char cachebuf[MAXFNDLEN];
    int c;

	if (DebugSwitch) {
	    fprintf(stderr, "Debugging level = %d\n", DebugSwitch);
	}
	if (DebugSwitch & 1) {
	    fprintf(stderr, "delimiter = %s\n", fndstr);
	}

	InitFieldDefs(ffp);
	while ((c=getc(tfp)) != EOF ) {
	    if(c==*fndstr) {
	        if (cache(tfp, fndstr+1, cachebuf)) {
		    /* it was the opening delim, read field name */
		    char fnbuf[FIELDNAMELEN];
		    char *fnp = fnbuf;

		    while ((c=getc(tfp)) != EOF) {
		        if (c == *fndstr) {
			    /* maybe first char of closing delim, try cache */
			    if (cache(tfp, fndstr+1, cachebuf)) {
			        /* It was the closing delim.  The field */
				/* name is in fnbuf.  Process it. */
				*fnp = 0;
				TranslateField(fnbuf);
				break;	/* exit the while */
			    }
			    else {
				/* wasn't the closing delim, copy the chars */
				char *cp = cachebuf;
				*fnp++ = *fndstr;
				while(*cp)
				    *fnp++ = *cp++;
			    }
			}
			else
			    /* wasn't closing delim, copy to field name */
			    if (c != EOF)
				*fnp++ = c;
			    else {
				fprintf(stderr, "EOF inside field name\n");
				exit(1);
			    }
		    }  /* while */
		}
		else {
		    /* it wasn't the delim, copy the cached characters */
		    char *pc = cachebuf;
		    putchar(*fndstr);
		    while(*pc)
		        putchar(*pc++);
		}
	    }
	    else
	        putchar(c);
			
	}

}

/* cache(tfp, target, buffer)
 *
 * Returns  TRUE    if characters read from stdin match the
 *		    given target string.
 *	    FALSE   if the chars from stdin did not match the target.
 *		    The characters read will be returned in buffer.
 *
 */
cache(tfp, target, buffer)
FILE *tfp;
char *target, *buffer;
{
    char c;
    *buffer = 0;
    while (*target) {
	c = *buffer++ = getc(tfp);
	*buffer = 0;
	if (c != *target++)
	    return(FALSE);
    }
    return(TRUE);
}

/* TranslateField(fieldname)
 *
 * If there is a field descriptor whose name matches the given pattern,
 * writes the contents of that field to standard output.  If there is no such
 * field, writes nothing.
 *
 * If the field name pattern begins with a special character, then outputs
 * the single digit 1 or 0 based on the field descriptor.  The special
 * characters are:
 *	?	Expands to 1 if field name is defined and its contents are
 *		non-empty.
 *	@	Expands to 1 if field name is defined,  though its contents
 *		may be empty.
 * 
 */
TranslateField(fnpat)
char *fnpat;
{
    struct FieldDescription *desc;
    
    char *np, *cp;	/* name and contents pointers */
    int nflag = FALSE;	/* name pattern '?' (field is nonempty) flag */
    int dflag = FALSE;	/* name pattern '@' (field is defined) flag */
    int cempty;		/* contents empty flag */

    switch (*fnpat) {
	case '?':
	    nflag = TRUE;
	    fnpat++;
	    break;
	case '@':
	    dflag = TRUE;
	    fnpat++;
	    break;
    }

    desc = GetMatchingField(fnpat);
    np = (desc ? desc->name : NULL);
    cp = (desc ? desc->contents : NULL);
    
    cempty = TRUE;
    if (cp) {
	char *cpt;
	for (cpt = cp; *cpt; cpt++)
	    if (!isspace(*cpt))
		cempty = FALSE;
    }

    if (nflag)
	putchar( desc && !cempty ? '1' : '0');
    else if (dflag)
        putchar( desc ? '1' : '0' );
    else if (cp)
	fputs(desc->contents, stdout);
}



#if 0
/*
 * This code is good for debugging the pattern matching functions.
 */
	while (1)
	{
	    struct FieldDescription *desc;
	    char pat[120];
	    
	    printf("\npattern: ");
	    gets(pat);
	    desc = GetMatchingField(pat);
	    if (desc)
		printf("  Name    : %s\n  Contents: %s\n",
			desc->name, desc->contents);
	    else
		printf("No match for %s\n", pat);
	}
#endif




/*************************************************************************
 * Field description manipulation
 *************************************************************************
 *
 * InitFieldDefs	Reads in field definitions, parses them
 *			to build table of field descriptors.
 * GetMatchingField	Returns pointer to field description of field whose
 *			name matches pattern
 *
 * These next three functions are probably not going to be useful (in fact
 * they are now empty!) given that it is easy to walk through the array
 * of field descriptors "manually" using pointers, but perhaps they will be
 * useful someday.
 *
 * GetNextField		Returns pointer to next field descriptor structure
 * RewindField		Resets pointer used by GetNextField to first
 *			field description
 * FieldIndex		Returns index of current field descriptor.
 */

#define	MAXFIELDDESCS	100	/* max. # of descs that can be in table */
struct FieldDescription FieldDescriptors[MAXFIELDDESCS-1];


extern char *ParseFieldDef();	/* forward declarations */
extern char *ReadFieldDefs();

/* InitFieldDefs(ffp)
 *
 * Reads in field description file, parses field descriptions and
 * builds table FieldDescriptors.  Descriptors will be placed in
 * table in the order they appear in the file.  The end of the table
 * is indicated by a descriptor with a NULL field name pointer
 * (NOT a pointer to a zero-length field name).
 */
InitFieldDefs(ffp)
FILE *ffp;		/* field definitions file */
{
    char *field;
    struct FieldDescription *desc = FieldDescriptors;

	field = ReadFieldDefs(ffp);
	while ((field = ParseFieldDef(field, desc)) != 0)
	     desc++;
	desc->name = 0;		/* table terminator */
/*
 * Print out the table for debugging
 */
	if (DebugSwitch & 2) {
	    for( desc = FieldDescriptors; desc->name; desc++)
		printf("\nName:\t\t%s\nContents:\t%s\n",
		        desc->name, desc->contents);
	}
}



/* GetMatchingField(pattern)
 *
 * Returns pointer to field description whose name matches pattern, or
 * NULL if none of the field names match.
 */
struct FieldDescription *
GetMatchingField(pattern)
char *pattern;
{
    struct FieldDescription *desc = FieldDescriptors;
    int found = FALSE;

	for( desc = FieldDescriptors; desc->name; desc++)
	     if(match(desc->name, pattern)) {
	         found = TRUE;
		 break;
	     }
	return(found ? desc : NULL);

/*      np = search(getstr(FALSE,"RE Search for: "), arg, dot, 1);*/
}


/*
 * These next three functions are probably not going to be useful (in fact
 * they are now empty!) given that it is easy to walk through the array
 * of field descriptors "manually" using pointers, but perhaps they will be
 * useful someday.
 */

/* GetNextField()
 *
 * Returns pointer to next field descriptor structure, or NULL
 * if no more fields descriptions.
 */
struct FieldDescription *
GetNextField()
{
}  /* GetNextField */



RewindField()
{
}  /* RewindField */



FieldIndex()
{
}  /* FieldIndex */





/*************************************************************************
 * Pattern matching and substitution
 *************************************************************************
 * match(pattern, target)   Returns TRUE if target matches pattern.
 * prefixp(small, big)	    Returns TRUE if small is a prefix of big.
 * canon(src, dest)	    "Canonicalizes" the string src and leaves
 *			    result in dest.  Removes spaces and hyphens.
 */


match(target, pattern)
char *target, *pattern;
{
    char *cpat[120];
    char *ctarg[120];
    canon(target, ctarg);
    canon(pattern, cpat);
    return(prefixp(ctarg, cpat));
}

prefixp(small, big)
char *small, *big;
{
    int rv = TRUE;

    while(*small && *big)
	if (*small++ != *big++) {
	    rv = FALSE;
	    break;
	}
    return(rv);
}

#define makelower(c)	isupper(c) ? tolower(c) : c

canon(src, dest)
char *src, *dest;
{
    while (*src) {
        if (*src != ' ' && *src != '\t' && *src != '-')
	    *dest++ = makelower(*src);
	src++;
    }
    *dest = 0;
}




/*************************************************************************
 * "Raw" field definition manipulation.  Works directly on the file,
 * used by higher-level field manipulators like GetMatchingField et al.
 *************************************************************************
 *
 * ReadFieldDefs	reads field description file into memory for
 *			use by GetNextField and RewindField.  Closes
 *			file when done.  Returns pointer to first character
 *			read from file.
 * ParseFieldDefs	parses field definition whose starting address
 *			is given,  leaves pointers to name and contents
 *			in given struct FieldDescription.  Returns
 *			pointer to character after this field, or
 *			NULL if this field is empty.
 */

char FieldDefs[FIELDDEFLEN];	/* Area in which to store field definitions */


/* ReadFieldDefs(ffp)
 *
 * Reads field definitions from given file into FieldDefs.
 * Returns pointer to first character read from file.
 * Guarantees string to be null terminated.
 * Closes file.
 */
char *
ReadFieldDefs(ffp)
FILE *ffp;
{
    int c, n = 0;
    char *p = FieldDefs;
    char *linestart = p;			/* mg 26-Jul-89 */

	while ((c = getc(ffp)) != EOF) {
	   if (n++ == FIELDDEFLEN) {
		fprintf(stderr, 
			"Field description too long - must be < %d",
			FIELDDEFLEN);
		exit(1);
	   }
	   *p++ = c;
	   if (c == '\n')			/* mg 26-Jul-89 */
	       linestart = p;			/* mg 26-Jul-89 */
	   if (c == '\014') {			/* mg 26-Jul-89 */
	       p = linestart;			/* mg 26-Jul-89 */
	       break;				/* mg 26-Jul-89 */
	   }	    				/* mg 26-Jul-89 */
	}
	*p = 0;
	fclose(ffp);
	return(FieldDefs);
}  /* ReadFieldDefs */


/* ParseFieldDef	parses field definition whose starting address
 *			is given,  leaves pointers to name and contents
 *			in given struct FieldDescription.  Returns
 *			pointer to the character just after this field,
 *			or NULL if there are no more fields in the file.
 * Multi-line field contents are defined as starting at the first character
 * on the line after the field name.  Its last character is the last
 * character on the line before the delimiter line.  Note this causes
 * a "negative length" contents if the field is empty; this is treated as a
 * special case.
 */
#define	    skipspace(p)	while ( *(p) == ' ' ||  (*p) == '\t') (p)++ 
#define	    fcdelim	'_'

char *
ParseFieldDef( fdstart, rd )
char *fdstart;
struct FieldDescription *rd;
{
     char *p = fdstart;

     while (isspace(*p)) p++;	/* skip spaces, tabs, newlines, FF */
     if (*p == 0)		/* return NULL if no next field */
	return(NULL);
     rd->name = p;		/* points to field name */
     p = index(p, ':');
     if ( p == 0 || p > index(rd->name, '\n') ) {
         fprintf(stderr, "Missing : in field name %.40s\n", rd->name);
	 exit(1);
     }
     *p++ = 0;			/* terminate name (overwrite ':'), */
				/*   move just after ':' */
     if ( *p == fcdelim) {	/* if multi-line contents delimiter */
/*
 * Multi-line contents.  p points to delimiter just after colon.
 */
	char *pce;		/* pointer to end of contents */

	while( *p++ != '\n' )	/* skip delimiter and all chars */
	    continue;		/*   up to and including \n */
	rd->contents = p;	/* point to start of contents */
				/*   (just after the newline) */
findend:
	p = index(p, fcdelim);	/* look for the ending delimiter */
	if (p == 0) {
	    fprintf(stderr,
		    "Unterminated multi-line field contents: %.40s\n",
		    rd->contents);
	    exit(1);
	}
	pce = p - 1;		/* save pointer to end */
	p++;			/* go past delimiter */
        if (*pce != '\n')	/* not end if delimiter char is not */
	    goto findend;	/* the first char on the line */
	skipspace(p);
	if (*p != '\n')		/* nor if there is anything but */
	    goto findend;	/* whitespace after it on the line */
	if (pce < rd->contents)	/* if marked end < start, it was empty */
	    rd->contents = pce;
	*pce = 0;		/* terminate the contents */
	return(++p);		/* pointer to start of next field */
     }
/*
 * Single line contents.  p is just after colon.
 */
     else {			/* single-line contents */
     	skipspace(p);
	rd->contents = p;	/* in case single-line or null contents */
	p = index(p,'\n');
	if (p == 0) {
	    fprintf(stderr,
		    "Missing newline in single-line contents: %.40s\n",
		    rd->contents);
        }
	*p = 0;			/* terminate the contents */
	return(++p);		/* pointer to start of next field */
     }  /* else */
     
}  /* ParseFieldDef */



/**********************************************************************
 * Main program
 **********************************************************************
 */
#define getmainarg(argc, argv)	   ( (*argv)[2] ? &(*argv)[2] \
					        : (argc--, *(++argv))  )

char *fndstr = FIELDNAMEDELIM;		/* default */
FILE *tfp = NULL;			/* template file */
FILE *ffp = stdin;			/* field definitions file */

main(argc, argv)
int argc;
char *argv[];
{
    char *ffname = NULL;
    char *tfname = NULL;

    DebugSwitch = 0;
    while (argv++, --argc) {
        if ((*argv)[0] == '-') {
	    switch ((*argv)[1]) {
	    case 'f':
		ffname = getmainarg(argc, argv);
		break;
	    case 't':
		tfname = getmainarg(argc, argv);
		break;
	    case 'd':
		fndstr = getmainarg(argc, argv);
		break;
	    case 'x':
		{
	        char *s;
		    s = getmainarg(argc, argv);
		    DebugSwitch = (s && *s) ?  atoi(s) : 1;
		}
	        break;
	    }  /* switch */
	}  /* if */
	else {
	    if (! tfname)
		tfname = *argv;
	}
    }  /* while */

    ffp = stdin;
    tfp = NULL;
    if (ffname && (ffp = fopen(ffname, "r")) == NULL) {
	char err[130];
	sprintf(err, "could not open field desc. file %s", ffname);
	perror(err);
	exit(1);
    }
    if (tfname && (tfp = fopen(tfname, "r")) == NULL) {
	char err[130];
	sprintf(err, "could not open template file %s", tfname);
	perror(err);
	exit(1);
    }

    if (tfp && ffp) {
        fill(tfp, ffp, fndstr);
	fclose(tfp);
	fclose(ffp);
    }
    exit(0);
}  /* main */
