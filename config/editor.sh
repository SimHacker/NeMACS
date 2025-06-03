: "editor.sh	save ed commands for later processing by applyedit.sh "

# This accepts ed commands on standard input and a filename as an argument.
# If no argument is given to it, it creates an empty cache file into which
# later invocations will store editor commands.
# If the cache file exists, then each invocation of editor.sh that is
# given a filename appends editor commands to the cache file,
# preceded by that file name on each line.  Later, applyedit.sh will use
# the contents of the cache file to generate a script that invokes ed to
# modify the given file.
#
# If editor.sh is invoked with a filename argument without first having
# been invoked with none, the cache file will not have been created.
# Instead of caching the command in the file, it executes it immediately.
# Thus, scripts that make many edits to the same file separately
# can arrange to cache their edits by first calling editor.sh with no argument,
# invoking editor.sh once for each file, and then invoking applyedit.sh to
# actually change the files.  Scripts that make only one edit to a file can
# simply invoke editor.sh once with a file argument.

: "${EDITCMD=editor.cache}"	# we might inherit cmd tmp name in environment

# if no argument present, clear the command file.  This ensures it is present
# so we'll append to it next time we're called with a file argument.
#
if [ $# = 0 ] 
   then > $EDITCMD
        exit 0 
fi

FILE=$1

# if $EDITCMD is present, then cache the commands for later application by
# applyedit.sh.  Otherwise, assume we were invoked interactively, and
# apply the editor command immediately.
#
if [ -f $EDITCMD ]
    then sed "s;^;$FILE ;" >> $EDITCMD
    else echo "editing $FILE"
	 NFILE=${FILE}++
	 (cat; echo "w $NFILE"; echo "q") | ed - $FILE
	 if cmp -s $FILE $NFILE
	    then echo "  No change; not updating $FILE"
		rm -f $NFILE
	    else echo "  Updating $FILE"
		mv $NFILE $FILE
	 fi
fi

exit 0
