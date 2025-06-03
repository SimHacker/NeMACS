: "machmc500.sh configure Emacs for a Masscomp"
# Run this file while in this config directory.

# Exit with nonzero status if we're not on a Masscomp 

if  ( [ -d /usr/bin/masscomp ] ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for the  Masscomp"
    else exit 1
fi

# We think we're on a Masscomp now.
# Let the generic scripts do what they can for us
#
../config/sysv.sh		# mostly system V
../config/proc68k.sh -f

# Do Masscomp-specific customization:
#   -	has ranlib
#   -	use termcap rather than terminfo
#   -	don't use C compiler optimizer, since it's historically buggy
#
echo "Doing Masscomp-specific customization"

../config/TERMINFO.sh FALSE	# but uses termcap instead of terminfo
../config/MACHINE.sh "Masscomp"
../config/RANLIB.sh TRUE
../config/KILLPG.sh FALSE	#AJB 01-Dec-88
../config/SELECT.sh TRUE	#AJB 01-Dec-88

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_MASSCOMP[ 	]/	s/FALSE/TRUE/p
EOF

editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^CFLAGSOPT/			s/-O//p
EOF

exit 0
