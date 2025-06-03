: " TERMINFO.sh    use terminfo (if TRUE) or termcap (if FALSE) "

# If given no argument, or if given TRUE, configures Emacs to use the terminfo
# library (i.e., for System V).  If given an argument of FALSE (all caps!),
# uses the termcap driver (i.e., for bsd).
#
# Run this script to customize your sources to select either the termcap
# library or the terminfo library as the generic terminal driver.  This is the
# driver used for all terminals that do not have their own special terminal
# driver (e.g., TrmVT100 for vt100's).  It calls upon the standard terminal
# capabilities database library supplied by the system to determine what the
# terminal can do and how to tell it to do it.  On bsd systems, this library
# is called termcap; on System V, it is called terminfo.  The Emacs driver
# that uses the system-supplied terminal capabilities database is called
# TrmTERM.  Programs written to use termcap can usually run with terminfo, but
# often require a few modifications; programs written to use terminfo
# generally cannot use termcap at all.  Some "hybrid" systems offer both
# termcap and terminfo so they can run programs designed for either.  The job
# of the TERMINFO configuration parameter is to decide which of these Emacs is
# to use.
#

if [ $# != 0 ]
    then WANTED=$1
    else if [ -d /usr/lib/terminfo ]
	    then WANTED=TRUE   
	    else WANTED=FALSE
	fi
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "Using terminfo (NOT termcap) library"
    else OTHER=TRUE	; echo "Using termcap (NOT terminfo) library"
fi

editor.sh ../src/Trm.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*TERMINFO; s;$OTHER;$WANTED;p
--OOO--


if [ $WANTED = TRUE ]
    then # use terminfo, not termcap
	editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^TLIBS[^ 	]/		s/^/#/
/ +++ /,/ --- / g/^#TLIBSCURSES/		s/^#//p
--OOO--

    else # use termcap, not terminfo
	editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^TLIBS[^ 	]/		s/^/#/
/ +++ /,/ --- / g/^#TLIBSCAP/			s/^#//p
--OOO--
fi
