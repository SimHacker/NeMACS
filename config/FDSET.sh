: " FDSET.sh configure Emacs to enable or disable HAS_FDSET "

# Run this script to customize your sources to enable or disable code
#
# If given no argument or an argument of TRUE, enables HAS_FDSET.
# If given an argument of FALSE, it disables HAS_FDSET.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Setting HAS_FDSET TRUE"
    else   OTHER=TRUE;		    echo "Setting HAS_FDSET FALSE"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/config.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*HAS_FDSET; s;$OTHER;$WANTED;p
--OOO--
