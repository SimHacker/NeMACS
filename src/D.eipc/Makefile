# D.eipc/Makefile	Emacs Inter-Process Communication
#
# 

RANLIB		= ranlib $@
SUBLIBMOVE	= rm -f ../$(EIPCLIBA) ; ln $(EIPCLIBA) ../$(EIPCLIBA)
EIPCLIBA	= libeipc.a
CFLAGS		= -O -I.. -I../D.unix #-R
CONFIG		= ../config.h ../defs.h
UTILS		=

COMMONO		= eipc.o
CLIENTO		= service.o
BSDO		= bsdClient.o bsdEmacs.o bsdTcpAddr.o bsdTcpListen.o
PIPEO		= pipeClient.o pipeEmacs.o
#MPXO		= mpxClient.o

LIBOBJS		= $(COMMONO) $(CLIENTO) $(BSDO) $(MPXO) $(PIPEO)


# for nameserver version, add these to LIBOBJS:
#		  eipcconnect.o eipcchan.o eipcserver.o

move:	$(EIPCLIBA)
	$(SUBLIBMOVE)

utils:	$(UTILS)

$(EIPCLIBA): $(LIBOBJS)
	-ar r $@ $(LIBOBJS)
	$(RANLIB)

# utilities
rawexample: rawexample.c	$(EIPCLIBA) eipc.h
	cc -o $@ $(CFLAGS) $@.c $(EIPCLIBA)


SYSDIR	= ../D.unix
EIPCH	= ../Chan.h eipc.h bsd.h pipe.h
SYSH	= $(SYSDIR)/SysTypes.h $(SYSDIR)/SysError.h $(SYSDIR)/SysSignal.h
EVENTH	= $(SYSDIR)/SysEvent.h ../event.h

######################################################################
# Emacs side and common modules
######################################################################

eipc.o:		eipc.c	$(CONFIG) $(EIPCH) $(SYSH)

# BSD protocols
bsdEmacs.o:	bsdEmacs.c	$(CONFIG) $(EIPCH) $(SYSH) $(EVENTH)
bsdTcpListen.o:	bsdTcpListen.c	$(CONFIG) $(EIPCH) $(SYSH)
bsdTcpAddr.o:	bsdTcpAddr.c	$(CONFIG) $(EIPCH) $(SYSH)

# Named pipe
pipeEmacs.o:	pipeEmacs.c	$(CONFIG) $(EIPCH) $(SYSH)


######################################################################
# Client side interfaces
######################################################################

# high-level common service layer
service.o:  service.c $(CONFIG)	$(EIPCH)

# low-level EIPC mechanisms
bsdClient.o:	bsdClient.c	$(CONFIG) $(EIPCH) bsd.h
mpxClient.o:	mpxClient.c	$(CONFIG) $(EIPCH)
pipeClient.o:	pipeClient.c	$(CONFIG) $(EIPCH)



# glenn skinner's internet version with session nameserver.  Not yet
# integrated with V2.20, but feel free to experiment.
eipcchan.o:	eipcchan.c  	$(CONFIG) $(EIPCH)
eipcconnect.o:	eipcconnect.c	$(CONFIG) $(EIPCH)
eipcserver.o:	eipcserver.c	$(CONFIG) $(EIPCH)
emacs-ipcd:	eipcserver.o $(EIPCLIBA)
	cc -o $@ eipcserver.o $(EIPCLIBA)


clean:
	rm -f $(UTILS) *.[oa] $(EXPENDABLE)
cleanall:   clean

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= eipc.c service.c bsdEmacs.c bsdTcpAddr.c bsdTcpListen.c \
    pipeClient.c pipeEmacs.c mpxClient.c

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
