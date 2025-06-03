/* dbbuild.c	    build database from shell script produced by "dblist -p" 
 * 
 * Usage: dbbuild  [-u] [-d] [database-shell-file ...]
 *
 * This program reads a database-updating shell script containing a series
 * of dbadd commands, as produced by dblist -p, and adds the entries it
 * finds there to the databases.  The dbadd commands in the script can
 * refer to more than one database.  If a database does not exist, it will
 * be created.  The -u (update) option causes entries to be added only to
 * those databases that are older than the script file.
 *
 * The program does some checking of the format of the shell script.  It
 * will produce an error message and terminate if it finds bogus input when
 * it expects to read a dbadd command, or if it finds an incomplete entry.
 * Any complete entries in the shell script that occur prior to the "bad"
 * entry or premature EOF will have been put in their database.
 *
 * BUGS
 * Scripts that deviate from the format produced by dblist -p but which 
 * are still valid shell scripts confuse dbbuild.  In particular, 
 * the here-document-terminator must be enclosed in double quotes.
 *
 * The code that parses the script file is hairy, and going through a twisty
 * maze of fseeks that could be simplified.
 *
 * LATER
 *  Add a -c option to specify that the database be emptied first if it
 *  already exists.
 */

#include <stdio.h>
#include "config.h"
#include "defs.h"

#include "SysTypes.h"
#include "portfile.h"

#include "ndbm.h"

#define ENTRYBUFSIZE	8000
#define MAXWORDLENGTH	160
#define MAXLINELENGTH	256

#include "SysError.h"

extern char *malloc();

int debug;		/* -d flag */
int update;		/* -u flag */
int lock = 0;		/* lock db every 100 times */
long line;		/* global line number counter  */
time_t ScriptModTime;	/* modtime of source shell script */

#undef EndsTextLine	/* use our own version */
#define EndsTextLine(c)	    ((c) == '\n')


/* gchar returns the next character from the given file, incrementing the line
 * counter when necessary.
 */
int
gchar(fp)
FILE *fp;
{
    int c  = fgetc(fp);

    if ( EndsTextLine (c)) line ++;
    return(c);
}


/* read_quoted_string reads a string via gchar.  The string may be enclosed in
 * double or single quotes, and may contain characters quoted by a preceding
 * backslash; in particular, embedded quotes may be quoted this way.
 *
 * BUG:  This will mishandle strings that begin with a backslash-quoted
 * character -- it assumes that the string begins with a single- or
 * double-quote or a non-backslash-quoted character.
 */
char *
read_quoted_string (fp)
FILE *fp;
{
    static char lbuf[MAXWORDLENGTH+1];
    register char p, *q = lbuf;
    int delim = 0;		/* zero if whitespace delimited, else ' or " */

#   define IsSpace(p)	(p == ' ' || p == '\t' || EndsTextLine (p))

    /* find the first nonblank character and store it if it's not a quote.
     * If it's a quote, set delim to it; otherwise, leave delim zero,
     * signifying that the string is to be ended by whitespace.
     */
    for (;;) {
	p = *q = gchar (fp);
	if (IsSpace (p))
	    continue;
	if (p == '\'' || p == '"')  /* if it's a quote, arrange that */
	    delim = p;		    /* matching quote terminates string */
	else
	    q++;
	break;
    }
	
    /* scan to the next quote (if delim is a quote) or whitespace (if delim
     * is zero).
     */
    for (;;) {
	p = gchar (fp);
	if (p == '\\') {
	    *q++ = gchar (fp);
	    continue;
	}
	if (delim && p == delim)
	    break;
	if (!delim && IsSpace (p))
	    break;
	*q++ = p;
    }

    *q = '\0';
    return (lbuf);
}


/* Opens the database whose name is given and returns a pointer to it.  If the
 * database doesn't exist, creates it.  Returns NULL if the database should
 * not be updated because it is newer than the script file.
 */

visible database *
open_database (dbname)
char *dbname;
{
    FILE           *fp;
    database	   *db;
    static char	    lbuf[100];

    /* if updating, return NULL if .dat file is newer than script
     */
    Strcpy (lbuf, dbname);
    Strcat (lbuf, ".dat");
    file_clear_cache ();
    if (update && (file_modtime (lbuf) > ScriptModTime))
	return (NULL);

    if ((db = open_db (dbname)))
	return (db);
    /*
     * else it doesn't exist, create it
     */
    if ((fp = fopen (lbuf, "w")) == NULL) {
	perror ("can't write .dat file");
	exit (1);
    }
    (void) fclose (fp);
    Strcpy (lbuf, dbname);
    Strcat (lbuf, ".dir");
    if ((fp = fopen (lbuf, "w")) == NULL) {
	perror ("can't write .dir file");
	exit (1);
    }
    (void) fclose (fp);
    Strcpy (lbuf, dbname);
    Strcat (lbuf, ".pag");
    if ((fp = fopen (lbuf, "w")) == NULL) {
	perror ("can't write .pag file");
	exit (1);
    }
    (void) fclose (fp);
    return (open_db (dbname));
}


