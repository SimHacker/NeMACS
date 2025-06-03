/*************************************************************\
*                                                             *
* samplemath.h		sample math library for Cmacs demo    *
*                                                             *
\*************************************************************/

/* raise x to nth power */
int power (x, n)
int x, n;
{
	int result;

	for (result = 1; n > 0; --n)
		result *= x;
	return (result);
}
