/* dbcmd.c	database management command interface
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Simple data base manager routines, styled after the dbm routines
 * that came with Unix V7 (it uses a much modified version of them).
 *
 * HISTORY
 *  {2}	11-Dec-84  Devon S. McCullough (Devon@MIT-MC) at unipress
 *	Added RemoveDatabaseEntry.  If you want RemoveDatabaseEntries
 *	(i.e., from all slots) just call repeatedly until it errors.
 *	Made FetchDatabaseEntry check for read-only buffer.
 *
 *  {1}	25-Oct-84  Mike Gallaher (mg) at unipress
 *	Made PutDatabaseEntry put only the visible part of the buffer
 *	(the part within the virtual bounds)
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGSTDERR	TRUE	/* uncomment to enable debug logging */
#include "debuglog.h"

#include "emalloc.h"

#include "buffer.h"

#include "DspTextFrame.h"

#include "exob.h"		/* for DefOperator */

#include "undo.h"
#include "ndbm.h"

/* +++ CONFIG +++ */

#define SearchLen 10		/* max number of components in a database */
				/* search list */

/* --- CONFIG --- */

/***************************************************************************\
* 									    *
* 			Search list manipulation			    *
* 									    *
\***************************************************************************/


typedef struct dbsearch {
    int			dbs_size;	/* number of component databases */
    struct dbsearch    *dbs_next;	/* next search list */
    char	       *dbs_name;	/* name of this search list */
    database	       *dbs[SearchLen];	/* component databases */
} DBSEARCH;

static DBSEARCH *dbroot;	/* the root of the database search lists */


/* FindSL returns a pointer to the search list with the given name.
 */
hidden DBSEARCH *
FindSL (name)
char           *name;
{
    register DBSEARCH *p;

    for (p = dbroot; p; p = p->dbs_next)
	if (strcmp (p->dbs_name, name) == SUCCEED)
	    return (p);
    return (NULL);
}

/* FreeDb releases the storage associated with the given database
 * if that database is no longer a member of any search list.
 * This must be called only after the database has been removed from the
 * search list slot where it is supposed to be deleted from, or this will
 * just find that instance and leave it alone.
 *
 * This is called by remove-from-search-list and clear-search-list.
 */
hidden
FreeDb (db)
database *db;
{
    register DBSEARCH *p;
    register int    i;
    boolean	    found = FALSE;

    for (p = dbroot; p; p = p->dbs_next) {
	for (i = 0; i < p->dbs_size; i++) {
	    if (db == p->dbs[i]) {
		found = TRUE;
		break;
	    }
	}
    }

    if (!found)
	free_db (db);

    return (0);
}

/* delete-search-list removes all databases from the given search list and
 * deletes the search list.
 */
hidden WiredFunction
WDeleteSearchList ()
{
    register DBSEARCH	*sl, *p;
    register char	*name;

    name = getstr (TRUE, ": delete-search-list (name) ");
    if (STRNULL (name))
	return (0);
    if ((sl = FindSL (name)) != NULL) {
	register database   *db;
	register int	     i;

	i = sl->dbs_size;
	while (i-- > 0) {
	    db = sl->dbs[i];
	    sl->dbs[i] = NULL;
	    sl->dbs_size--;
	    FreeDb (db);
	}
	if (dbroot == sl) {
	    dbroot = sl->dbs_next;
	} else {
	    for (p = dbroot; p; p = p->dbs_next) {
		if (p->dbs_next == sl) {
		    p->dbs_next = sl->dbs_next;
		}
	    }
	}
	DoFree (sl->dbs_name, "WDeleteSearchList");
	DoFree (sl, "WDeleteSearchList");
    }
    return (0);
}

hidden int
MungSearchList (cname)
char *cname;
{
#   define MoveToHead	(*cname == 'm')
#   define Remove	(*cname == 'r')

    register DBSEARCH *p;
    register database *db;
    register int    i;
    register char  *name, *content;
    char            slname[MAXMACNAMELEN + 1], prompt[MAXDSPLINELEN + 1];

    Sprintf (prompt, ": %s (name) ", cname);
    name = getstr (TRUE, prompt);
    if (STRNULL (name))
	return (0);
    Strncpy (slname, name, MAXMACNAMELEN);
    content = getstr (TRUE, ":_database file name ");
    if (STRNULL (content))
	return (0);
    if ((p = FindSL (slname)) == NULL) {	/* {3} */
	/* no search list of this name, create new search list */
	DoMalloc (p, (DBSEARCH *), sizeof (DBSEARCH),
		  return (0), "MungSearchList");
	p->dbs_name = savestr (slname);
	p->dbs_size = 0;
	p->dbs_next = dbroot;
	dbroot = p;
    }
    content = SaveAbs (content);

    /* see if database is already in the search list */
    for (i = 0; i < p->dbs_size; i++) {
	if (strcmp (content, p->dbs[i]->dbnm) == SAME) {
	    if (i && MoveToHead) {
		/* if not already at head, move it there */
		register database *q = p->dbs[i];

		while (i--)
		    p->dbs[i + 1] = p->dbs[i];
		p->dbs[0] = q;
	    }
	    if (Remove) {
		FreeDb (p->dbs[i]);
		for (; i < p->dbs_size - 1; i++)
		    p->dbs[i] = p->dbs[i + 1];
		p->dbs_size--;
	    }
	    return (0);
	}
    }
    if (Remove)		/* db is not in search list anyway; just exit */
	return (0);
    if (p->dbs_size >= SearchLen) {	/* error if too many already */
	error2 (Err_max, "components in the search list");
	return (0);
    }
    if ((db = open_db (content)) == NULL) {
	error2 (Err_nodatabase, content);
	return (0);
    }
    /* slide the rest of the dbs down */
    for (i = p->dbs_size; i > 0; i--)
	p->dbs[i] = p->dbs[i - 1];
    p->dbs[0] = db;
    p->dbs_size++;
    return (0);
}

