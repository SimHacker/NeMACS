: " LIBDIR.sh	configure binary installation directory "

# This script accepts one argument, the name of the new library directory.
# If given no arguments, configures the files to use the standard directory.

# The directory that this config file is executed in will determine its mode.
# If it is executed in "binary" then it is in BINGEN mode.  If it is executed 
# in "config" then it is in NORMAL mode.

if [ -f ./config.c ]
    then dir=.
	 echo "LIBDIR.sh BINGEN MODE: directory is" $dir
    else dir="../src"
fi

LIBDIR=/usr/local/lib		# "standard" library directory
if [ $# != 0 ]
    then LIBDIR=$1
fi
echo Libraries will be installed under $LIBDIR

editor.sh $dir/Makefile <<EOF
/ +++ /,/ --- / g;^LIBDIR.*;  s;=.*;= $LIBDIR;p
EOF

editor.sh $dir/config.c <<EOF
/ +++ /,/ --- / g;=[ 	]*"/;	    s;"/.*/emacs/;"$LIBDIR/emacs/;p
EOF
