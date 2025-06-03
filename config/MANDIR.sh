: " MANDIR.sh	configure Emacs to use nonstandard man directory "
# This script accepts one argument, the name of the directory in which you
# want the man pages stored.  Normally, the man pages go with the rest of
# the section 1 man pages.  If given no argument, arranges that no man pages
# will be installed at all.
# 
# NOTE: This must be run after the generic system configuration scripts
# (sysxxx.sh), since they force it to the proper default for the system.

if [ $# != 0 ]
    then
	MANDIR=$1
	echo man pages will be installed in $MANDIR
    editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g;^MANDIR.*;  s;=.*;= $MANDIR;p
EOF
    else    echo Disabling installation of man pages
    editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g;^INSTALLMAN.*;  s;^;#;p
EOF
fi


