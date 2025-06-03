#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= compress.tar maketd.shar split.shar which.c whoami.c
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


