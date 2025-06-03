/* ndbm.c	low-level database handling primitives
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 */

/*LINTLIBRARY*/

/*
 * Data base routines, based loosely on the standard Unix dbm routines. They
 * fetch and store (key,content) pairs from one of many possible databases.
 * The contents may be arbitrarily large.  See ndbm.h for the data type	     
 * used.
 *
 * database *open_db(file)
 * 	char   *file;
 * 		- Opens the named database.  Needs the files <file>.dat,
 * 		  <file>.pag, <file>.dir.  Returns a pointer to a database
 * 		  structure which is used as input to all the other
 * 		  routines.
 *
 * free_db (db)
 * 	register    database * db;
 * 		- Releases and closes the given database.  You will
 * 		  probably never have to invoke this.
 *
 * lock_db (db)
 *	register database *db;
 *		- Lock the database for a group of IO
 *
 * unlock_db (db)
 *		- Unlock the group lock of lock_db()
 *
 *
 * put_db (key, keylen, content, contentlen, db)
 * 	register database *db;
 * 	char   *key, *content;
 * 	bufpos keylen, contentlen;
 * 		- Given a key and content as strings, put_db puts them
 * 		  into the given database.  The content can be very large.
 * 		  This interacts gracefully with readers in other
 * 		  processes, but not with other writers.  It only works
 * 		  properly if there are any number of readers but only one
 * 		  writer.
 *
 * get_db (key, keylen, content, contentlen, spacefunc, db)
 * 	char *key;
 * 	bufpos keylen;
 * 	char **content;
 * 	bufpos *contentlen;
 * 	char *(*spacefunc)(length);
 * 		- Using the given key string, get_db returns its body in
 * 		  content and contentlen.  The buffer into which the
 * 		  content is read is allocated by calling
 *		  (*spacefunc)(length).  If spacefunc is 0 a default is
 * 		  used that places the contents in allocated memory (but
 * 		  subsequent get_db's will use the same storage).
 *
 * delete_db (key, keylen, db)
 *	char *key;
 *	bufpos keylen;
 *		- Deletes the entry with the given key from the database.
 * 
 * firstkey (db)
 * 	register database *db;
 * 		- Returns the key of the first entry in the database (in
 * 		  some random ordering).
 *
 * nextkey (key, db)
 * 	register    database * db;
 * 	datum key;
 * 		- Returns the next key after the given key, in the same
 * 		  random ordering as firstkey().  These routines are used
 * 		  to step through the database.  The order really is
 * 		  random.
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

/*#define DEBUGSTDERR	TRUE	/* uncomment to enable debug logging */
#include "debuglog.h"

#include "emalloc.h"

#include "portfile.h"
#include "ndbm.h"

visible boolean	    dontLockDatabases;

hidden database       *curDatabase;

hidden		    fetch ();
hidden success	    delete ();
hidden success	    store ();
hidden bufpos	    cmpdatum ();
hidden long	    hashinc ();
hidden long	    calchash ();
hidden		    firsthash ();
hidden		    ndbm_access ();
/*hidden long	    forder ();*/
hidden success	    getbit ();
hidden success	    setbitf ();

#if	ALIGNMENT == 1		/* if alignment doesn't matter */

#define getlong(p)	*(long *)(p)
#define putlong(p,val)	*(long *)(p) = val

#else	/* Otherwise ensure correct alignment */

/*
 * These functions ensure that words and longwords will be accessed and
 * stored on the proper boundaries to satisfy the machine hardware.
 */

#define BADBOUNDARY(p) ((int) p & (ALIGNMENT - 1))	/* {2} */


/* getlong accepts a pointer to a longword which is not necessarily on a
 * longword boundary.  Returns a pointer to a copy of that longword which IS
 * guaranteed to be properly aligned.  Note that this copy is static to this
 * function and will not be preserved across multiple invocations of getlong.
 */
