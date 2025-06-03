: " ECHOKEYS.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the ECHOKEYS variable in
# keyecho.c to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable ECHOKEYS to FALSE.  
# July 14, 1988 AJ Broderick
# Functions in this module are called by the key-reader (GetChar) and
# command-key-dispatcher (ProcessKeys) in keyboard.c to echo keystrokes as
# they are typed (usually after a timeout has elapsed).

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "ECHOKEYS set ON"
    else OTHER=TRUE	; echo "ECHOKEYS set OFF"
fi
   
editor.sh ../src/keyecho.c << EOF
/ +++ /,/ --- /	g/^#define[ 	]*ECHOKEYS/ s/$OTHER/$WANTED/p
EOF

