# maclib/D.term/Makefile
#
MACMOVE	    = cp
EBINDIR	    = /usr/lib/emacs
MACDIR	    = $(EBINDIR)/maclib
#MACDIRTREE = /D.term
DESTDIR	    = $(MACDIR)$(MACDIRDTREE)
MACFILES    = nostandalone
SHELL	    = /bin/sh

noarg:
	@echo "No argument specified to make; doing nothing."

update: $(MACFILES)
	(cd $(DESTDIR); rm -f $?)
	$(MACMOVE) $? $(DESTDIR)
	touch update

nostandalone:
	@echo "Don't use this makefile directly -- use ../Makefile."
#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= *NeWS.ml altosIII.ml backdel.ml fortune.ml gvt.ml h19.ml \
	hp9837.ml i400.ml ibm5151.ml ibm6153.ml ip32.ml iris-ansi-net.ml \
	iris-ansi.ml masscomp.ml rwsiris.ml s4.ml seiko.ml sun.ml tand.ml \
	tws.ml uw.ml v200.ml vt100.ml vt200.ml vterm.ml wsiris.ml wyse.ml \
	wyse75.ml xenix-ansi.ml xonxoff.ml xterm.ml xterms.ml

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

