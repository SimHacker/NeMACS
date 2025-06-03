: 'nonstd.sh	install "wrapper" script to invoke Emacs'

# Use this only if you want to keep the Emacs libraries in a non-standard
# place, i.e., somewhere other than /usr/local/lib, where Emacs would
# normally look for them.  This script is distributed in binary
# distributions in lib/emacs; run it from there.  Given that you have
# placed the libraries in the directory where you want to keep them, this
# script moves the Emacs binary into the library directory (ELIBDIR).  It
# replaces it with a script that invokes Emacs from there, after setting
# environment variables that tell Emacs where it should look for its
# libraries and databases.
#
# Assume that the binary distribution tape has been read into the directory
# where the Emacs binary and library files are to reside, creating
# subdirectories bin and lib.
#
#	    cd to lib/emacs
#	    ./nonstd [BINDIR=bindir] [ELIBDIR=elibdir]
#		where bindir	is where Emacs will be invoked from (must be
#				in all user's PATH so everyone can find it)
#		      elibdir	is where Emacs libraries will reside.  This
#				directory will contain maclib, databases,
# 				doc, and the helper utilities.  This is
# 				almost always the same directory in which
# 				this script is executed, so it defaults to
#				the current directory.

for i do eval $i ; done		# process "assignment" args

: "${BINDIR=/usr/bin}"
: "${ELIBDIR=`pwd`}"
: "${dbindir=../../bin}"
# configure "wrapper" script for non-standard library directories

ed emacsw << EOF
/ELIBDIR=/s;=.*\$;=$ELIBDIR;
w
q
EOF

# link the Emacs executable to this directory (since it's a convenient
# place to keep it) and install the shell script that invokes it so people
# can find it
#
rm -f $ELIBDIR/emacs
ln $dbindir/emacs $ELIBDIR
rm -f $BINDIR/emacs
cp emacsw $BINDIR/emacs
chmod +x $BINDIR/emacs
