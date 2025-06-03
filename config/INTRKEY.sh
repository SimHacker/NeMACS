: " INTRKEY.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the INTRKEY variable in
# src/D.unix/SysKbd.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable INTRKEY to FALSE.  
# July 14, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "INTRKEY set ON"
    else OTHER=TRUE	; echo "INTRKEY set OFF"
fi

editor.sh ../src/D.unix/SysKbd.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*INTRKEY/ s/$OTHER/$WANTED/p
EOF

