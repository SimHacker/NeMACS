: " GENDRIVER.sh  configure to use generic terminal driver (termcap/terminfo)"

# If given no argument, or if given TRUE, configures Emacs to use the generic
# terminal driver for all terminal types that have no "wired" driver of
# their own.  If given an argument of FALSE (all caps!), no generic driver
# will be compiled in, so the Emacs will only work with terminals for which
# it has wired drivers.
#
# Run this script to customize your sources to include the terminfo/termcap
# driver, by
# enabling the driver in config.c and searching the proper libraries
# when linking temacs.  If given no argument, or an argument of TRUE, enables
# the driver.  If given an argument of FALSE (all caps!), disables the driver,
# undoing the effect of a previous 'GENDRIVER.sh TRUE'.

# The directory that this config file is executed in will determine its mode.
# If it is executed in "binary" then it is in BINGEN mode.  If it is executed 
# in "config" then it is in NORMAL mode.

if [ -f ./config.c ]
    then dir=.
	 echo "GENDRIVER.sh BINGEN MODE: directory is" $dir
    else dir="../src"
fi

# Take first argument as a TRUE or FALSE answer.
if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE
	echo "Enabling generic (termcap or terminfo) terminal driver"
    else OTHER=TRUE
	echo "Disabling generic (termcap or terminfo) terminal driver"
fi

if [ -f $dir/Trm.h ]
then
editor.sh $dir/Trm.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*GENERICTERM; s;$OTHER;$WANTED;p
--OOO--
fi

if [ $WANTED = TRUE ]
    then   # enable it

	editor.sh $dir/Makefile <<"EOF"
/ +++ /,/ --- / g/^#TLIBS[ 	=]/	    s/^#//p
EOF
    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<"EOF"
/ +++ /,/ --- / g/^#GENERIC/	    s/^#//p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^/.*"".*TrmGENERIC;		s;^/\*;;p
EOF

    else  # disable it

	editor.sh $dir/Makefile <<"EOF"
/ +++ /,/ --- / g/^TLIBS[ 	=]/	    s/^/#/p
EOF

    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<"EOF"
/ +++ /,/ --- / g/^GENERIC/	    s/^/#/p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^[^/].*"".*TrmGENERIC;	s;^;/*;p
EOF

fi

