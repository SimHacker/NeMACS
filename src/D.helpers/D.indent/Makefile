# src/D.helpers/D.indent/Makefile   makefile for indent utility
#
#		Copyright(c) 1985	Unipress Software, Inc.
#
EBINDIR		= /usr/local/lib/emacs
MOVE		= cp
LIBS		= ../../libpost.a
OBJS		= indent.o io.o lexi.o parse.o pr_comment.o

# The CFLAGSXXX macros are passed down from the D.helpers Makefile.
# CFLAGSALL, CFLAGSOPT, and CFLAGSINC here are for use only when compiling in
# this directory; normally, they are overridden by D.helpers/Makefile.
CFLAGSALL = 
CFLAGSOPT =
CFLAGSINC = -I../.. -I.

CFLAGS		= $(CFLAGSALL) $(CFLAGSOPT) $(CFLAGSINC)    # $(CFLAGSPURE)
CFLAGSMINUSO	= $(CFLAGSALL) $(CFLAGSINC)		    # $(CFLAGSPURE)
CFLAGSIMPURE	= $(CFLAGSALL) $(CFLAGSINC) $(CFLAGSOPT)

indent: 	$(OBJS)
	$(CC) $(LDFLAGS) $(CFLAGS) -o indent $(OBJS) $(LIBS)

indent.o: indent.c
	$(CC) $(CFLAGSMINUSO) -c indent.c  #breaks some optimizers
lexi.o: lexi.c
	$(CC) $(CFLAGSIMPURE) -c lexi.c   #writes into initialized array
io.o: io.c
parse.o: parse.c
pr_comment.o: pr_comment.c
$(OBJS): indent_globs.h indent_codes.h

install:
	$(MOVE) indent $(EBINDIR)

cleanall:  clean
clean:
	rm -f *.[oa] indent $(EXPENDABLE)

indent.spl: indent.1
	tbl indent.1 | nroff -man -Ttn300 | grep -v '^\.' >indent.spl

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= *.[ch]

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
