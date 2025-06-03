: " X10DRIVER.sh configure Emacs to use X10 windows driver "

# usage:	X10DRIVER.sh [TRUE|FALSE] 

# Run this script to customize your sources to include the X10 driver, by
# enabling the driver in config.c and searching -lX when linking temacs.  If given
# no argument, or an argument of TRUE, enables the driver.  If given an
# argument of FALSE (all caps!), disables the driver, undoing the effect of a
# previous 'X10DRIVER.sh TRUE'.

# The directory that this config file is executed in will determine its mode.
# If it is executed in "binary" then it is in BINGEN mode.  If it is executed 
# in "config" then it is in NORMAL mode.

if [ -f ./config.c ]
    then dir=.
	 echo "X10DRIVER.sh BINGEN MODE: directory is" $dir
    else dir="../src"
fi

XPREFIX=X1	#so the old editor.sh stuff will work
XVERSION=X10

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE
fi

if [ $WANTED=TRUE -a -d /usr/include/X ]
    then WANTED=$WANTED
    else WANTED=FALSE	# libs not here so we cannot have it
fi

if [ $WANTED = TRUE ]
    then echo "Enabling $XVERSION window system driver"

	editor.sh $dir/Makefile <<EOF
/ +++ /,/ --- / g/^WLIBSX/	    	    s/^/#/p
/ +++ /,/ --- / g/^#WLIBS${XVERSION}/       s/^#//p
EOF
    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<EOF
/ +++ /,/ --- /	g/^WTERMX/	    	    s/^/#/p
/ +++ /,/ --- /	g/^#WTERM${XVERSION}/	    s/^#//p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/	g;^[^/].*Trm${XPREFIX};  s;^;/*;p
/ +++ TERMLIST/,/ --- TERMLIST/	g;^/.*Trm${XVERSION};	  s;^/\*;;p
EOF

    else echo "Disabling ${XVERSION} window system drivers"

	editor.sh $dir/Makefile <<"EOF"
/ +++ /,/ --- / g/^WLIBSX/	    s/^/#/p
EOF
    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<EOF
/ +++ /,/ --- / g/^WTERMX/	    s/^/#/p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^[^/].*Trm${XPREFIX};   s;^;/*;p
EOF

fi

