: " NEWMALLOC.sh    use power-of-two malloc package"

# Run this script to customize your sources to generate an Emacs which uses a
# modified version of the CalTech power-of-two malloc.  If given no argument,
# or if given TRUE, uses the power-of-two malloc.  If given an argument of
# FALSE (all caps!), uses the malloc package supplied by the system library.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "Using system-supplied malloc package"
    else OTHER=TRUE	; echo "Using the power-of-two malloc package"
fi

# this will handle both enable and disable cases properly
#
editor.sh ../src/D.term/2malloc.h << --OOO--
/ +++ /,/ --- /	g;^/\*[ 	]*#define[ 	]*NEWMALLOC; s;^/\*;;p
/ +++ /,/ --- /	g;^#define[ 	]*NEWMALLOC; s;$OTHER;$WANTED;p
--OOO--
