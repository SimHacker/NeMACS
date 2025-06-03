: "applyedit.sh		apply the editor commands saved by editor.sh"

# applyedit.sh translates the editor commands cached by editor.sh into a script
# which, when executed, will apply those commands to the proper files.  The
# script will not modify files that didn't actually change, to avoid
# unnecessary recompilation.

: "${EDITLOG=/dev/null}"	# file to log editor output (set by install)
: "${EDSCRIPT=EditSources.sh}"	# configuration edit script we will produce
: "${EDITCMD=editor.cache}"	# raw editor commands produced by editor.sh

EXECUTE=TRUE			# comment this line to disable auto execution

if [ ! -f $EDITCMD ]
    then echo "$0: Can't find cached editor commands ($EDITCMD)."
	 echo "    Try running config.sh instead of $0 directly."
	 exit 1
fi

rm  -f $EDSCRIPT		# remove the old script
echo "Generating editor script to configure sources"

# for all the files mentioned in the command file $EDITCMD
# get all the changes to the file in order from $EDITCMD
# save them in $EDSCRIPT which when executed will apply the changes
# and save the new file in $NFILE. If the file was changed, it will be 
# updated.
FILELIST=`awk '{ print $1 }' $EDITCMD | sort -u`

echo "# Editor script created  by $0 on `date`"	    >> $EDSCRIPT
for FILE in $FILELIST
    do echo "#     $FILE"			    >>$EDSCRIPT
    done

for FILE in $FILELIST
    do NFILE=${FILE}++

	cat >> $EDSCRIPT << VOARM
echo "-----------------"
echo "editing $FILE"
ed - $FILE << EOF
`grep "$FILE" $EDITCMD | sed 's/[^ ]* //'`
w $NFILE
q
EOF
if cmp -s $FILE $NFILE
   then echo "No change; not updating $FILE"
       rm -f $NFILE
elif [ -s $NFILE ]
   then echo "updating $FILE"
        mv $NFILE $FILE
   else echo "ERROR: edit of $FILE failed -- aborting" 1>&2
        exit 1
fi
VOARM
    done

# We remove the cache file so that editor.sh will not append to it
# accidentally should it be invoked by hand later.
#
rm -f $EDITCMD

# Run the script to change the sources, or tell the user how.
#
if [ x$EXECUTE = xTRUE ]
    then echo "Applying editor commands to source files"
	 sh $EDSCRIPT >$EDITLOG && rm -f $EDSCRIPT
    else echo "Type '"sh $EDSCRIPT"' to apply changes to the source files."
fi
