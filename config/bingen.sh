: "bingen.sh		find and copy the C files from src for a bin distribution"

echo ""
echo "START: bingen.sh"
#
# This script locates and copies the C files that are necessary for a binary
# copy of Emacs.  This script must be run in the config directory.
# The files in question are:
#

FILELIST="main.c version.c messages.c config.c defs.h ChanDefs.h config.h \
	  messages.h mlgen.h 2malloc.h libemacs.a libsys.a libeipc.a \
	  libpre.a libpost.a libtrm.a libopt.a"

CONFIGLIST="MORSE.sh GENDRIVER.sh HPDRIVER.sh IRISDRIVER.sh LIBDIR.sh OLDNAMES.sh \
	    PSDRIVER.sh ROOTDIR.sh SUNDRIVER.sh X10DRIVER.sh X11DRIVER.sh \
	    editor.sh confirm.sh prompt.sh getline.sh bininstall.sh binstall"

HELPFILES="binintro.help gendriver.help psdriver.help x11driver.help \
	   x10driver.help sundriver.help irisdriver.help libdir.help \
	   emacsname.help oldnames.help mandir.help binintro2.help"


# The following are supposed to be passed from the parent makefile.
# 
: "${LIBMOVE=ln}"
: "${LIBDIR=../local/lib}"
: "${EBINDIR=${LIBDIR}/emacs}"

# The following are not passed from the parent makefile.
# 
: "${DEST=${LIBDIR}/emacs/binary}"
: "${SRC=../src}"
: "${CNF=../config}"

echo ""
# make the destination directory
mkdir.sh ${DEST}
# make a bin directory also
mkdir.sh ../local/bin
mkdir.sh ${EBINDIR}/maclib

# copy over the appropriate .c src files
echo ""
echo "Copying source files from:" $SRC "==>" $DEST
for i in $FILELIST
do
	if $LIBMOVE ${SRC}/$i ${DEST}/$i 
		then echo $LIBMOVE":" $i "...ok"
	fi
done

# copy over the Makefile
echo ""
echo "Copying the Makefile from: ../config ==>" $DEST
if $LIBMOVE ../config/binMakefile ${DEST}/binMakefile
	then echo $LIBMOVE": binMakefile ...ok"
fi

# copy over the appropriate configuration files
echo ""
echo "Copying config files from:" $CNF "==>" $DEST
for i in $CONFIGLIST
do
	if $LIBMOVE ${CNF}/$i ${DEST}/$i 
		then echo $LIBMOVE":" $i "...ok"
		     chmod a+x $i
	fi
done

# copy over the appropriate help description files
echo ""
echo "Copying help files from:" $CNF "==>" $DEST
for i in $HELPFILES
do
	if $LIBMOVE ${CNF}/$i ${DEST}/$i 
		then echo $LIBMOVE":" $i "...ok"
	fi
done

# Get the values of CFLAGSALL, CFLAGSINC, CFLAGSOPT, CFLAGSPURE and LDFLAGS.
# Place these values at the beginning of the binMakefile.
# get all the stuff from ../src/Makefile that we need
echo ""
echo "Building: headerMakefile"
rm -f ./headerMakefile
echo "# Values taken from ../src/Makefile" >headerMakefile
echo "#" >>headerMakefile
grep "^CFLAGSALL" ../src/Makefile >>headerMakefile
grep "^CFLAGSINC" ../src/Makefile >>headerMakefile
grep "^CFLAGSOPT" ../src/Makefile >>headerMakefile
grep "^CFLAGSPURE" ../src/Makefile >>headerMakefile
grep "^LDFLAGS" ../src/Makefile >>headerMakefile
grep "^CONFIG" ../src/Makefile >>headerMakefile
grep "^MLIBS[A-Z]" ../src/Makefile >>headerMakefile
grep "^TLIBS[A-Z]" ../src/Makefile >>headerMakefile
grep "^WLIBS[A-Z]" ../src/Makefile >>headerMakefile
echo "#" >>headerMakefile
echo "# End of section containing values from ../src/Makefile" >>headerMakefile
echo "" >>headerMakefile

echo "Building: Makefile (from headerMakefile and binMakefile)"
rm -f ./finalMakefile
if [ -f ./headerMakefile ]
    then cat ./headerMakefile > ./finalMakefile
fi
if [ -f ./headerMakefile ]
    then cat ./binMakefile >> ./finalMakefile
fi

echo ""
echo "Copying files from: ../config ==>" $DEST
if $LIBMOVE ../config/finalMakefile ${DEST}/Makefile
	then echo $LIBMOVE": Makefile ...ok"
fi

echo ""
echo "Copying install script from: ../config ==>" $EBINDIR
if $LIBMOVE ../config/binstall ${EBINDIR}/binstall
	then echo $LIBMOVE": binstall ...ok"
	     chmod a+x binstall
fi

echo ""
echo "END: bingen.sh"
echo ""

