/****************************************************************\
*                                                                *
* sampledisp.h		sample display library for Cmacs demo    *
*                                                                *
\****************************************************************/

/* table header for table of the powers of n */
void table_header (n)
int n;
{
	printf("Table of the powers of %d\n", n);
	printf("Exponent\t\tResult\n");
}

/* print one line in a table of values */
void table_entry (x, n)
int	x, /* the exponent */
	n; /* the result */
{
	printf ("%d\t\t\t%d\n", x, n);
}
