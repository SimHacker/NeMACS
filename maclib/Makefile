# maclib/Makefile   MLisp library installation makefile
#
# make install	    installs all MLisp files from this directory and its
#		    subdirectories
#
# make clean	    removes all expendable files
# make cleanall	    removes all expendable files and does unupdate
# make unupdate	    removes update timestamp files so that the next make
# 		    install will install all the files
# 
# comment out MACDIRTREE for flat maclib directory
# uncomment MACDIRTREE for hierarchical maclib directory structure
# You might think this installation procedure is unnecessarily complex.
# If you do, don't use it - use find instead.
#
BINDIR	    =/usr/local/bin
EBINDIR	    = /usr/local/lib/emacs
MACDIR	    = $(EBINDIR)/maclib
#MACDIRTREE  = /$$j
MACDIRS	    = . D.emulate D.public D.term D.uns D.prs
MACMOVE	    = cp
MACFILES    = nostandalone
SHELL	    = /bin/sh
ADDONS	    =
SOURCEFILES = *.ml

######################################################################
# MLisp library installation
#

install: updateall

# the "dummy" avoids shell syntax error in case MACDIRS is null
#
updateall:
	@-for j in $(MACDIRS) dummy				    ;\
	    do if [ -d $$j ]					    ;\
		then (cd $$j					    ;\
		    if [ ! -d $(MACDIR)$(MACDIRTREE) ]		    ;\
			then mkdir $(MACDIR)$(MACDIRTREE)	    ;\
			else true;fi				    ;\
		    echo "Installing libraries from $$j"	    ;\
		    make $(MFLAGS) update			    \
			"MACDIR=$(MACDIR)$(MACDIRTREE)"		    \
			"MACMOVE=$(MACMOVE)" "MACFILES=`echo *.ml`" \
		); fi						    ;\
	    done

#######################################################################
# update is only intended to be called from the inner (recursive) make.
# use updateall instead.
#
update: $(MACFILES)
	-(cd $(MACDIR); rm -f $? *.mo)
	-$(MACMOVE) $? $(MACDIR)
	-touch update
unupdate:
	rm -f `find . -name update -print`

nostandalone:
	@echo "Use 'make updateall' instead of 'make update' directly."

######################################################################
# cleanup
#
#LEXPENDABLE = *.mo	# this is included in EXPENDABLE at the moment
clean:
	-for i in $(MACDIRS) ; do \
	    if [ -d $$i ]; then \
	       (cd $$i; rm -f $(LEXPENDABLE) $(EXPENDABLE)) ;\
	    fi ;\
	done
cleanall: clean unupdate

# This installation always installs ALL the files
#install:
#	find `pwd` -name '*.ml' -print |\
#	$(MACMOVE) `cat`  $(MACDIR)

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------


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



