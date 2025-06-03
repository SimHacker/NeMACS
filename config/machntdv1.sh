: "machntdv1.sh	configure Emacs for Northern Telecom DV 1 "
# Run this file while in this config directory.

# Exit with nonzero status if we're not on a Northern Telecom DV 1.

if  ( [ -f /bin/uname ] && /bin/uname -a | grep -s DV1 ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for the Northern Telecom DV 1 "
    else exit 1
fi

# We think we're on a NTDV1 now.
# Let the generic scripts do what they can for us
../config/sysv.sh		# mostly system V
../config/proc68k.sh
../config/MACHINE.sh "ntdv1"

echo "Doing NTDV1-specific customization"
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_NTDV1[ 	]/	s/FALSE/TRUE/p
EOF

editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^#POSTNTDV1/			    s/^#//p
EOF

exit 0
