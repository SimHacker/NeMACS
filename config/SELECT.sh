: " SELECT.sh configure Emacs to enable or disable HAS_SELECT "

# Run this script to customize your sources to enable or disable code
#
# If given no argument or an argument of TRUE, enables HAS_SELECT.
# If given an argument of FALSE, it disables HAS_SELECT.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Setting HAS_SELECT TRUE"
    else   OTHER=TRUE;		    echo "Setting HAS_SELECT FALSE"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/config.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*HAS_SELECT; s;$OTHER;$WANTED;p
--OOO--
