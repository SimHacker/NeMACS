# man/db/Makefile   Emacs manual databases Makefile
#
# CAUTION:  make clean removes the database files (*.{dat,dir,pag}).
# Be sure that you have fresh .sh files before doing so.
#
BKPDIR	=   /slow/usr/BACKUP
BINDIR	=   /usr/local/bin
EBINDIR	=   /usr/local/lib/emacs
SETPATH	=   PATH=$(BINDIR):$(EBINDIR):$${PATH}

SCRIPTS	=   function.sh variable.sh library.sh
DBS	=   function variable library

whoops:
	@echo "You must give make a dependency argument."

scripts:
	@-for file in $(DBS)				;\
	    do if [ -f $${file}.dat -a -f $${file}.pag   \
		    -a -f $${file}.dir ]		;\
		then 					 \
		echo "Creating Script \"$${file}.sh.Z\"";\
		( $(SETPATH) ;  dblist $${file} -p 	 \
		  | compress -c 			 \
		  > $${file}.sh.Z	; )		;\
		else 					 \
		echo -n "** \"$${file}\" not found "	;\
		echo  "(or not all the parts, anyway)"	;\
		( ls -1 $${file}.dat $${file}.pag	 \
		  $${file}.dir )			;\
		fi					;\
	    done

dbs:
	@-for file in $(DBS)				;\
	    do if [ -f $${file}.sh ]			;\
		then 					 \
		echo "Building Database \"$${file}\""	;\
		( $(SETPATH) ; dbcreate $${file}	;\
		  dbbuild $${file}.sh ; )		;\
		elif [ -f $${file}.sh.Z ]		;\
		then 					 \
		echo "Building Database \"$${file}\" (Z)";\
		( $(SETPATH) 				;\
		  dbcreate $${file}			;\
		  compress -dc < $${file}.sh.Z |	 \
		  dbbuild ; )				;\
		else true ; fi				;\
	    done

clean:
	rm -f *.BAK *.CKP *.dat *.pag *.dir $(EXPENDABLE)

cleanall:   clean

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= $(SCRIPTS)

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
