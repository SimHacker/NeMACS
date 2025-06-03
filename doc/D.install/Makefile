# doc/D.install/Makefile    Emacs Installation Guide

DOCNAME		= InstallGuide
TROFF	    	= ptroff

TRLIBS	    	= ../../man/tmac/tmac.unipress
MANBIN	    	= ../../man/bin

#--- Below this line is the same for all documents
# 
# See the print script in the distribution root directory for an easy way to
# print any or all of the Emacs documents.
#
# make print	Prints a copy of the User's Guide, index, and table of
#		contents.
#
# make pdoc	Prints a copy of the User's Guide with no index or table of
#		contents.

TRFLAGS	    	= -ms

NRSRC	    	= $(DOCNAME).nr
ASCII	    	= $(DOCNAME).txt
PS	    	= $(DOCNAME).ps

SHELL		= /bin/sh

print: 		pdoc ptoc pindex

pdoc:		$(NRSRC)
	tbl $(TRLIBS) $(NRSRC) | $(TROFF) $(TRFLAGS) 2> TMPitoc.raw

ps:
	rm -f $(PS) toc.ps index.ps
	@make $(PS) toc.ps index.ps

$(PS): $(NRSRC)
	tbl $(TRLIBS) $(NRSRC) | $(TROFF) -t $(TRFLAGS) 2>TMPitoc.raw >$@

STRIPBLANKLINES = tr -s '\012' '\012'
$(ASCII): $(NRSRC)
	tbl $(TRLIBS) $(NRSRC) | nroff $(TRFLAGS) 2> /dev/null |\
	     ul -tdumb | $(STRIPBLANKLINES) > $@

#----------------------------------------------------------------------------
# index and table of contents
#----------------------------------------------------------------------------

TMPitoc.raw:	$(NRSRC)
	tbl $(TRLIBS) $(NRSRC) | $(TROFF) -t $(TRFLAGS) 2> $@ >/dev/null

pindex:		TMPindex.nr
	$(TROFF) $(TRFLAGS) $(TRLIBS) TMPindex.nr

ptoc:		TMPtoc.nr
	$(TROFF) $(TRFLAGS) $(TRLIBS) TMPtoc.nr

toc.ps:	 	TMPtoc.nr
	$(TROFF) -t $(TRFLAGS) TMPtoc.nr >$@ 2>/dev/null
index.ps: 	TMPindex.nr
	$(TROFF) -t $(TRFLAGS) TMPindex.nr >$@ 2>/dev/null

TMPtoc.nr:	TMPitoc.raw
	$(MANBIN)/dotoc TMPitoc.raw >$@

TMPindex.nr:	TMPitoc.raw
	$(MANBIN)/doindex TMPitoc.raw >$@

#----------------------------------------------------------------------
# checking and cleanup
#----------------------------------------------------------------------

check:
	$(MANBIN)/check $(TRLIBS) $(NRSRC)

EXPENDABLE  = *.mo *.[oa] *.CKP *.BAK .emacs_[0-9]* a.out core
LEXPENDABLE =  $(ASCII) $(PS) TMP*

clean:
	rm -f $(EXPENDABLE) $(LEXPENDABLE)
	compress $(DOCNAME).sh

cleanall: clean

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= $(NRSRC)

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
