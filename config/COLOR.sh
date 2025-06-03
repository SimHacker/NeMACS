: " COLOR.sh  enable settable color support"

# Run this script to customize your sources to generate an Emacs that can
# support settable frame colors.  If given no argument, or if given TRUE,
# arranges that functions be compiled that allow MLisp code to change colors.
# If given an argument of FALSE (all caps!), arranges that all frames have
# a fixed color scheme that cannot be changed from within Emacs.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi
if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "Enabling color support"
    else OTHER=TRUE	; echo "Disabling color support"
fi

editor.sh ../src/DspTextFrame.h << --OOO--
/ +++ /,/ --- / g/^#define[ 	]*COLOR/ s/$OTHER/$WANTED/p
--OOO--
