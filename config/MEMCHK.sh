: " MEMCHK.sh   turn malloc checking on (if TRUE) or off (if FALSE) "

# For DEBUGGING only; use MEMCHK.sh FALSE for normal operation.
# 
# If given an argument of TRUE,  enables full malloc
# checking.  If given no argument, or an argument of FALSE
# (all caps!), disables full malloc checking.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE   
fi

if [ $WANTED = TRUE ]
    then WHICH=debug	; echo "Enabling full malloc checking"
	editor.sh ../src/emacs.c <<EOF
/ +++ /,/ --- /	g;^/\*.*MALLOC_DEBUG_LEVEL;  s;^/\*;;p
EOF
    else WHICH=2malloc	; echo "Disabling full malloc checking"
	editor.sh ../src/emacs.c <<EOF
/ +++ /,/ --- /	g/^#.*MALLOC_DEBUG_LEVEL/  s;^;/*;p
EOF
fi
   

editor.sh ../src/Makefile << EOF
/ +++ /,/ --- /	g/^MALLOCO/   s/^/#/p
/ +++ /,/ --- /	g/^#MALLOCO.*=.*$WHICH/   s/^#//p
EOF
rm -f ../src/libpre.a