hidden long
getlong (p)
register char  *p;
{
    long            xp;

    if (BADBOUNDARY (p)) {
	*((char *) &xp) = *p++;
	*(1 + (char *) &xp) = *p++;
	*(2 + (char *) &xp) = *p++;
	*(3 + (char *) &xp) = *p++;
	return (xp);
    } else
	return *(long *) p;
}


hidden
putlong (p, val)
register char  *p;
long            val;
{
    if (BADBOUNDARY (p)) {
    
	/* This fix is necessary to avoid "fatal error in /lib/ugen" (the
	 * message gives no other explanation!)
	 */
#	if MACH_MIPS
	    register char *vp = (char *) &val;

	    *(char *) p++ = *vp;
	    *(char *) p++ = *(1 + vp);
	    *(char *) p++ = *(2 + vp);
	    *(char *) p++ = *(3 + vp);
#	else
	    *(char *) p++ = *((char *) &val);
	    *(char *) p++ = *(1 + (char *) &val);
	    *(char *) p++ = *(2 + (char *) &val);
	    *(char *) p++ = *(3 + (char *) &val);
#	endif

    } else
	*(long *) p = val;
}


#endif  /* ALIGNMENT == 1 */


/***************************************************************************\
*                                                                           *
* 		     main entry points called from outside                  *
*                                                                           *
\***************************************************************************/

visible database *
open_db (file)
char           *file;
{
    register database *db;
    register int    len;

    DoMalloc (db, (database *), sizeof (*db), return (0), "open_db:db");
    len = strlen (file) + 5;
    DoMalloc (db->dirnm, (char *), (4 * len), return (0), "open_db:db->dirnm");
    db->pagnm = db->dirnm + len;
    db->datnm = db->pagnm + len;
    db->dbnm = db->datnm + len;
    len -= 5;
    Strcpy (db->dirnm, file);
    Strcpy (db->dirnm + len, ".dir");
    Strcpy (db->pagnm, file);
    Strcpy (db->pagnm + len, ".pag");
    Strcpy (db->datnm, file);
    Strcpy (db->datnm + len, ".dat");
    Strcpy (db->dbnm, file);
    db->oldpagb = -1;
    db->olddirb = -1;
    if (setup_db (db) < 0) {
	DoFree (db->dirnm, "open_db");
	DoFree ((char *) db, "open_db");
	return (NULL);
    }
    db->maxbno = file_fd_size (db->dirf) * BYTESIZ - 1;
#if MULTIUSER
    (void) unset_db (db);
#endif
    return (db);
}


/* free_db closes the files associated with the given database, if they are
 * open, and frees the storage associated with that database.
 */
visible success
free_db (db)
register database *db;
{
    if (db == NULL)
	return (FAIL);
    if (curDatabase == db) {
	if (db->dirf >= 0)
	    file_close (db->dirf);
	if (db->pagf >= 0)
	    file_close (db->pagf);
	if (db->datf >= 0)
	    file_close (db->datf);
	db->dirf = -1;
	db->pagf = -1;
	db->datf = -1;
	curDatabase = NULL;
    }
    DoFree (db->dirnm, "free_db");
    DoFree ((char *) db, "free_db");
    return (SUCCEED);
}


/* setup_db opens the files if necessary, and, if MULTIUSER, locks them to
 * prevent contention headaches.  A call to this must be dynamically matched
 * by a call to unset_db to unlock the database.
 *     
 * Returns  SUCCEED if the files were opened successfully
 *	    FAIL if the files could not be opened, or if db is given as NULL
 */
