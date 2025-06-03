: " machiris.sh configure Emacs for Silicon Graphics Iris "
# Run this file while in this config directory.

# return nonzero if not running on an IRIS
#
# Thanks to Herb Kuta at SGI.
#

# IRIS-4D:	name name 3.2 2 R2300
# IRIS-3030:	name name m68020 5.0+5.3+ (GL2-W3.5) GL2 GL2.4 3030
# IRIS-2400T:	name name m68020 5.0+ (GL2-W3.4) GL2 GL2.4 2400T
#
# On 3030 running 5.0-derivative:
#   -	use 68000 processor
#   -	uses termcap instead of terminfo
#   -	has ranlib
#
# On 4D running 5.3-derivative:
#   -	use MIPS processor
#   -	use shared GL and C lib
#
# On both types of machine:
#   -	uses special graphics libraries for the IRIS terminal driver;
#	turn on WLIBSSGI and MLIBSSGI in Makefile.
#   -	turn on EIPC with pty's.
#

if  ( ./sniffcpp.sh sgi ) ||
    ( [ x$1x = x-fx ] )
    then echo "Configuring for Silicon Graphics IRIS"
	../config/sysv.sh		    # IRIS is mostly system V
	../config/IRISDRIVER.sh TRUE
	../config/EIPC.sh TRUE
	../config/PTY.sh TRUE
	../config/KILLPG.sh FALSE           #AJB 01-Dec-88
	../config/SYMLINKS.sh TRUE	    #AJB 01-Dec-88
	../config/SELECT.sh TRUE	    #AJB 01-Dec-88
	../config/FDSET.sh        TRUE	    #AJB 01-Dec-88
	../config/MEMSTATS.sh     TRUE	    #rehmi 31-Aug-89
	../config/TCPCONNECT.sh   TRUE	    #AJB 24-Aug-89
	../config/UDPCONNECT.sh   FALSE
	../config/PIPECONNECT.sh  FALSE

	if [ -x /bin/4d ] && /bin/4d
	    then echo "Machine type is IRIS-4D"
		../config/procMIPS.sh -f       # MIPS processor
		../config/MACHINE.sh "IRIS-4D"
		../config/RANLIB.sh TRUE 'ar ts \$@ >/dev/null'
		../config/CFLAGSALL.sh '-G 0'
		#../config/MEMSTATS.sh FALSE
		../config/BSDDIR.sh TRUE    #AJB 01-Dec-88
		# We put the GL ahead of curses on the 4D so that the
		# GL's clear() is pulled instead of that of curses.  On
		# the 3K, we don't need to do as termcap's clear() is a
		# macro (and can't, otherwise select() from GL is pulled
		# instead of select() from libbsd.a)
		wlibs="-lgl_s"
		mlibs="-lsun -lbsd -lm -lmalloc -lc_s"
	    else echo "Machine type is IRIS series 2000 or 3000"
		../config/proc68k.sh -f	    # MC68000 series processor
		../config/MACHINE.sh "IRIS-3000"
		../config/TERMINFO.sh FALSE  # use termcap instead of terminfo
		../config/RANLIB.sh TRUE
		# Must put bsd ahead of gl so that the select() comes from
		# from libbsd.a and not libgl.a
		wlibs=""
		mlibs="-lsun -lbsd -lgl -lm"
		# 3K libc doesn't have putenv
editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^#PUTENVO/			s/^#//p
EOF
	fi
    else exit 1
fi


editor.sh ../src/Makefile <<EOF  # WARNING: EOF not quoted
/ +++ /,/ --- / g/^MCFLAGSINC/			s;=.*;= -I/usr/include/bsd;p
/ +++ /,/ --- / g/^#[WM]LIBSSGI/		s/^#//p
/ +++ /,/ --- / g/^MLIBSSGI/	s/=[^#]* #/= $mlibs #/p
/ +++ /,/ --- / g/^WLIBSSGI/	s/=[^#]* #/= $wlibs #/p
EOF
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_SGI/	s/FALSE/TRUE/p
EOF
if uname -a|grep 'GL2-W3\.4' >/dev/null
    then editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^MLIBSSGI/		s/-lsun -lbsd//p
EOF
fi

exit 0
