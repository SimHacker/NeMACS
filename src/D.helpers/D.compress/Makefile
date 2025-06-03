# Makefile for compress

# The CFLAGSXXX macros are passed down from the D.helpers Makefile.
#
CFLAGS= $(CFLAGSALL) $(CFLAGSOPT) $(CFLAGSINC) # $(CFLAGSPURE)

DESTDIR=
LIBS=
MAKE=	make
BINDIR=$(BINDIR) # /usr/local/bin
EBINDIR=$(EBINDIR) # /usr/local/lib/emacs
CC=	cc
CFLAGS=	-I../..

build:	all

all :	compress atob btoa

compress : compress.c USERMEM
	$(CC) $(CFLAGS) -DUSERMEM=`cat USERMEM` -o compress compress.c

# USERMEM may have to be set by hand.  It should contain the amount of
# available user memory in bytes.  See the README file for more info.

USERMEM:
	sh usermem > USERMEM

atob:	atob.c
	$(CC) $(COMFLAGS) -o atob atob.c

btoa:	btoa.c
	$(CC) $(COMFLAGS) -o btoa btoa.c

install: compress atob btoa zmore zcmp zdiff compressdir uncompressdir tarmail untarmail
	cp compress $(EBINDIR)
	rm -f $(EBINDIR)/uncompress $(EBINDIR)/zcat
	ln $(EBINDIR)/compress $(EBINDIR)/uncompress
	ln $(EBINDIR)/compress $(EBINDIR)/zcat
	cp zmore zcmp zdiff compressdir uncompressdir $(EBINDIR)
	cp atob btoa tarmail untarmail $(EBINDIR)

cleanall: clean
clean:
	rm -f compress atob btoa *.o #USERMEM

#----------------------------------------------------------------------
#
#

compressfiles:
	@echo 'You really do not want to compress the uncompress sources...'

uncompressfiles:
	@echo 'Already uncompressed'
