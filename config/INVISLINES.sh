: " INVISLINES.sh    turn on effects (if TRUE) or off (if FALSE) "

# TRUE to enable invisible lines (lines that are not displayed)
# If given no argument, or if given TRUE,  sets the INVISLINES variable in
# DspTextFrame.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable INVISLINES to FALSE.  (Experimental Features)
# July 8, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "INVISLINES set ON"
    else OTHER=TRUE	; echo "INVISLINES set OFF"
fi

editor.sh ../src/buffer.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*INVISLINES/ s/$OTHER/$WANTED/p
EOF


