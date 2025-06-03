/* sigport.h	    portable signal mechanism definitions
 *
 *		Copyright(c) 1986	Unipress Software, Inc.
 *
 * This file contains signal-mechanism definitions relevant on all systems.
 * Emacs expects to have a signal mechanism interface similar to the one
 * found on Berkeley Unix systems.  Each system is free to implement that
 * interface in any way that is easy for it, as long as it provides the
 * primitives documented below.  The system-dependent definitions reside
 * in the file SysSignal.h in the system-specific source directory (e.g.
 * D.unix).
 *
 * The system-specific library must provide the following interface to the
 * signal mechinism:
 *
 *
 *  sigset (signo, f)	installs a signal action (ignore, default, or
 *			handler) such that a handler will remain installed
 *			even after the signal is delivered -- that is, the
 *			action does NOT revert to SIG_DFL when the signal is
 *			delivered.
 *  sigsys (signo, f)	identical to sigset
 *  sigignore (signo)	temporarily ignores the given signal until it is
 *			released by sigrelse.  If the signal occurs while
 *			it is being ignored, it will never be noticed.
 *  sighold (signo)	defers processing of the given signal until it is
 *			released by sigrelse.  If the signal occurs while
 *			it is held, it will be serviced as soon as the
 *			sigrelse is issued.
 *  sigrelse (signo)	Allows a signal to be serviced again if it had been
 *			held or ignored.  If it had been held, signals that
 *			occurred while it was held will be serviced
 *			instantly.
 *  sigpause (signo)	Unblocks delivery of the given signal and waits for
 *			the delivery of *any* signal.
 *
 *  SIGPAUSE(s)		unblocks the given signal and waits for any signal
 *  SIGALLOWALL()	unblocks all signals
 *
 * Note that while the "signal" function is available directly on many
 * systems, Emacs should not use it; it should use sigset or sigsys
 * instead.  (signal behaves differently on different systems; e.g., it
 * leaves the handler installed on 4.2 Unix, but not elsewhere.)
 *
 * Files that must be included before this one:
 *	config.h	to define the target system
 *	Chan.h		to define ASYNCPROCESSES
 */

#include "SysSignal.h"
