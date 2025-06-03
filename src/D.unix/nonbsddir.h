/* nonbsddir.h		definitions for 4.2BSD-compatible directory access
 *
 *
 * This file is included on all systems that do not provide the Berkeley
 * directory interface functions (opendir, readdir, closedir, etc.)
 * 
 *
 *   5-Apr-86	mg	    changed MAXNAMLEN to PMAXNAMLEN to avoid
 *			    conflict with MAXNAMLEN in defs.h
 *  18-Jan-86	hga	    adapted for Emacs
 *  09-Jul-83	D A Gwyn    created
 */

/* NOTE: PMAXNAMLEN must be one less than a multiple of 4 */

#define PMAXNAMLEN	15		/* maximum filename length */
#define DIRBLKSIZ	512		/* size of directory block */

struct direct				/* data from readdir() */
	{
	long		d_ino;		/* inode number of entry */
	unsigned short	d_reclen;	/* length of this record */
	unsigned short	d_namlen;	/* length of string in d_name */
	char		d_name[PMAXNAMLEN+1];	/* name of file */
	};

typedef struct
	{
	int	dd_fd;			/* file descriptor */
	int	dd_loc;			/* offset in block */
	int	dd_size;		/* amount of valid data */
	char	dd_buf[DIRBLKSIZ];	/* directory block */
	}	DIR;			/* stream data from opendir() */

extern DIR		*opendir();
extern struct direct	*readdir();
extern long		telldir();
extern void		seekdir();
extern void		closedir();

#define rewinddir( dirp )	seekdir( dirp, 0L )