/* find_database returns a pointer to a database structure open on the database
 * whose name is given.  Returns NULL if the database should not be updated
 * because it is newer than the script.  Maintains an internal table of open
 * databases, and opens each database (via open_database) only once.  This
 * table consists of two parallel arrays containing the database name and the
 * database structure for each database.  The table is terminated by a null
 * string in the name slot.
 */
#define MAXDBS	    10	    /* max # of databases we can handle at once */
#define MAXNAMELEN  100	    /* max length of a database name */

visible database *
find_database (dbname)
register char *dbname;
{
    static database    *dbs[MAXDBS];
    static char		dbnames[MAXDBS][MAXNAMELEN];
    static int		next;
    register database  *db;
    register int	i;

    /* If it's in the table, then we have already opened this database, so just
     * return its database structure pointer.
     */
#   define NamesMatch(a,b) (*(a) == *(b) && strcmp(a,b) == SAME)
    for (i = 0; dbnames[i][0]; i++) {
	if (NamesMatch (dbnames[i], dbname)) {
	    return (dbs[i]);
	}
    }
    /* It's not in the table, add it.  open_database will return NULL if we're
     * not supposed to update this database; we'll just enter the NULL in the
     * table and return it as the pointer when we're asked about that database
     * later, indicating that our caller shouldn't update it.
     */
    if (next >= MAXDBS) {
	Fprintf (stderr, "too many databases at %s\n", dbname);
	exit (1);
    }
    db = dbs[next] = open_database (dbname);
    Strcpy (dbnames[next], dbname);
    next++;
    return(db);
}

quit (code)
int code;
{
    exit(code);
}

char *argv0;

usage()
{
    Printf("Usage:  %s database-shell-file\n", argv0);
}

/***********************************************************************\
* 								        *
* 			    Begin questionable code		        *
* 								        *
\***********************************************************************/

/* find returns the position within the file fp at which the next occurrence
 * of the string p begins.
 */
long
find(p, fp)
char *p;
FILE *fp;
{
    long stat;
    if (*p) {
	if (*p == gchar (fp))
	    stat = find (p + 1, fp);
        else
	    return (0);
    }
    else
	return (ftell (fp));
    return (stat);
}


/* do_script extracts database entries from script file open on scriptfp
 * 
 * dbname   has the database name in it
 * node	    has the "node" or entry name in it
 * pattern  has the terminator symbol in it (look for that)
 *
 */