hidden success
setup_db (db)
register database *db;
{
    if (db == NULL)
	return (FAIL);

    if (
#if MULTIUSER
	curDatabase != db || !file_fd_identical (curDatabase->pagf,db->pagf)
#else
	curDatabase != db
#endif
	) {
	if (curDatabase) {
	    if (curDatabase->dirf > 0)
		file_close (curDatabase->dirf);
	    if (curDatabase->pagf > 0)
		file_close (curDatabase->pagf);
	    if (curDatabase->datf > 0)
		file_close (curDatabase->datf);
	    curDatabase->dirf = -1;
	    curDatabase->pagf = -1;
	    curDatabase->datf = -1;
	    curDatabase = NULL;
	}
	db->dirf = file_open (db->dirnm, O_RDWR);
	db->dbrdonly = FALSE;
	if (db->dirf < 0) {
	    db->dbrdonly = TRUE;
	    db->dirf = file_open (db->dirnm, O_RDONLY);
	}
	db->pagf = file_open (db->pagnm, db->dbrdonly ? O_RDONLY : O_RDWR);
	db->datf = file_open (db->datnm, db->dbrdonly ? O_RDONLY : O_RDWR);
	if (db->dirf < 0 || db->pagf < 0 || db->datf < 0) {
	    file_close (db->dirf);
	    file_close (db->pagf);
	    file_close (db->datf);
	    return (FAIL);
	}
#ifdef FIOCLEX
	/* Arrange that these files be closed whenever the process exec(2)'s
	 */
	(void) ioctl ((int) db->dirf, (int) FIOCLEX, (char *) NULL);
	(void) ioctl ((int) db->pagf, (int) FIOCLEX, (char *) NULL);
	(void) ioctl ((int) db->datf, (int) FIOCLEX, (char *) NULL);
#endif
#if MULTIUSER
	/* Invalidate the pag and dir caches because the files whose blocks
	 * they contain are now closed.
	 */
	db->oldpagb = -1;
	db->olddirb = -1;
#endif
    }

#if MULTIUSER
    /* Lock the pag file to prevent other processes from updating it or any of
     * the other files.  This is only an advisory lock; those other
     * processes must use this same function for this to work.
     */
    if (lock_db (db) < 0)
	return (FAIL);

    /* If the pag file has been updated since we last did a store or delete,
     * then our pag and dir caches are no longer valid; mark them so.
     */
    if (curDatabase) {
	if (file_fd_modtime (db->pagf) != db->mtime) {
	    db->oldpagb = -1;
	    db->olddirb = -1;
	}
    }

#endif	/* MULTIUSER */

    curDatabase = db;
    return (SUCCEED);
}

/* unset_db releases the database files that had previously been reserved by a
 * setup_db.  This must be matched by a previous call to setup_db.
 */
unset_db (db)
register database *db;
{
#if MULTIUSER
    (void) unlock_db (db);
#endif
}

/***************************************************************************\
*                                                                           *
*			    Database file locking			    *
*                                                                           *
\***************************************************************************/


#if MULTIUSER

/* Lock the pag file to prevent other processes from updating it or any of
 * the other files
 */
visible success
lock_db (db)
register database *db;
{
    if (!dontLockDatabases && !db->dblocked && !db->dbrdonly) {
	DEBUG2 ("Locking database %s\n", db->dbnm);
	if (file_fd_lock (db->pagf) < 0)
	    return (FAIL);
	db->dblocked = TRUE;
    }
    return (SUCCEED);
}

visible success
unlock_db (db)
register database *db;
{
    if (db->dblocked) {
	DEBUG2 ("Unlocking database %s\n", db->dbnm);
	if (file_fd_unlock (db->pagf) < 0)
	    return (FAIL);
	db->dblocked = FALSE;
    }
    return (SUCCEED);
}
#endif /* MULTIUSER */


/***************************************************************************\
*                                                                           *
* 		   This section maintains the .dat file.                    *
*                                                                           *
\***************************************************************************/

visible success
put_db (key, keylen, content, contentlen, db)
register database  *db;
char		   *key, *content;
bufpos		    keylen, contentlen;
{
    datum          keyd, value;

    keyd.dptr = key;
    keyd.dsize = keylen;
    fetch (&value, &keyd, db);		/* sets up and locks db */
    if (setup_db (db) < 0)
	return (FAIL);
    keyd.val2 = contentlen;
    keyd.val1 = (value.dptr && value.val2 >= contentlen)
	? file_seek (db->datf, value.val1, 0)
	: file_seek (db->datf, 0L, 2);
    if (store (&keyd, db) < 0)
	return (FAIL);
    if (file_write (db->datf, content, (bufpos) contentlen) < 0)
	return (FAIL);
    unset_db (db);
    return (SUCCEED);
}


