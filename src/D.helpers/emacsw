: 'emacsw.sh	invoke emacs using non-standard library directories'

# This is initially installed as lib/emacs/emacsw.  The "nonstd" script
# edits the values of ELIBDIR and EPATH appropriately and installs it as
# "emacs", usually in some directory in PATH.
# It would be nice to use the ${corge=gralt} construct, but the shell turns
# on the eighth bit in such values! (at least on 4.2).
ELIBDIR=/usr/emacs/master/local/lib/emacs
EPATH=$ELIBDIR/maclib
export ELIBDIR EPATH

exec ${ELIBDIR}/emacs $*
