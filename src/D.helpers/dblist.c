/* dblist.c	list entries from a database
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Whereas the underlying database mechanism accepts arbitrary binary keys of
 * any length, and binary data of any length, this utility imposes some
 * restrictions on the entries it handles.  It treats the keys as text strings
 * with a limit of 200 characters, and treats the entries as text that must
 * end with a newline.  If an entry does not end with a newline, it adds one
 * so that the shell (or dbbuild) script "here document" terminator will begin
 * on a new line.
 */

#include "config.h"
#include "defs.h"	    /* only for bufpos */

#include "SysTypes.h"
#include "portfile.h"
#include "ndbm.h"

#define MAXKEYLEN   200	    /* maximum length of database key string */

/* shellquote accepts a pointer to a null-terminated raw string and returns
 * a pointer to a version of that string that is suitably quoted for the
 * bourne shell.  It will be enclosed in doublequotes; any doublequotes
 * embedded in the string will be themselves quoted with backslash.
 */
hidden char *
shellquote (s)
register char *s;
{
    static char qbuf[MAXKEYLEN];
    register char *d = qbuf;

    *d++ = '"';
    while (*s && d < qbuf+sizeof(qbuf)-1) {
	if (*s == '"' || *s == '\\' )
	    *d++ = '\\';
	*d++ = *s++;
    }
    *d++ = '"';
    *d = '\0';
    return (qbuf);
}

main (argc,argv)
int argc;
char  **argv;
{
    register    database *db;
    register char  *p;
    char	   *ndb;
    char           *dbname   = NULL;
    int i;
    boolean	    listlens = FALSE;
    boolean	    makeproc = FALSE;
    datum key;
    extern boolean  dontLockDatabases;

    dontLockDatabases = TRUE;

    if (argc<2) {
	Printf ("Usage: %s database [ -l ] [ -p newdatabase ]\n",
			argv[0]);
	exit (1);
    }
    for( i = 1; i < argc; i++ ) {
        p=argv[i];
        if( *p != '-' ) {
            if ((db = open_db (p)) == NULL) {
	        Printf ("%s: data base %s not found\n", argv[0], p);
	        exit (1);
            }    
            dbname = p;
            continue;
        }
        *p++;
	switch (*p++) {
		default: 
		    Printf ("Bogus switch: -%c\n", *--p);
                    Printf( " %o ", *p );
		    exit (1);
		case 'l': 
		    listlens = TRUE;
		    break;
		case 'p': 
		    makeproc = TRUE;
                    if( i == argc -1) {
			 ndb=dbname; 
		    } else { 
                        ndb = argv[ i+1 ];
                        if( ++i == argc -1 && dbname == NULL )
			    i--;
                    }
		    break;
		case 0: 
                    if ((db = open_db (argv[i+1])) == NULL) {
	               Printf ( "%s: data base %s not found\n", 
                                     argv[0],argv[i+1]);
	               exit (1);
                    }    
                    dbname = argv[i+1];
                    i++;
		    break;
	    }
    }

    for (firstkey (&key, db); key.dptr != NULL; nextkey (&key, &key, db)) {
	static char buf[MAXKEYLEN];

	if (key.dsize >= sizeof (buf))
	    key.dsize = sizeof (buf) - 1;
	Bcopy (key.dptr, buf, key.dsize);
	buf[key.dsize] = '\0';

	if (makeproc) {
	    static char *ret;
	    static int retlen;

	    /* If an error occurs reading the entry, we'll simply generate an
	     * empty entry for it.
	     */
	    (void) get_db (buf, key.dsize, &ret, &retlen, 
			    (char *(*)()) NULL, db);
	    ret[retlen] = '\0';
	    Printf ("dbadd %s %s <<\"</FoO ThE bAr/>\"\n%s",
			   ndb, shellquote (buf), ret);
	    if (ret[retlen-1] != '\n')
		Printf ("\n");
	    Printf ("</FoO ThE bAr/>\n");
	} else {
	    Printf (listlens ? "%-12s %d,%d\n" : "%s\n",
		    buf, key.val1, key.val2);
	}
    }
    exit(0);
}
