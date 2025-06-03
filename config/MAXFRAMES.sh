: " MAXFRAMES.sh    set variable MAXFRAMES to numerical parameter "

# If MAXFRAMES.sh is given an arguement, it will set the variable
# MAXFRAMES in ../src/Trm.h to it.  If it is not passed an arguement
# it will do nothing.  
# July 18, 1988 AJ Broderick

if [ $# != 0 ]
    then WANTED=$1
	 echo "MAXFRAMES being set to "$WANTED
	 WANTED="MAXFRAMES	"$WANTED
    else exit 0
fi


editor.sh ../src/Trm.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*MAXFRAMES/ s/MAXFRAMES[ 	]*[0-9]*/$WANTED/p
EOF

