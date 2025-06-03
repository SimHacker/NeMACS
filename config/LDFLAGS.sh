: " LDFLAGS.sh	set cc flags to be used on all modules "

# Run this script to set the ld(1) flags that will be used when linking 
# modules into executable binaries.
#
# If given no argument, sets LDFLAGS to the null string.
# If given any arguments, sets LDFLAGS to that string.

LDFLAGS=
if [ $# != 0 ]
    then LDFLAGS="$*"
fi

echo "ld flags '$LDFLAGS' will be applied when linking executables"
editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^LDFLAGS/			s/=.*/= $LDFLAGS/p
--OOO--