/* extend-database-search-list <slname> <dbname>
 *
 * Make sure database is at the head of the given search list.  If not already
 * in it, add it at the head of the search list.
 */

hidden WiredFunction
WExtendDatabaseSearchList ()
{
    return (MungSearchList ("extend-database-search-list"));
}

hidden WiredFunction
WMoveToHeadOfSearchList ()
{
    return (MungSearchList ("move-to-head-of-search-list"));
}

hidden WiredFunction
WRemoveFromSearchList ()
{
    return (MungSearchList ("remove-from-search-list"));
}

/*********************  displaying search lists  *************************/

/* List the names and contents of all database search lists
 */
hidden int
DoListDatabases ()
{
    register DBSEARCH *p;
    register int    i;

    for (p = dbroot; p; p = p->dbs_next) {
	char            lbuf[MAXDSPLINELEN + 1];

	Sprintf (lbuf, "%.133s:\n", p->dbs_name);
	InsStr (lbuf);
	for (i = 0; i < p->dbs_size; i++) {
	    register database *db = p->dbs[i];

	    Sprintf (lbuf, "    %.60s%.60s\n", db->dbnm,
			    db->dbrdonly ? "   (read only)" : "");
	    InsStr (lbuf);
	}
    }
    return (0);
}

hidden WiredFunction
WListDatabases ()
{
    return ( UseTypeoutWindow ("*database-list*", DoListDatabases) );
}

/***************************************************************************\
* 									    *
* 		       database entry manipulation			    *
* 									    *
\***************************************************************************/


extern char *OpenBufferHole ();

/* fetch-database-entry <dbname> <key>
 *			   
 * fetches an entry from a database into the current buffer
 */
hidden WiredFunction
WFetchDatabaseEntry ()
{
    register DBSEARCH *dbs;
    register int    i;
    char           *dbname, *key, *content, lbuf[MAXDSPLINELEN + 1];
    char           *msg = ": fetch-database-entry (search list) ";
    bufpos          keylen, contentlen;

    if ((dbname = getstr (TRUE, msg)) == NULL)
	return (0);
    if ((dbs = FindSL (dbname)) == NULL) {
	error (Err_nosearchlist);
	return (0);
    }
    CHECKREADONLY ( return(0) );
    Sprintf (lbuf, "%s%s (key) ", msg, dbs->dbs_name);
    key = GetCStr (&keylen, lbuf);
    if (key == NULL)
	return (0);

    for (i = 0; i < dbs->dbs_size; i++) {
	if (get_db (key, keylen, &content, &contentlen,
		    OpenBufferHole, dbs->dbs[i]) == SUCCEED)
	    break;
    }
    TFSetCant1LineOpt (TRUE);
    if (i >= dbs->dbs_size)
	error (Err_noentry);
    return (0);
}


/* put-database-entry <database> <key>
 *
 * Puts the contents of the current buffer into a database
 * 
 */
