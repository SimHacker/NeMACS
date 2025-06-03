: "prompt.sh	print a prompt without newline "

if [ -f /bin/uname ]
    then echo 1>&2 "$1\c"	    # system V
    else echo 1>&2 -n "$1"	    # bsd
fi
