: " GUARDLINES.sh    turn on (if TRUE) or off (if FALSE) "

# TRUE to enable guarded lines (lines that resist trespass)
# If given no argument, or if given TRUE,  sets the GUARDLINES variable in
# buffer.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable GUARDLINES to FALSE. 
# July 14, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "GUARDLINES set ON"
    else OTHER=TRUE	; echo "GUARDLINES set OFF"
fi

editor.sh ../src/buffer.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*GUARDLINES/ s/$OTHER/$WANTED/p
EOF

