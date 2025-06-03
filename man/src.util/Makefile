# man/src.util/Makefile	    manual generation utilities
#
# These utilities are used to generate the reference manual.  This makefile is
# invoked by D.refman/Makefile to generate binaries of the utilities, which are
# kept in the man/bin directory.
#
# fill	is used to generate the reference manual -- see man/D.refman/Makefile.
#	It fills in a form template from fields in database entries to produce
# 	troff source code for a reference manual page.
#
# xmf	is an obsolete utility that was once used to generate the reference
# 	manual, but is no longer used.  It converted nroff output into a format
# 	that could be used on the Xerox 9700 to achieve multiple fonts on a
# 	line by overstriking the line.

BIN	 = ../bin
CFLAGS	 = -I../../src
FILL	 = $(BIN)/fill
XMF	 = $(BIN)/xmf
BINUTILS = $(FILL) #$(XMF)

utils:	$(BINUTILS)
$(FILL):	fill.c
	cc $(CFLAGS) fill.c -o $@
$(XMF):	xmf.c
	cc $(CFLAGS) xmf.c -o $@
clean:
	rm -f $(UTILS) $(BINUTILS) $(EXPENDABLE)

compressfiles:
	
uncompressfiles:
	

