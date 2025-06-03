: " DUMPABLE.sh configure Emacs to enable or disable dumpable session "

# Run this script to customize your sources to enable or disable code
# to dump a runnable "snapshot" of an Emacs session.  Note that this facility
# is not supported and does not work on many systems.
# See the file doc/dump-emacs for more information.
# If given no argument or an argument of TRUE, enables dumpable sessions.
# If given an argument of FALSE, it disables dumpable sessions.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Enabling dumpable session"
    else   OTHER=TRUE;		    echo "Disabling dumpable session"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/emacsdump.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*DUMPABLE; s;$OTHER;$WANTED;p
--OOO--
