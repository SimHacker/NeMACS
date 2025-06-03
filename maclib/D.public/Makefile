# maclib/D.public/Makefile
#
MACMOVE	    = cp
EBINDIR	    = /usr/local/lib/emacs
MACDIR	    = $(EBINDIR)/maclib
#MACDIRTREE  = /D.public
DESTDIR	    = $(MACDIR)$(MACDIRTREE)
MACFILES    = nostandalone
SHELL	    = /bin/sh

noarg:
	@echo "No argument supplied to make; doing nothing."

update: $(MACFILES)
	(cd $(DESTDIR); rm -f $?)
	$(MACMOVE) $? $(DESTDIR)
	touch update

nostandalone:
	@echo "Don't use this makefile directly -- use ../Makefile."
#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= actadamode.ml ada-comments.ml ada.ml adamode.ml ask.ml aton.ml \
	bandy.ml brl.ml cryptic.ml dabbrevs.ml don.ml freq.ml look-for.ml \
	newman.ml picture.ml pooh.ml rehmi.ml rot13.ml rutgers.ml surprise.ml \
	trw-occur.ml trw-spell.ml vi-tags.ml vi-tags.raw.ml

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

