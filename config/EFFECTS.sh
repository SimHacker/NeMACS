: " EFFECTS.sh    turn on effects (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the EFFECTS variable in
# DspTextFrame.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable EFFECTS to FALSE.  (Experimental Features)
# July 8, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "EFFECTS set ON"
    else OTHER=TRUE	; echo "EFFECTS set OFF"
fi

editor.sh ../src/DspTextFrame.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*EFFECTS/ s/$OTHER/$WANTED/p
EOF

