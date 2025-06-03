: " MLISPARRAYS.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the MLISPARRAYS variable in
# mlvars.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable MLISPARRAYS to FALSE.  
# July 14, 1988 AJ Broderick
# Set TRUE to compile code to handle arrays as MLisp primitive data types.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "MLISPARRAYS set ON"
    else OTHER=TRUE	; echo "MLISPARRAYS set OFF"
fi

editor.sh ../src/mlvars.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*MLISPARRAYS/ s/$OTHER/$WANTED/p
EOF

