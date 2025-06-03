: " FCNTL.sh configure Emacs to enable or disable HAS_FCNTL "

# Run this script to customize your sources to enable or disable code
#
# If given no argument or an argument of TRUE, enables HAS_FCNTL.
# If given an argument of FALSE, it disables HAS_FCNTL.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Setting HAS_FCNTL TRUE"
    else   OTHER=TRUE;		    echo "Setting HAS_FCNTL FALSE"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/config.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*HAS_FCNTL; s;$OTHER;$WANTED;p
--OOO--
