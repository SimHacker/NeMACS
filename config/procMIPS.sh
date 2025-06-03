: "procMIPS.sh	configure Emacs to run on MIPS processor "
# Run this file while in this config directory.
# NOTE: This assumes that the generic sys*.sh has already run, and has set
# all the MACH_XXX parameters in config.h to FALSE.

# return nonzero if we're not on a MIPS processor
#   We rely on the c preprocessor (cpp) to define the symbol "mips".
#
if  ( [ x$1x = x-fx ] ) ||
	./sniffcpp.sh mips

    then echo "Configuring for MIPS processor"
    else exit 1
fi

# configure the Emacs sources to run on a MIPS processor
#
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_MIPS/	s/FALSE/TRUE/p
EOF

exit 0
