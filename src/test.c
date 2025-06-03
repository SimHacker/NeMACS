#define A 1
#if defined(A)
	A is defined
#endif
#define B 2
#undef B
#if   !defined(B) && defined(A)
	A is and  B isnt defined 
#endif

