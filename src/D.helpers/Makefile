# D.helpers/Makefile	    Emacs helpers Makefile
#
#		Copyright(c) 1986	Unipress Software, Inc.
#
# This file contains dependencies for building all the helper
# utilities distributed with Emacs.  The configuration-dependent macros are
# supposed to be passed down from the main Makefile (in src), so under normal
# circumstances you needn't have to change this file.
#
# 'make helpers' will make all the helpers whose names are included in
# the following macros:
#
#	HELPERS		defines the 'generally useful' utilities
#			(database utilities, indent utility)
#			These are things you would invoke yourself
#			from outside Emacs.
#	EHELPERS	defines the 'Emacs specific' utilities
#			(collectmail, loadst, emacsedit)
#			These are invoked by Emacs, from various
#			MLisp files; you normally don't have to know
#			they exist once they are installed.
# 
# The binaries will be left in this directory (src/D.helpers).  The 'make
# install' dependency will install the binaries in the directories
# where they will reside permanently.  The macro BINDIR is the name of
# the directory where the generally useful helpers will be moved.  The
# macro EBINDIR is the name of the directory where the Emacs specific
# helpers will go.  
#
# These macro definitions can be overridden by command line macro
# definitions (as is done by the main makefile in src).  For example,
# if you type
#	make install HELPERS="dbadd dbprint dblist"  EHELPERS="collectmail"
# only those helpers will be compiled and installed.
#
# NOTE: The definitions of the macros here will be overridden by the
# definitions passed down by the main Makefile.  If you want to change
# them, you should do so in src/Makefile.

BINDIR		= /usr/bin
EBINDIR		= /usr/lib/emacs
HELPERS		= indent dbadd dbbuild dbcreate dbprint dblist filesort \
		  cdecl compress eipccat eattach mdep docscript
EHELPERS	= collectmail mergemail loadst emacsedit nonstd emacsw uml
BINMOVE		= cp

# EIPC facility used by emacsedit
#
EIPCDIR		= ../D.eipc
EIPCLIBA	= libeipc.a
EIPCH		= $(EIPCDIR)/eipc.h

# These are explicitly overriden by ../Makefile.
#
CFLAGSOPT	= -O
CFLAGSPURE	= -R
CFLAGSALL	=
CFLAGSINC	= -I..
LDFLAGS		=
MLIBS		=

# These are *not* overridden by ../Makefile.
#
CFLAGSMINUSO	= $(CFLAGSALL) $(CFLAGSINC) $(CFLAGSPURE)
CFLAGSIMPURE	= $(CFLAGSALL) $(CFLAGSINC) $(CFLAGSOPT)
CFLAGS		= $(CFLAGSOPT) $(CFLAGSPURE) $(CFLAGSALL) $(CFLAGSINC)

# HELPERMACS is passed on to the makes within our own subdirectories.
# Those helpers are expected to construct CFLAGS themselves, from the
# separate CFLAGSOPT, CFLAGSIMPURE, etc. passed down to them here.
# Note that those helpers better not need to include any system-dependent
# files, since the system-dependent directory isn't given to them in CFLAGSINC.
#
HELPERMACS    = "BINDIR=$(BINDIR)" "EBINDIR=$(EBINDIR)" \
		"BINMOVE=$(BINMOVE)" "MLIBS=$(MLIBS)" \
		"CFLAGSALL=$(CFLAGSALL)" "CFLAGSOPT=$(CFLAGSOPT)" \
		"CFLAGSPURE=$(CFLAGSPURE)" "CFLAGSINC=-I../.." \
		"EIPCLIBA=$(EIPCLIBA)" "LDFLAGS=$(LDFLAGS)" \
		"ADDONS=$(ADDONS)"

CONFIGH	= ../config.h ../defs.h
ELIBS	= ../libpre.a ../libsys.a ../libpost.a


helpers: $(HELPERS) $(EHELPERS) buildaddons

emacsw: emacsw.sh
	cp $@.sh $@; chmod 755 $@
nonstd:	nonstd.sh
	cp $@.sh $@; chmod 755 $@

# The database commands
#
DBH	= $(CONFIGH) ../ndbm.h
DBOBJS	= ../messages.o  error.o ../ndbm.o $(ELIBS)
../messages.o:
	cd ..; make $(MFLAGS) "CFLAGS=$(CFLAGS)" messages.o

error.o: error.c
docscript: docscript.sh
	cp $@.sh $@; chmod 755 $@
dbcreate: dbcreate.sh
	cp $@.sh $@; chmod 755 $@
dbadd:  dbadd.o		$(DBH) $(DBOBJS)
	cc $(LDFLAGS) $(CFLAGS) -o $@ $@.o $(DBOBJS) $(MLIBS)
dbbuild:  dbbuild.o     $(DBH) $(DBOBJS)
	cc $(LDFLAGS) $(CFLAGS) -o $@ $@.o $(DBOBJS) $(MLIBS)
dbprint:  dbprint.o	$(DBH) $(DBOBJS)
	cc $(LDFLAGS) $(CFLAGS) -o $@ $@.o $(DBOBJS) $(MLIBS)
dblist:  dblist.o	$(DBH) $(DBOBJS)
	cc $(LDFLAGS) $(CFLAGS) -o $@ $@.o $(DBOBJS) $(MLIBS)

uml:	uml.c
	cc $(CFLAGS) -o uml uml.c


# The indent utility, which resides in src/D.helpers/D.indent
#
indent:
	(cd D.indent; \
	    make $(MFLAGS) $(HELPERMACS) indent; mv indent ..)

# The file sorter
#
filesort: filesort.c $(ELIBS)
	cc $(CFLAGS) filesort.c ../sindex.o -o filesort

