: " NAMEDPIPE.sh configure Emacs to enable or disable HAS_NAMEDPIPE "

# Run this script to customize your sources to enable or disable code
#
# If given no argument or an argument of TRUE, enables HAS_NAMEDPIPE.
# If given an argument of FALSE, it disables HAS_NAMEDPIPE.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Setting HAS_NAMEDPIPE TRUE"
    else   OTHER=TRUE;		    echo "Setting HAS_NAMEDPIPE FALSE"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/config.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*HAS_NAMEDPIPE; s;$OTHER;$WANTED;p
--OOO--
