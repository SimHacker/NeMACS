: "proc.SPARC.sh     configure Emacs to run on 68000 processor "
# Run this file while in this config directory.
# NOTE: This assumes that the generic sys*.sh has already run, and has set
# all the MACH_XXX parameters in config.h to FALSE.

# AJ Broderick
# return nonzero if we're not on a Sun SPARC chip 
#
if  ( [ x$1x = x-fx ] ) ||
    ( [ -f /bin/sparc ] && /bin/sparc ) 
    then echo "Configuring for Sun(tm) Sparc(tm) processor"
    else exit 1
fi

# configure the Emacs sources to run on a SPARC	
#
#editor.sh ../src/config.h <<"EOF"
#/ +++ /,/ --- / g/^#define[ 	]*MACH_SPARC/	s/FALSE/TRUE/p
#EOF

exit 0
