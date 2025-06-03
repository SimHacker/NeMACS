# D.term/Makefile   Emacs terminal control modules makefile
#
# This file contains all productions necessary to make the terminal drivers
# library used by Emacs.  This library should need to be remade only when a
# new terminal driver is released, not every time Emacs is reconfigured.
# Trm.c contains the correct externs to use libtrm.a during the
# reconfiguration compile.
#
# To add a new driver, e.g. TrmVORM.c:
#	- place its source file in in the D.term directory
#	- in D.term/Makefile, add TrmVORM.o to the TERMS macro and
#	  add a dependency to compile TrmVORM.o at the end. This will
#	  cause it to be compiled and placed in the libtrm.a archive.
#	- in D.term/Trm.c, add an extern declaration and add an element to 
#	  to the termtable structure to cause the driver to be linked in,
#	  and to define the terminal name (i.e., TERM environment variable)
#	  associated with the driver.
#	- Remove the existing libtrm.a archive
#	- cd to the src directory and remake Emacs.
#	  The D.term makefile will be called to rebuild libtrm.a.
#
# NOTE: The definitions of the macros here will be overridden by the
# definitions passed down by the main Makefile.  If you want to change
# them, you should do so in src/Makefile -- see SUBMACS in that file.

RANLIB		= ranlib $@
SUBLIBMOVE	= rm -f ../$(TRMLIBA) ; ln $(TRMLIBA) ../$(TRMLIBA)
TRMLIBA		= libtrm.a
CFLAGS		= -O -R

# +++ CONFIG +++

# GENERIC   names the driver module that will be used for terminals that have
#	    no special driver of their own.  This should be either the termcap
# 	    driver (bsd systems) or the terminfo driver (System V).
#
# WTERMXnn    uncomment to compile and add to the library the X windows driver
# WTERMPS    uncomment to compile and add to the library the PostScript driver
#
GENERIC	= TrmTERM.o	# termcap driver

#WTERMX10	=  TrmX10.o	# X10 window system driver
WTERMX11	=  TrmX11.o	# X11 window system driver
#WTERMPS  	= TrmPS.o	# NeWS driver
#WTERMSUN 	= TrmSun.o	# SunWindows driver
#WTERMSGI 	= TrmIRIS.o    	# SGI Iris driver

HPTERMS	    	= TrmHP.o

# --- CONFIG ---

# The terminal drivers to be compiled.  All should compile on all systems.
# These will all be put in an archive and only the ones you select in
# Trm.c will be linked in the Emacs image.  It doesn't hurt to leave
# drivers in here that you won't use, except that it costs the time
# to compile them and the space taken up by their object files.
# UNSTERMS gives the unsupported terminal drivers.  These are not
# guaranteed to work, but probably will.
#
WTERMS	= $(WTERMX10) $(WTERMX11) $(WTERMPS) $(WTERMSUN) $(WTERMSGI)

MAINTERMS   =   $(GENERIC) $(WTERMS)
OTHERTERMS  =	TrmVT100.o  TrmH19.o TrmC100.o TrmI400.o \
		TrmMiniB.o TrmTEK4025.o TrmAmb.o TrmBG.o TrmGT40.o \
		TrmGigi.o TrmFSSun.o
UNSTERMS    =	TrmCIT500.o TrmADM3A.o TrmAAX364.o TrmFr200.o TrmHP2392A.o \
		TrmCLNZ.o TrmAmiga.o

TERMS	    =	$(MAINTERMS) $(HPTERMS) # $(OTHERTERMS) $(UNSTERMS) 

# cm.o and pad.o must come last for systems without ranlib
# debugtrm.o used only when DEBUGTRM is TRUE (see Trm.h)
# 
OBJS	= Trm.o $(TERMS) debugtrm.o cm.o pad.o

move:	$(TRMLIBA)
	$(SUBLIBMOVE)
$(TRMLIBA): $(OBJS)
	-ar r $@ $(OBJS)
	$(RANLIB)
clean:
	rm -f *.[oa] $(EXPENDABLE)
cleanall:   clean

#======================================================================
# Dependencies to build individual driver modules
#----------------------------------------------------------------------

CONFIG		= ../config.h ../defs.h
EXOBH		= ../mlvars.h ../mlargs.h ../exobexec.h ../exob.h 
FRAMEH		= ../DspTextFrame.h
VSCREENH	= ../DspVScreen.h $(TRMH)
BUFFERH		= ../buffer.h $(FRAMEH)
TRMH		= ../Trm.h
EVENTH		= ../event.h
FONTH		= ../Trm.h
MALLOCH		= ../emalloc.h 


