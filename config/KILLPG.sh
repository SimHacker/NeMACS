: " KILLPG.sh configure Emacs to enable or disable HAS_KILLPG "

# Set TRUE if killpg(2) system call exists
# Run this script to customize your sources to enable or disable code
#
# Set HAS_KILLPG to FALSE for systems that do not have it, i.e. System V.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Setting HAS_KILLPG TRUE"
    else   OTHER=TRUE;		    echo "Setting HAS_KILLPG FALSE"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/config.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*HAS_KILLPG; s;$OTHER;$WANTED;p
--OOO--
