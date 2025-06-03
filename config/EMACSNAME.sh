: " EMACSNAME.sh    set name of installed Emacs image "
# This script accepts one argument, the name which you want to give to the
# executable Emacs image when it is installed.  This is the name that users
# must type to invoke the program.  It defaults to 'emacs'.

EMACSNAME=emacs	    # default, if no arg given

if [ $# != 0 ]
    then EMACSNAME=$1
fi
echo "Executable Emacs image will be called $EMACSNAME"
editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g;^EMACSNAME.*;  s;=.*;= $EMACSNAME;p
EOF
