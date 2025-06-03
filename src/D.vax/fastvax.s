 # fastvax.s
 #
 # written by :	Stephen J. Friedl
 #		Kent State University
 #		23-Jan-84
 #
 # these routines are MUCH faster than their corresponding
 # ones in C, but they only run on a Vax.
 #

 #
 # _strlen(string)
 #
 # returns the length of the given string.  Note:
 # won't work if the string is longer than 64K bytes.
 #
	.text
	.align	1
	.globl	_strlen
_strlen:.word	0x4			# save R2 only
	movl	4(ap),r2		# string arg to a register
	locc	$0,$0xFFFF,(r2)		# look for the '\0' character
	subl3	r2,r1,r0		# length = str - old
	ret

 #
 # _sindex(big, small)
 #
 # searches for a substring of `big' which matches small,
 # and returns a pointer to this substring.  If no matching
 # substring is found, return 0.
 #
#define		BA		r4	/* big string address */
#define		SA		r5	/* small string address */
#define		BL		r6	/* big string length */
#define		SL		r7	/* small string length */
	.align	1
	.globl	_sindex
_sindex:.word	0x00fc			# save r2 -> SL
	movl	8(ap), SA		# small -> SA
	movl	4(ap), BA		# big -> r8

 #
 # find the length of the strings by looking for '\0' at the end
 #
	locc	$0,$0xFFFF,(SA)		# find length of `small'
	subl3	SA,r1,SL		# ... to SL
	locc	$0,$0xFFFF,(BA)		# find length of `big'
	subl3	BA,r1,BL		# ... to BL
 #
 # now match it!  When it is done, z=1 if a match
 # was found, and r3 points one byte after the found
 # string in the big string.
 #
	matchc	SL,(SA),BL,(BA)		# matchc big.l,big.a,small.l,small.a
	beql	gotit			#
	clrl	r0			# didn't find it
	ret
gotit:	subl3	SL,r3,r0		# calculate the addr
	ret
