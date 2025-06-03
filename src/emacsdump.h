/* emacsdump.h
 *
 * Files that must be included before this file:
 *	config.h
 */
/* +++ CONFIG +++ */

#define DUMPABLE    FALSE
			    /* TRUE to generate code for dumping the
			     * current emacs session to a "dumped image"
			     * file.  This facility is still experimental;
			     * dumped Emacs sessions may behave oddly when
			     * they are re-animated.
			     */
/* --- CONFIG --- */

/* unexec only works on 4.[23], so force DUMPABLE off otherwise. */
#if !(SYS_4_2 || MACH_SGI) || MACH_APOLLO || MACH_TITAN || MACH_80386 || MACH_MIPS || MACH_MASSCOMP
#   undef   DUMPABLE
#   define  DUMPABLE FALSE
#endif
