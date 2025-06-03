: " USESTDIN.sh    use only stdin for input (no async processes)"

# Run this script to customize your sources to use only standard input as the
# input stream.  This disallows asynchronous processes.
# If given no argument, or an argument of TRUE, enables only stdin.  If
# given an argument of FALSE (all caps!), allows the choice of the preferred
# input mechanism for the system, depending on the type of asynchronous process
# channel used.
# 

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi
if [ x$WANTED = xFALSE ]
    then OTHER=TRUE;
	echo "Keyboard input mechanism allows async processes"
    else OTHER=FALSE;
	echo "Keyboard input uses stdin; no support for async processes"
fi

../config/ASYNCPROC.sh $OTHER

editor.sh ../src/iobuf.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*USESTDIN; s;$OTHER;$WANTED;p
--OOO--
