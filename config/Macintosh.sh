: " sysmac.sh configure Emacs for Macintosh"

# This script configures the Emacs sources to run on a Macintosh.
# Unless your Mac can execute this shell script somehow, you have to do this
# on a Unix system and then move the files to the Mac to compile them.
#
../config/MACHINE.sh "Macintosh"

editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*SYS_[^ 	]*[ 	]*TRUE/	s/TRUE/FALSE/p
/ +++ /,/ --- / g/^#define[ 	]*SYS_MAC[	 ]/	s/FALSE/TRUE/p
/ +++ /,/ --- / g/^#define[ 	]*MACH_[^ 	]*[ 	]*TRUE/	s/TRUE/FALSE/p
/ +++ /,/ --- / g/^#define[ 	]*LONGNAMES/	s/FALSE/TRUE/p
EOF

editor.sh ../src/version.c <<"EOF"
g/sysname\[\]/	    s/=[ 	]*"[^"]";/= "Macintosh";/p
EOF

../config/proc68k.sh -f

exit 0
