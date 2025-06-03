: " SMALLSCREEN.sh  allow for screens up to 135 columns x 34 rows"

# Run this script to customize your sources to generate an Emacs that can
# handle screens up to about 135 columns by 34 rows, suitable for vt100's in
# wide-screen mode.  If given no argument, or if given TRUE, arranges for the
# small screen.  If given an argument of FALSE (all caps!), arranges for a
# large screen, undoing the effect of a previous 'smallscreen.sh TRUE'.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi
if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "Enabling small screen"
    else OTHER=TRUE	; echo "Enabling large screen"
fi

editor.sh ../src/DspVScreen.h << --OOO--
/ +++ /,/ --- / g/^#define[ 	]*SMALLSCREEN/ s/$OTHER/$WANTED/p
--OOO--