hidden WiredFunction
WPutDatabaseEntry ()
{
    register DBSEARCH *dbs;
    register int    slot;
    char            lbuf[MAXDSPLINELEN + 1];
    char           *key, *dbname;
    bufpos          keylen;

    dbname = getstr (TRUE, ": put-database-entry (search list) ");
    if (STRNULL (dbname))
	return (0);

    if ((dbs = FindSL (dbname)) == NULL) {
	error (Err_nosearchlist);
	return (0);
    }
    Sprintf (lbuf,
	     ": put-database-entry (database) %.20s (key) ", dbs->dbs_name);
    key = GetCStr (&keylen, lbuf);
    if (STRNULL (key))
	return (0);
    /* Move the gap to the end of the buffer so the buffer will be a
     * contiguous string of bytes.
     */
    GapTo ((bufpos)(s1_cache + s2_cache + 1));

    /* Always write into the first database in the search list.  If that
     * database is read-only, generate an error.  Formerly, this code had
     * written into the first database that was not read-only.  If there
     * were an entry that matched the key in a higher database, that entry
     * would mask the new one, so the user would not see the new entry when
     * they read it back.
     */
#if 1
    slot = dbs->dbs[0]->dbrdonly ? -1 : 0;
#else
    slot = -1;
    for (i = 0; i < dbs->dbs_size; i++) {
	if (dbs->dbs[i]->dbrdonly)
	    continue;
#   if 1
	slot = i;
	break;
#   else
	if (get_db (key, keylen, (char **) NULL, (bufpos *) NULL,
		    (char *(*) ()) NULL, dbs->dbs[i]) != SUCCEED) {
	    slot = i;	/* it wasn't in this db, go use this db */
	    break;
	} else if (slot < 0) {
	    slot = i;	/* it was in this db; keep looking for one that
			 * doesn't already have it, but use this one if none
			 * such
			 */
	}
#   endif
    }
#endif
    /* slot is now:
     *	    index of first writable db in list that didn't have the key
     * or   index of first writable db in list that did have the key
     * or   -1 if all dbs in the search list were read-only
     */
    if (slot < 0) {
	error2 (Err_readonlydb, dbs->dbs_name);
	return (0);
    }
    DEBUG3 ("Writing %s into %s\n", key, dbs->dbs[slot]->dbnm);

    /* Note that keylen may have been changed by get_db, so we have to use
     * strlen here.  The key *has* been zero-terminated by GetCStr.
     */
    if (put_db (key, (bufpos) strlen (key),
#if    0
		&CharAt (1),
		(bufpos) (s1_cache + s2_cache),
#else
		&CharAt (FirstCharacter), 
		(bufpos) (NumCharacters - FirstCharacter + 1),
#endif
		       dbs->dbs[slot]) < 0) {
	error (Err_dbputfailed);
    }
    return (0);
}


/* remove-database-entry <database> <key>
 *
 * Removes an entry from a database, but only from first slot found.
 * 
 */
hidden WiredFunction
WRemoveDatabaseEntry ()
{
    register DBSEARCH *dbs;
    register int    i;
    char            lbuf[MAXDSPLINELEN + 1];
    char           *dbname, *key;
    bufpos	    keylen;

    dbname = getstr (TRUE, ": remove-database-entry (search list) ");
    if (STRNULL (dbname))
	return (0);

    if ((dbs = FindSL (dbname)) == NULL) {
	error (Err_nosearchlist);
	return (0);
    }
    Sprintf (lbuf,
	  ": remove-database-entry (database) %.20s (key) ", dbs->dbs_name);
    key = GetCStr (&keylen, lbuf);

    if (STRNULL (key))
	return (0);
    {
	int		slot = -1;

	for (i = 0; i < dbs->dbs_size; i++) {
	    if (dbs->dbs[i]->dbrdonly)
		continue;
	    if (delete_db (key, keylen, dbs->dbs[i]) == SUCCEED)
		return (0);
	    slot = i;
	}
	if (slot < 0) {
	    error2 (Err_readonlydb, dbs->dbs_name);
	    return (0);
	}
    }
    error (Err_noentry);
    return (0);
}

/*********************  displaying database keys  ***************************/

/* list keys in a given database
 */
hidden
DoLstDbKeys()
{
    register database      *db;
    register char          *dbname;

    dbname = getstr (TRUE, ": &list-database-keys (database fileset) ");
    if (STRNULL (dbname))
	return (0);

    dbname = SaveAbs (dbname);
    if ((db = open_db (dbname)) == NULL) {
	error2 (Err_nodatabase, dbname);
	return (0);
    }
    {
	datum		    key;

	for (firstkey (&key, db); key.dptr!=NULL; nextkey (&key, &key, db)) {
	    InsCStr (key.dptr, key.dsize);
	    InsCStr ("\n", (bufpos) 1);
	}
    }
    return (0);
}

hidden WiredFunction
WListDBkeys ()
{
    return ( UseTypeoutWindow ("*database-key-list*", DoLstDbKeys) );
}

visible
SymsOfDb ()
{
    extern boolean dontLockDatabases;
    
    DefIntVar ("don't-lock-databases",		&dontLockDatabases);

    DefOperator ("extend-database-search-list", WExtendDatabaseSearchList);
    DefOperator ("move-to-head-of-search-list", WMoveToHeadOfSearchList);
    DefOperator ("remove-from-search-list",	WRemoveFromSearchList);
    DefOperator ("delete-search-list",		WDeleteSearchList);
    DefOperator ("fetch-database-entry",	WFetchDatabaseEntry);
    DefOperator ("&list-databases",		WListDatabases);
    DefOperator ("&list-database-keys",		WListDBkeys);
    DefOperator ("put-database-entry",		WPutDatabaseEntry);
    DefOperator ("remove-database-entry",	WRemoveDatabaseEntry);
}
