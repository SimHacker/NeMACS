: " CHANGEFONT.sh    turn on (if TRUE) or off (if FALSE) "

# If TRUE, compile code to allow session font to be changed on the fly
# If given no argument, or if given TRUE,  sets the CHANGEFONT variable in
# Trm.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable CHANGEFONT to FALSE.  
# July 14, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "CHANGEFONT set ON"
    else OTHER=TRUE	; echo "CHANGEFONT set OFF"
fi

editor.sh ../src/Trm.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*CHANGEFONT/ s/$OTHER/$WANTED/p
EOF

