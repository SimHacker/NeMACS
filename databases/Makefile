# databases/Makefile
#
# Makefile for Emacs database files.  This makefile is invoked by the main
# makefile via the installdb action.  'make installhl' must have already
# been done to install the helper utilities dbbuild and dblist before this
# makefile can be used.
#
# DBS 	   lists the names of the databases to be installed, without suffixes.
# AUXFILES lists the names of the auxiliary text files used by various
# 	   MLisp packages.
# ADDONS   lists the names of addon directories, without the D. prefix.
# 	   If the directory doesn't exist, it is ignored.
#
# To add a database to the list so it will be installed by 'make install':
#	Add its name (without suffix) to DBS.
#	Add dependencies for building it and its script to the list between
#	  the lines of dashes.
#
DATMOVE	    = cp
EBINDIR	    = /usr/local/lib/emacs
DBDIR	    = $(EBINDIR)/databases
BINDIR	    = /usr/local/bin
DBS	    = info quickinfo troff termcap printcap postscript
AUXFILES    = emacs.startup emacs.news emacs.tutorial
ADDONS	    = cmacs ada forth

SETPATH	    = PATH=$(BINDIR):$(EBINDIR):$${PATH}
#DBBUILD    = $(SETPATH) dbcreate $@ ;sh $@.sh  # use this if you really want
#DBBUILD	    = $(SETPATH) dbbuild $@.sh	# but this is MUCH faster
DBBUILD	    = -if [ -f $@.sh ] ; then \
			$(SETPATH) dbbuild $@.sh ; \
			else $(SETPATH) zcat $@.sh.Z | $(SETPATH) dbbuild ; fi
SHELL	    = /bin/sh

#----------------------------------------------------------------------
info:
	rm -f info.???
	$(DBBUILD)
	-if [ -f demo.sh ] 				;\
	    then echo "Adding demo nodes to info" 	;\
	    	 $(SETPATH) dbbuild demo.sh 		;\
	    else if [ -f demo.sh.Z ] 			;\
		    then echo "Adding demo nodes to info" ;\
		    $(SETPATH) zcat demo.sh | $(SETPATH) dbbuild 	;\
		 fi 					;\
	fi
	-if [ -f menu.sh ] 				;\
	    then echo "Adding menu nodes to info" 	;\
	    	 $(SETPATH) dbbuild menu.sh 		;\
	    else if [ -f menu.sh.Z ] 			;\
		    then echo "Adding menu nodes to info" ;\
		    $(SETPATH) zcat menu.sh | $(SETPATH) dbbuild 	;\
		 fi 					;\
	fi
	chmod -w info.???
quickinfo:
	$(DBBUILD)
troff:
	$(DBBUILD)
termcap:
	$(DBBUILD)
printcap:
	$(DBBUILD)
postscript:
	$(DBBUILD)

#----------------------------------------------------------------------
all:	$(DBS)

install:  dbdir installdbs installaux addons

# the "dummy" avoids shell syntax error in case ADDONS is null
addons:
	@-for j in dummy $(ADDONS)				    ;\
	    do	if [ -d D.$$j ]					    ;\
		    then (cd D.$$j				    ;\
			 echo "Installing addon $$j in $(DBDIR) "   ;\
			 make $(MFLAGS) install \
			     DBDIR=$(DBDIR) EBINDIR=$(EBINDIR) \
			     BINDIR=$(BINDIR) DATMOVE=$(DATMOVE) )  ;\
		    else true;fi				    ;\
	    done

# the dummy avoids shell syntax error if DBS is null
installdbs: $(DBS)
	@-for db in dummy $(DBS)				    ;\
	   do if [ -f $${db}.dat ]				    ;\
		then echo "Installing $${db} in $(DBDIR)"	    ;\
		     (cd $(DBDIR); rm -f $${db}.dir $${db}.dat $${db}.pag ) ;\
		     $(DATMOVE) $${db}.???  $(DBDIR)		    ;\
		else true; fi					    ;\
	   done

installaux:  $(AUXFILES)
	(cd $(DBDIR); rm -f $(AUXFILES))
	$(DATMOVE) $(AUXFILES) $(DBDIR)

dbdir:
	@-if [ ! -d $(DBDIR) ]					    ;\
	    then echo "Creating $(DBDIR)"			    ;\
		 mkdir $(DBDIR) ; else true; fi

emacs.news:   ../doc/RelNotes.txt
	if [ -d ../doc ] ; then \
	(echo "This file is a copy of the Emacs Release Notes, which are";\
	 echo "available in printed form; see the directory doc/D.relnotes.";\
	 echo; cat ../doc/RelNotes.txt) > emacs.news ;\
	fi
../doc/RelNotes.txt:
	if [ -d ../doc ] ; then \
	    cd ../doc; make RelNotes.txt ;\
	fi

LEXPENDABLE = info.sh.last*
clean:
	rm -f $(EXPENDABLE) $(LEXPENDABLE)
	for db in $(DBS)	;\
	   do rm -f $${db}.???	;\
	   done

cleanall:  clean
	@-for i in $(ADDONS)					    ;\
	   do if [ -d D.$$i ]					    ;\
		then echo "Cleaning D.$$i"			    ;\
		  (cd D.$$i; make $(MFLAGS) "EXPENDABLE=$(EXPENDABLE)" clean) ;\
		else true; fi					    ;\
	   done
#------------------------------------------------------------------------
# Compress / Uncompress the database files.
#------------------------------------------------------------------------

SOURCEFILES = *.sh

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
