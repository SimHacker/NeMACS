cat $1
shift
for i
    do dd if=$i ibs=1 skip=4
    done

