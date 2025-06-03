: " OLDNAMES.sh	 includes or excludes compat.ml from Globalpro.ml "

# If OLDNAMES.sh is given an argument of TRUE then the MLisp file compat.ml will
# be loaded during execution of Globalpro.ml.  compat.ml enables compatibility
# with older MLisp programs.  The names of several Emacs functions have been
# changed in Unipress Emacs Version 2.20.  compat.ml creates a synonym list
# which allows the old function names to call the new functions.

# If you answer TRUE to this question, you will allow EMACS to always
# load compat.ml when it executes Globalpro.ml.  The default answer to
# this question is FALSE, i.e. do not allow EMACS to load compat.ml
# during startup.  July 1989 AJB

# Here is where you edit the file Globalpro.ml

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	
	 echo "Enabling Backward Compatibility "
editor.sh ../maclib/Globalpro.ml <<"EOF"
/ +++ /,/ --- / g/(load "compat.ml")/	s/^;(/(/p
EOF
    else OTHER=TRUE
	 echo "Disabling Backward Compatibility "
editor.sh ../maclib/Globalpro.ml <<"EOF"
/ +++ /,/ --- / g/(load "compat.ml")/	s/^(/;(/p
EOF
fi

