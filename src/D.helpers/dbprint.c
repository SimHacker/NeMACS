/* dbprint.c	print entry from database
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 */

#include "config.h"
#include "defs.h"	    /* only for bufpos */

#include "SysTypes.h"
#include "ndbm.h"

main(argc,argv)
char  **argv;
{
    register    database * db;
    char   *content;
    int     contentlen;

    if (argc != 3) {
	Printf ("Usage: %s database key\n", argv[0]);
	exit (1);
    }
    if ((db = open_db (argv[1])) == 0) {
	Printf ("%s: data base %s not found\n", argv[0], argv[1]);
	exit (1);
    }
    if (get_db (argv[2], (bufpos) strlen (argv[2]),
		&content, &contentlen, (char *(*)()) NULL, db) < 0) {
	Printf ("%s: key %s not found in database %s\n",
		 argv[0], argv[2], argv[1]);
	exit (1);
		    
    } else
	(void) write (1, content, contentlen);
    exit(0);
}
