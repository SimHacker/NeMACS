: " PUTENV.sh configure Emacs to enable or disable HAS_PUTENV "

# Run this script to customize your sources to enable or disable code
#
# If given no argument or an argument of TRUE, enables HAS_PUTENV.
# If given an argument of FALSE, it disables HAS_PUTENV.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then   OTHER=FALSE ;	    echo "Setting HAS_PUTENV TRUE"
    else   OTHER=TRUE;		    echo "Setting HAS_PUTENV FALSE"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/config.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*HAS_PUTENV; s;$OTHER;$WANTED;p
--OOO--

# if HAS_PUTENV == TRUE then we want to comment out the
# EMACS version of PUTENVO, but if the machine does not 
# have PUTENV then we want to include our own.
# comment out PUTENVO on SysV and Suns cause they have it.
if [ $WANTED = TRUE ]
    then   echo "Commenting out PUTENVO"
editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^PUTENVO/			s/^/#/p
EOF
    else   echo "Including PUTENVO"
editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^#PUTENVO/			s/^#//p
EOF

fi
