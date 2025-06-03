# man/Makefile		makefile for manuals
#
# make print	    prints the man pages describing Emacs and its utilities.
#		    Be sure to set TROFF appropriately for your system first.
# 		    As shipped, this uses 'ptroff', which works on standard
# 		    TransScript installations, such as are found on Suns with
# 		    LaserWriters.
#
# make install	    installs man pages in the system man page directory
#		    (/usr/man/man1, /usr/man/u_man/man1, etc.)  This is
# 		    invoked by the main src/Makefile.  You should invoke 'make
# 		    installman' from that directory rather than doing it here.

# change TROFF appropriately for your system
#
TROFF	    = ptroff

# MANMOVE and MANDIR are explicitly overridden by src/Makefile; change them
# there rather than here.
MANMOVE	    = cp
MANDIR	    = /usr/man/man1

MANPAGES    = collectmail.1 dbadd.1 dbbuild.1 dbcreate.1 dblist.1 \
	      dbprint.1 emacs.1 emacsedit.1 indent.1 loadst.1 mergemail.1
MANPAGEHEADER = tmac/manpage

######################################################################
# Install Emacs and utilities man pages
#
install: update
update: $(MANPAGES)
	(cd $(MANDIR); rm -f $?)
	$(MANMOVE) $? $(MANDIR)
	touch $@
unupdate:
	rm -f update

######################################################################
# Print Emacs and utilities man pages
#
print:
	$(TROFF) -man $(MANPAGEHEADER) $(MANPAGES)

######################################################################
# Utilities for generating manuals from source.
# Perhaps this should check that $man is defined, since dbstream, fe, and
# other things assume that it is.
#
utils:
	cd src.util; make utils


######################################################################
# cleanup
#
EXPENDABLE  = *.[oa] a.out core *.mo *.BAK *.CKP

clean:
	rm -f $(EXPENDABLE)

SUBDIRS = D.refman D.usersguide src.util D.cmacs D.viplus D.ada
cleanall:  clean
	@-for i in $(SUBDIRS) ; do \
	    if [ -d $$i ] ; then \
		(cd $$i; make $(MFLAGS) "EXPENDABLE=$(EXPENDABLE)" clean) \
	    ; else true; fi ; done

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= $(MANPAGES)
BINDIR= /usr/local/bin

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


