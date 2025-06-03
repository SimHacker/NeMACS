: " RENDERBYTE.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the RENDERBYTE variable in
# DspTextFrame.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable RENDERBYTE to FALSE.  (Experimental Features)
# July 8, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "RENDERBYTE set ON"
    else OTHER=TRUE	; echo "RENDERBYTE set OFF"
fi

editor.sh ../src/DspTextFrame.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*RENDERBYTE/ s/$OTHER/$WANTED/p
EOF


