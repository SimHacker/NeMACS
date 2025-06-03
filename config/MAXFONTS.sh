: " MAXFONTS.sh    set variable MAXFONTS to numerical parameter "

# If MAXFONTS.sh is given an arguement, it will set the variable
# MAXFONTS in ../src/Trm.h to it.  If it is not passed an arguement
# it will do nothing.  
# July 18, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
	 echo "MAXFONTS being set to "$WANTED
	 WANTED="MAXFONTS	"$WANTED
    else exit 0
fi


editor.sh ../src/Trm.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*MAXFONTS/ s/MAXFONTS[ 	]*[0-9]*/$WANTED/p
EOF

