/* ndbm.h	database handling definitions
 *
 *		Copyright(c) 1984,1988	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This set of data base routines is similar to the Unix dbm library,
 * with  a  few  changes:
 * 
 *	data base  entries aren't (key,value) pairs, they are simply
 *	datum's which  have two longs to hold the values.
 * 
 *	This mechanism supports multiple data bases.
 *
 * Files which must be included before this file:
 *	config.h
 *	defs.h
 *	SysTypes.h
 *	SysFile.h	for LOCK_EX	(flock)
 *	unistd.h	for F_ULOCK	(lockf)
 *	fcntl.h		for F_SETLK	(fcntl)
 */

#define MULTIUSER    TRUE	/* TRUE to enable timestamp checking and file
				 * locking to avoid contention among processes
				 * updating the database.
				 */


#define	PBLKSIZ	4096		/* Page block size */
#define	DBLKSIZ	4096		/* directory block size */
#define	BYTESIZ	8		/* bits per byte */

/* pbtob    Convert page block # to byte offset (for lseek)
 * dbtob    Convert directory block # to byte offset
 * These might be done with shifts instead of multiplies...
 */

#ifdef lint
#   define pbtob(blkno)	(long)((long) (blkno) * (long) PBLKSIZ)
#   define dbtob(blkno)	(long)((long) (blkno) * (long) DBLKSIZ)
#else
#   define pbtob(blkno)	((long) (blkno) * (long) PBLKSIZ)
#   define dbtob(blkno)	((long) (blkno) * (long) DBLKSIZ)
#endif

typedef struct {
    long            bitno;
    long            maxbno;
    long            blkno;
    long            hmask;

    long            oldpagb;
    long            olddirb;

    char            pagbuf[PBLKSIZ];
    char            dirbuf[DBLKSIZ];

    int             dirf;
    int             pagf;
    int             datf;
    char           *dbnm, *dirnm, *datnm, *pagnm;
    boolean         dbrdonly;

#if MULTIUSER
    boolean	    dblocked;
    time_t	    mtime;
#endif
}               database;

typedef struct {
    char           *dptr;
    bufpos          dsize;
    long            val1, val2;
}               datum;


extern database *open_db ();
extern success	free_db ();
extern success	put_db ();
extern success	get_db ();
extern success	delete_db ();
extern success	lock_db ();
extern success	unlock_db ();

extern success	firstkey ();
extern		nextkey ();
