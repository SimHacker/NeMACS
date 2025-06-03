char *signam[] = {
    "NOSUCHSIG",
    "SIGHUP",	/* hangup */
    "SIGINT",	/* interrupt */
    "SIGQUIT",	/* quit */
    "SIGILL",	/* illegal instruction */
    "SIGTRAP",	/* trace trap (not reset when caught) */
    "SIGIOT",	/* IOT instruction */
    "SIGEMT",	/* EMT instruction */
    "SIGFPE",	/* floating point exception */
    "SIGKILL",	/* kill (cannot be caught or ignored) */
    "SIGBUS",	/* bus error */
    "SIGSEGV",	/* segmentation violation */
    "SIGSYS",	/* bad argument to system call */
    "SIGPIPE",	/* write on a pipe with no one to read it */
    "SIGALRM",	/* alarm clock */
    "SIGTERM",	/* software termination signal from kill */
    "SIGURG",	/* urgent condition on IO channel */
    "SIGSTOP",	/* sendable stop signal not from tty */
    "SIGTSTP",	/* stop signal from tty */
    "SIGCONT",	/* continue a stopped process */
    "SIGCHLD",	/* to parent on child stop or exit */
    "SIGCLD",	/* System V name for SIGCHLD */
    "SIGTTIN",	/* to readers pgrp upon background tty read */
    "SIGTTOU",	/* like TTIN for output if (tp->t_local&LTOSTOP) */
    "SIGIO/SIGPOLL",	/* input/output possible signal */
    "SIGXCPU",	/* exceeded CPU time limit */
    "SIGXFSZ",	/* exceeded file size limit */
    "SIGVTALRM",	/* virtual time alarm */
    "SIGPROF",	/* profiling time alarm */
    "SIGWINCH",	/* window changed */
    "SIGLOST",	/* resource lost (eg, record-lock lost) */
    "SIGUSR1",	/* user defined signal 1 */
    "SIGUSR2",	/* user defined signal 2 */
    ""
};
