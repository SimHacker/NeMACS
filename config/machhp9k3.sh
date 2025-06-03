: "mach9k3.sh	configure Emacs for Hewlett-Packard 9000 series 300 HPUX "
# Run this file while in this config directory.

# Exit with nonzero status if we're not on a HP9000/300.

#if [ -f /bin/uname ] && /bin/uname -a | grep -s hp9k3
if  ( [ -f /bin/hp9000s200 ] && /bin/hp9000s200 ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for HP 9000 series 200 or 300 HPUX"
    else exit 1
fi

# We think we're on a HP9000/{200,300} now.
# Let the generic scripts do what they can for us
../config/sysv.sh		# mostly system V
../config/proc68k.sh -f
../config/DUMPABLE.sh	FALSE
../config/EIPC.sh 	FALSE
../config/PTY.sh 	FALSE
../config/CFLAGSOPT.sh		# no cc optimization flags
../config/LDFLAGS.sh 	-n
../config/CFLAGSALL.sh 	+Ns5000 +Nd5000

echo "Doing HP9000/300-specific customization"

../config/FDSET.sh TRUE		#AJB 01-Dec-88
../config/KILLPG.sh FALSE	#AJB 01-Dec-88
../config/BSDDIR.sh TRUE	#AJB 01-Dec-88

editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^#MLIBSHP9K3/			s/^#//p
EOF

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_HP9K3/	s/FALSE/TRUE/p
EOF

exit 0
