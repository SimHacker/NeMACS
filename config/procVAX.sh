: "procvax.sh	configure Emacs to run on vax processor "
# NOTE: This assumes that the generic sys*.sh has already run, and has set
# all the MACH_XXX parameters in config.h to FALSE.
# Run this file while in this config directory.

# return nonzero if we're not on a vax
# NOTE: The existence of directory /usr/include/vax may not necessarily imply
# that the machine is a vax, but it has been so on all the machines we've
# seen. -mg
#
if  ( [ -f /bin/vax ]	  && /bin/vax ) ||
    ( [ -f /bin/uname ]   && /bin/uname -m|grep -is vax ) ||
    sniffcpp.sh vax ||
    ( [ -d /usr/include/vax ] )

    then echo "Configuring for VAX family processor"
    else exit 1
fi

# configure the Emacs sources to run on a VAX
#
editor.sh ../src/Makefile <<"EOF"
/ +++ /,/ --- / g/^MACHSPEC/			s/^/#/p
/ +++ /,/ --- / g/^#MACHSPEC.*vax/		s/^#//p
/ +++ /,/ --- / g/^#MACHSPECDIR/		s/^#//p
/ +++ /,/ --- / g/^#MACHSPECLIBA/		s/^#//p
/ +++ /,/ --- / g/^MACHSPECLIBAN.*ThereIsNone/	s/^/#/p
EOF
editor.sh ../src/config.h <<"EOF"
/ +++ /,/ --- / g/^#define[ 	]*MACH_VAX/	s/FALSE/TRUE/p
EOF

exit 0
