: " HPDRIVER.sh configure Emacs to use HP terminal driver "

# Run this script to customize your sources to include the HP driver, by
# enabling the driver in config.c.  If given no argument, or an argument of TRUE,
# enables the driver.  If given an argument of FALSE (all caps!), disables the
# driver, undoing the effect of a previous 'HPDRIVER.sh TRUE'.

# Take first argument as a TRUE or FALSE answer.
if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

# The directory that this config file is executed in will determine its mode.
# If it is executed in "binary" then it is in BINGEN mode.  If it is executed 
# in "config" then it is in NORMAL mode.

if [ -f ./config.c ]
    then dir=.
	 echo "HPDRIVER.sh BINGEN MODE: directory is" $dir
    else dir="../src"
fi

if [ $WANTED = TRUE ]
    then echo "Enabling HP driver"

	editor.sh $dir/Makefile << --OOO--
/ +++ /,/ --- / g/^#TLIBS[ 	=]/	    s/^#//p
/ +++ /,/ --- / g/^TLIBS[^ 	]/		s/^/#/
/ +++ /,/ --- / g/^#TLIBSCURSES/		s/^#//p
--OOO--
    
    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<"EOF"
/ +++ /,/ --- / g/^#HPTERMS/	    s/^#//p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^/.*TrmHP";		s;^/\*;;p
EOF

    else echo "Disabling HP driver"

    if [ -f $dir/D.term/Makefile ]
        then
	editor.sh $dir/D.term/Makefile <<"EOF"
/ +++ /,/ --- / g/^HPTERMS/	    s/^/#/p
EOF
    fi
	editor.sh $dir/config.c <<EOF
/ +++ TERMLIST/,/ --- TERMLIST/ g;^[^/].*TrmHP";	s;^;/*;p
EOF

fi
