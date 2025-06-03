: " sys42.sh configure Emacs for generic 4.2 "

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

# return nonzero if we're not on 4.2bsd
#   there's certainly a better way to test... -mg
#
if [ -f /bin/hostname ]
    then echo "Configuring for generic 4.2bsd system"
    else exit 1
fi

# configure the Emacs sources to run on 4.2bsd
#
../config/MACHINE.sh "4.2bsd"

editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g;^MANDIR;			s;=.*;= /usr/man/man1;p
/ +++ /,/ --- / g/^POST[^ 	]/		s/^/#/p
/ +++ /,/ --- / g/^BCOPYO/			s/^/#/p
/ +++ /,/ --- / g/^LDFLAGS/			s/=.*/= -z/p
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
/ +++ /,/ --- / g/^#RANLIB/			s/^#//p
/ +++ /,/ --- / g/^RANLIB/			s/=.*/= ranlib \$@/p
EOF
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*SYS_[^ 	]*[ 	]*TRUE/	s/TRUE/FALSE/p
/ +++ /,/ --- / g/^#define[ 	]*SYS_4_2[	 ]/	s/FALSE/TRUE/p
/ +++ /,/ --- / g/^#define[ 	]*MACH_[^ 	]*[ 	]*TRUE/	s/TRUE/FALSE/p
/ +++ /,/ --- / g/^#define[ 	]*LONGNAMES/	s/FALSE/TRUE/p
EOF

# We have to do this after setting the defaults for TLIBSXXX, above.
#
../config/TERMINFO.sh	FALSE	    # use termcap instead of TERMINFO
../config/SYMLINKS.sh	TRUE	    # AJB 01-Dec-88
../config/FCNTL.sh	TRUE	    # AJB 01-Dec-88
../config/SELECT.sh	TRUE	    # AJB 01-Dec-88
../config/BSDDIR.sh	TRUE	    # AJB 01-Dec-88
../config/FDSET.sh	TRUE	    # AJB 01-Dec-88
../config/NAMEDPIPE.sh	FALSE	    # AJB 01-Dec-88
../config/KILLPG.sh	TRUE
../config/PUTENV.sh	FALSE
../config/DOPRNT.sh	FALSE
../config/MEMSTATS.sh	FALSE
../config/TCPCONNECT.sh  TRUE
../config/UDPCONNECT.sh  FALSE
../config/PIPECONNECT.sh  FALSE

exit 0
