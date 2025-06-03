: " sysv.sh configure Emacs for generic System V"

# This script may be called from within a machxxx script.

# NOTE:  This script sets up things that are known to be appropriate for all
# systems in its class, and tries to set up reasonable defaults for things
# that may vary from one machine to another.  machxxx and procxxx scripts are
# expected to override those defaults as they see fit.  This script:
#
#   - leaves the processor type indeterminate in config.h.  One of the procxxx
#     scripts is expected to set it up later.
#
#   - sets up the makefile assuming that there is no machine-specific
#     directory or library, and no window-system library -- it comments the
#     individual [MWT]LIBSXXX macros, but uncomments the aggregate [MWT]LIBS
#     macros.  A machxxx script is expected to uncomment the proper
#     [MWT]LIBSXXX macros.  Most machine-specific scripts invoke some other
#     script, such as TERMINFO.sh, to do this for them.
#
#   - sets a default for RANLIB.  A machxxx script may invoke RANLIB.sh to
#     change it later on.

# return nonzero if we're not on system V
#   there's certainly a better way to test... -mg
#
if [ -f /bin/uname ]
    then echo "Configuring for generic System V"
    else exit 1
fi

# configure the Emacs sources to run on generic System V
#
../config/MACHINE.sh "System V"

editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g;^MANDIR;			s;=.*;= /usr/man/u_man/man1;p
/ +++ /,/ --- / g/^#BCOPYO/			s/^#//p
/ +++ /,/ --- / g/^POST/			s/^/#/p
/ +++ /,/ --- / g/^LDFLAGS/			s/=.*/= -n/p
/ +++ /,/ --- / g/^CFLAGSALL/			s/=.*/=/p
/ +++ /,/ --- / g/^CFLAGSOPT/			s/=.*/= -O/p
/ +++ /,/ --- / g/^CFLAGSPURE/			s/^/#/p
/ +++ /,/ --- / g/^MCFLAGSINC/			s/=.*/=/p
/ +++ /,/ --- / g/^MACHSPEC/			s/^/#/p
/ +++ /,/ --- / g/^#MACHSPECLIBAN.*ThereIsNone/	s/^#//p
/ +++ /,/ --- / g/^MLIBS[^ 	]/		s/^/#/p
/ +++ /,/ --- / g/^WLIBS[^ 	]/		s/^/#/p
/ +++ /,/ --- / g/^TLIBS[^ 	]/		s/^/#/p
/ +++ /,/ --- / g/^#MLIBS[ 	]/		s/^#//p
/ +++ /,/ --- / g/^#WLIBS[ 	]/		s/^#//p
/ +++ /,/ --- / g/^#TLIBS[ 	]/		s/^#//p
/ +++ /,/ --- / g/^RANLIB/			s/^/#/p
/ +++ /,/ --- / g/^#RANLIB/			s/=.*/= ranlib \$@/p
EOF
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*SYS_[^ 	]*[ 	]*TRUE/	s/TRUE/FALSE/p
/ +++ /,/ --- / g/^#define[ 	]*SYS_V[	 ]/	s/FALSE/TRUE/p
/ +++ /,/ --- / g/^#define[ 	]*MACH_[^ 	]*[ 	]*TRUE/	s/TRUE/FALSE/p
/ +++ /,/ --- / g/^#define[ 	]*LONGNAMES/	s/FALSE/TRUE/p
EOF

# We have to do this after setting the defaults for TLIBSXXX, above.
#
../config/TERMINFO.sh TRUE	# use terminfo instead of TERMCAP
../config/NAMEDPIPE.sh TRUE	# AJB 01-Dec-88
../config/FCNTL.sh TRUE		# AJB 01-Dec-88
../config/BSDDIR.sh FALSE	# AJB 01-Dec-88     
../config/FDSET.sh FALSE	# AJB 01-Dec-88
../config/MEMSTATS.sh TRUE	# rehmi 31-Aug-89
../config/KILLPG.sh FALSE
../config/PUTENV.sh TRUE
../config/SYMLINKS.sh FALSE
../config/SELECT.sh FALSE
../config/DOPRNT.sh FALSE
../config/EIPC.sh  FALSE
../config/TCPCONNECT.sh  FALSE
../config/PIPECONNECT.sh  TRUE

exit 0
