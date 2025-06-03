: " MEMSTATS.sh    enable or disable memory usage stats collection "

# If given no argument, or if given FALSE,  configures Emacs so
# it will not collect memory usage statistics.  If given an
# argument of TRUE, configures Emacs so it will collect memory
# usage statistics, which will be available through the MLisp
# functions memory-allocation-statistics and memory-in-use.

if [ $# != 0 ]
    then WANTED=$1
    else WANTED=FALSE
fi

if [ $WANTED = TRUE ]
    then OTHER=FALSE	; echo "Enabling collection of memory stats"
    else OTHER=TRUE	; echo "Disabling collection of memory stats"
fi
   
editor.sh ../src/2malloc.h << EOF
/ +++ /,/ --- /	g/^#define[ 	]*MSTATS/ s/$OTHER/$WANTED/p
EOF

