: " TCPCONNECT.sh configure Emacs to enable or disable HAS_TCPCONNECT "

# Set TRUE if TCP exists
# Run this script to customize your sources to enable or disable code
#
# Set TCPconnect to FALSE for systems that do not have it, i.e. System V.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Setting TCPconnect TRUE"
    else   OTHER=TRUE;		    echo "Setting TCPconnect FALSE"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/D.eipc/eipc.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*TCPconnect; s;$OTHER;$WANTED;p
--OOO--
