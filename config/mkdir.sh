: "mkdir.sh		generic directory maker"

# During Emacs installation we often need to make the directories of a pathname of 
# an arbitrary length.  On some machines, you can do this by invoking mkdir(1) with
# and argument of -p as well as the pathname.
# What mkdir.sh will do is take a pathname of arbitrary length and break it down
# into its discrete directories and make those in turn as needed.

# BUGS:  This has a limit of 5 directories and the loop goes through
#	 five iterations whether it needs to or not.  This is because
#	 I could not figure out how to use the "while" builtin.
#
#	 also, I cannot figure out how to make this script stop trying
#	 to "mkdir ."  how can I do: if ($i == ".") then shift?

# AJ Broderick 15-Jun-89

DIR=$1
for i in 1 2 3 4 5 6 7 8 9 
do
    DIRLIST=$DIR" "$DIRLIST
    DIR=`dirname $DIR`
done

for i in $DIRLIST
do
    if [ ! -d $i ]
	then mkdir $i
	     echo "Creating directory: "$i
    fi
done
