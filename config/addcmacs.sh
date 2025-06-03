: "addcmacs.sh	    install cmacs"
# This script expects to be invoked with one argument:
#	install	    install the addon product, assuming it has been merged 
#		    into the Emacs distribution
# 	list	    generate a list on standard output of the files that
#		    comprise this addon product. Filenames are relative to the
# 		    distribution root.
# 	binlist	    generate a list on standard output of the files that
# 		    comprise the binary distribution of this addon product.
# 		    Filenames are relative to the binary distribution root.
# 	print	    generate a shell script on stdout which when executed will
# 		    print documentation for this addon.  Assumes that TROFF is
# 		    set to the name of the troff formatter on the current
# 		    system.  The script is intended to be executed from the
# 		    distribution root, so filenames are given relative to that
# 		    directory.

FILES="README.cmacs maclib/D.cmacs  src/D.helpers/D.cdecl\
	src/D.helpers/D.mdep\
	doc/BUGS.cmacs databases/D.cmacs\
	config/addcmacs.sh man/D.cmacs"

BINFILES="bin/cmacs lib/emacs/cdecl lib/emacs/cpp lib/emacs/mdep \
	lib/emacs/maclib/cmacs.ml \
	lib/emacs/maclib/cdecl.ml lib/emacs/maclib/cpp.ml \
	lib/emacs/databases/common.??? lib/emacs/databases/bsd.??? \
	lib/emacs/databases/sysv.??? lib/emacs/databases/unisoft.???"

CONFIRM=confirm.sh
TIME=/bin/time

case $1 in
    install)
	shift
	cd ../src
	make installalias   ALIAS=cmacs	$*				&&\
	make installhl	    HELPERS= EHELPERS= ADDONS="cpp cdecl mdep" $* &&\
	make installml	    MACDIRS=D.cmacs $*				&&\
	make installdb	    DBS= ADDONS=cmacs $*
	;;
    list)
	echo $FILES
	;;
    binlist)
	echo $BINFILES
	;;
    print)
	if [ `$CONFIRM "Print Cmacs Installation Guide?" TRUE` = TRUE ]
	   then echo "echo 'Printing Cmacs Installation Guide'
		(cd doc/D.install; $TIME make $MAKEN cmacs TROFF=$TROFF ADDON=cmacs)"
	fi
	if [ `$CONFIRM "Print Cmacs Users Guide?" TRUE` = TRUE ]
	   then echo "echo 'Printing Cmacs Users Guide';
		(cd man/D.cmacs; $TIME make $MAKEN print TROFF=$TROFF)"
	fi
	;;
esac
