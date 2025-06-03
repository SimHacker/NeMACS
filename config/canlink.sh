: "canlink.sh		test for cross-device link"

# usage: canlink.sh directory

# returns 0 (success) if files in the current filesystem may
# be hard-linked to files in the given directory.
# 
# This tries to link itself from here to the given directory.
# If we fail, then it must be due to cross-device link so we
# tell config to use cp instead of ln.  Will return true to
# it's caller if the test link is successful, otherwise
# false.
# 
# AJ Broderick [13-Sept-1988]

BINDIR=$1
#echo "canlink: In directory:" $1

if ln ./canlink.sh $BINDIR/canlink.sh > /dev/null 2>&1
	then rm $BINDIR/canlink.sh
	     #echo "TRUE"
	     exit 0
	else #echo "FALSE"
	     #prompt.sh "Can't link from "$PWD
	     #prompt.sh " to "
	     #echo $BINDIR
	     exit 1
fi

