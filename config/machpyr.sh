: " machpyr.sh configure Emacs for Pyramid"
# Run this file while in this config directory.

# return nonzero if we're not on a pyramid
if  ( [ -f /bin/pyr ] && /bin/pyr ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for Pyramid"
    else exit 1
fi

# let the generic scripts do what they can for us
#
../config/sys42.sh		    # Pyramid is mostly 4.2

echo "Doing Pyramid-specific configuration"

../config/MACHINE.sh	"Pyramid"
../config/FDSET.sh	FALSE
../config/MEMSTATS.sh	FALSE
../config/PUTENV.sh	FALSE
../config/LDFLAGS.sh	-z
../config/CFLAGSOPT.sh	-O
../config/CFLAGSPURE.sh
../config/CFLAGSALL.sh

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_PYRAMID[ 	]/	s/FALSE/TRUE/p
EOF

exit 0
