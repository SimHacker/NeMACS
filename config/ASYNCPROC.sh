: " ASYNCPROC.sh configure Emacs to enable or disable asynchronous processes "

# Run this script to customize your sources to enable or disable asynchronous
# process. If given no argument or an argument of TRUE, enables asynchronous 
# process. If given an argument of FALSE, it disables asynchronous process

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]

    then   OTHER=FALSE ;	    echo "Enabling Asynchronous Processes"

    else   OTHER=TRUE;		    echo "Disabling Asynchronous Processes"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/ChanDefs.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*ASYNCPROCESS; s;$OTHER;$WANTED;p
--OOO--
