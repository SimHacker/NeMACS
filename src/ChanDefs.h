/* ChanDefs.h	process communication channel parameter definitions
 *
 */

/* +++ CONFIG +++ */

#define ASYNCPROCESSES	TRUE
				/* Set ASYNCPROCESSES TRUE to enable
				 * asynchronous processes.  If FALSE,
				 * asynchronous process related MLisp
				 * functions will be undefined.
				 */
#define	EIPC		FALSE	/* FALSE to use EIPC facility */


/* --- CONFIG --- */

/* Force EIPC off on systems that cannot support it.  EIPC requires
 * ASYNCPROCESSES.  Under PIPEcode, it requires named pipes.
 */

#if !ASYNCPROCESSES || (PIPEcode &&!HAS_NAMEDPIPE)
#   undef	EIPC
#   define	EIPC  FALSE
#endif

#if 0
-------

/*   We turn it off
 * on XNX86 just to save space.
 *
 * A bug in named pipes on HP9000/500 causes EIPC to eat file descriptors, so
 * we turn it off here.
 */
#if SYS_XNX86 || MACH_HP9K5
#   undef	EIPC
#   define	EIPC  FALSE
#endif

/* turn off EIPC for now until we fix named-pipe EIPC
 */
#if !SYS_4_2
#   undef	EIPC
#   define	EIPC	FALSE
#endif
------
#endif
