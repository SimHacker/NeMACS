# doc/Makefile	    makefile for installing maintainer's documentation

DOCFILES    = README BUGS* Notes.* Installation hints \
	      mlisp-std RelNotes.txt source-std version \
	      termdriver.tek termdriver.nr \
	      dump-emacs source-changes symptoms
SUBDIRS	    = D.relnotes D.unix.fixes D.install

# The following are explicitly overridden by the main makefile in src.
#
DOCMOVE	    = cp
EBINDIR	    = /usr/local/lib/emacs
DOCDIR	    = $(EBINDIR)/doc

# generate the release notes
#
RelNotes.txt:
	(cd D.relnotes; make RelNotes.txt; ln RelNotes.txt ../$@)

# Install Emacs maintainer's doc.  This naively installs ALL the doc
# files, even if none of them have changed.
#
install:    RelNotes.txt
	@-if [ ! -d $(DOCDIR) ]				;\
	    then echo "Creating $(DOCDIR)"		;\
		 mkdir $(DOCDIR)			;\
	    else true;fi
	@-(cd $(DOCDIR); rm -f $(DOCFILES))
	@-$(DOCMOVE) $(DOCFILES) $(DOCDIR)
	@echo "Installed files in $(DOCDIR)

unupdate:
	rm -f update

# cleanup
EXPENDABLE = a.out *.[oa] *.BAK *.CKP *.mo
clean:
	rm -f $(EXPENDABLE)

cleansubdirs:  clean
	@-for i in $(SUBDIRS)						;\
	    do echo "Cleaning $$i"					;\
	    (cd $$i; make $(MFLAGS) clean "EXPENDABLE=$(EXPENDABLE)")	;\
	done

cleanall:   clean   cleansubdirs

#------------------------------------------------------------------------
# Compress / Uncompress the doc files.
#------------------------------------------------------------------------

SOURCEFILES=RelNotes.txt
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

# Now compress subsequent directories.
compressdir:
	for i in * ;\
	do \
	if [ -d $$i ] ; then \
		echo "compressing $$i" ; \
		(cd $$i; make compressfiles) ; \
	fi ; \
	done

uncompressdir:
	for i in * ; \
	do \
	if [ -d $$i ] ; then \
		echo "un-compressing $$i" ; \
		(cd $$i; make uncompressfiles) ; \
	fi ; \
	done
