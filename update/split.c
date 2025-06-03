/* split.c	    split file into chunks of n bytes
 *
 * This is compatible with the standard version, and adds the -b option to
 * count bytes (characters) rather than lines.
 *
 *  16-Apr-86	unipress!mg (Mike Gallaher)
 *	created.
 */

#include <stdio.h>
#include <ctype.h>

#define FALSE	0
#define TRUE	1

#define DFL_CHUNK_PREFIX    "x"
#define DFL_C_CHUNK_SIZE    10000	    /* for chars */
#define DFL_L_CHUNK_SIZE    1000	    /* for lines */

char	chunk_prefix[50];
int	chunk_size;
char   *argv0;	    	    	    	/* holds prog name for error msgs */

/* Return the next chunk name in sequence, or NULL if sequence exhausted.
   If reset is TRUE, reset sequence to beginning and return the first name
   in the sequence.  The next call made with reset FALSE will return the
   second name in the sequence, and so on.  Names are prefixed by string in
   chunk_prefix, with suffix starting with "aa" through "zz". */

char *
chunk_name (reset)
int reset;
{
    static char name[100];
    static int sufpos;
    if (reset) {
	strncpy (name, chunk_prefix, sizeof (name));
	sufpos = strlen (name);
	name[sufpos] = 'a';
	name[sufpos+1] = 'a';
	name[sufpos+2] = '\0';
    } else {
	if (name[sufpos+1]++ >= 'z') {
	    name[sufpos+1] = 'a';
	    if (name[sufpos]++ >= 'z')
		return (NULL);
	}
    }
    return (name);
}

/* Split stdin into files, named by successive calls to chunk_name, of size
   characters each (if chars == 1) or size lines each (if chars == 0). */

split (chars, size)
register int chars, size;
{
    register char *name = chunk_name (TRUE);
    register FILE *chunk = NULL;
    register int left = 0;
    register int c;

    while ((c = getchar()) != EOF) {
	if (left == 0) {
	    if (chunk)
		fclose (chunk);
	    if (name == NULL) {
		char buf[BUFSIZ];
		fprintf (stderr, "%s: ran out of names for chunks\n", argv0);
		exit (1);
	    }
	    if ((chunk = fopen (name, "w")) == NULL) {
		char buf[BUFSIZ];
		sprintf ("%s: can't write %s", argv0, name);
		perror (buf);
		exit (1);
	    }
	    left = size;
	    name = chunk_name (FALSE);
	}
	putc (c, chunk);
	if (chars || c == '\n')
	    left--;
    }
    if (chunk)
	fclose (chunk);
}

/* main is responsible for setting chunk_prefix and reading command line
   arguments, and setting stdin to the input file. */

main (argc, argv)
int argc;
char *argv[];
{
    register int i;
    int chars = 0;		    /* TRUE if chars, FALSE if lines */
    int usestdin = 0;		    /* TRUE if '-' specified */

    argv0 = argv[0];			/* for error messages */
    chunk_size = 0;			/* if it stays zero, default later */
    strncpy (chunk_prefix, DFL_CHUNK_PREFIX, sizeof (chunk_prefix));

    for (i = 1; i < argc; i++) {
	register char *argi = argv[i];
	if (argi[0] == '-') {
	    switch (argi[1]) {
		case '\0':	    /* '-' as file name arg means use stdin */
		    usestdin = 1;
		    break;
		case 'b':
		    chars = 1;
		    break;
		default:
		    if (!isdigit(argi[1])) {
			usage ();
			exit (1);
		    }
		    chunk_size = atoi(&argi[1]);
		    if (chunk_size <= 0) {
			fprintf (stderr, 
"%s: chunksize must be positive integer\n", argv[0]);
			exit (1);
		    }
		    break;
	    }
	} else
	    break;		/* from "for" loop */
    }
    if (!usestdin && i < argc) {
	if (freopen (argv[i], "r", stdin) == NULL) {
	    char buf[BUFSIZ];
	    sprintf (buf, "%s: can't read %s", argv[0], argv[i]);
	    perror (buf);
	    exit (1);
	}
	i++;
    }
    if (i < argc)
	strncpy (chunk_prefix, argv[i], sizeof (chunk_prefix));

    if (chunk_size == 0)    /* if it defaulted (went unspecified) */
	chunk_size = chars ? DFL_C_CHUNK_SIZE : DFL_L_CHUNK_SIZE;
    split (chars, chunk_size);
    return (0);
}

/* print usage message */
usage ()
{
    fprintf (stderr,
"usage: %s [-b] [-chunksize] [file [chunkprefix]]\n\
    -b means count bytes rather than lines\n\
    give file as - for stdin\n\
    chunksize defaults to %d for lines,  %d for chars\n\
    chunkprefix defaults to %s\n",
    argv0, DFL_L_CHUNK_SIZE, DFL_C_CHUNK_SIZE, DFL_CHUNK_PREFIX);
}