hidden char    *
DefaultSpacefunc (n)
bufpos          n;
{
    static char    *space;
    static bufpos   spacelen;

    if (spacelen >= n && space)
	return (space);
    spacelen = spacelen * 3 / 2;
    if (n + 100 > spacelen)
	spacelen = n + 100;
    if (space)
	DoFree (space, "DefaultSpacefunc");
    DoMalloc (space, (char *), spacelen, return (0), "DefaultSpacefunc");
    return (space);
}


visible success
get_db (key, keylen, content, contentlen, spacefunc, db)
char           *key;
bufpos          keylen;
char          **content;
bufpos         *contentlen;
char           *(*spacefunc) ();
register database *db;
{
    datum           value;
    bufpos	    len;

    if (spacefunc == (char *(*)()) NULL)
	spacefunc = DefaultSpacefunc;
    {
	datum kvalue;

	kvalue.dptr  = key;
	kvalue.dsize = keylen;
 	fetch (&value, &kvalue, db);	    /* sets up and locks db */
    }
    if (value.dptr == NULL)
	return (FAIL);
    if (content == NULL || contentlen == 0)
	return (FAIL);	/* was 1 */
    *contentlen = value.val2;
    if ((*content = (*spacefunc) (value.val2)) == 0)
	return (FAIL);
    (void) setup_db (db);
    if (file_seek (db->datf, value.val1, 0) < 0)
	return (FAIL);
    len = file_read (db->datf, *content, (bufpos) *contentlen);
    unset_db (db);
    return ( len == *contentlen ? SUCCEED : FAIL);
}

visible success
delete_db (key, keylen, db)
register database  *db;
char		   *key;
bufpos		    keylen;
{
    datum           keyd;

    keyd.dptr = key;
    keyd.dsize = keylen;
    return (delete (&keyd, db));
}

/***************************************************************************\
*                                                                           *
*		    Enumerating keys in the database			    *
*                                                                           *
\***************************************************************************/

/* firstkey returns in the datum keyp the first data item in the database db.
 * Returns SUCCEED if the database could be opened, FAIL if not.  
 */
visible success
firstkey (keyp, db)
datum	 *keyp;
register database *db;
{
#if MULTIUSER
    if (setup_db (db) < 0)
	return (FAIL);
#endif
    firsthash (keyp, 0L, db);
#if MULTIUSER
    unset_db (db);
#endif
    return (SUCCEED);
}


visible
nextkey (dkeyp, skeyp, db)
datum           *dkeyp;
datum           *skeyp;
register database *db;
{
    register int    i;
    datum           item, bitem;
    long            hash;
    boolean         f;

#if MULTIUSER
    if (setup_db (db) < 0)
	return;
#endif
    hash = calchash (skeyp);
    ndbm_access (hash, db);
    f = TRUE;
    for (i = 0;; i++) {
	makdatum (&item, db->pagbuf, i);
	if (item.dptr == NULL)
	    break;
	if (cmpdatum (skeyp, &item) <= 0)
	    continue;
	if (f || cmpdatum (&bitem, &item) < 0) {
	    bitem = item;
	    f = FALSE;
	}
    }
    if (f == FALSE) {
	*dkeyp = bitem;
    } else {
	hash = hashinc (hash, db);
	if (hash == 0)
	    *dkeyp = item;
	else
	    firsthash (dkeyp, hash, db);
    }
#if MULTIUSER
    unset_db (db);
#endif
}

/***************************************************************************\
*                                                                           *
* 		   This section maintains the .pag file.                    *
*                                                                           *
\***************************************************************************/

