: "distperm.sh	change permissions and ownership throughout the distribution"

MODES=g+w,o-w
OWNER=root
GROUP=emacs

# run this from distribution root
if [ ! -d config ]
    then cd ..
fi
PATH=:/etc:$PATH    ; export PATH

echo "Fixing permissions=$MODES    owner=$OWNER	    group=$GROUP"
for i in `find . -type d -print`
    do	echo "Fixing $i"
	chmod +x $i
	(cd $i; chmod $MODES *; chgrp $GROUP *; chown $OWNER *)
    done

chmod +x config/*.sh
