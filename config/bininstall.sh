: "BININSTALL.sh    ask user questions about installing binary distribution"

# BININSTALL.sh		 Copyright (C) 1989  by  UniPress Software, Inc.

# THIS SCRIPT WILL INTERVIEW THE CUSTOMER INSTALLING A BINARY DISTRIBUTION
# OF EMACS AND WILL SET THE APPROPRIATE VALUES IN THE MAKEFILES.  THE
# CUSTOMER DECIDE WHAT DRIVERS TO LINK INTO THE EMACS IMAGE.

# find the local equivalent of more
#
for MORE in more page pg cat
    do	if sh -c "$MORE /dev/null" >/dev/null 2>&1
	    then break
	fi
    done

# show the binary installation INTRO BANNER
$MORE binintro.help

if [ `confirm.sh "Are you ready to continue?" TRUE` != TRUE ]
   then exit 0
fi

$MORE binintro2.help

# later add the facility to delete all the library files so that they don't
# take up space.
if [ `getline.sh "Do you want to REBUILD or QUIT ?" REBUILD` != REBUILD ]
   then exit 0
fi

echo ""

PSDRIVER=FALSE
if [ -d /usr/NeWS ]
    then  ASSIST=TRUE
	  until [ $ASSIST = FALSE ]
	  do
	    TEMP=$PSDRIVER
	    PSDRIVER=`confirm.sh "Include NeWS window driver?" $PSDRIVER`
	    if [ $PSDRIVER = HELP ]
		then $MORE psdriver.help
		     PSDRIVER=$TEMP
		else ASSIST=FALSE
	    fi
	  done
    else  PSDRIVER=FALSE	# NeWS isn't there
fi

X11DRIVER=FALSE
if [ -d /usr/include/X11 ]
    then  ASSIST=TRUE
	  until [ $ASSIST = FALSE ]
	  do
	    TEMP=$X11DRIVER
	    X11DRIVER=`confirm.sh "Include X11 window driver?" $X11DRIVER`
	    if [ $X11DRIVER = HELP ]
		then $MORE x11driver.help
		     X11DRIVER=$TEMP
		else ASSIST=FALSE
	    fi
	  done
    else X11DRIVER=FALSE	    # don't compile X10 support if Xlibs not there
fi

X10DRIVER=FALSE
if [ $X11DRIVER = FALSE -a -d /usr/include/X ]
    then  ASSIST=TRUE
	  until [ $ASSIST = FALSE ]
	  do
	    TEMP=$X10DRIVER
	    X10DRIVER=`confirm.sh "Include X10 window driver?" $X10DRIVER`
	    if [ $X10DRIVER = HELP ]
		then $MORE x10driver.help
		     X10DRIVER=$TEMP
		else ASSIST=FALSE
	    fi
	  done
    else X10DRIVER=FALSE	    # don't compile X11 support if Xlibs not there
fi

SUNDRIVER=FALSE
if [ -f /bin/sun ] && /bin/sun
    then  ASSIST=TRUE
	  until [ $ASSIST = FALSE ]
	  do
	    TEMP=$SUNDRIVER
	    SUNDRIVER=`confirm.sh "Include Sun window driver?" $SUNDRIVER`
	    if [ $SUNDRIVER = HELP ]
		then $MORE sundriver.help
		     SUNDRIVER=$TEMP
		else ASSIST=FALSE
	    fi
	  done
    else  SUNDRIVER=FALSE
fi

IRISDRIVER=FALSE
if [ $X11DRIVER = FALSE -a $X10DRIVER = FALSE -a $PSDRIVER = FALSE -a -f /usr/include/gl.h ]
    then  ASSIST=TRUE
	  until [ $ASSIST = FALSE ]
	  do
	    TEMP=$IRISDRIVER
	    IRISDRIVER=`confirm.sh "Include IRIS-GL window driver?" $IRISDRIVER`
	    if [ $IRISDRIVER = HELP ]
		then $MORE irisdriver.help
		     IRISDRIVER=$TEMP
		else ASSIST=FALSE
	    fi
	  done
    else  IRISDRIVER=FALSE
fi