/* cmpdatum compares the keys in the two given datums (i.e., the string
 * defined by their dptr/dsize fields).  Returns:
 * 
 *	negative	if d1p <  d2p
 *	zero (SAME)	if d1p == d2p
 *	positive	if d1p >  d2p
 */
hidden bufpos
cmpdatum (d1p, d2p)
register datum        *d1p, *d2p;
{
    register bufpos n;
    register char  *p1, *p2;

    n = d1p->dsize;
    if (n != d2p->dsize)
	return (n - d2p->dsize);
    if (n == 0)
	return (SAME);
    p1 = d1p->dptr;
    p2 = d2p->dptr;
    do {
	if (*p1++ != *p2++)
	    return (*--p1 - *--p2);
    } while (--n);
    return (SAME);
}

/* fetch finds the entry with the given key.  Returns null datum in itemp if
 * not found.
 */
hidden
fetch (itemp, keyp, db)
datum		*itemp;
datum           *keyp;
register database *db;
{
    register int    i;

#if MULTIUSER
    if (setup_db (db) < 0)
	return;
#endif
    ndbm_access (calchash (keyp), db);
    for (i = 0;; i++) {
	makdatum (itemp, db->pagbuf, i);
	if (itemp->dptr == NULL)
	    break;
	if (cmpdatum (keyp, itemp) == SAME)
	    break;
    }
#if MULTIUSER	    
    unset_db (db);
#endif
}

/* delete deletes the entry with the given key.
 */
hidden success
delete (keyp, db)
register database *db;
datum           *keyp;
{
    register int    i;
    datum           item;

#if MULTIUSER
    if (setup_db (db) < 0)
	return (FAIL);
#endif

    if (db->dbrdonly) {
#if MULTIUSER
	unset_db (db);
#endif
	return (FAIL);
    }
    ndbm_access (calchash (keyp), db);
    for (i = 0;; i++) {
	makdatum (&item, db->pagbuf, i);
	if (item.dptr == NULL) {
#if MULTIUSER
	    unset_db (db);
#endif
	    return (FAIL);
	}
	if (cmpdatum (keyp, &item) == SAME) {
	    (void) delitem (db->pagbuf, i);
	    break;
	}
    }
#if !MULTIUSER
    (void) setup_db (db);
#endif
    if (file_seek (db->pagf, pbtob (db->blkno), 0) < 0)
	return (FAIL);
    if (file_write (db->pagf, db->pagbuf, (bufpos) PBLKSIZ) < 0)
	return (FAIL);
#if MULTIUSER
    db->mtime = file_fd_modtime (db->pagf); /* save time I last modified */
    unset_db (db);
#endif
    return (SUCCEED);
}

hidden success
store (keyp, db)
register database *db;
datum           *keyp;
{
    register int    i;
    register long   b;
    datum           item;
    char            ovfbuf[PBLKSIZ];

#if !MULTIUSER
    if (setup_db (db) < 0)
	return (FAIL);
#endif
    if (db->dbrdonly)
	return (FAIL);
    for (;;) {
	/* store itself is surrounded by setup_db, so we don't need to do one
	 * here
	 */
	ndbm_access (calchash (keyp), db);
	for (i = 0;; i++) {
	    makdatum (&item, db->pagbuf, i);
	    if (item.dptr == NULL)
		break;
	    if (cmpdatum (keyp, &item) == SAME) {
		(void) delitem (db->pagbuf, i);
		break;
	    }
	}
	i = additem (db->pagbuf, keyp);
	if (i >= 0) {
	    if (file_seek (db->pagf, pbtob (db->blkno), 0) < 0)
		return (FAIL);
	    if (file_write (db->pagf, db->pagbuf, (long) PBLKSIZ) < 0)
		return (FAIL);
#if MULTIUSER
	    db->mtime = file_fd_modtime (db->pagf);
#endif
	    return (SUCCEED);
	}

	if (keyp->dsize + 2 * sizeof (long) + 2 * sizeof (short) >= PBLKSIZ)
	    return (FAIL);
	bzero (ovfbuf, PBLKSIZ);
	for (i = 0;;) {
	    makdatum (&item, db->pagbuf, i);
	    if (item.dptr == NULL)
		break;
	    if (calchash (&item) & (db->hmask + 1)) {
		(void) additem (ovfbuf, &item);
		(void) delitem (db->pagbuf, i);
		continue;
	    }
	    i++;
	}
	if (file_seek (db->pagf, pbtob (db->blkno), 0) < 0)
	    return (FAIL);
	if (file_write (db->pagf, db->pagbuf, (bufpos) PBLKSIZ) < 0)
	    return (FAIL);
	b = db->blkno + db->hmask + 1L;
	if (file_seek (db->pagf, pbtob (b), 0) < 0)
	    return (FAIL);
	if (file_write (db->pagf, ovfbuf, (bufpos) PBLKSIZ) < 0)
	    return (FAIL);
#if MULTIUSER
	db->mtime = file_fd_modtime (db->pagf);
#endif
	(void) setbitf (db);
    }
    /* ASSERT: never gets here */
}


