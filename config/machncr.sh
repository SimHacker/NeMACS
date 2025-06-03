: "machncr.sh	configure Emacs to run on ncr tower processor "
# Run this file while in this config directory.
# NOTE: This assumes that the generic sys*.sh has already run.

# Exit with nonzero status if we're not on a ncr.

#output of uname -a on various ncr's we've seen:
# UnixV 030100 config 68000

if  ( [ -f /bin/uname ] ) ||
    ( [ x$1x = x-fx ] )
    then MACHINE=`/bin/uname -m`
	if [ `expr $MACHINE : '^UnixV'` = 0 ]
	    then exit 1
	    else echo "Machine is NCR Tower ($MACHINE)"
	fi
    else exit 1
fi

# We think we're on an ncr now.

RELEASE=`uname -r`

../config/sysv.sh		# an ncr must be system V
../config/MACHINE.sh	"$MACHINE"
../config/MSTATS.sh	FALSE
../config/CFLAGSALL.sh
../config/CFLAGSOPT.sh
../config/CFLAGSPURE.sh
../config/KILLPG.sh	FALSE

echo "Doing NCR-specific customization"
editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g/^MACHSPEC/			s/^/#/p
/ +++ /,/ --- / g/^#MACHSPECLIBAN.*ThereIsNone/	s/^#//p
EOF

exit 0
