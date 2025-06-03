: " ROOTDIR.sh	configure installation root directory "

# This script accepts one argument, the name of the new root directory.
# If given no arguments, configures the files to use the standard directory.
# NOTE: This in effect moves the Emacs tree from /usr/local to whatever
# directory you specify.  It assumes that you want to keep binaries in
# $ROOTDIR/bin and all # the Emacs library files in $ROOTDIR/lib.  If that is
# not the case, you have to edit the Makefile and config.c by hand.

# The directory that this config file is executed in will determine its mode.
# If it is executed in "binary" then it is in BINGEN mode.  If it is executed 
# in "config" then it is in NORMAL mode.

if [ -f ./config.c ]
    then dir=.
	 echo "ROOTDIR.sh BINGEN MODE: directory is" $dir
    else dir="../src"
fi

# get new root directory to use in ROOTDIR (no ending '/')
ROOTDIR=/usr/local		# "standard" root directory
if [ $# != 0 ]
    then ROOTDIR=$1
fi
echo Default installation root is $ROOTDIR

editor.sh $dir/Makefile <<EOF
/ +++ /,/ --- / g;^ROOTDIR.*;  s;=.*;= $ROOTDIR;p
EOF
editor.sh $dir/config.c <<EOF
/ +++ /,/ --- / g;=[ 	]*"/;	    s;"/.*/lib/;"$ROOTDIR/lib/;p
EOF

