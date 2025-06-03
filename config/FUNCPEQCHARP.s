: " FUNCPEQCHARP.sh    specify whether func ptrs are same size as char ptrs"

# Run this script to configure the Emacs sources accordingly as the
# machine's character pointers are the same size as function pointers.
# If given no argument, or an argument of TRUE, assumes that both types of
# pointer are the same size.  If given an argument of
# FALSE (all caps!), arranges that the Emacs C code does not make that
# assumption.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE; echo "Assuming func ptrs are same size as char ptrs"
    else OTHER=TRUE ; echo "Not assuming func ptrs are same size as char ptrs"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/exob.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*FUNCPEQCHARP; s;$OTHER;$WANTED;p
--OOO--
