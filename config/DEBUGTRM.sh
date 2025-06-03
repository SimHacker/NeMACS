: " DEBUGTRM.sh  enable settable color support"

# Run this script to customize your sources to generate an Emacs that includes
# code for debugging terminal drivers, which reports which driver is being 
# used, its internal state, etc. If given no argument, or if given TRUE,
# then includes code for debugging terminal drivers.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi
if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "Enabling DEBUGTRM"
    else OTHER=TRUE	; echo "Disabling DEBUGTRM"
fi

editor.sh ../src/Trm.h << --OOO--
/ +++ /,/ --- / g/^#define[ 	]*DEBUGTRM/ s/$OTHER/$WANTED/p
--OOO--
