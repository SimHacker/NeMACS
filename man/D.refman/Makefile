# Makefile for Emacs reference manual
#
# See the print script in the distribution root directory for an easy way to
# print any or all of the Emacs manuals.
# 
# make print	prints the Reference Manual and its index.  Be sure to set
#		TROFF to the correct version of troff that you use locally,
#		or let it be overridden by the correct definition from the
# 		print script.
#

#----------------------------------------------------------------------
# You may change the following macros to suit your needs.
#   TROFF	the program to use for troff(1)
#   TRFLAGS	the flags to give to troff (must include -ms)
# 
# You may comment out any of the following macros to omit entire sections
# of the manual.  To change the order in which the sections appear, change
# the ALLFILES macro.
#
#   TITLEPAGE	manual title page, copyright, etc.
#   FUNCFILES	function descriptions
#   VARFILES	variable descriptions
#   LIBFILES	library descriptions
#   EPILOGUE	user comment reply card, etc.
#   
# You probably won't have to change the following unless you are revising the
# manual or using a custom set of troff macros:
#
#   LTMAC	the directory (relative to this one) in which to find troff
#		macro libraries
#   BIN		the directory (relative to this one) in which to find
#		executable utilities used in generating the manual
#   TRCOMLIBS	lists troff macro libraries used by all sections of the manual
#   
#----------------------------------------------------------------------

TROFF		= ptroff
TRFLAGS		= -ms

# To omit a section, comment out its macro here.
#

TITLEPAGE	= Titlepage.nr
#INTROFILES	= intro.defs		intro.nr	blank.nr
FUNCFILES	= function.defs		function.nr	blank.nr
VARFILES	= variable.defs		variable.nr	blank.nr
#LIBFILES	= library.defs		library.nr	blank.nr
EPILOGUE	= epilogue.nr

ALLFILES	= $(TITLEPAGE) $(INTROFILES) $(FUNCFILES) $(VARFILES) $(LIBFILES) $(EPILOGUE)

#----------------------------------------------------------------------
#   the following are things you probably won't change
#----------------------------------------------------------------------

TRCOMLIBS	= ../tmac/tmac.unipress tmac.refman

CONDFILTER	= awk -f refcond.awk
TFILTER		= grep -v '^[ 	]*$$'
MANBIN		= ../bin
DBDIR		= ./db
SHELL		= /bin/sh

# CHKFILES are checked by 'make check', using the checknr flags given by CHKMACS
# 
CHKFILES	= checkdummy.nr $(ALLFILES)
CHKMACS	    	= -a.LS.LE -a.SC.SE

#   the following are removed by make clean
#   
EXPENDABLE	= *.BAK *.CKP
TRTMPS		= function.nr variable.nr library.nr test.nr
LEXPENDABLE	= *.tmpl $(TRTMPS) TMPitoc.raw index.nr

#----------------------------------------------------------------------

# Keys in the list that have no database entry are listed in Undoc.<dbname>
.SUFFIXES:
.SUFFIXES: .tmpl .nr
DBSTREAM	= PATH=$(MANBIN):$$PATH $(MANBIN)/dbstream
.tmpl.nr:
	$(DBSTREAM) $(DBDIR)/$* $*.tmpl 2>Undoc.$* < K.$* | $(CONDFILTER) > $@
#----------------------------------------------------------------------

print: utils prefman pindex

prefman: $(ALLFILES)
	$(TROFF) $(TRFLAGS) $(TRCOMLIBS) $(ALLFILES) 2> TMPitoc.raw 

TMPitoc.raw:  $(ALLFILES)
	troff -t $(TRFLAGS) $(TRCOMLIBS) $(ALLFILES) 2> TMPitoc.raw >/dev/null

index.nr: TMPitoc.raw
	$(MANBIN)/doindex TMPitoc.raw >index.nr

pindex: index.nr
	$(TROFF) $(TRFLAGS) $(TRCOMLIBS) index.nr 

format: utils $(ALLFILES)

#----------------------------------------------------------------------
FUNCDB	= $(DBDIR)/function.dat
VARDB	= $(DBDIR)/variable.dat
LIBDB	= $(DBDIR)/library.dat

$(FUNCDB) $(VARDB) $(LIBDB):
	cd $(DBDIR); make dbs

#----------------------------------------------------------------------
function.nr:	function.tmpl K.function $(FUNCDB)
function.tmpl:	T.function reftmpl.m4
	m4 reftmpl.m4 T.function | $(TFILTER) > function.tmpl
variable.nr:	variable.tmpl K.variable $(VARDB)
variable.tmpl:	T.variable reftmpl.m4
	m4 reftmpl.m4 T.variable | $(TFILTER) > variable.tmpl
library.nr:	library.tmpl K.library $(LIBDB)
library.tmpl:	T.library reftmpl.m4
	m4 reftmpl.m4 T.library | $(TFILTER) > library.tmpl


#----------------------------------------------------------------------
# maintainence
#----------------------------------------------------------------------

# 'make test' swaps the real key-list files with the ones in D.test, which
# contain only a few keys.  This is for generating a short manual to test the
# manual generation procedure.
#
test:
	mkdir tmp
	mv K.* tmp
	mv D.test/K.* .
	mv tmp/K.* D.test
	rmdir tmp
check:
	checknr $(CHKMACS) $(CHKFILES)
clean:
	rm -f  $(LEXPENDABLE) $(EXPENDABLE)
	cd db; make clean
utils:
	cd ../src.util; make
#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= $(ALLFILES)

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
