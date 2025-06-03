: " INSTALLMACH.sh	configure Emacs to install machine-specific files "

# If given no argument, or if given an argument of TRUE, configures for
# installation of machine-specific files (fonts, etc.).  If given argument of
# FALSE, arranges that machine-specific files will not be installed.
# 

if [ $# != 0 ]
    then INSTALLMACH=$1
    else INSTALLMACH=TRUE
fi

if [ $INSTALLMACH = TRUE ]
    then    echo Enabling installation of machine-specific files
	    editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g;^#INSTALLMACH.*;	s/^#//p
EOF
    else    echo Disabling installation of machine-specific files
	    editor.sh ../src/Makefile <<EOF
/ +++ /,/ --- / g;^INSTALLMACH.*;	s/^/#/p
EOF
fi


