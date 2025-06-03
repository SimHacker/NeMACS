: " UDPCONNECT.sh configure Emacs to enable or disable HAS_UDPCONNECT "

# Set TRUE if UDP exists
# Run this script to customize your sources to enable or disable code
#
# Set UDPconnect to FALSE for systems that do not have it, i.e. System V.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Setting UDPconnect TRUE"
    else   OTHER=TRUE;		    echo "Setting UDPconnect FALSE"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/D.eipc/eipc.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*UDPconnect; s;$OTHER;$WANTED;p
--OOO--
