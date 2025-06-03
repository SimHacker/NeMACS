: " machsun.sh configure Emacs for Sun Microsystems workstation"
# Run this file while in this config directory.
# modified July 1988 AJ Broderick (broderic@unipress)
# return nonzero if we're not on a sun
#
if  ( [ x$1x = x-fx ] ) ||
    ( [ -f /bin/sun ] && /bin/sun )
    then echo "Configuring for Sun Microsystems workstation"
    else exit 1
fi

# let the generic scripts do what they can for us
#
../config/sys42.sh		    # sun is mostly 4.2
if [ -f /bin/sparc ] && /bin/sparc
    then ../config/procSPARC.sh
    else if [ -f /bin/sun386 ] && /bin/sun386
	then ../config/proc386.sh
	else ../config/proc68k.sh
    fi
fi

# make Sun-specific customizations
#   -	use Sun-specific library
#
echo "Doing Sun-specific configuration"

../config/MACHINE.sh	"Sun"
../config/CFLAGSOPT.sh	-O
../config/NAMEDPIPE.sh	TRUE	    # AJB 01-Dec-88
../config/PUTENV.sh	TRUE
../config/MEMSTATS.sh	TRUE

editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^MACHSPEC/			s/^/#/p
/ +++ /,/ --- / g/^#MACHSPEC.*sun/		s/^#//p
/ +++ /,/ --- / g/^#MACHSPECDIR/		s/^#//p
/ +++ /,/ --- / g/^#MACHSPECLIBAN.*ThereIsNone/	s/^#//p
/ +++ /,/ --- / g/^BCOPYO/	s/^/#/p
/ +++ /,/ --- / g/^PUTENVO/	s/^/#/p

EOF
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_SUN[ 	]/	s/FALSE/TRUE/p
EOF

exit 0
