# ps/Makefile   PS library installation makefile
#
# make install	    installs all PS files from this directory and its
#		    subdirectories
#
# make clean	    removes all expendable files
# make cleanall	    removes all expendable files and does unupdate
# make unupdate	    removes update timestamp files so that the next make
# 		    install will install all the files
# 
# comment out PSDIRTREE for flat ps directory
# uncomment PSDIRTREE for hierarchical ps directory structure
# You might think this installation procedure is unnecessarily complex.
# If you do, don't use it - use find instead.
#
# PSFILES names the files that will be installed from the ps directory and
# each of its subdirectories.
#
EBINDIR	    = /usr/local/lib/emacs
PSDIR	    = $(EBINDIR)/ps
#PSDIRTREE  = /$$j
PSDIRS	    = . D.uns D.demo
PSMOVE	    = cp
#PSFILES    = nostandalone
PSFILES     =	*.ps README
SHELL	    = /bin/sh
ADDONS	    =

######################################################################
# PS library installation
#
install: updateall


# the "dummy" avoids shell syntax error in case PSDIRS is null
#
updateall:
	@-for j in $(PSDIRS) dummy				    ;\
	    do if [ -d $$j ]					    ;\
		then (cd $$j					    ;\
		    if [ ! -d $(PSDIR)$(PSDIRTREE) ]		    ;\
			then mkdir $(PSDIR)$(PSDIRTREE)	    ;\
			else true;fi				    ;\
		    echo "Installing libraries from $$j"	    ;\
		    make $(MFLAGS) update			    \
			"PSDIR=$(PSDIR)$(PSDIRTREE)"		    \
			"PSMOVE=$(PSMOVE)" 			    \
		); fi						    ;\
	    done

#######################################################################
# update is only intended to be called from the inner (recursive) make.
# use updateall instead.
#
update: $(PSFILES)
	-(cd $(PSDIR); rm -f $? *.mo)
	-$(PSMOVE) $? $(PSDIR)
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
	-for i in $(PSDIRS) ; do \
	    (cd $$i; rm -f $(LEXPENDABLE) $(EXPENDABLE)) ; done
cleanall: clean unupdate

# This installation always installs ALL the files
#install:
#	find `pwd` -name '*.ml' -print |\
#	$(PSMOVE) `cat`  $(PSDIR)

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES=	*.ps
BINDIR=/usr/local/bin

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



