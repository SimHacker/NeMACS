: " BINDIR.sh	configure binary installation directory "

# This script accepts one argument, the name of the new binary directory.
# If given no arguments, configures the files to use the standard directory.

BINDIR=/usr/local/bin		# "standard" binary directory
if [ $# != 0 ]
    then BINDIR=$1
fi
echo Binaries will be installed under $BINDIR

editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g;^BINDIR.*;  s;=.*;= $BINDIR;p
EOF

