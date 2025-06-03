: " machusft52.sh configure Emacs for Unisoft System V 5.2"
# Run this file while in this config directory.

# return nonzero if we're not on a Unisoft System V release 5.2
#
# NOTE: This doesn't really test for Unisoft-ness -- we need a way to tell for
# sure whether it is Unisoft or plain System V.
# 
if  ( [ -f /bin/uname ] && [ "`/bin/uname -rvm`" = "5.2 7b m68k" ] ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for Unisoft System V release 5.2"
    else exit 1
fi    

# let the generic scripts do what they can for us
#
../config/sysv.sh
../config/proc68k.sh
../config/TERMINFO.sh FALSE # but uses termcap instead of terminfo
../config/smallify.sh	    # for performance
../config/MACHINE.sh "Unisoft 5.2"

# Unisoft 5.2-specific customizations
#   -	uses termcap instead of terminfo
#   -	is Unisoft
#
editor.sh ../src/config.h << --OOO--
/ +++ /,/ --- / g/^#define[ 	]*SYS_UNISOFT[	 ]/	s/FALSE/TRUE/p
--OOO--

exit 0
