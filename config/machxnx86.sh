: " xenix.sh configure Emacs for Microsoft Xenix"
# Run this file while in this config directory.

if  ( [ -f /bin/uname ] && /bin/uname -a |grep "XENIX.*286" >/dev/null ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for Microsoft Xenix 80286"
    else exit 1
fi    

# let the generic scripts do what they can for us
#
../config/sysv.sh		# xenix-86 is mostly system V
../config/proc286.sh

# make xenix-specific customizations
#   -	weird compiler flags
#   -	search libx.a for rdchk, etc.
#   -	use termcap instead of terminfo (curses)
#   -	has ranlib
#
echo "Doing Xenix286-specific configuration"

../config/MACHINE.sh	    "IBM PC/AT"
../config/TERMINFO.sh	    FALSE	# but uses termcap instead of terminfo
../config/RANLIB.sh	    TRUE
../config/PUTENV.sh	    FALSE
../config/CFLAGSOPT.sh
../config/CFLAGSPURE.sh
../config/CFLAGSALL.sh	    "-Meht100"
../config/LDFLAGS.sh	    "-F 3800"
../config/EIPC.sh	    FALSE

editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^#MLIBSXNX86/			s/^#//p
EOF
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*SYS_XNX86/	s/FALSE/TRUE/p
/ +++ /,/ --- / g/^#define[ 	]*SYS_MICROSOFT/ s/FALSE/TRUE/p
/ +++ /,/ --- / g/^#define[ 	]*MACH_IBMPC/	s/FALSE/TRUE/p
EOF

exit 0
