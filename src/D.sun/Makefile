# D.sun/Makefile Sun Workstation machine-specific library and auxiliary files
#
# (This is not done automatically; you have to do it yourself, by hand).
# The main Emacs makefile invokes this makefile via 'make move' to create
# the Sun-specific library libsun.a and move it upstairs into the main Emacs
# source directory.  Additional dependencies you can invoke yourself are:
#
# 'make installfont'	installs the eight-bit ANSI draft European character
#			set font into /usr/suntool/fixedwidthfonts.  You must
#			do this in order to use the accent package to display
#			European characters with accents.  See doc/Notes.Sun.
#
# 'make kbdzs'		creates the special device used by TrmSun to beep
#			the keyboard.  If you don't install this, Emacs can
#			only use visible bell (flash) from within Suntools.
#
# 'make suntools'	installs emacs as a suntool.  NOTE: This has not
#			been tested on recent Sun releases.
#
# NOTE: The definition of RANLIB and SUBLIBMOVE here will be overridden by
# the definitions passed down by the main Makefile.  If you want to change
# them, you should do so in src/Makefile.

FONTS	= serif.r8.11
FONTMOVE = cp
FONTDIR	= /usr/lib/fonts/fixedwidthfonts

#OBJS		= TrmSun.o
RANLIB		= ranlib $@
MACHSPECLIBA	= libsun.a
SUBLIBMOVE	= rm -f ../$(MACHSPECLIBA) ; ln $(MACHSPECLIBA) ..
LEXPENDABLE	= *.[oa]

move:	$(MACHSPECLIBA)
	$(SUBLIBMOVE)
$(MACHSPECLIBA):   $(OBJS)
	ar r $@ $(OBJS)
	$(RANLIB)
clean:
	rm -f $(EXPENDABLE) $(LEXPENDABLE)
cleanall:   clean


###

install:    installfont	/dev/kbdzs

# install special emacs font(s)
#
installfont:
	@echo "Installing fonts into $(FONTDIR):"
	-@for i in $(FONTS) ; do echo -n "   $$i: "; \
	    if [ ! -f $(FONTDIR)/$$i ] ;\
		then $(FONTMOVE) $$i $(FONTDIR) && \
		     echo "installed "; \
		else echo "already installed"; fi;\
	 done

# install the special keyboard device for beeping
#
/dev/kbdzs:
	@echo "Installing keyboard beeping device:"
	/etc/mknod /dev/kbdzs c 12 2; chmod 666 /dev/kbdzs

# Auxiliary files for SunTools
# This procedure will install Emacs as a suntool.  It has not been tested
# under release 3.0 of sun unix.
# It will
#   1) copy the source files into DESTDIR (usually /usr/suntool/src)
#   2) edit the suntools source and makefile to teach it about emacstool
#   3) create new suntools
#   4) create new emacstool
#   5) move new suntools and emacstool into DESTDIR/.. (usually
#	/usr/suntool)

DESTDIR		= /usr/suntool/src
suntools:	
		cp $(DESTDIR)/Makefile    $(DESTDIR)/Makefile.old
		cp $(DESTDIR)/suntools.c  $(DESTDIR)/suntool.old
		cp $(DESTDIR)/toolmerge.c $(DESTDIR)/toolmerge.old
		cp emacstool.c            $(DESTDIR)
		cp emacstool.c		  $(DESTDIR)/emacstool.old
		cp unicorn.icon           $(DESTDIR)
		cp Make.suntools      	  $(DESTDIR)/Makefile
		edit.suntools
		(cd $(DESTDIR); make suntools)
		edit.emacstool
		(cd $(DESTDIR); make emacstool)
		cp $(DESTDIR)/emacstool.old $(DESTDIR)/emacstool.c
		rm $(DESTDIR)/emacstool.old
		$(MOVE) $(DESTDIR)/emacstool     $(DESTDIR)/..
		mv $(DESTDIR)/../suntools   $(DESTDIR)/../suntools.old
		$(MOVE) $(DESTDIR)/suntools      $(DESTDIR)/..
#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= emacstool.c ron.icon unicorn.icon serif.r8.11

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
