# D.helpers/D.mdep/Makefile
#
# Parent makefiles invoke this one at various times with the following
# arguments:
# 
#   install
#   build
#   clean
#   cleanall
#

#----------------------------------------------------------------------
# between dashed lines modified for Emacs
#
# The following can be passed from a parent makefile
# The CFLAGSXXX macros are passed down from the D.helpers Makefile.
#
CFLAGS=	$(CFLAGSALL) $(CFLAGSOPT) $(CFLAGSINC)  #$(CFLAGSPURE) 
BINMOVE = cp
BINDIR	= /usr/local/bin
EBINDIR	= /usr/local/lib/emacs

build:	mdep
cleanall: clean
clean:
	rm -f core *.o mdep

install: mdep
	(cd $(EBINDIR); rm -f mdep)
	$(BINMOVE) mdep $(EBINDIR)
#	install -s mdep ${DESTDIR}${WHERE}/mdep

#----------------------------------------------------------------------


DESTDIR=
LIBS=
MAKE=	make
WHERE=	/usr/local/bin

all:	mdep

mdep:	mdep.o
	${CC} ${CFLAGS} -o $@ mdep.o


#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= mdep.c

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
