/* dbadd.c	Utility to add entries to database
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Usage:   dbadd   database key
 *
 * Opens database and looks for entry with the given key, and
 * replaces its text with the text read from standard input.  If
 * there is no entry with the given key, a new one will be created.
 *
 * This had tried to use malloc to allocate the buffer because then it could
 * grow its buffer to hold a file of practically any size., but that turned
 * out to be too slow, and was not worth the cost for the small entries
 * that it is most often used for so we now use a fixed-size array to hold
 * the entries.  Turn on USEMALLOC if you want to experiment again.
 *
 * LATER:	malloc some smaller initial input buffer size, issue
 *		read for that number of bytes.  If read returned
 *		that number (ie the file is at least that big)
 *		realloc some more space and read again, until the
 *		read returns 0.
 *		
 */

#include <stdio.h>
#include "config.h"
#include "defs.h"

#include "SysTypes.h"
#include "portfile.h"
#include "ndbm.h"


#define USEMALLOC FALSE

#if	USEMALLOC
    char   *malloc(), *realloc();
    char   *buf;
    int	    bufsize;
#   define BUFSIZEINIT 	3*1024
#   define BUFSIZEINCR	5*1024

#else
#   define BUFSIZE		20000
    char	buf[BUFSIZE];
#endif


main (argc, argv)
int	argc;
char  **argv;
{
    register database *db;
    char *dbname, *key;
    register long      n, len = 0;

    if (argc != 3) {
	Printf ("Usage: %s database key\n", argv[0]);
	exit (1);
    }
    dbname = argv[1];
    key = argv[2];
    if ((db = open_db (dbname)) == NULL) {
	Printf ("%s: data base %s not found\n", argv[0], dbname);
	exit (1);
    }
#if USEMALLOC
    buf = malloc (BUFSIZEINIT);
    bufsize = BUFSIZEINIT;
    while ((n = file_read (0, buf + len, (bufsize - len))) > 0) {
	len += n;
	if (len >= bufsize) {
	   bufsize += BUFSIZEINCR;
	   if ((buf = realloc (buf, bufsize)) == 0) {
		Fprintf (stderr,
			"%s: could not realloc more than %d bytes\n",
			argv[0], bufsize);
		exit (1);
	   }
	}
    }
#else
    len = file_read (0, buf, (long) BUFSIZE);
    if (len == BUFSIZE) {
	Fprintf (stderr,
		 "%s: warning: entry %s may be truncated\n",
		 argv[0], key);
    }
    
#endif
    if (put_db (key, (bufpos) strlen (key), buf, (bufpos) len, db) < 0) {
	Fprintf (stderr, "%s: ", argv[0]);
	file_error (dbname, "error updating database");
	exit (1);
    }
    exit (0);
}