hidden
firsthash (keyp, hash, db)
register datum	   *keyp;
register database  *db;
long		    hash;
{
    register int    i;
    datum           bitem;

    for (;;) {
	/* firsthash itself is surrounded by setup_db, so we needn't do one
	 * here
	 */
	ndbm_access (hash, db);
	makdatum (&bitem, db->pagbuf, 0);
	for (i = 0;; i++) {
	    makdatum (keyp, db->pagbuf, i);
	    if (keyp->dptr == NULL)
		break;
	    if (cmpdatum (&bitem, keyp) < 0)
		bitem = *keyp;
	}
	if (bitem.dptr != NULL) {
	    *keyp = bitem;
	    return;
	}
	hash = hashinc (hash, db);
	if (hash == 0)
	    return;
    }
}


/* ndbm_access reads into the pag cache the block corresponding to the given
 * hash value, which was previously computed by calchash.  Anything that
 * depends on the pag cache must call ndbm_access first.  Calls to ndbm_access
 * must be surrounded by setup_db/unset_db.
 */
hidden
ndbm_access (hash, db)
register database *db;
long            hash;
{
    for (db->hmask = 0;; db->hmask = (db->hmask << 1) + 1) {
	db->blkno = hash & db->hmask;
	db->bitno = db->blkno + db->hmask;
	if (getbit (db) == SUCCEED)
	    break;
    }
    if (db->blkno != db->oldpagb) {
	bzero (db->pagbuf, PBLKSIZ);
#if !MULTIUSER
	/* ndbm_access is surrounded by setup_db so we needn't do one here */
	(void) setup_db (db);
#endif
	(void) file_seek (db->pagf, pbtob (db->blkno), 0);
	(void) file_read (db->pagf, db->pagbuf, (bufpos) PBLKSIZ);
	(void) chkblk (db->pagbuf);
	db->oldpagb = db->blkno;
    }
}

#if	0
visible long
forder (keyp, db)
register database *db;
datum           *keyp;
{
    long            hash;

/*	if (setup_db(db) < 0)
		return(-1);
 */
    hash = calchash (keyp);
    for (db->hmask = 0;; db->hmask = (db->hmask << 1) + 1) {
	db->blkno = hash & db->hmask;
	db->bitno = db->blkno + db->hmask;
	if (getbit (db) == SUCCEED)
	    break;
    }
    return (db->blkno);
}

#endif /* 0 */

/***************************************************************************\
*                                                                           *
* 		   This section maintains the .dir file.                    *
*                                                                           *
\***************************************************************************/


