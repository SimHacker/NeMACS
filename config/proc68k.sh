: "proc68k.sh	configure Emacs to run on 68000 processor "
# Run this file while in this config directory.
# NOTE: This assumes that the generic sys*.sh has already run, and has set
# all the MACH_XXX parameters in config.h to FALSE.

# return nonzero if we're not on an MC68000
#   don't know an easy way to tell for sure -- perhaps kludge with adb??
#
if  ( [ x$1x = x-fx ] ) ||
    ( [ -f /bin/mc68010 ] && /bin/mc68010 ) ||
    ( [ -f /bin/mc68020 ] && /bin/mc68020 ) ||
    ( [ -f /bin/m68k ]	  && /bin/m68k ) ||
    ( ../config/sniffcpp.sh mc68000 mc68010 mc68020 mc68030 mc68k m68k) ||
    ( [ -f /bin/uname ]   && /bin/uname -m|grep -s 68 )

    then echo "Configuring for MC68000 series processor"
    else exit 1
fi

# configure the Emacs sources to run on a 68000
#
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_68K/	s/FALSE/TRUE/p
EOF

exit 0