# The mail collector and merger, used by rmail.ml
#
collectmail: collectmail.c  maildefs.h $(CONFIGH) $(ELIBS)
	cc $(CFLAGS) -o collectmail collectmail.c $(ELIBS)
mergemail: mergemail.c	    maildefs.h $(CONFIGH) $(ELIBS)
	cc $(CFLAGS) -o mergemail mergemail.c $(ELIBS) $(MLIBS)

# The time and statistics gatherer.  Should not be compiled with -R
# flag because it tries to modify initialized data (in function nlist).
#
loadst: loadst.c
	cc $(CFLAGSINC) loadst.c -o loadst; chmod 2755 loadst

# The EIPC utilities
#
emacsedit: emacsedit.c ../$(EIPCLIBA)  $(EIPCH)
	cc -o $@ $(CFLAGS) -I$(EIPCDIR) $@.c ../$(EIPCLIBA) $(MLIBS)
eipccat: eipccat.c ../$(EIPCLIBA)  $(EIPCH)
	cc -o $@ $(CFLAGS) -I$(EIPCDIR) $@.c ../$(EIPCLIBA) $(MLIBS)
eattach: eattach.c ../$(EIPCLIBA)  $(EIPCH)
	cc -o $@ $(CFLAGS) -I$(EIPCDIR) $@.c ../$(EIPCLIBA) $(MLIBS)

# The C declaration helper
cdecl:
	(cd D.cdecl; \
		make $(MFLAGS) $(HELPERMACS) cdecl; mv cdecl ..)

# The Makefile generator
mdep:
	(cd D.mdep; \
		make $(MFLAGS) $(HELPERMACS) mdep; mv mdep ..)

# Compress --
compress:
	(cd D.compress; \
		make $(MFLAGS) $(HELPERMACS) all; mv compress ..)


#----------------------------------------------------------------------
# Install the utilities in HELPERS and EHELPERS
#----------------------------------------------------------------------

install:    hupdate eupdate instaddons

hupdate:  $(HELPERS)
	@-if [ x"$?" != x ] ; then \
	    echo "Installing in $(BINDIR): $?"	;\
	    (cd $(BINDIR); rm -f $?) ;\
	    $(BINMOVE) $?	$(BINDIR) ;\
	    (cd $(BINDIR); chmod +x $?) ;\
	    touch $@ ;\
	else true; fi
eupdate: $(EHELPERS)
	@-if [ x"$?" != x ] ; then \
	    echo "Installing in $(EBINDIR): $?"	;\
	    (cd $(EBINDIR); rm -f $?) ;\
	    $(BINMOVE) $? $(EBINDIR) ;\
	    (cd $(EBINDIR); chmod +x $?) ;\
	    touch $@ ;\
	else true; fi
	
#----------------------------------------------------------------------
# clean expendable files
#----------------------------------------------------------------------

LEXPENDABLE = $(HELPERS) $(EHELPERS) ?update *.[oa] OUT
clean:
	rm -f $(EXPENDABLE) $(LEXPENDABLE)
cleanall:  clean cleanaddons
	(cd D.indent; make $(MFLAGS) clean)

unupdate:
	rm -f ?update

# dependencies for files in src
../libpre.a:
	(cd ..; make libpre.a)
../libsys.a:
	(cd ..; make libsys.a)
../libpost.a:
	(cd ..; make libpost.a)
../$(EIPCLIBA):
	(cd ..; make $(EIPCLIBA))

#======================================================================
# Addons    these allow addon utilities to be installed without having to
#	    modify this makefile
#
# buildaddons	builds the addons but does not install them.
#		(Maybe it should move them into D.helpers?)
# instaaddons	installs the addons, building them first if necessary.
# cleanaddons	cleans the addon source directories
#
#----------------------------------------------------------------------

ADDONS	    = cpp cdecl compress mdep

ADDONDEP    = buildaddons   # default, in case invoked as 'make doaddons'

ADDONMACROS =	EXPENDABLE="$(EXPENDABLE)" $(HELPERMACS)
buildaddons:
	@make doaddons	ADDONDEP=build	    $(ADDONMACROS)
instaddons:
	@make doaddons	ADDONDEP=install    $(ADDONMACROS)
cleanaddons:
	@make doaddons	ADDONDEP=clean	    $(ADDONMACROS)

# doaddons should never be used directly, but only by buildaddons et al.
# the "dummy" avoids complaints in case ADDONS is null
doaddons:
	@-for j in dummy $(ADDONS); \
	    do	if [ -d D.$$j ] ;\
		    then (cd D.$$j ;\
			 echo "$(ADDONDEP)ing D.$$j" ;\
			 make $(MFLAGS) $(ADDONDEP) $(ADDONMACROS) \
			     CFLAGSMINUSO="-I../.." );\
		    else true;fi; \
	    done


#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= collectmail.c dbadd.c dbbuild.c dblist.c dbprint.c eattach.c \
    eipccat.c emacsedit.c error.c filesort.c loadst.c mergemail.c
BINDIR= /usr/local/bin

compressfiles: compressdir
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

uncompressfiles: uncompressdir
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



compressdir:
	-@for i in * ;\
	do \
	if [ -d $$i ] ; then \
		echo "compressing $$i" ; \
		(cd $$i; \
		make compressfiles "BINDIR=$(BINDIR)" "EBINDIR=$(EBINDIR)") ; \
	fi ; \
	done

uncompressdir:
	-@for i in * ; \
	do \
	if [ -d $$i ] ; then \
		echo "un-compressing $$i" ; \
		(cd $$i; \
		make uncompressfiles "BINDIR=$(BINDIR)" "EBINDIR=$(EBINDIR)") ; \
	fi ; \
	done

