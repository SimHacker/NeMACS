: " LINENUMBERS.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the LINENUMBERS variable in
# buffer.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable LINENUMBERS to FALSE.  (Experimental Features)
# July 14, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "LINENUMBERS set ON"
    else OTHER=TRUE	; echo "LINENUMBERS set OFF"
fi

editor.sh ../src/buffer.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*LINENUMBERS/ s/$OTHER/$WANTED/p
EOF

