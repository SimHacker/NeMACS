# D.unix/Makefile	UNIX Emacs sytem-dependent modules makefile
#
# This file contains all productions necessary to make the system-dependent
# modules used by UNIX Emacs.  All the configuration-dependent macros are
# supposed to be passed down from the master Makefile (in src).  Under normal
# circumstances, you should not have to change anything in this file 
# (D.unix/Makefile).
#
# +++ CONFIG +++
# Comment out the RANLIB line in non-Unisoft USG System III/V, Pixel, and V7

#RANLIB		= ranlib $@
SUBLIBMOVE	= rm -f ../$@ ; ln $@ ../$@
SYSLIBA		= libsys.a

# Generic modules.  These modules contain portable generic versions of
# functions that are not available in all UNIX libraries (e.g.  sindex and
# bcopy) for machines that do not have them in a machine-specific library.
# These will compile to effectively empty .o files on systems where they
# are not needed, so you normally needn't worry about commenting out any of
# these.
#
#   SIGBSDO	Emulates bsd signal mechanism on top of V7/System V one.
#		Uncomment on SYS_III/SYS_V, comment everywhere else.
#   GETWDO	getwd, used on systems without one in system library
#		(eg Xenix286)
#   SLEEPO	a version of sleep that uses the 4.1 signal mechanism.
#   		Uncomment this on 4.1bsd.
#   DALARMO	Sets off a SIGLARM in t deciseconds.  On 4.2bsd, has
#		decisecond resolution.  On all other systems, has only 1
#		second resolution.  Used on all systems.
#   DIROBJ	Directory handling. These modules emulate the 4.2BSD directory
#		interface for non-4.2 systems. Comment this out if you're on
#		a 4.2BSD UNIX or Pixel version 2.21 or greater.
#
SIGBSDO		= sigbsd.o
GETWDO		= getwd.o
SLEEPO		= sleep.o
DALARMO		= dalarm.o
DIROBJ		= closedir.o opendir.o readdir.o seekdir.o telldir.o

GENOBJ = $(SIGBSDO) $(GETWDO) $(SLEEPO) $(DALARMO) $(DIROBJ)

# Optional modules that may be included in some configurations. They will
# be linked into the Emacs image only if actually used by the rest of the
# code.  You don't really have to do anything to these, but if you know you
# will not need some of them you can save some compilation time by commenting
# them out here.  
#
# MCHANOBJ	used only if the compile-time parameter ASYNCPROCESSES is
#		defined TRUE (in Chan.h)
# TTYLOCKO	used only if the compile-time parameter ONEEMACSPERTTY is
#		defined TRUE (in emacs.c)
# SIGCHILDO	used if your configuration uses SIGCHLD (SIGCLD) signal.
#		Very few configurations do not use it.
TTYLOCKO	= ttylock.o
MCHANOBJ	= ptychan.o pipechan.o selectbsd.o SysProc.o # mpxchan.o
SIGCHILDO	= sigchild.o
UNEXECO		= unexec.o

OPTOBJ = $(TTYLOCKO) $(MCHANOBJ) $(SIGCHILDO) $(UNEXECO)

# --- CONFIG ---

# UNIX library dependencies start here

OBJS  =	file.o filebig.o filelock.o filename.o signal.o syncproc.o system.o \
	SysTty.o SysKbd.o \
	$(GENOBJ) $(OPTOBJ)

move:	$(SYSLIBA)
	$(SUBLIBMOVE)
$(SYSLIBA): $(OBJS)
	-ar r $@ $(OBJS)
	$(RANLIB)
clean:
	rm -f *.[oa] $(EXPENDABLE)
cleanall:   clean

# These are dependencies for .o files that should be with the rest of
# them, below, but these have to be changed to make them compile under
# certain systems because of braindamaged optimizers, etc.
#
# (There are none at the moment, but any that surface will go here.)

# File I/O and system-dependent function sources
#
CONFIG	    = ../config.h ../defs.h ../messages.h
SIGNALH	    = SysSignal.h
SYSKBDH	    = SysKbd.h
SYSDIRH	    = SysDir.h
SYSTTYH	    = SysTty.h
SYSTYPESH   = SysTypes.h
SYSFILEH    = ../portfile.h
BUFFERH	    = ../buffer.h $(SYSTYPESH) $(SYSFILEH)
MLISPH	    = ../mlargs.h ../mlvars.h ../exobexec.h ../exob.h
EVENTH	    = ../event.h SysEvent.h
CHANH	    = ../Chan.h ../exob.h $(EVENTH)
TRMH	    = ../Trm.h ../DspTextFrame.h ../DspVScreen.h ../keyboard.h \
		$(SYSTTYH) $(SYSTYPESH) $(CHANH)

