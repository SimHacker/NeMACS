: " EIPC.sh    enable the use of Emacs foreign process communication"

# Run this script to customize your sources to enable the EIPC facility.  The
# EIPC facility allows foreign processes (which are not necessarily children
# of the Emacs session) to request services from the Emacs session via a
# network.  If given no argument, or an argument of TRUE, enables the EIPC
# facility.  If given an argument of FALSE (all caps!), disables the EIPC
# code.
# 

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE ; echo "Enabling EIPC facility"
    else OTHER=TRUE  ; echo "Disabling EIPC facility"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/ChanDefs.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*EIPC; s;$OTHER;$WANTED;p
--OOO--
