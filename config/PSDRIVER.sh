: " PSDRIVER.sh	    configure Emacs to use PostScript (NeWS) driver "

# Run this script to customize your sources to include the PostScript (NeWS)
# driver, by enabling the driver in config.c and searching -lcps when linking
# temacs.  If  given an argument of TRUE, enables the driver.
# If given an  argument of FALSE (all caps!), disables the driver, undoing
# the effect of a previous 'PSDRIVER.sh TRUE'.  If given no argument, decides
# whether the system has NeWS, and enables the driver if so or disables it
# if not.
# Modified July 8, 1988  AJ Broderick

# The directory that this config file is executed in will determine its mode.
# If it is executed in "binary" then it is in BINGEN mode.  If it is executed 
# in "config" then it is in NORMAL mode.

if [ -f ./config.c ]
    then dir=.
	 echo "PSDRIVER.sh BINGEN MODE: directory is" $dir
    else dir="../src"
fi

if [ $# != 0 ]
    then WANTED=$1     # this is what we want, let's try to get it.
    else if [ ! -d /usr/NeWS ]	# if system doesn't have NeWS at all
	    then WANTED=FALSE   #   then we cant use PostScript
	    else WANTED=TRUE    #   else use PostScript driver
	 fi
fi

if ( [ $WANTED = TRUE ] && [ -d /usr/NeWS ] )  # just double checking!
    then echo "Enabling PostScript (NeWS) driver"

	editor.sh $dir/Makefile <<"EOF"
/ +++ /,/ --- / g/^#WLIBSPS/	    s/^#//p
EOF

    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<EOF
/ +++ /,/ --- / g/^#WTERMPS/	    s/^#//p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^/.*TrmPS;		s;^/\*;;p
EOF

    else echo "Disabling PostScript (NeWS) driver"

	editor.sh $dir/Makefile <<"EOF"
/ +++ /,/ --- / g/^WLIBSPS/	    s/^/#/p
EOF

    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<EOF
/ +++ /,/ --- / g/^WTERMPS/	    s/^/#/p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^[^/].*TrmPS;	s;^;/*;p
EOF

fi