# sorry this is so ugly....ajb 6-Sept-89
ADIR=`pwd`
BDIR=`dirname $ADIR`
CDIR=`dirname $BDIR`
DDIR=`dirname $CDIR`
BINDIR=$DDIR/bin
ASSIST=TRUE
until [ $ASSIST = FALSE ]
do
    TEMP=$BINDIR
    BINDIR=`getline.sh "Directory in which to install binaries?" $BINDIR`
    if [ $BINDIR = ? ]
	then $MORE bindir.help
	     BINDIR=$TEMP
	else ASSIST=FALSE
    fi
done

if [ `basename $BINDIR` = bin ]
	then LIBDIR=`dirname $BINDIR`/lib
	else LIBDIR=/usr/local/lib
fi
ASSIST=TRUE
until [ $ASSIST = FALSE ]
do
    TEMP=$LIBDIR
    LIBDIR=`getline.sh "Directory in which to install libraries?" $LIBDIR`
    if [ $LIBDIR = ? ]
	then $MORE libdir.help
	     LIBDIR=$TEMP
	else ASSIST=FALSE
    fi
done

EMACSNAME=emacs
ASSIST=TRUE
until [ $ASSIST = FALSE ] 
do
    TEMP=$EMACSNAME
    EMACSNAME=`getline.sh "Name of executable Emacs (within $BINDIR)?" $EMACSNAME`
    if [ $EMACSNAME = ? ]
	then $MORE emacsname.help
	     EMACSNAME=$TEMP
	else ASSIST=FALSE
    fi
done

OLDNAMES=FALSE
ASSIST=TRUE
until [ $ASSIST = FALSE ] 
do
    OLDNAMES=`getline.sh "Install Emacs backward-compatibility option?" FALSE`
    if [ $OLDNAMES = ? ]
	then $MORE oldnames.help
	     OLDNAMES=FALSE
	else ASSIST=FALSE
    fi
done

INSTALLMAN=TRUE
ASSIST=TRUE
until [ $ASSIST = FALSE ] 
do
    TEMP=$INSTALLMAN
    INSTALLMAN=`confirm.sh "Install Emacs man pages?" $INSTALLMAN`
    if [ $INSTALLMAN = HELP ]
	then $MORE installman.help
	     INSTALLMAN=$TEMP
	else ASSIST=FALSE
    fi
done

if [ x$INSTALLMAN = xTRUE ]
    then
	if [ -d /usr/man/man1 ];	then MANDIR=/usr/man/man1	;fi
	if [ -d /usr/man/u_man/man1 ];	then MANDIR=/usr/man/u_man/man1	;fi
	ASSIST=TRUE
	until [ $ASSIST = FALSE ] 
	do
	    TEMP=$MANDIR
	    MANDIR=`getline.sh "Directory in which to install man pages?" $MANDIR`
	    if [ $MANDIR = ? ]
		then $MORE mandir.help
		     MANDIR=$TEMP
		else ASSIST=FALSE
	    fi
	done
    else
	MANDIR=		    # disable installation of man pages
fi

echo ""
echo "  Now that you have answered all the questions, Emacs will be configured"
echo "  to use the drivers that you have chosen.  After the configuration is"
echo "  completed, there will be a short compilation and linking step."
echo "  Finally, the completed Emacs binary will be moved to the directory"
echo "  that you have chosen:" $BINDIR
echo ""
if [ `confirm.sh "Configure Emacs and continue installation?" TRUE` != TRUE ]
   then exit 0
fi

GENDRIVER.sh TRUE	# this is TRUE all the time
PSDRIVER.sh  $PSDRIVER
X11DRIVER.sh $X11DRIVER
X10DRIVER.sh $X10DRIVER
SUNDRIVER.sh $SUNDRIVER
IRISDRIVER.sh $IRISDRIVER
LIBDIR.sh $LIBDIR
OLDNAMES.sh $OLDNAMES

# figure out what to do about the Emacs name, oldname compatibility and
# manual pages.  Check on LIBDIR and BINDIR.

# a lot of stuff has to be figured out here.  Use make install to do the work
# don't try to do the work yourself.

if make  			#call make install with parameters
   then echo "MAKE: COMPLETED SUCESSFULLY"
	echo ""
	echo "Moving ./temacs ==>" $BINDIR"/"$EMACSNAME
	mv ./temacs $BINDIR/$EMACSNAME

   else echo "MAKE: UNSUCCESSFUL"
fi
