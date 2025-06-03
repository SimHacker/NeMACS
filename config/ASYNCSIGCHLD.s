: " ASYNCSIGCHLD.sh    turn on (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the ASYNCSIGCHLD variable in
# src/D.unix/SysSignal.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable ASYNCSIGCHLD to FALSE.  
# July 14, 1988 AJ Broderick

# If TRUE, asynchronous processes will use SIGCHLD (or SIGCLD for USG) to
# find out when children have exited.  If FALSE, they will rely on other
# means, such as noticing when read(2) returns an error.  Currently this only
# makes sense for PIPEcode.  PTYcode and MPXcode both assume the system
# implements SIGCHLD.

if [ $# != 0 ] then WANTED=$1 else WANTED=TRUE fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "ASYNCSIGCHLD set ON"
    else OTHER=TRUE	; echo "ASYNCSIGCHLD set OFF"
fi

editor.sh ../src/D.unix/SysSignal.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*ASYNCSIGCHLD/ s/$OTHER/$WANTED/p
EOF

