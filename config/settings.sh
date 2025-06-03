# "settings.sh	    make default config parameter settings
# This file is intended to be sourced (via .)  from files that want to have
# default configuration parameters set up as shell variables.  (This MUST be
# sourced, since otherwise the variable settings cannot be passed up to the
# caller.  The settings will be taken from an existing settings file, or they
# will be given "wired" default values if there is no settings file.
# This file assumes that the current directory is the config directory.

SETTINGS=./Settings	# defaults for responses will be taken from here

# First set up defaults in case there isn't a settings file yet
#
SMALLSCREEN=FALSE
GENDRIVER=TRUE
IRISDRIVER=FALSE
PSDRIVER=FALSE
X10DRIVER=FALSE
X11DRIVER=FALSE
SUNDRIVER=FALSE
ROOTDIR=/usr/local
BINDIR=$ROOTDIR/bin
LIBDIR=$ROOTDIR/lib/emacs
BINMOVE=ln
LIBMOVE=ln
EMACSNAME=emacs
OLDNAMES=FALSE
INSTALLMAN=TRUE
MANDIR=
INSTALLMACH=TRUE


# Let the settings file override those defaults if it exists
#
if [ -f $SETTINGS ]
    then . $SETTINGS
fi

