: "proc386.sh	configure Emacs to run on 80386 processor "
# Run this file while in this config directory.
# NOTE: This assumes that the generic ssy*.sh has already run, and has set
# all the MACH_XXX parameters in config.h to FALSE

# return nonzero if we're not on an Intel 80386
#
if ./sniffcpp.sh "i386"
    then echo "Configuring for Intel 80386 processor"
    else exit 1
fi

# configure the Emacs sources to run on a '386
#
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_80386/	s/FALSE/TRUE/p
EOF

exit 0