hidden success
getbit (db)
register database *db;
{
    long            bn;
    register long   b, i, n;

    if (db->bitno > db->maxbno)
	return (0);
    n = db->bitno % BYTESIZ;
    bn = db->bitno / BYTESIZ;
    i = bn % DBLKSIZ;
    b = bn / DBLKSIZ;
    if (b != db->olddirb) {
	bzero (db->dirbuf, DBLKSIZ);
#if !MULTIUSER
	(void) setup_db (db);
#endif
	(void) file_seek (db->dirf, dbtob (b), 0);
	(void) file_read (db->dirf, db->dirbuf, (bufpos) DBLKSIZ);
	db->olddirb = b;
    }
    if (db->dirbuf[i] & (1 << n))
	return (FAIL);
    return (SUCCEED);
}


hidden success
setbitf (db)
register database *db;
{
    long            bn;
    register long   i, n, b;

    if (db->dbrdonly)
	return (FAIL);
    if (db->bitno > db->maxbno) {
	db->maxbno = db->bitno;
	(void) getbit (db);
    }
    n = db->bitno % BYTESIZ;
    bn = db->bitno / BYTESIZ;
    i = bn % DBLKSIZ;
    b = bn / DBLKSIZ;
    db->dirbuf[i] |= (1 << n);
#if !MULTIUSER
    (void) setup_db (db);
#endif
    if (file_seek (db->dirf, dbtob (b), 0) < 0)
	return (FAIL);
    if (file_write (db->dirf, db->dirbuf, (bufpos) DBLKSIZ) < 0)
	return (FAIL);
    return (SUCCEED);
}

/* makdatum fetches from the pag file the datum that points at the key and
 * data stored in the n'th record in the pag file.  The datum contains a char
 * pointer to the key (in memory in the pag buffer) and to the place in the
 * dat file where the corresponding data is stored.  Returns in the datum
 * given by itemp the following:
 * 
 *	dptr	    pointer, in the pag buffer, to the key of the n'th record
 *	dsize	    size of the key of the n'th record
 *	val1	    seek address within dat file of n'th record
 *	val2	    length of data within dat file of n'th record
 * 
 * buf is the block from the pag file, n is the number of the record within
 * the pag file (0 is the first).
 */
hidden
makdatum (itemp, buf, n)
datum	       *itemp;
char            buf[PBLKSIZ];
int             n;
{
    register short *sp;
    register int    t;
    register char  *lp;		/* {4} */

    sp = (short *) buf;
    if (n < 0 || n >= sp[0]) {
	itemp->dptr = NULL;
	itemp->dsize = 0;
	return;
    }
    t = PBLKSIZ;
    if (n > 0)
	t = sp[n + 1 - 1];
    lp = buf + sp[n + 1];	/* {4} */
    itemp->val1 = getlong (lp);
    lp += sizeof (long);	/* {4} */
    itemp->val2 = getlong (lp);
    lp += sizeof (long);	/* {4} */
    itemp->dptr = lp;
    itemp->dsize = t - sp[n + 1] - 2 * sizeof (long);
}


int             hitab[16] = {
#if 1
		    61, 57, 53, 49, 45, 41, 37, 33,
		    29, 25, 21, 17, 13, 9, 5, 1,
#else
		    055, 043, 036, 054, 063, 014, 004, 005,
		    010, 064, 077, 000, 035, 027, 025, 071,
#endif
};

long            hltab[64] = {
		     06100151277L, 06106161736L, 06452611562L, 05001724107L,
		     02614772546L, 04120731531L, 04665262210L, 07347467531L,
		     06735253126L, 06042345173L, 03072226605L, 01464164730L,
		     03247435524L, 07652510057L, 01546775256L, 05714532133L,
		     06173260402L, 07517101630L, 02431460343L, 01743245566L,
		     00261675137L, 02433103631L, 03421772437L, 04447707466L,
		     04435620103L, 03757017115L, 03641531772L, 06767633246L,
		     02673230344L, 00260612216L, 04133454451L, 00615531516L,
		     06137717526L, 02574116560L, 02304023373L, 07061702261L,
		     05153031405L, 05322056705L, 07401116734L, 06552375715L,
		     06165233473L, 05311063631L, 01212221723L, 01052267235L,
		     06000615237L, 01075222665L, 06330216006L, 04402355630L,
		     01451177262L, 02000133436L, 06025467062L, 07121076461L,
		     03123433522L, 01010635225L, 01716177066L, 05161746527L,
		     01736635071L, 06243505026L, 03637211610L, 01756474365L,
		     04723077174L, 03642763134L, 05750130273L, 03655541561L,
};

