: " CFLAGSPURE.sh gives flag that makes initialized data read-only and shared."

# Run this script to specify flag that makes initialized data read-only 
# and shared.
#
# If given no argument, sets CFLAGSPURE to the null string.
# If given any arguments, sets CFLAGSPURE to that string.

CFLAGSPURE=
if [ $# != 0 ]
    then CFLAGSPURE="$*"
	echo "Enabling CFLAGSPURE in Makefile."
	editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^#CFLAGSPURE/			s/^#[ 	]*//p
/ +++ /,/ --- / g/^CFLAGSPURE/			s/=.*/= $CFLAGSPURE/p
--OOO--
    else echo "Disabling CFLAGSPURE in Makefile."
	editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^CFLAGSPURE/			s/^/#/p
--OOO--
fi

