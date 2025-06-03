/**************************************************************\
*							       *
* table.c			sample program for Cmacs demo  *
*                                                              *
\**************************************************************/
#include <ctype.h>
#include <stdio.h>
#define BASE		0
#define TABLEENTRIES	10

main (argc, argv)
int	argc;
char	*argv[];
{
	int i;
	int x = 0; 

	if (argv[1] != NULL) 
	    x = atoi(argv[1]);
	
	table_header(x);
	for (i = 1; i <= TABLEENTRIES; ++i) {
		table_entry(i, power(x, i));
	}
}

