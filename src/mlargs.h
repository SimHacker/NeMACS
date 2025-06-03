/* mlargs.h		interface to MLisp argument passing mechanism
 *
 * This file uses pointers to structures defined in:
 *      mlvars.h	BINDING, VARIABLENAME, Expression, ReleaseExpr
 *	exob.h		struct exob
 */

#if	FULL_EMACS

/***************************************************************************\
* 									    *
* 	    macros that map exob arguments to MLisp arguments		    *
* 									    *
\***************************************************************************/

/* Although MLisp currently uses the same argument passing mechanism used by
 * all exobs, this may not always be the case... 
 */

#define ArgNum		EI.Nis
					/* current argument number which is
					 * the position in the arg list of the
					 * next argument that would be read by
					 * ProcArg, getword, etc.  This is a
					 * read-only quantity; don't change
					 * it!
					 */

#define CurrentArg	EI.ArgN		/* current argument */

#define ArgLimit	EI.ArgMax
					/* no args after this address; it lies
					 * just after the last argument to the
					 * function currently being exeucted.
					 */

#define ArgsAreLeft()	    (EI.ArgN < EI.ArgMax)
#define ExecutingMLisp	    (EI.FuncName != NULLCHARP)

#define StepToNextArg()	    if(NLINT) { \
    EI.Nis++; EI.ArgN = (char *) NextIStatement (EI.ArgN); } else

#define StepToArgN(n)	    if(NLINT) { \
    if (n < EI.Nis) { EI.ArgN = EI.Arg1; EI.Nis = 1; } \
    while (n > EI.Nis && ArgsAreLeft()) StepToNextArg ();} else
#define ArgIsWord()	    (((I_STATEMENT *) EI.ArgN)->op == op_word)
#define ArgIsString()	    (((I_STATEMENT *) EI.ArgN)->op == op_string)

/***************************************************************************\
* 									    *
* 		Extension language result value manipulation		    *
* 									    *
\***************************************************************************/

extern Expression GlobalValue;	    /* Storage for the value of the last
				     * expression evaluated.
				     */
#define MLvalue (&GlobalValue)	    /* Define to simplify accessing the */
				    /*   global mlisp return structure. */

/********  macros to access the extension language interface variable  ******/

#define INLINEVoidResult    FALSE   /* true to use inline VoidResult */
				    /* macro instead of function */

#define ResultString		MLvalue->exp_string
#define ResultLength		MLvalue->exp_strlen
#define	ResultInteger		MLvalue->exp_int
#define ResultMarker		MLvalue->exp_marker
#define ResultArray		MLvalue->exp_array
#define ResultArraySize		MLvalue->exp_arsize
#define ResultRefCnt		MLvalue->exp_refcnt
#define ResultType		MLvalue->exp_type
#define ResultFree		MLvalue->exp_release

#define ResultIsString		(ResultType == IsString)
#define ResultIsInteger		(ResultType == IsInteger)
#define ResultIsMarker		(ResultType == IsMarker)
#define ResultIsArray		(ResultType == IsArray)
#define ResultIsVoid		(ResultType == IsVoid)

/* FREE and NOFREE given as arg to SetResultFree, SetResultString,
 * SetResultCString, SetResultMarker
 */
#define FREE	    TRUE
#define NOFREE	    FALSE

#define SetResultFree(free)	ResultFree = (free)

#define SetResultInteger(i)	if(NLINT){ResultInteger=(i);\
				      ResultType = IsInteger;}else
#define SetResultMarker(m,free)	if(NLINT){ResultType = IsMarker;\
				      ResultMarker = (m);\
				      SetResultFree(free); } else
#define SetResultString(s,free)	if(NLINT){ResultLength =\
					 strlen(ResultString = (s));\
				      ResultType = IsString;\
				      SetResultFree(free); } else
#define SetResultCString(s,l,free) if(NLINT){ResultString=(s);\
				      ResultLength=(l);ResultType = IsString;\
				      SetResultFree(free); } else
#define SetResultLength(l)	ResultLength = (l)
#define SetResultArray(a, s)	if(NLINT){ResultArray = (a);\
				      ResultArraySize = (s);\
				      ResultType = IsArray;} else
#define SetResultVoid()		ResultType = IsVoid
#define SetResultRefCnt(n)	ResultRefCnt = n

#define FreeResult()		ReleaseExpr(MLvalue)
#if INLINEVoidResult
#define VoidResult()		if(NLINT){FreeResult(); SetResultVoid();} else
#endif

#define	    PrintResult()	PrintExpValue(MLvalue, FALSE)


#endif	/* FULL_EMACS */

/***************************************************************************\
* 									    *
* 	      extern declarations for arg-related functions		    *
* 									    *
\***************************************************************************/

extern int	     EvalArg();		/* Evaluate the n'th argument */
extern int           HasArg();		/* Returns TRUE iff the function has
					 * an n'th arg.  Positions ArgN and
					 * Nis at that arg.
					 */
extern bufpos        NumericArg();	/* Returns n'th arg as integer */
extern int           StringArg();	/* Returns n'th arg as string */
extern struct exob  *ProcArg();		/* Reads a procedure name argument */
extern struct exob  *FunCallArg ();	/* returns Exob from MLisp arg that is
					 * a function call
					 */
#if	FULL_EMACS
extern Expression	   *ArrayArg();	/* returns n'th arg as array*/
extern struct VariableName *VnameArg();	/* Read variable name argument */
extern struct Binding	   *GetArg1();	/* Convert to integer the first
					 * argument, which must be a numeric
					 * variable
					 */
#endif
