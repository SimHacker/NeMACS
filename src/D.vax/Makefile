# D.vax/Makefile    VAX-specific library functions

# NOTE: The definition of RANLIB and SUBLIBMOVE here will be overridden by
# the definitions passed down by the main Makefile.  If you want to change
# them, you should do so in src/Makefile.

# 4.1bsd and system V have no bcopy or bcmp.  On system V, you can either
# use the standard memcpy and memcmp functions (see config.h) or you can use
# the VAX-specific modules here.

OBJS		= bcopy.o
RANLIB		= ranlib $@
SUBLIBMOVE	= rm -f ../$(MACHSPECLIBA) ; ln $(MACHSPECLIBA) ..
MACHSPECLIBA	= libvax.a
EXPENDABLE	= *.[oa]

move:	$(MACHSPECLIBA)
	$(SUBLIBMOVE)
$(MACHSPECLIBA):   $(OBJS)
	ar r $@ $(OBJS)
	$(RANLIB)

clean:
	rm -f $(EXPENDABLE)
cleanall:   clean

###

install:
	@echo "No Vax-specific files need to be installed"

bcopy.o:
	as -o bcopy.o bcopy.s

#--- UNUSED modules follow

# Unfortunately, neither of the Vax-specific fastvax or malloc are
# usable right now.  Fastvax only handles strings up to 64k long,
# and malloc... well, I don't trust it very far.  It should be easy
# to do fastvax properly - look at it for details.  Malloc should go
# away in favor of 2malloc.c (which is its cousin, derived from common
# ancestor).  The vax-specific stuff in malloc could be #if'ed into
# 2malloc.

malloc.o:	malloc.c
fastvax.o :	fastvax.s
	/lib/cpp fastvax.s | as -o fastvax.o

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= bcopy.s fastvax.s malloc.c sindex.s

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
