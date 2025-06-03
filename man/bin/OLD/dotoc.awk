#  dotoc.awk  05 Feb 87  rnj
#
#  input line format:  TOC \t pagenum \t headerlevel \t headernum \t header

BEGIN  {
	FS = "\t";
}

/^TOC[^U]/  {
	if ($3 == "H" )  {
		print ".ne 5v";
		print ".sp 1.25v";
		print ".ps 14"
		printf("\\fB%s\t%s  \t%s\\fP\n", $4, $5, $2);
		print ".ps 10"
		print ".sp .75v";
	} else  {
		# $3 should always be >= 2 but just in case
		if ($3 <= 2)
			indent = 0;
		else	indent = ($3 - 2) * 5;
		printf("%s\t\\h'%dn'%s  \t%s\n", $4, indent, $5, $2);
	}
}

/^TOCUN/  {
	# $3 should always be >= 2 but just in case
	if ($3 <= 2)
		indent = 0;
	else	indent = ($3 - 2) * 5;
	printf("\t\\h'%dn'%s  \t%s\n", indent, $5, $2);
}

