: " CFLAGSOPT.sh	set cc flags to be used on optimized modules "

# Run this script to specify the cc(1) optimizer flags that will be used
# when compiling all the Emacs modules.
#
# If given no argument, sets CFLAGSOPT to the null string.
# If given any arguments, sets CFLAGSOPT to that string.

CFLAGSOPT=
if [ $# != 0 ]
    then CFLAGSOPT="$*"
	echo "cc flags '$CFLAGSOPT' will be used on optimized modules "
	editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^#CFLAGSOPT/			s/^#[ 	]*//p
/ +++ /,/ --- / g/^CFLAGSOPT/			s/=.*/= $CFLAGSOPT/p
--OOO--
    else echo "No cc optimization flags will be used for any module"
	editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^CFLAGSOPT/			s/^/#/p
--OOO--
fi

