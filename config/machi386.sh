: "machi386.sh	configure Emacs to run on Intel 386 series processor "
# Run this file while in this config directory.
# NOTE: This assumes that the generic sys*.sh has already run.

# Exit with nonzero status if we're a SMI `RoadRunner' - 386 CPU,
# but, use the sun drivers.
if /bin/sun386
    then exit 1
fi

# Exit with nonzero status if we're not on a i386.

if  ( ./sniffcpp.sh "i386" ) ||
    ( [ x$1x = x-fx ] )
    then echo "Machine is an i386"
    else exit 1
fi


if [ -f /bin/uname ]
then RELEASE=`/bin/uname -r`
fi
MACHINE=i386

../config/sysv.sh
../config/MACHINE.sh "$MACHINE"


echo "Doing i386-specific customization"
editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g/^MACHSPEC/			s/^/#/p
/ +++ /,/ --- / g/^#MACHSPECLIBAN.*ThereIsNone/	s/^#//p
EOF
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_80386/	s/FALSE/TRUE/p
EOF

exit 0