SysKbd.o:	SysKbd.c    $(CONFIG) $(CHANH) $(SYSTTYH) $(EVENTH) \
			    $(SYSKBDH) $(TRMH) $(SIGNALH)
filename.o:	filename.c  $(CONFIG) $(SYSDIRH) $(SYSFILEH) $(MLISPH)
system.o:	system.c    $(CONFIG) $(MLISPH)
syncproc.o:	syncproc.c  $(CONFIG) $(MLISPH) $(CHANH) $(BUFFERH) \
			    ../states.h $(SIGNALH) $(TRMH)
SysTty.o:	SysTty.c    $(CONFIG) $(SYSFILEH) $(MLISPH) $(CHANH) \
			    $(SYSTTYH) $(SYSKBDH) $(TRMH) $(SIGNALH)

file.o:		file.c      $(CONFIG) $(SYSFILEH) $(SYSDIRH)
filebig.o:	filebig.c   $(CONFIG) $(SYSFILEH)
filelock.o:	filelock.c  $(CONFIG) $(SYSFILEH)
signal.o:	signal.c    $(CONFIG) $(CHANH) $(SIGNALH) $(SYSKBDH)
sigchild.o:	sigchild.c  $(CONFIG) $(SIGNALH) $(CHANH) waitdefs.h

ttylock.o:	ttylock.c   $(CONFIG)
sigbsd.o:	sigbsd.c    $(CONFIG) $(SIGNALH)
getwd.o:	getwd.c	    $(CONFIG) $(SYSDIRH) $(SIGNALH)
sleep.o:	sleep.c	    $(CONFIG)
dalarm.o:	dalarm.c    $(CONFIG)

unexec.o:	unexec.c $(CONFIG) ../emacsdump.h

#
# Asynchronous process code.
#
ACHANH	    =	$(SIGNALH) $(MLISPPH) $(SYSTTYH) $(EVENTH) $(CHANH)

mpxchan.o:	mpxchan.c   $(CONFIG) $(ACHANH)
pipechan.o:	pipechan.c  $(CONFIG) $(ACHANH) waitdefs.h

ptychan.o:	ptychan.c   $(CONFIG) $(ACHANH)
SysProc.o:	SysProc.c   $(CONFIG) $(ACHANH)
selectbsd.o:	selectbsd.c $(CONFIG) $(ACHANH) $(TRMH)

#
# Directory interface for non-4.2BSD UNIXes
#
closedir.o:	closedir.c
opendir.o:	opendir.c
readdir.o:	readdir.c
seekdir.o:	seekdir.c
telldir.o:	telldir.c

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= *.[ch]

compressfiles:
	-@for file in $(SOURCEFILES) ; \
	do \
	    if [ -f $$file ] ; then \
		if [ -f $$file.Z ] ; then \
		    Znewer=`find $$file.Z -newer $$file -print` ; \
		    if [ -l "$$Znewer"x -ne 1 ] ; then \
			echo "$$file.Z newer than $$file -- no action" ;\
		    else \
			echo "compressing $$file over older $$file.Z" ;\
			PATH="$(BINDIR):$(EBINDIR)" compress -f $$file ;\
		    fi \
		else \
		    echo "compressing $$file" ; \
		    PATH="$(BINDIR):$(EBINDIR)" compress -f $$file ; \
		fi \
	    else \
		echo "no $$file" ; \
	    fi \
	done

uncompressfiles:
	-@for file in $(SOURCEFILES) ; \
	do \
	    if [ -f $$file.Z ] ; then \
		if [ -f $$file ] ; then \
		    Znewer=`find $$file -newer $$file.Z -print` ; \
		    if [ -l "$$Znewer"x -ne 1 ] ; then \
			echo "$$file newer than $$file.Z -- no action" ;\
		    else \
			echo "uncompressing $$file.Z over older $$file" ;\
			PATH="$(BINDIR):$(EBINDIR)" uncompress -f $$file.Z ;\
		    fi \
		else \
		    echo "uncompressing $$file.Z" ; \
		    PATH="$(BINDIR):$(EBINDIR)" uncompress -f $$file.Z ; \
		fi \
	    else \
		echo "no $$file.Z" ; \
	    fi \
	done

