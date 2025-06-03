/* D.unix/waitdefs.h    definitions relevant to the wait system call
 */
#if SYS_4_1 || SYS_4_2
#   if SYS_4_2
#	include <sys/wait.h>
#   else
#	include <wait.h>
#   endif
    typedef union wait WAIT;
#   define WSTATUS(w)	w.w_status
#   define WSTOPSIG(w)	w.w_stopsig
#   define WRETCODE(w)	w.w_retcode
#   define WTERMSIG(w)	w.w_termsig
#   define WCOREDUMP(w)	w.w_coredump
#else /* not bsd */
    typedef int WAIT;
#   define WSTATUS(w)	w
#   define WSTOPSIG(w)	0		/* meaningless on non-bsd */
#   define WRETCODE(w)	((w >> 8) & 0x7f)
#   define WTERMSIG(w)	(w & 0x7f)
#   define WCOREDUMP(w)	(w & 0x80)	/* only test for zeroness */

#   define WSTOPPED        0177    /* value of status if process is stopped */

#   define WIFSTOPPED(w)   (WSTATUS(w) == WSTOPPED)
#   define WIFSIGNALED(w)  (WTERMSIG(w) != 0 && WSTATUS(w) != WSTOPPED)
#   define WIFEXITED(w)    (WTERMSIG(w) == 0)
#endif /* not bsd */

