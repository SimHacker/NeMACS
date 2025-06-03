: " RANLIB.sh	use ranlib(1) on libraries during compilation "

# Run this script to arrange that the Unix ranlib(1) program be run on
# libraries when building Emacs.  
#
# If given no argument, or if given TRUE, ranlib(1) will be run on libraries.
# If given an argument of FALSE (all caps!), ranlib will not be run at all.
# If given a first argument of TRUE and a second argument, sets the
# command to be used instead of "ranlib".  (System V.3 uses "ar ts",
# for instance.)  The command should have the pattern "$@" where the
# name of the archive is to be substituted.  You may have to quote
# the '$', as in
#
#	RANLIB.sh TRUE 'ar ts \$@'
#

RANLIB=TRUE		    # use ranlib if given no argument
if [ $# != 0 ]
    then RANLIB=$1
fi
if [ $# = 2 ]
    then RANLIBCMD="$2"
    else RANLIBCMD='ranlib \$@'
fi

if [ $RANLIB = TRUE ]
    then echo "Libraries will be treated with '$RANLIBCMD'"
	editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^#RANLIB/			s/^#//p
/ +++ /,/ --- / g/^RANLIB/			s%=.*%= $RANLIBCMD%p
--OOO--

    else echo "Libraries will not be treated with ranlib(1)"
	editor.sh ../src/Makefile << --OOO--
/ +++ /,/ --- / g/^RANLIB/			s/^/#/p
--OOO--
fi

