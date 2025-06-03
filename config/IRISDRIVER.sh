: " IRISDRIVER.sh configure Emacs to use Mex bitmap driver "

# Run this script to customize your sources to include the Mex driver, by
# enabling the driver in config.c and searching the gl libraries
# when linking temacs.  If given no argument, or an argument of TRUE, enables
# the driver.  If given an argument of FALSE (all caps!), disables the driver,
# undoing the effect of a previous 'IRISDRIVER.sh TRUE'.

# Take first argument as a TRUE or FALSE answer.
if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE
fi

# The directory that this config file is executed in will determine its mode.
# If it is executed in "binary" then it is in BINGEN mode.  If it is executed 
# in "config" then it is in NORMAL mode.

if [ -f ./config.c ]
    then dir=.
	 echo "IRISDRIVER.sh BINGEN MODE: directory is" $dir
    else dir="../src"
fi

if [ $WANTED = TRUE ]
    then echo "Enabling Iris bitmap driver"
#	 echo '#  terminfo driver will not work with GL driver because'
#	 echo '#  "clear" multiply defined in libgl.a and libcurses.a'
#	GENDRIVER.sh FALSE	

	editor.sh $dir/Makefile <<"EOF"
/ +++ /,/ --- / g/^#WLIBSSGI/	    s/^#//p
EOF
    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<"EOF"
/ +++ /,/ --- / g/^#WTERMSGI/	    s/^#//p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^/.*TrmIRIS;		s;^/\*;;p
EOF

    else echo "Disabling Iris bitmap driver"

	editor.sh $dir/Makefile <<"EOF"
/ +++ /,/ --- / g/^WLIBSSGI/	    s/^/#/p
EOF
    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<"EOF"
/ +++ /,/ --- / g/^WTERMSGI/	    s/^/#/p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^[^/].*TrmIRIS;	s;^;/*;p
EOF

fi

