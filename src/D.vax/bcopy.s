# D.vax/bcopy.s	    VAX-specific byte manipulation functions
#
# Under 4.[23]bsd, these functions are already in the C library, but these
# vax-tailored versions should be faster.
#
# bcopy (from, to, count) char *from, *to; int count;
#
#	Copy "count" bytes from "from" to "to"; not guaranteed to
#	work if "from" and "to" overlap.
#
# bcmp (s1, s2, len) char *s1, *s2; int len;
#
#	Compare n bytes, return 0 iff equal
#	NOTE: This is not general, and does not work for strings > 64k,
#	      because Emacs only uses it for strings < 64k.

	.align	2
	.globl	_bcopy
_bcopy:
	.word	0
	movl	4(ap),r1		# r1 = from
	movl	8(ap),r3		# r3 = to
	brb	2f
1:
	subl2	r0,12(ap)		# count-=65535 (bytes moved this time)
	movc3	r0,(r1),(r3)		# r1, r3 magically point to next 65K
2:
	movzwl	$65535,r0
	cmpl	12(ap),r0		# <= 65535 bytes to move?
	jgtr	1b			# brif not, move 65535 and try again
	movc3	12(ap),(r1),(r3)	# move up to 65535 bytes
	ret

	.align	2
	.globl	_bcmp
_bcmp:
	.word	0
	# note: this depends on len being <= 65535, but it always is
	# because we're only called from compile.c.
	cmpc3	12(ap),*4(ap),*8(ap)	# swooosh!
	ret
