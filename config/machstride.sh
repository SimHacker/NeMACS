: "machstride.sh configure Emacs for a Stride"
# Run this file while in this config directory.

# Exit with nonzero status if we're not on UniStride

if  ( [ -f /bin/uname ] && [ "`/bin/uname -s`" = "UniStride" ] ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for UniStride"
    else exit 1
fi

# We think we're on UniStride now.
# Let the generic scripts do what they can for us
#
../config/sysv.sh		# mostly system V
../config/proc68k.sh -f

# Do Stride-specific customization:
#   -	has ranlib
#   -	use termcap rather than terminfo
#
echo "Doing UniStride-specific customization"

../config/TERMINFO.sh FALSE	# but uses termcap instead of terminfo
../config/MACHINE.sh "UniStride"
../config/RANLIB.sh TRUE
../config/FDSET.sh TRUE		# AJB 01-Dec-88
../config/SELECT.sh TRUE	# AJB 01-Dec-88

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_STRIDE[ 	]/	s/FALSE/TRUE/p
EOF

editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^#MLIBSSTRIDE/	s/^#//p
EOF

exit 0
