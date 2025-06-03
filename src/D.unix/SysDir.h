/* D.unix/SysDir.h	 Unix-specific directory header file
 *
 *		Copyright(c) 1987,1986	Unipress Software, Inc.
 *
 * This file is included on all Unix systems by modules that want to do things
 * to directories.
 * 
 * Files that must be included before this file:
 *	"config.h"	to define HAS_BSD_DIR, system type
 */

/* New code for Charles River Data Systems UNOS 8.0 */
/* UNOS 8.0 needs the POSIX include file */
#if HAS_BSD_DIR
#if MACH_IBMRT			/* msk */
# include "nonbsddir.h"
#else
# if MACH_CRDS             /* [AJB] */
#	include <dirent.h>  /* say hello to POSIX, Emacs [AJB]*/
# else
#   include "SysTypes.h"   /* sys/dir requires this */
#   if MACH_CRAY
#	include <dirent.h>
#	define direct dirent
#   else
#	include <sys/dir.h>
#   endif
# endif			/*msk*/
# endif                    /* [AJB] */
#else
#   include "nonbsddir.h"
#endif



/* MAXNAMLEN is defined under SYS_4_2, in the file <sys/dir.h>, as the maximum
 * length of a component in a pathname (usually 255).
 */
#ifndef MAXNAMLEN
#	define MAXNAMLEN	14
#endif  /* MAXNAMLEN */

/* Pixel has their own nonstandard functions in libc.a */

#if MACH_PIXEL
#define closedir    pixclosedir
#define opendir	    pixopendir
#define readdir	    pixreaddir
#define seekdir	    pixseekdir
#define telldir	    pixtelldir
#endif


/* Macros for scanning directory items.  On Unix, these are just wrappers
 * for the bsd directory-access functions (opendir, readdir, etc.).  On
 * non-bsd, systems, these functions are emulated.
 */
#define DirInfo			DIR
#define DItemInfo		struct direct
#if MACH_CRAY
#   define GetItemName(cp,lp,p)	(cp)=(p)->d_name, *(lp)=strlen((p)->d_name)
#else
#   define GetItemName(cp,lp,p)	(cp) = (p)->d_name, *(lp) = (p)->d_namlen
#endif

#define OpenDir(name)		opendir (name)
#define GetDirItem(dirp)	readdir(dirp)
#define CloseDir(dirp)		closedir (dirp)
