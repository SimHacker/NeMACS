: "machapollo.sh configure Emacs for  the Apollo Workstation "
# Run this file while in this config directory.

# Exit with nonzero status if we're not on a Apollo.

# if [ -f /sys/apollo_logo ]
if  ( [ -f /bin/uname ] && /bin/uname -a | grep -s apollo ) ||
    ( [ x$1x = x-fx ] )
     then echo "Configuring for the Apollo Workstation " 
     else exit 1
fi

# We think we're on a Apollo now.
# let the generic scripts do what they can for us

../config/sys42.sh		# Apollo is a 4.2 based 

echo "Doing the Apollo-specific configuration" 

../config/proc68k.sh -f
../config/MACHINE.sh	"Apollo"
../config/RANLIB.sh	FALSE
../config/CFLAGSALL.sh
../config/CFLAGSOPT.sh	-O
../config/CFLAGSPURE.sh
../config/LDFLAGS.sh
../config/EIPC.sh   FALSE

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_[^ 	]*[ 	]*TRUE/	s/TRUE/FALSE/p
/ +++ /,/ --- / g/^#define[ 	]*MACH_APOLLO/	s/FALSE/TRUE/p
EOF

exit 0
