: "interview.sh	    build config parameters from user responses"

# Note: all the text to the help files are stored in the
# files in config/*.help.  As of 28-Dec-1988 these files are:
#			    smallscreen.help
#			    gendriver.help
#			    psdriver.help
#			    x10driver.help
#			    x11driver.help
#			    sundriver.help
#			    irisdriver.help
#			    bindir.help
#			    libdir.help
#			    binmove.help
#			    libmove.help
#			    emacsname.help
#			    installman.help
#			    mandir.help
#			    watch.help
#			    installmach.help
#			    oldnames.help	(12-Jun-89)
# Edit these files to change the text of the HELP files for 
# this install script.

# we may be started in the dist. root, or in src or config underneath it;
# we want to run in the config directory.
#

# find the local equivalent of more
#
for MORE in more page pg cat
    do	if sh -c "$MORE /dev/null" >/dev/null 2>&1
	    then break
	fi
    done

# go to the config directory
if [ -d config ]
    then cd config
    else cd ../config
fi
PATH=.:$PATH ; export PATH

$MORE introduction.help	    # print the intro banner

ASSIST=TRUE
until [ $ASSIST = FALSE ]
do
    DOIT=`confirm.sh "Are you ready to install Unipress Emacs now?" TRUE`
    if [ $DOIT = HELP ]
	then $MORE doit.help
	else if [ $DOIT != TRUE ]
		then exit 1
		else ASSIST=FALSE
	     fi
    fi
done

echo ""

# Get the default settings into shell variables, and set SETTINGS.
#
. ./settings.sh

###########################################################

#   Now ask the questions
#
SMALL=FALSE
ASSIST=TRUE
until [ $ASSIST = FALSE ]
do
    TEMP=$SMALLSCREEN
    SMALLSCREEN=`confirm.sh "Small screen (up to 24x132) only?" $SMALLSCREEN`
    if [ $SMALLSCREEN = HELP ]
	then $MORE smallscreen.help
	     SMALLSCREEN=$TEMP
	else ASSIST=FALSE
    fi
done

ASSIST=TRUE
until [ $ASSIST = FALSE ]
do
    TEMP=$GENDRIVER
    GENDRIVER=`confirm.sh "Include character terminal (termcap/terminfo) driver?" $GENDRIVER`
    if [ $GENDRIVER = HELP ]
	then $MORE gendriver.help
	     GENDRIVER=$TEMP
	else ASSIST=FALSE
    fi
done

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

# See if the directories exist.  We need them so we can see if we can ln into
# them, below.  This is a bad way of doing this, but it works in most cases.
# This will create the parents of the directories, if necessary, then the
# directories themselves
# If all else fails, create the directories by hand before running this script.
#
if [ ! -d `dirname $BINDIR` ]
#    then echo "Creating `dirname $BINDIR`"
#         mkdir `dirname $BINDIR`
     then mkdir.sh $BINDIR
	  chmod a+x $BINDIR
fi
if [ ! -d `dirname $LIBDIR` ]
#    then echo "Creating `dirname $LIBDIR`"
#	 mkdir `dirname $LIBDIR`
     then mkdir.sh $LIBDIR
	  chmod a+x $LIBDIR
fi

# removed because mkdir.sh should take care of all this.
# if [ ! -d $BINDIR ]
#     then echo "Creating $BINDIR"
# 	 mkdir $BINDIR
# fi
# if [ ! -d $LIBDIR ]
#     then echo "Creating $LIBDIR"
# 	 mkdir $LIBDIR
# fi

# If the destination directories are on the same filesystem as this
# distribution, offer "ln" as the default command used to move the files.
# If they are on another filesystem, use cp.
#
if canlink.sh $BINDIR
	then BINMOVE=ln
	else BINMOVE=cp
fi

ASSIST=TRUE
until [ $ASSIST = FALSE ]
do
    TEMP=$BINMOVE
    BINMOVE=`getline.sh "Command to use to install binaries?" $BINMOVE`
    if [ $BINMOVE = ? ]
	then $MORE binmove.help
	     BINMOVE=$TEMP
	else ASSIST=FALSE
    fi
done

if canlink.sh $LIBDIR
	then LIBMOVE=ln
	else LIBMOVE=cp
fi

ASSIST=TRUE
until [ $ASSIST = FALSE ]
do
    TEMP=$LIBMOVE
    LIBMOVE=`getline.sh "Command to use to install libraries?" $LIBMOVE`
    if [ $LIBMOVE = ? ]
	then $MORE libmove.help
	     LIBMOVE=$TEMP
	else ASSIST=FALSE
    fi
done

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

# This shouldn't have to check machine type -- that should really be done by
# an earlier configuration step, but since there's only one case we'll live
# with it for this release.
# which earlier configuration step? how can it be done now? AJB 27-Dec-88
if [ -f /bin/sun ] && /bin/sun
    then ASSIST=TRUE
	 until [ $ASSIST = FALSE ] 
	 do
         TEMP=$INSTALLMACH
	 INSTALLMACH=`confirm.sh "Install machine-specific fonts, etc?" TRUE`
	 if [ $INSTALLMACH = HELP ]
	    then $MORE installmach.help
		 INSTALLMACH=$TEMP
	    else ASSIST=FALSE
	 fi
	 done
    else INSTALLMACH=FALSE
fi

######################################################################

# Now store the responses in settings file
#
echo "Storing the answers to these questions in config/Settings."
cat > $SETTINGS << EOF
SMALL=$SMALL
SMALLSCREEN=$SMALLSCREEN
GENDRIVER=$GENDRIVER
PSDRIVER=$PSDRIVER
X10DRIVER=$X10DRIVER
X11DRIVER=$X11DRIVER
SUNDRIVER=$SUNDRIVER
IRISDRIVER=$IRISDRIVER
BINDIR=$BINDIR
LIBDIR=$LIBDIR
BINMOVE=$BINMOVE
LIBMOVE=$LIBMOVE
EMACSNAME=$EMACSNAME
MANDIR=$MANDIR
INSTALLMAN=$INSTALLMAN
INSTALLMACH=$INSTALLMACH
OLDNAMES=$OLDNAMES
EOF
