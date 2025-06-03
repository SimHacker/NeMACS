: "machIBMRT.sh	configure Emacs to run on IBMRT series processor "
# Run this file while in this config directory.
# NOTE: This assumes that the generic sys*.sh has already run.

# Exit with nonzero status if we're not on a IBMRT.

if  ( [ -d /vrm ] ) ||
    ( [ x$1x = x-fx ] )
    then MACHINE="IBMRT/AIX"
	echo "Machine is an IBM RT/PC running AIX"
	../config/sysv.sh		# a IBMRT must be system V

    else if [ -f /dev/ros ] && ./sniffcpp.sh "ibm032"
	    then	MACHINE="IBMRT/4.2"
		echo "Machine is an IBM RT/PC running 4.2bsd"
		../config/sys42.sh
	    else
		exit 1
	fi
fi

# We think we're on an IBMRT now.

../config/MACHINE.sh "$MACHINE"

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_IBMRT/	s/FALSE/TRUE/p
EOF

exit 0