hidden long
hashinc (hash, db)
register database *db;
long            hash;
{
    long            bit;

    hash &= db->hmask;
    bit = db->hmask + 1;
    for (;;) {
	bit >>= 1;
	if (bit == 0)
	    return (0L);
	if ((hash & bit) == 0)
	    return (hash | bit);
	hash &= ~bit;
    }
}

/* calchash computes the hash value for the given string, which is given an
 * struct item containing the char pointer and length of the string.  The hash
 * value depends on the length of the string and the data in the string.
 * The hash value is "scaled" according to the size of the database pag
 * file, so that the hash values tend to lie within the existing pag file.
 */
hidden long
calchash (itemp)
register datum           *itemp;
{
    register bufpos i, j, f;
    long            hashl;
    int             hashi;

    hashl = 0;
    hashi = 0;
    for (i = 0; i < itemp->dsize; i++) {
	f = itemp->dptr[i];
	for (j = 0; j < BYTESIZ; j += 4) {
	    hashi += hitab[f & 0xf];
	    hashl += hltab[hashi & 0x3f];
	    f >>= 4;
	}
    }
    return (hashl);
}


hidden success
delitem (buf, n)
char            buf[PBLKSIZ];
int		n;
{
    register short *sp;
    register bufpos i1, i2, i3;

    sp = (short *) buf;
    if (n < 0 || n >= sp[0])
	return (FAIL);
    i1 = sp[n + 1];
    i2 = PBLKSIZ;
    if (n > 0)
	i2 = sp[n + 1 - 1];
    i3 = sp[sp[0] + 1 - 1];
    if (i2 > i1)
	while (i1 > i3) {
	    i1--;
	    i2--;
	    buf[i2] = buf[i1];
	    buf[i1] = 0;
	}
    i2 -= i1;
    for (i1 = n + 1; i1 < sp[0]; i1++)
	sp[i1 + 1 - 1] = sp[i1 + 1] + i2;
    sp[0]--;
    sp[sp[0] + 1] = 0;
    return (SUCCEED);
}


hidden int
additem (buf, itemp)
char            buf[PBLKSIZ];
datum           *itemp;
{
    register short *sp;
    register char  *p;
    register bufpos i1, i2;

    sp = (short *) buf;
    i1 = PBLKSIZ;
    if (sp[0] > 0)
	i1 = sp[sp[0] + 1 - 1];
    i1 -= itemp->dsize + 2 * sizeof (long);
    i2 = (sp[0] + 2) * sizeof (short);
    if (i1 <= i2)
	return (-1);
    sp[sp[0] + 1] = i1;
    p = &buf[i1];
    putlong (p, itemp->val1);
    p += sizeof (long);
    putlong (p, itemp->val2);
    p += sizeof (long);
    for (i2 = 0; i2 < itemp->dsize; i2++) {
	*p++ = itemp->dptr[i2];
    }
    sp[0]++;
    return (sp[0] - 1);
}


hidden success
chkblk (buf)
char            buf[PBLKSIZ];
{
    register short *sp;
    register int    t, i;

    sp = (short *) buf;
    t = PBLKSIZ;
    for (i = 0; i < sp[0]; i++) {
	if (sp[i + 1] > t) {
	    bzero (buf, PBLKSIZ);
	    return (FAIL);
	}
	t = sp[i + 1];
    }
    if (t < (sp[0] + 1) * sizeof (short)) {
	bzero (buf, PBLKSIZ);
	return (FAIL);
    }
    return (SUCCEED);
}


