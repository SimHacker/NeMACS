: " CFLAGSALL.sh	set cc flags to be used on all modules "

# Run this script to set the cc(1) flags that will be used when compiling all
# the Emacs modules.
#
# If given no argument, sets CFLAGSALL to the null string.
# If given any arguments, sets CFLAGSALL to that string.

CFLAGSALL=		    # use ranlib if given no argument
if [ $# != 0 ]
    then CFLAGSALL="$*"
fi

echo "cc flags '$CFLAGSALL' will be applied to all modules "
editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^CFLAGSALL/			s/=.*/= $CFLAGSALL/p
--OOO--
