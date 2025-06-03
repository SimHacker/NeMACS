# databases/D.cmacs/Makefile
#
# Makefile for C library databases.
# 
# To add a database to the list so it will be installed by 'make install':
#	Add its name (without suffix) to DBS.
#	Add its script name (.sh suffix) to SCRIPTS.
#	Add dependencies for building it and its script to the list between
#	  the lines of dashes.
#
DATMOVE	    = ln
EBINDIR	    = /usr/local/lib/emacs
DBDIR	    = $(EBINDIR)/databases
BINDIR	    = /usr/local/bin
DBS	    = common bsd sysv unisoft
GROUPS	    = syscalls lib c-lang bsd-net

SETPATH	    = PATH=$(BINDIR):$(EBINDIR):$${PATH}
#DBBUILD    = $(SETPATH) dbcreate $@ ;sh $@.sh  # use this if you really want
#DBBUILD	    = $(SETPATH) dbbuild $@.sh	# but this is MUCH faster
DBBUILD	    = -if [ -f $@.sh ] ; then \
			$(SETPATH)	dbbuild $@.sh ; \
			else $(SETPATH) zcat $@.sh.Z | $(SETPATH) dbbuild ; fi

.SUFFIXES: .dat .sh
.sh.dat:
	$(SETPATH) dbbuild $*.sh
.dat.sh:
	dblist $* -p > $@
#----------------------------------------------------------------------
lib:
	$(DBBUILD)
syscalls:
	$(DBBUILD)
bsd-net:
	$(DBBUILD)
c-lang:
	$(DBBUILD)

#----------------------------------------------------------------------
all:	$(GROUPS)

install:  dbdir installdbs
installdbs: all
	for db in $(DBS)	;\
	   do (cd $(DBDIR); rm -f $${db}.dir $${db}.dat $${db}.pag ) ;\
	      $(DATMOVE) $${db}.???  $(DBDIR) ;\
	   done

dbdir:
	-if [ ! -d $(DBDIR) ] ;\
	    then mkdir $(DBDIR) ; else true; fi

LEXPENDABLE = *.sh.last*
clean:
	rm -f $(EXPENDABLE) $(LEXPENDABLE)
	for db in $(DBS)	;\
	   do rm -f $${db}.???	;\
	   done

cleanall: clean

#------------------------------------------------------------------------
# Compress all the scripts
#------------------------------------------------------------------------

compressfiles:
	for file in $(SCRIPTS) ; \
	do file=$${file}.sh \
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
	-@for file in $(SCRIPTS) ; \
	do file=$${file}.sh \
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