Trm.o:		Trm.c	      $(CONFIG) $(VSCREENH)
cm.o:		cm.c	      $(CONFIG) $(TRMH) ../stringdefs.h
pad.o:		pad.c	      $(CONFIG) $(TRMH)
debugtrm.o:	debugtrm.c    $(CONFIG) $(TRMH)

#----------------------------------------------------------------------
# character terminal drivers
#----------------------------------------------------------------------

TrmTERM.o:	TrmTERM.c     $(CONFIG) $(TRMH) $(EXOBH) ../emalloc.h

TrmCLNZ.o:	TrmCLNZ.c     $(CONFIG) $(TRMH) ../emalloc.h
TrmVT100.o:	TrmVT100.c    $(CONFIG) $(TRMH)
TrmFSSun.o:	TrmFSSun.c    $(CONFIG) $(TRMH)
TrmH19.o:	TrmH19.c      $(CONFIG) $(TRMH)
TrmGigi.o:	TrmGigi.c     $(CONFIG) $(TRMH)
TrmAmb.o:	TrmAmb.c      $(CONFIG) $(TRMH)
TrmAmiga.o:	TrmAmiga.c    $(CONFIG) $(TRMH)
TrmHP.o:	TrmHP.c	      $(CONFIG) $(TRMH)
TrmBG.o:	TrmBG.c	      $(CONFIG) $(TRMH)
TrmC100.o:	TrmC100.c     $(CONFIG) $(TRMH)
TrmGT40.o:	TrmGT40.c     $(CONFIG) $(TRMH)
TrmI400.o:	TrmI400.c     $(CONFIG) $(TRMH)
TrmMiniB.o:	TrmMiniB.c    $(CONFIG) $(TRMH)
TrmTEK4025.o:	TrmTEK4025.c  $(CONFIG) $(TRMH)
TrmCIT500.o:	TrmCIT500.c   $(CONFIG) $(TRMH)
TrmADM3A.o:	TrmADM3A.c    $(CONFIG) $(TRMH)
TrmAAX364.o:	TrmAAX364.c   $(CONFIG) $(TRMH)
TrmFr200.o:	TrmFr200.c    $(CONFIG) $(TRMH)
TrmHP2392A.o:	TrmHP2392A.c  $(CONFIG) $(TRMH)


#----------------------------------------------------------------------
# window-system "terminal" drivers
#----------------------------------------------------------------------

TrmIRIS.o:	TrmIRIS.c   $(CONFIG) $(TRMH) $(EVENTH) $(FONTH) \
			    $(FRAMEH) $(EXOBH)
	cc -c $(CFLAGS) TrmIRIS.c

TrmSun.o:	TrmSun.c    $(CONFIG) $(TRMH) $(EVENTH) $(EXOBH) \
			    $(BUFFERH) $(FONTH) $(FRAMEH) $(MALLOCH)

#----------------------------------------------------------------------
# X

X10INCL	= -I/usr/include/X
X11INCL	= -I/usr/include/X11

TrmX11.o:	TrmX11.c  $(CONFIG) $(TRMH) $(EVENTH) $(FONTH) $(EXOBH)
	cc -c $(CFLAGS) $(X11INCL) TrmX11.c
TrmX10.o:	TrmX10.c  $(CONFIG) $(TRMH) $(EVENTH) $(FONTH) $(EXOBH)
	cc -c $(CFLAGS) $(X10INCL) TrmX10.c

#----------------------------------------------------------------------
# PS driver (e.g., NeWS)

NEWSHOME = /usr/NeWS
CPS	= $(NEWSHOME)/bin/cps
PSINCL	= -I$(NEWSHOME)/include -I$(NEWSHOME)/clientsrc/client

.SUFFIXES:  .cps

.cps.h:
	$(CPS) $*.cps

TrmPS.h:	TrmPS.cps
	$(CPS) TrmPS.cps

TrmPS.o:	TrmPS.c	    $(CONFIG) $(TRMH) $(EVENTH) $(FONTH) $(MALLOCH) \
			    $(EXOBH) TrmPS.cps TrmPS.h TrmPScodes.h
	cc -c $(CFLAGS) $(PSINCL) TrmPS.c


#----------------------------------------------------------------------
# Add new driver dependencies above this line.  You can probably just
# copy an existing line and change the name.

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

