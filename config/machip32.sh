: " machip32.sh configure Emacs for InterPro32"
# Run this file while in this config directory.

if  ( [ x$1x = x-fx ] ) ||
    ( [ -d /usr/ip32 ] && [ -f /bin/uname ] &&
		    [ "`/bin/uname -rvm`" = "2.0v1 sys32 NS-32032" ] )
    then echo "Configuring for InterPro32 workstation"
    else exit 1
fi    

# let the generic scripts do what they can for us
#
../config/sysv.sh		    # Interpro32 is mostly system V
../config/proc32k.sh
../config/MACHINE.sh "InterPro32"

# do InterPro-specific customizations
#
echo "Doing Interpro32-specific configuration"
editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^MACHSPEC/			s/^/#/p
/ +++ /,/ --- / g/^#MACHSPEC.*ip32/		s/^#//p
/ +++ /,/ --- / g/^#MACHSPECDIR/		s/^#//p
/ +++ /,/ --- / g/^#MACHSPECLIBA/		s/^#//p
/ +++ /,/ --- / g/^MACHSPECLIBAN.*ThereIsNone/	s/^/#/p
/ +++ /,/ --- / g/^#WLIBSIP32/			s/^#//p
/ +++ /,/ --- / g/^#WLIBS[ 	]/		s/^#//p
EOF
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_IP32/	s/FALSE/TRUE/p
EOF
exit 0
