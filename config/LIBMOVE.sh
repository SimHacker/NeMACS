: " LIBMOVE.sh	configure command used to install libraries "

# This script accepts one argument, the name of the new library installation
# command.
# If given no arguments, configures the files to use the default command.

LIBMOVE=ln		    # "standard" library installation command
if [ $# != 0 ]
    then LIBMOVE=$1
fi
echo "Libraries will be installed using '"$LIBMOVE"'"

editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g;^LIBMOVE.*;  s;=.*;= $LIBMOVE;p
EOF

