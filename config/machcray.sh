: "machcray.sh	configure Emacs for a CRAY "
# Run this file while in this config directory.

# Exit with nonzero status if we're not on a CRAY.

# UNTESTED: what does /bin/uname return on a CRAY?
# please tell unipress!emacs.
if  ( [ -f /bin/uname ] && /bin/uname -a | grep -s cray ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for a CRAY "
    else exit 1
fi

# We think we're on a CRAY now.
# Let the generic scripts do what they can for us

# UNTESTED: If you know how these should be set
# please tell unipress!emacs.
../config/sysv.sh		# mostly system V
../config/proc68k.sh
../config/MACHINE.sh "cray"

echo "Doing CRAY-specific customization"
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_CRAY[ 	]/	s/FALSE/TRUE/p
EOF

# Here is where you edit the Makefile; uncomment the following lines
# after you add the names of things you want to modify.
#editor.sh ../src/Makefile <<"EOF"
#/ +++ /,/ --- / g/^#somethingCRAYspecific[	]/	s/^#//p
#EOF

exit 0
