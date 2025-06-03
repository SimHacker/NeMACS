: "proc286.sh	configure Emacs to run on an Intel 80286 processor "

# NOTE: This assumes that the generic sys*.sh has already run, and has set
# all the MACH_XXX parameters to FALSE in config.h, and 
# Run this file while in this config directory.

# return nonzero if we're not on an 80286
#
if  ( [ -f /bin/i286 ]	  && /bin/i286 ) ||
    ( [ -f /bin/uname ]   && /bin/uname -a|grep 286 >/dev/null)

    then echo "Configuring for 80286 processor"
    else exit 1
fi


# configure the sources to run on an 80286
#
# if a machine-specific directory D.80286 ever appears, uncomment these lines
#editor.sh ../src/Makefile <<"EOF"
#/ +++ /,/ --- / g/^MACHSPEC/			s/^/#/p
#/ +++ /,/ --- / g/^#MACHSPEC.*80286/		s/^#//p
#/ +++ /,/ --- / g/^#MACHSPECDIR/		s/^#//p
#/ +++ /,/ --- / g/^#MACHSPECLIB/		s/^#//p
#EOF
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_80286/	s/FALSE/TRUE/p
EOF

exit 0
