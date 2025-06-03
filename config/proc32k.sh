: "proc32k.sh	configure Emacs to run on Nat. Semi. 32000 processor "

# Run this file while in this config directory.
# NOTE: This assumes that the generic sys*.sh has already run, and has set
# all the MACH_XXX parameters in config.h to FALSE.

# return nonzero if we're not on an NS32000
#
if  ( [ -f /bin/ns32000 ] && /bin/ns32000 ) ||
    ( [ -f /bin/uname ]   && /bin/uname -m|grep -s 32 )

    then echo "Configuring for NS32000 series processor"
    else exit 1
fi

# configure the Emacs sources to run on a 32000
#
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_[^ 	]*[ 	]*TRUE/	s/TRUE/FALSE/p
/ +++ /,/ --- / g/^#define[ 	]*MACH_32K/	s/FALSE/TRUE/p
EOF

exit 0
