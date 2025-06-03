#  doindex.awk  06 Feb 87  rnj
#
#  input line format:	INDEX \t entry \t pagenum
#
#  Makefile must insure that lines are sorted and unique, and
#  that the last line of input is a throwaway.  Suggested sort:
#	sort -u -t\t +1df -2 +2n

BEGIN	{
    FS = "\t";
}

/CHAPTER/  {
    next;
}

{
    if ($2 == lastentry)  {
	pagelist = pagelist ", " $3;
	next;
    }

    if (entry) {	
	print "\&" entry "  " pagelist;
	print ".br";
	lastentry = $2;
	pagelist = $3;
    }

    if (split($2, e, ",") > 1)  {
	if (e[1] != key)  {
	    key = e[1];
	    print "\&" key ",";
	    print ".br"
	}
	entry = "\\h'3n'" e[2] e[3] e[4] e[5];
    } else
	entry = key = $2;
}

