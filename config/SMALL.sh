
: " SMALL.sh  produce smallest Emacs possible"

# Run this script to customize your sources to generate an Emacs that
# is as small as possible.  This reduces the number of abbrev tables,
# syntax tables, and forces the use of small screen (see SMALLSCREEN.sh)
# and removes most terminal drivers.  If given no argument, or an argument
# of TRUE, configures for small Emacs.  If given an argument of FALSE,
# configures for a normal Emacs.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi
if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "Configuring for small image size"
    else OTHER=TRUE	; echo "Configuring for normal image size"
fi

editor.sh ../src/config.h << --OOO--
/ +++ /,/ --- / g/^#define[ 	]*SMALL/ s/$OTHER/$WANTED/p
--OOO--
