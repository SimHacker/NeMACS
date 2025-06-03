: "machcrds.sh	configure Emacs to run on CRDS UNOS machine"

# (Charles River Data Systems)
# From Roger F. Powell @ UUCS (typed in by AJ Broderick Oct 4 1988)
# Run this file while in this config directory.
# NOTE: This assumes that the generic sys*.sh has already run.

# Exit with nonzero status if we're not on a CRDS machine
# Must have UNOS8.0 which includes a command "unos8" linked to true 

if  ( [ x$1x = x-fx ] ) ||
    ( [ -x /bin/unos8 ] && /bin/unos8 )
	then echo "Configuring for a CRDS UNOS machine"
	else exit 1
fi
# Exit with nonzero status if we're not on CRDS

# If we got this far we must be on a CRDS.
# Let the generic scripts do what they can for us.
#
../config/sysv.sh		# mostly System V
../config/proc68k.sh -f

# Do CRDS specific customization:
#	- use termcap rather than terminfo
#
echo "Doing CRDS specific customizations."

../config/TERMINFO.sh FALSE
../config/PIPE.sh TRUE
../config/MACHINE.sh "CRDS"
../config/BSDDIR.sh TRUE	# AJB 01-Dec-88

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_CRDS/	s/FALSE/TRUE/p
EOF

exit 0
