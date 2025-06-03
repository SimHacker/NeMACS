: " VISITREV.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE, sets the VISITFILESREVERSE variable 
# in emacs.c to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable VISITFILESREVERSE to FALSE.  
# July 14, 1988 AJ Broderick
# set TRUE to visit files in the reverse order from that in which they 
# were given on the command line.			

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "VISITFILESREVERSE set ON"
    else OTHER=TRUE	; echo "VISITFILESREVERSE set OFF"
fi
   
editor.sh ../src/emacs.c << EOF
/ +++ /,/ --- /	g/^#define[ 	]*VISITFILESREVERSE/ s/$OTHER/$WANTED/p
EOF

