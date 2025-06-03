: "sco.sh   customize Emacs for SCO Xenix (obsolete)"

# NOTE:  All Xenix versions prior to Microsoft (IBM) 2.00 and SCO 2.2 are
# obsolete.  All later versions use machxnx86.sh only.
# If you have any previous version, you will have lots of hacking ahead of you
# to get Emacs to compile due to compiler bugs and a tiny-brained make(1).
# This script may help you get started if you have no choice but to use such a
# system.
#
# Run machxnx86.sh before this script.
#
# The 1023 in LDFLAGS could probably be smaller.
cd ../src
editor.sh ../src/Makefile  <<'EOF'
g/man\/man1/s/^MANDIR/#MANDIR/
g/u_man/s/^#MANDIR/MANDIR/
g/^LDFLAGS/	s/=/= -F 4000 -SEG 1023/
g/^CFLAGSALL/	s/=/= -Mlt200 -LARGE/
EOF

# This removes all non-essential parts of the makefile so that what's
# left will fit into Xenix make.  Expendable parts are enclosed in
# #IF-#ENDIF pairs.
sed "/^#IF NOT_XNX286/,/^#ENDIF/d" makefile. >makefile
rm makefile.




