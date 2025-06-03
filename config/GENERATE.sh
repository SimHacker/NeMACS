: " GENERATE.sh    turn on (if TRUE) or off (if FALSE) "

# generates MLisp code equivalent to typed keystrokes
# If given no argument, or if given TRUE,  sets the GENERATE variable in
# mlgen.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable GENERATE to FALSE.  
# July 14, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "GENERATE set ON"
    else OTHER=TRUE	; echo "GENERATE set OFF"
fi

editor.sh ../src/mlgen.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*GENERATE/ s/$OTHER/$WANTED/p
EOF

