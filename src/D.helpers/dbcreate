:
#! /bin/sh  # if only this worked everywhere...
#
# dbcreate	creates the three empty files that the dbadd
#		helper and the Emacs database functions fill in
#
    unlink=false
    case $1 in
	    -u*)	unlink=true; shift	;;
    esac

    if [ $# = 0 ]
       then echo "usage: $0 [-u] dbfile [dbfile ...]"
	    echo "	-u unlink files before clearing them"
	    echo "		This protects databases that are linked"
	    echo "		from being emptied."
    fi


    for dbname
	do  if $unlink
		then
		    rm ${dbname}.dat
		    rm ${dbname}.dir
		    rm ${dbname}.pag
	    fi
	    > ${dbname}.dat
	    > ${dbname}.dir
	    > ${dbname}.pag
	done
