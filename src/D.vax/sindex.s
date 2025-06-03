	.data
	.text
LL0:	.align	1
	.globl	_sindex
	.set	L45,0xf00
	.data
	.text
_sindex:
	.word	L45
	movl	4(ap),r11
	movl	8(ap),r10
	tstl	r11
	jeql	L99999
	tstb	(r11)
	jneq	L49
L99999:	clrl	r0
	ret
L49:	tstl	r10
	jeql	L99998
	tstb	(r10)
	jneq	L51
L99998:	movl	r11,r0
	ret
L51:	tstb	(r11)
	jeql	L99999
	cmpb	(r11)+,(r10)
	jneq	L51
	movl	r11,r9
	movl	r10,r8
L54:	incl	r8
	tstb	(r8)
	jeql	L55
	cmpb	(r8),(r9)+
	jeql	L54
L55:	tstb	(r8)
	jneq	L51
	subl3	$1,r11,r0
	ret

