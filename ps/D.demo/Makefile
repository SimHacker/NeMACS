# ps/D.demo/Makefile
#
# Most of the parameter macros defined below are overridden by arguments
# passed by ps/makefile.
#
PSMOVE	    = cp
EBINDIR	    = /usr/lib/emacs
PSDIR	    = $(EBINDIR)/ps
DESTDIR	    = $(PSDIR)$(PSDIRTREE)
PSFILES    = text panel tests graph # *.ps
SHELL	    = /bin/sh

noarg:
	@echo "No argument specified to make; doing nothing."

update: $(PSFILES)
	(cd $(DESTDIR); rm -f $?)
	$(PSMOVE) $? $(DESTDIR)
	touch update

nostandalone:
	@echo "Don't use this makefile directly -- use ../Makefile."

EXPENDABLE = *.BAK *.CKP core a.out OUT
cleanall: clean
clean:
	rm -f $(EXPENDABLE)

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= $(PSFILES)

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

