: "mach3b.sh	configure Emacs to run on 3b series processor "
# Run this file while in this config directory.
# NOTE: This assumes that the generic sys*.sh has already run.

# Exit with nonzero status if we're not on a 3b.

#output of uname -a on various 3b's we've seen:
# mach mach 2.0v3 314 3B20S
# mach mach 2.1.0 04180 3B20S
# mach mach 3.0 2 3B2
# mach mach 2.0 2 3B2

if  ( [ -f /bin/uname ] ) ||
    ( [ x$1x = x-fx ] ) 
    then MACHINE=`/bin/uname -m`
	if [ `expr $MACHINE : '^3B'` = 0 ]
	    then exit 1
	    else echo "Machine is 3B series ($MACHINE)"
	fi
    else exit 1
fi

# We think we're on a 3b now.

RELEASE=`uname -r`

../config/sysv.sh		# a 3b must be system V
../config/MACHINE.sh "$MACHINE"
../config/PUTENV.sh FALSE	# AJB 01-Dec-88


# The C compiler's optimizer didn't work on early releases of 3B System V.
# It is supposed to work in C compiler version 3.0 and 4.0.  I don't know a
# reliable way to test the version of the compiler itself, so this uses the
# release of the Unix itself.  It would be better to have this test for the
# known bad ones instead of the known good ones, but I don't know what
# those were for sure.  -mg
#
#
if [ $RELEASE = 2.0v3 -o $RELEASE = 2.0v4 -o `expr $RELEASE : '^3'` != 0 ]
    then OPTIMIZER=-O
    else OPTIMIZER=""
fi

# Use the -f flag on 3b2 release 1.n, 2.n, but not >= 3.0
if [ $MACHINE = 3B2 -a `expr $RELEASE : '^[012]'` != 0 ]
    then FFLAG=-f
    else FFLAG=""
fi

echo "Doing 3B-specific customization"
echo "	OPTIMIZER=$OPTIMIZER"
echo "	FFLAG=$FFLAG"

../config/CFLAGSPURE.sh
../config/CFLAGSOPT.sh	$OPTIMIZER
../config/CFLAGSALL.sh	$FFLAG

editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g/^MACHSPEC/			s/^/#/p
/ +++ /,/ --- / g/^#MACHSPECLIBAN.*ThereIsNone/	s/^#//p
EOF

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_3B/	s/FALSE/TRUE/p
EOF

exit 0
