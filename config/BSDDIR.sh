: " BSDDIR.sh configure Emacs to enable or disable HAS_BSD_DIR "

# Run this script to customize your sources to enable or disable code
#
# If given no argument or an argument of TRUE, enables HAS_BSD_DIR.
# If given an argument of FALSE, it disables HAS_BSD_DIR.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Setting HAS_BSD_DIR TRUE"
    else   OTHER=TRUE;		    echo "Setting HAS_BSD_DIR FALSE"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/config.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*HAS_BSD_DIR; s;$OTHER;$WANTED;p
--OOO--
