/* SysKbd.h	Unix-specific user-input device (Kbd) definitions
 *
 *		Copyright(c) 1985,1987	Unipress Software, Inc.
 *
 */

#ifndef stdout
#   undef NULL
#   undef EOF
#   include <stdio.h>		/* for stdout */
#endif



/* +++ CONFIG +++ */

#define INTRKEY		TRUE    /* TRUE for interrupt key support */

/* --- CONFIG --- */

/* stdio dependent macros.  These access fields within the FILE structure.  If
 * these allow changing the internals of the FILE structure, set FROBSTDIN to
 * TRUE, else to FALSE.  On systems where we don't know about the internal
 * format of the stdio FILE structure, these macros don't do anything.
 *
 *	StdInCount	number of unread characters in input buffer
 *	StdOutPend	number of characters pending output
 *	StdInClrEof	clears the end-of-file flag
 *	StdInSetEof	sets the end-of-file flag
 */
#if SYS_4_1 || SYS_4_2 || SYS_V7
#define	StdInCount(fp)			((fp)->_cnt)
#define StdOutPend(fp)			((fp)->_ptr - (fp)->_base)
#if MACH_APOLLO
#   define StdInClrEof(fp)		(fp)->_flag &= ~_SIEOF
#   define StdInSetEof(fp)		(fp)->_flag |= _SIEOF
#else
#   define StdInClrEof(fp)		(fp)->_flag &= ~_IOEOF
#   define StdInSetEof(fp)		(fp)->_flag |= _IOEOF
#endif
#define FROBSTDIN		TRUE
#endif

#if SYS_III || SYS_V
#define StdInCount(fp)		((fp)->_cnt)
/*#define StdOutPend(fp)	((fp)->_ptr - (fp)->_base)*/
#define StdOutPend(fp)		21
#define StdInClrEof(fp)
#define StdInSetEof(fp)
#define FROBSTDIN		TRUE
#endif