hidden
do_script (scriptfp, scriptname)
FILE *scriptfp;
char *scriptname;
{
    char dbadd[MAXWORDLENGTH + 1], dbname[MAXWORDLENGTH + 1],
	 pdbname[MAXWORDLENGTH + 1], pc;
    char node[MAXWORDLENGTH+1], pattern[MAXWORDLENGTH+1], temp[MAXLINELENGTH];

    line++;
    pdbname[0] = '\0';
    node[0] = '\0';
    while (fscanf (scriptfp, "%s", dbadd) != EOF) {
	long            pos, newpos;
	int             c;

	if (strcmp (dbadd, "dbadd") != SAME) {
	    if (dbadd[0] == '#') {
		/*
		 * indicates a shell comment - read the rest of the line 
		 */
		(void) fscanf (scriptfp, "%*[^\n]", temp);
		/* pick off the newline */
		c = gchar (scriptfp);
	    } else {
		/* format of database shell file is bad  */
		(void) fscanf (scriptfp, "%[^\n]", temp);
		Fprintf (stderr,"%s:  bad database shell file:  %s\n",
			      argv0, scriptname);
		Fprintf (stderr,"Line %d: expected dbadd command", line);
		Fprintf (stderr," - instead got:\n%s%s\n", dbadd, temp);
		if (*node)
		    Fprintf (stderr,
			    "Last node added was '%s' in database '%s'\n",
				  node, pdbname);
		else
		    Fprintf (stderr, "no nodes added succesfully\n");
		quit (1);
	    }

	} else {		/* first word *is* dbadd */
	    database       *db;
	    int             completed_entry;
	    long            patlen;

	    /* A valid dbadd command has been read
	     */
	    fscanf (scriptfp, "%s", dbname);
	    if (strcmp (pdbname, dbname) != SAME) {
		/*
		 * if strcmp returns non-zero, the names are not the same,
		 * so we are dealing with a new database. 
		 */
		Strcpy (pdbname, dbname);
		db = find_database (dbname);
	    }
	    Strcpy (node, read_quoted_string(scriptfp));
	    /* skip the white space that follows */
	    while ((c = gchar (scriptfp)) == ' ' || c == '\t');
	    if (c != '<') {
		Fprintf (stderr,"Line %d: expected ' <<' after %s\n", line, node);
		quit (1);
	    } else
		gchar (scriptfp);
	    Strcpy (pattern, read_quoted_string (scriptfp));

	    /* Read past any extraneous blanks following the pattern on the
	     * command line 
	     */
	    (void) fscanf (scriptfp, "%*[^\n]", temp);
	    /* Add a newline to the end of the pattern */
	    patlen = strlen (pattern);
	    pattern[patlen] = '\n';
	    pattern[patlen + 1] = '\0';
	    patlen++;
	    pos = ftell (scriptfp);

	    completed_entry = FALSE;
	    c = '\0';

	    while (!completed_entry) {
		static char     linebuf[132];	/* enough for most cases */
		int		linelen = 0;
		static int	bufsize;
		static char     *entrybufp;
		static int      entrysize;	/* so we know when we run
						 * over entrybuf */
		static int      sizemul;	/* when overrun, malloc in
						 * sizemul blocks */

		if (db == NULL) {	/* check_db returns NULL if we
					 * shouldn't use /* this db  */
		    completed_entry = TRUE;
		    Fprintf (stderr,"%s: skipping %s|%s\n", argv0, dbname, node);
		    continue;
		}
		if ((int)fgets (linebuf, 132, scriptfp) == EOF) {
		    Fprintf (stderr,"%s:\nLine %d:  ", argv0, line);
		    Fprintf (stderr,
			    "Unexpected EOF in entry '%s' of database '%s'\n",
			    node, dbname);
		    quit (1);
		}
		line++;		/* next line, please */
		if (strncmp (pattern, linebuf, strlen (pattern)) == SAME){
						    /* We have the
						     * end-matching pattern
						     */
#ifdef DEBUG
		    Printf ("Putting_db: Node: %s (|%d|) Buf (@%d) (|%d|) db=%d\n",
			    node, strlen (node), entrybufp+1,
			    strlen (entrybufp), db);
#endif DEBUG
#if MULTIUSER
		    if (!lock)
			lock_db (db);
#endif
		    if (put_db (node, (bufpos) strlen(node),
			       entrybufp+1, (bufpos) entrysize-1, db) < 0) {
			Fprintf (stderr, "%s: ", argv0);
			file_error (dbname, "error updating database");
			quit (1);
		    }
#if MULTIUSER
		    if (++lock == 500) {
			lock = 0;
			unlock_db (db);
		    }
#endif
#ifdef DEBUG
		    Printf ("Put node \"%s\" into database \"%s\"\n",node,dbname);
		    Printf ("\tData(%d):<data>\n",entrysize); /*,entrybufp+1);*/
#endif DEBUG
		    completed_entry = TRUE;
		    entrysize = 0;
		    *entrybufp = (char)0;
		    continue;	/* We've got it, and put it, now lose it */
		}
		linelen = strlen (linebuf);
		if (bufsize <= (entrysize + linelen)) {	/* Not enough space in
							 * buf */
		    char           *tmp;
		    tmp = entrybufp;
		    sizemul++;
		    
		    if (!entrybufp) {
			entrybufp = (char *) malloc (sizemul * 1024);
			bufsize = sizemul * 1024;
		    } else {
			entrybufp = (char *) realloc(entrybufp,sizemul * 1024);
			bufsize = sizemul * 1024;
		    }
		    if (!entrybufp) {
			Fprintf (stderr,
				"%s: not enough memory for %s|%s \n ",
				argv0, node, dbname);
			quit (1);
		    }
		}
/*		entrysize += strlen (linebuf);
		Strcat (entrybufp, linebuf);
 */
		Strcpy (entrybufp + entrysize, linebuf);
		entrysize += strlen (linebuf);	/* optimize */
	    }
	}			/* else - valid dbadd command */
    }				/* while not EOF */
}

/***********************************************************************\
* 								        *
* 			    End questionable code		        *
* 								        *
\***********************************************************************/

main(argc,argv)
int argc;
char  **argv; 
{
    int i;
    char *script = NULL;
    extern dontLockDatabases;
    
    dontLockDatabases = TRUE;
    argv0 = argv[0];
    for ( i = 1; i < argc; i++) {
	if (argv[i][0] == '-') {
	    switch (argv[i][1]) {
		case 'u':   update = TRUE; break;
		case 'd':   debug = TRUE; break;
		default:
		    usage();
	    }
	} else {
	    FILE *fp;
	    script = argv[i];
	    /* Check that the database-shell-file is readable */
	    if ((fp = fopen (script, "r")) == NULL) {
		char msg[200];
		Sprintf (msg, "can't read database shell script %s",
				script);
		perror (msg);
		exit(1);
	    }
	    ScriptModTime = file_modtime (script);
	    do_script (fp, script);
	}
    } /* for each command line word */

    /* if no script files given in command line, use stdin */
    if (script == NULL) {
	update = FALSE;			/* doesn't make sense for stdin */
	do_script (stdin, "stdin");
    }
    quit (0);
}

