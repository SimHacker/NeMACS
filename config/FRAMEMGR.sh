: " FRAMEMGR.sh    turn on (if TRUE) or off (if FALSE) "

# provide functions for managing multiple display frames
# If given no argument, or if given TRUE,  sets the FRAMEMGR variable in
# Trm.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable FRAMEMGR to FALSE.  
# July 14, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "FRAMEMGR set ON"
    else OTHER=TRUE	; echo "FRAMEMGR set OFF"
fi

editor.sh ../src/Trm.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*FRAMEMGR/ s/$OTHER/$WANTED/p
EOF

