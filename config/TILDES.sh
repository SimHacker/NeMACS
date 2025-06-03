: " TILDES.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the TILDES variable in
# buffer.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable TILDES to FALSE.  
# July 14, 1988 AJ Broderick
# TRUE to display tildes on non-lines 

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "TILDES set ON"
    else OTHER=TRUE	; echo "TILDES set OFF"
fi

editor.sh ../src/buffer.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*TILDES/ s/$OTHER/$WANTED/p
EOF

