: "docscript.sh	explodes flattened document into info nodes"
#
# usage:    docscript <flatfile> [<database>] [<nodeset>]
#
# prints database script on stdout

flatfile=$1
if [ $# -ge 2 ]
   then db=$2
   else db=info
fi
if [ $# -ge 3 ]
    then nodeset=$3
    else nodeset=nodeset
fi

cat >/tmp/explode.awk <<AWKEND
BEGIN	{
	#get the preface
	print "dbadd $db \"$nodeset:preface\" <<\"</FoO ThE bAr/>\"" > "level0";
	s = 0; SC_counter = 0;
	}

\$1 ~ /^.SC\$/	{
	SC_counter = \$2;
	menu[SC_counter] = 0;
	node = substr (\$0,length(\$1 \$2) +4, length(\$0) - length(\$1 \$2) - 4);
	if (menu[SC_counter - 1] == 0) {
		print "* menu:" >> "level" SC_counter - 1;
		menu[SC_counter - 1] = 1; }
	print "* " node "::" >> "level" SC_counter - 1;
	print "dbadd $db \"$nodeset:" node "\" <<\"</FoO ThE bAr/>\"" >> "level" \$2;
	next;
		}

\$1 ~ /^.SE\$/	{
	SC_counter = \$2;
	if (menu[SC_counter] == 0) {
		print "* menu:" >> "level" SC_counter; }
	menu[SC_counter] = 0;
	print "</FoO ThE bAr/>" >> "level" \$2;
	next;
		}

{print >> "level" SC_counter}

END	{
	print "</FoO ThE bAr/>" >> "level0";
	}
AWKEND
awk -f /tmp/explode.awk $flatfile
cat level*
rm level* /tmp/explode.awk
