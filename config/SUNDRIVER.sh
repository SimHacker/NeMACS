: " SUNDRIVER.sh configure Emacs to use SunView/SunWindows bitmap driver "

# Run this script to customize your sources to include the Sun driver, by
# enabling the driver in config.c and searching the SunView/SunWindows libraries
# when linking temacs.  If given no argument, or an argument of TRUE, enables
# the driver.  If given an argument of FALSE (all caps!), disables the driver,
# undoing the effect of a previous 'SUNDRIVER.sh TRUE'.

# Take first argument as a TRUE or FALSE answer.
if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE
fi

if [ -f /bin/sun ] && /bin/sun
    then  WANTED=$WANTED    #nop
    else  WANTED=FALSE
fi

# The directory that this config file is executed in will determine its mode.
# If the current directory contains the file config.c, we assume we are supposed
# to edit files in the binary directory.  Otherwise, we assume we are to edit the
# files in src.

if [ -f ./config.c ]
    then dir=.
	 echo "SUNDRIVER.sh BINGEN MODE: directory is" $dir
    else dir="../src"
fi

# Here we edit the files for configuration.
if [ $WANTED = TRUE ]
    then echo "Enabling Sun bitmap driver"

	editor.sh $dir/Makefile <<"EOF"
/ +++ /,/ --- / g/^#WLIBSSUN/	    s/^#//p
EOF
    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<"EOF"
/ +++ /,/ --- / g/^#WTERMSUN/	    s/^#//p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^/.*TrmSun;		s;^/\*;;p
EOF

    else echo "Disabling Sun bitmap driver"

	editor.sh $dir/Makefile <<"EOF"
/ +++ /,/ --- / g/^WLIBSSUN/	    s/^/#/p
EOF
    if [ -f $dir/D.term/Makefile ]
	then
	editor.sh $dir/D.term/Makefile <<"EOF"
/ +++ /,/ --- / g/^WTERMSUN/	    s/^/#/p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^[^/].*TrmSun;	s;^;/*;p
EOF
fi

