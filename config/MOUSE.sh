: " MOUSE.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the MOUSE variable in
# mouse.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable MOUSE to FALSE.  
# July 14, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "MOUSE set ON"
    else OTHER=TRUE	; echo "MOUSE set OFF"
fi

editor.sh ../src/mouse.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*MOUSE/ s/$OTHER/$WANTED/p
EOF

