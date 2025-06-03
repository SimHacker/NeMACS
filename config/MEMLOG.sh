: " MEMLOG.sh   turn malloc logging on (if TRUE) or off (if FALSE) "

# For DEBUGGING only; use MEMLOG.sh FALSE for normal operation.
# 
# If given an argument of TRUE, configures Emacs so it will produce a log file
# (/tmp/emalloc) listing all calls to malloc, realloc, and free.
# If given no argument, or an argument of FALSE (all caps!), disables
# malloc logging.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE   
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "Enabling malloc logging"
    else OTHER=TRUE	; echo "Disabling malloc logging"
fi
   

editor.sh ../src/emalloc.h << EOF
/ +++ /,/ --- /	g/^#.*LOGMALLOC/   s/$OTHER/$WANTED/p
EOF
