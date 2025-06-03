: " machhp9k5.sh configure Emacs for Hewlett-Packard 9000 series 500 HPUX"
# UNTESTED: I don't know what uname -m returns on the hp9k5...  if you know,
# please tell unipress!emacs.
# Run this file while in this config directory.

# return nonzero if not running on HP9000/500
#
#if [ -f /bin/uname ] && /bin/uname -a | grep -s 9030
if  ( [ -f /bin/hp9000s500 ] && /bin/hp9000s500 ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for HP9000 series 500 HPUX"
    else exit 1
fi    

# let the generic scripts do what they can for us
# (take a look at machhp9k3.sh if the machines are at all similar)
../config/sysv.sh		# mostly system V

# do HP9K5-specific customizations
#
echo "Doing HP9000/500-specific configuration"

../config/MACHINE.sh	"HP9000/500"
../config/LDFLAGS.sh	" -s -W l,-M24576"
../config/CFLAGSPURE.sh
../config/CFLAGSOPT.sh
../config/FDSET.sh TRUE
../config/KILLPG.sh FALSE
../config/BSDDIR.sh TRUE
../config/EIPC.sh  FALSE

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_HP9K5/	s/FALSE/TRUE/p
EOF

editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^#POSTHP9K5/			s/^#//p
/ +++ /,/ --- / g/^#MLIBSHP9K5/			s/^#//p
EOF

exit 0
