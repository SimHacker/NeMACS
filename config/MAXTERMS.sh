: " MAXTERMS.sh    set variable MAXTERM to numerical parameter "

# If MAXTERMS.sh is given an arguement, it will set the variable
# MAXTERMS in ../src/Trm.h to it.  If it is not passed an arguement
# it will do nothing.  
# July 18, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
	 echo "MAXTERMS being set to "$WANTED
	 WANTED="MAXTERMS	"$WANTED
    else exit 0
fi


editor.sh ../src/Trm.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*MAXTERMS/ s/MAXTERMS[		]*[0-9]*/$WANTED/p
EOF

