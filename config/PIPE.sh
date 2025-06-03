: " PIPE.sh    force use of pipes for async child process communication"

# Run this script to customize your sources to force the use of the Unix pipe
# mechanism to communicate with asynchronous child processes (shell windows,
# background compilations by ^X-^E, etc.).  This will force pipes to be used
# even if the system would otherwise use some other mechanism, such as
# pseudo-terminals (ptys).  If given no argument, or an argument of TRUE,
# forces the use of pipes.  If given an argument of FALSE (all caps!), allows
# the choice of the preferred mechanism for the system.
# 

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=TRUE   
fi

# To enable, uncomment the PIPEcode line, make sure it defines it to TRUE, and
# comment out the PTYcode line.  To disable, just comment out the PIPEcode
# line.
# 

if [ $WANTED = TRUE ]
    then OTHER=FALSE ; echo "Forcing use of pipes for async processes"
	editor.sh ../src/Chan.h << --OOO--
/ +++ /,/ --- /	g;^/\*[ 	]*#define[ 	]*PIPEcode; s;^/\*;;p
/ +++ /,/ --- /	g;^#define[ 	]*PIPEcode; s;$OTHER;$WANTED;p
/ +++ /,/ --- /	g;^#define[ 	]*PTYcode; s;^;/*;p
--OOO--
    else OTHER=TRUE  ; echo "Not forcing use of pipes for async processes"
	editor.sh ../src/Chan.h << --OOO--
/ +++ /,/ --- /	g;^#define[ 	]*PIPEcode; s;^;/*;p
--OOO--
fi

