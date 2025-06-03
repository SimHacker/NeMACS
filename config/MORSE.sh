: " MORSE.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the MORSE variable in
# main.c to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable MORSE to FALSE.  
# Set TRUE to compile internally the commands for sending 
# strings as morse code.

# The directory that this config file is executed in will determine its mode.
# If it is executed in "binary" then it is in BINGEN mode.  If it is executed 
# in "config" then it is in NORMAL mode.

if [ -f ./main.c ]
    then dir=.
	 echo "MORSE.sh BINGEN MODE: directory is" $dir
    else dir="../src"
fi

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "MORSE set ON"
    else OTHER=TRUE	; echo "MORSE set OFF"
fi
   
editor.sh $dir/main.c << EOF
/ +++ /,/ --- /	g/^#define[ 	]*MORSE/ s/$OTHER/$WANTED/p
EOF

