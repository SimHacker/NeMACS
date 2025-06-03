# D.helpers/D.cdecl/Makefile		@(#)makefile 2.2 1/20/88
#
# Parent makefiles invoke this one at various times with the following
# arguments:
# 
#   install
#   build
#   clean
#   cleanall
#
# the following can be added to CFLAGS for various things
#
# add -DNOVOID         If your compiler can not handle the void keyword.
# add -DBSD            For BSD4.[23] UNIX Systems. [NOT FOR EMACS]
# add -DDOS            For MS-DOS/PC-DOS Systems, Micro-Soft C 4.0, Turbo C
#                              Use the ANSI option.
# add -DNOGETOPT       If your library doesn't have getopt().
#                              Another routine will be used in its place.
# add -DNOVARARGS      If you have neither <stdarg.h> (ANSI C) or
#                              <varargs.h> (pre-ANSI C).
#                              Another method will be compiled instead.
# add -Ddodebug                To compile in debugging trace statements.
# add -Ddoyydebug      To compile in yacc trace statements.

#----------------------------------------------------------------------
# between dashed lines modified for Emacs
#
# The following can be passed from a parent makefile
#
# The CFLAGSXXX macros are passed down from the D.helpers Makefile.
#
CFLAGS=	$(CFLAGSALL) $(CFLAGSOPT) $(CFLAGSINC)  #$(CFLAGSPURE) 

BINMOVE = cp
BINDIR	= /usr/local/bin
EBINDIR	= /usr/local/lib/emacs

build:	c++decl
cleanall: clean
clean:
	rm -f cdgram.c cdlex.c cdecl y.output c++decl

install: c++decl
	(cd $(EBINDIR); rm -f cdecl c++decl)
	$(BINMOVE) cdecl $(EBINDIR)
	ln $(EBINDIR)/cdecl $(EBINDIR)/c++decl

#----------------------------------------------------------------------

CC= cc
ALLFILES= makefile cdgram.y cdlex.l cdecl.c cdecl.1 testset testset++

cdecl: c++decl test

c++decl: cdgram.c cdlex.c cdecl.c
	$(CC) $(CFLAGS) -o cdecl cdecl.c
	-ln cdecl c++decl

cdlex.c: cdlex.l
	lex cdlex.l && mv lex.yy.c cdlex.c

cdgram.c: cdgram.c
	yacc cdgram.y && mv y.tab.c cdgram.c

test:
	./cdecl < testset
	./c++decl < testset++

clobber: clean
	rm -f $(EBINDIR)/cdecl $(EBINDIR)/c++decl

cdecl.cpio: $(ALLFILES)
	ls $(ALLFILES) | cpio -ocv > cdecl.cpio

cdecl.shar: $(ALLFILES)
	shar $(ALLFILES) > cdecl.shar
