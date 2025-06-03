: " SYNCSIGCHLD.sh    turn on effects (if TRUE) or off (if FALSE) "

# If given no argument, or if given TRUE,  sets the SYNCSIGCHLD variable in
# src/D.unix/SysSignal.h to TRUE.  If given an argument of FALSE (all caps!),
# it sets the variable SYNCSIGCHLD to FALSE.  
# July 14, 1988 AJ Broderick
# If TRUE, synchronous processes (in syncproc.c, ExecBfp and FilterThroughp)
# will rely on SIGCHLD signal to invoke sigchild.c$child_sig, which will zero
# subproc_id when process dies.  Otherwise, wait(2) will be used.  
# Under System V "Unix" [sic], signal functions will be taken from the 
# jobs.c jobs library simulator.


if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "SYNCSIGCHLD set ON"
    else OTHER=TRUE	; echo "SYNCSIGCHLD set OFF"
fi

editor.sh ../src/D.unix/SysSignal.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*SYNCSIGCHLD/ s/$OTHER/$WANTED/p
EOF

