: " BINMOVE.sh	configure command used to install binaries "

# This script accepts one argument, the name of the new binary installation
# command.
# If given no arguments, configures the files to use the default command.

BINMOVE=ln		    # "standard" binary installation command
if [ $# != 0 ]
    then BINMOVE=$1
fi
echo "Binaries will be installed using '"$BINMOVE"'"

editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g;^BINMOVE.*;  s;=.*;= $BINMOVE;p
EOF

