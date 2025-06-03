dbadd troff "troffwords:alias" <<"</FoO ThE bAr/>"
Node: alias

raw	alias a b	make b an alias for macro, request, or register a
</FoO ThE bAr/>
dbadd troff "troffwords:kern" <<"</FoO ThE bAr/>"
Node: kern

raw	kern mode	adjust fit of characters; mode = on|off
</FoO ThE bAr/>
dbadd troff "troffwords:hyxd" <<"</FoO ThE bAr/>"
Node: hyxd

raw	hyxd mode	use exception dictionary; mode = on|off
</FoO ThE bAr/>
dbadd troff "troffwords:ffam" <<"</FoO ThE bAr/>"
Node: ffam

raw	ffam family	set typeface family implid by R I B BI
</FoO ThE bAr/>
dbadd troff "troffwords:(ga" <<"</FoO ThE bAr/>"
Node: (ga

raw	\(ga		grave accent
</FoO ThE bAr/>
dbadd troff "troffwords:(aa" <<"</FoO ThE bAr/>"
Node: (aa

raw	\(aa		acute accent
</FoO ThE bAr/>
dbadd troff "troffwords:wh" <<"</FoO ThE bAr/>"
Node: wh

raw	wh N a		page trap; invoke macro a at position N from bottom
</FoO ThE bAr/>
dbadd troff "troffwords:vs" <<"</FoO ThE bAr/>"
Node: vs

raw	vs N		set inter-line leading space to N
</FoO ThE bAr/>
dbadd troff "troffwords:ul" <<"</FoO ThE bAr/>"
Node: ul

raw	ul N		switch to font specified by uf for N input lines
</FoO ThE bAr/>
dbadd troff "troffwords:uf" <<"</FoO ThE bAr/>"
Node: uf

raw	uf F		set font for ul to F; default is I
</FoO ThE bAr/>
dbadd troff "troffwords:tr" <<"</FoO ThE bAr/>"
Node: tr

raw	tr abcd		translate a to b, etc., on output
</FoO ThE bAr/>
dbadd troff "troffwords:tm" <<"</FoO ThE bAr/>"
Node: tm

raw	tm string	output string to stderr
</FoO ThE bAr/>
dbadd troff "troffwords:tl" <<"</FoO ThE bAr/>"
Node: tl

raw	tl	three part title
</FoO ThE bAr/>
dbadd troff "troffwords:ti" <<"</FoO ThE bAr/>"
Node: ti

raw	ti N		set temporary indent to N
</FoO ThE bAr/>
dbadd troff "troffwords:tc" <<"</FoO ThE bAr/>"
Node: tc

raw	tc c		set tab repetition character to c
</FoO ThE bAr/>
dbadd troff "troffwords:ta" <<"</FoO ThE bAr/>"
Node: ta

raw	ta Nt		set tab to N adjusted left, unless t=R or C
</FoO ThE bAr/>
dbadd troff "troffwords:sy" <<"</FoO ThE bAr/>"
Node: sy

raw	sy shellcmd	execute cmdline and return.  .! = .sy
</FoO ThE bAr/>
dbadd troff "troffwords:sv" <<"</FoO ThE bAr/>"
Node: sv

raw	sv N		allocate contiguous vertical space N
</FoO ThE bAr/>
dbadd troff "troffwords:ss" <<"</FoO ThE bAr/>"
Node: ss

raw	ss N		set space character size to N/36 em
</FoO ThE bAr/>
dbadd troff "troffwords:sp" <<"</FoO ThE bAr/>"
Node: sp

raw	sp N		move base-line down N
</FoO ThE bAr/>
dbadd troff "troffwords:so" <<"</FoO ThE bAr/>"
Node: so

troff	so	source from (ie, include) file
</FoO ThE bAr/>
dbadd troff "troffwords:rt" <<"</FoO ThE bAr/>"
Node: rt

raw	rt		return (upward) to previous mark
</FoO ThE bAr/>
dbadd troff "troffwords:rs" <<"</FoO ThE bAr/>"
Node: rs

raw	rs		restore space mode
</FoO ThE bAr/>
dbadd troff "troffwords:rr" <<"</FoO ThE bAr/>"
Node: rr

raw	rr R		remove register R
</FoO ThE bAr/>
dbadd troff "troffwords:rn" <<"</FoO ThE bAr/>"
Node: rn

raw	rn a b		remove request, macro, or string a to b
</FoO ThE bAr/>
dbadd troff "troffwords:rm" <<"</FoO ThE bAr/>"
Node: rm

raw	rm a		remove request, macro, or string a
</FoO ThE bAr/>
dbadd troff "troffwords:rd" <<"</FoO ThE bAr/>"
Node: rd

raw	rd prompt	read insertion from stdin
</FoO ThE bAr/>
dbadd troff "troffwords:ps" <<"</FoO ThE bAr/>"
Node: ps

raw	ps N		set point size to N
</FoO ThE bAr/>
dbadd troff "troffwords:po" <<"</FoO ThE bAr/>"
Node: po

raw	po N		left margin offset by N
</FoO ThE bAr/>
dbadd troff "troffwords:pn" <<"</FoO ThE bAr/>"
Node: pn

raw	pn N		number next page N
</FoO ThE bAr/>
dbadd troff "troffwords:pm" <<"</FoO ThE bAr/>"
Node: pm

raw	pm t		print macro names and sizes; if t print total size
</FoO ThE bAr/>
dbadd troff "troffwords:pl" <<"</FoO ThE bAr/>"
Node: pl

raw	pl N		set page length to N
</FoO ThE bAr/>
dbadd troff "troffwords:pi" <<"</FoO ThE bAr/>"
Node: pi

raw	pi prog		pipe output to program prog
</FoO ThE bAr/>
dbadd troff "troffwords:pc" <<"</FoO ThE bAr/>"
Node: pc

raw	pc	page number
</FoO ThE bAr/>
dbadd troff "troffwords:os" <<"</FoO ThE bAr/>"
Node: os

raw	os		allocate deferred contiguous vertical space
</FoO ThE bAr/>
dbadd troff "troffwords:nx" <<"</FoO ThE bAr/>"
Node: nx

raw	nx filename	change to file filename
</FoO ThE bAr/>
dbadd troff "troffwords:ns" <<"</FoO ThE bAr/>"
Node: ns

raw	ns		set no-space mode on
</FoO ThE bAr/>
dbadd troff "troffwords:nr" <<"</FoO ThE bAr/>"
Node: nr

raw	nr R N M	set number register R to N; autoincrement M
</FoO ThE bAr/>
dbadd troff "troffwords:nn" <<"</FoO ThE bAr/>"
Node: nn

raw	nn N		do not number next N lines
</FoO ThE bAr/>
dbadd troff "troffwords:nm" <<"</FoO ThE bAr/>"
Node: nm

raw	nm N		line number mode on; next output line is N
</FoO ThE bAr/>
dbadd troff "troffwords:nh" <<"</FoO ThE bAr/>"
Node: nh

raw	nh		no hyphenation
</FoO ThE bAr/>
dbadd troff "troffwords:nf" <<"</FoO ThE bAr/>"
Node: nf

raw	nf		no filling or adjusting of output lines
</FoO ThE bAr/>
dbadd troff "troffwords:ne" <<"</FoO ThE bAr/>"
Node: ne

raw	ne N		need N vertical space
</FoO ThE bAr/>
dbadd troff "troffwords:na" <<"</FoO ThE bAr/>"
Node: na

raw	na		no adjusting of output lines
</FoO ThE bAr/>
dbadd troff "troffwords:mk" <<"</FoO ThE bAr/>"
Node: mk

raw	mk		mark current vertical position
</FoO ThE bAr/>
dbadd troff "troffwords:mc" <<"</FoO ThE bAr/>"
Node: mc

raw	mc c N		set margin character
</FoO ThE bAr/>
dbadd troff "troffwords:lt" <<"</FoO ThE bAr/>"
Node: lt

raw	lt	length of title is N units
</FoO ThE bAr/>
dbadd troff "troffwords:ls" <<"</FoO ThE bAr/>"
Node: ls

raw	ls N		multiply leading by N for each line
</FoO ThE bAr/>
dbadd troff "troffwords:ll" <<"</FoO ThE bAr/>"
Node: ll

raw	ll N		set line-length to N
</FoO ThE bAr/>
dbadd troff "troffwords:lg" <<"</FoO ThE bAr/>"
Node: lg

raw	lg N		ligature mode on if N > 0
</FoO ThE bAr/>
dbadd troff "troffwords:lc" <<"</FoO ThE bAr/>"
Node: lc

raw	lc c		set leader repetition character to c
</FoO ThE bAr/>
dbadd troff "troffwords:it" <<"</FoO ThE bAr/>"
Node: it

raw	it N a		input-line-count trap; invoke macro a after N lines
</FoO ThE bAr/>
dbadd troff "troffwords:in" <<"</FoO ThE bAr/>"
Node: in

raw	in N		set indent to N
</FoO ThE bAr/>
dbadd troff "troffwords:ig" <<"</FoO ThE bAr/>"
Node: ig

raw	ig b		ignore till call of b
</FoO ThE bAr/>
dbadd troff "troffwords:if" <<"</FoO ThE bAr/>"
Node: if

raw	if	cond (> 0), !cond (<= 0), 'a'b' (a==b), !'a'b' (a!=b)
</FoO ThE bAr/>
dbadd troff "troffwords:ie" <<"</FoO ThE bAr/>"
Node: ie

raw	ie	'if' portion of if-else; syntax same as if
</FoO ThE bAr/>
dbadd troff "troffwords:hy" <<"</FoO ThE bAr/>"
Node: hy

raw	hy N		hyphenate in mode N
</FoO ThE bAr/>
dbadd troff "troffwords:hw" <<"</FoO ThE bAr/>"
Node: hw

raw	hw word1	user-specified hyphenation exception words
</FoO ThE bAr/>
dbadd troff "troffwords:hc" <<"</FoO ThE bAr/>"
Node: hc

raw	hc c		hyphen-point indicator character is c; default \%
</FoO ThE bAr/>
dbadd troff "troffwords:ft" <<"</FoO ThE bAr/>"
Node: ft

raw	ft F		change font to F
</FoO ThE bAr/>
dbadd troff "troffwords:fp" <<"</FoO ThE bAr/>"
Node: fp

raw	fp N F		make N an alias for font F
</FoO ThE bAr/>
dbadd troff "troffwords:fl" <<"</FoO ThE bAr/>"
Node: fl

raw	fl		flush output buffer
</FoO ThE bAr/>
dbadd troff "troffwords:fi" <<"</FoO ThE bAr/>"
Node: fi

raw	fi		fill output lines
</FoO ThE bAr/>
dbadd troff "troffwords:fc" <<"</FoO ThE bAr/>"
Node: fc

raw	fc a b		set field delimiter a and pad character b
</FoO ThE bAr/>
dbadd troff "troffwords:ex" <<"</FoO ThE bAr/>"
Node: ex

raw	ex		exit
</FoO ThE bAr/>
dbadd troff "troffwords:ev" <<"</FoO ThE bAr/>"
Node: ev

raw	ev N		switch environments; N = 0,1,2
</FoO ThE bAr/>
dbadd troff "troffwords:eo" <<"</FoO ThE bAr/>"
Node: eo

raw	eo		turn off escape character mechanism
</FoO ThE bAr/>
dbadd troff "troffwords:em" <<"</FoO ThE bAr/>"
Node: em

raw	em a		at end invoke macro a
</FoO ThE bAr/>
dbadd troff "troffwords:el" <<"</FoO ThE bAr/>"
Node: el

raw	el	'else' portion of if-else
</FoO ThE bAr/>
dbadd troff "troffwords:ec" <<"</FoO ThE bAr/>"
Node: ec

raw	ec c		set escape character to c; default is \
</FoO ThE bAr/>
dbadd troff "troffwords:dt" <<"</FoO ThE bAr/>"
Node: dt

raw	dt N a		diversion trap; invoke macro a at position N
</FoO ThE bAr/>
dbadd troff "troffwords:ds" <<"</FoO ThE bAr/>"
Node: ds

troff	ds  define string, for later substitution by \* or \*(
</FoO ThE bAr/>
dbadd troff "troffwords:di" <<"</FoO ThE bAr/>"
Node: di

raw	di a		divert output to macro a
</FoO ThE bAr/>
dbadd troff "troffwords:de" <<"</FoO ThE bAr/>"
Node: de

raw	de a b		define macro a; end at call of b
</FoO ThE bAr/>
dbadd troff "troffwords:da" <<"</FoO ThE bAr/>"
Node: da

raw	da a		divert and append to a
</FoO ThE bAr/>
dbadd troff "troffwords:cu" <<"</FoO ThE bAr/>"
Node: cu

raw	cu N		like ul
</FoO ThE bAr/>
dbadd troff "troffwords:cs" <<"</FoO ThE bAr/>"
Node: cs

raw	cs F N M	font F made monospace
</FoO ThE bAr/>
dbadd troff "troffwords:ch" <<"</FoO ThE bAr/>"
Node: ch

raw	ch a N		change trap a position to N
</FoO ThE bAr/>
dbadd troff "troffwords:cf" <<"</FoO ThE bAr/>"
Node: cf

raw	cf file		copy file verbatim to output
</FoO ThE bAr/>
dbadd troff "troffwords:ce" <<"</FoO ThE bAr/>"
Node: ce

raw	ce N		center next N input lines
</FoO ThE bAr/>
dbadd troff "troffwords:cc" <<"</FoO ThE bAr/>"
Node: cc

raw	cc c		set control character to c; default is . (period)
</FoO ThE bAr/>
dbadd troff "troffwords:c2" <<"</FoO ThE bAr/>"
Node: c2

raw	c2 c		set no-break control character to c; default is '
</FoO ThE bAr/>
dbadd troff "troffwords:br" <<"</FoO ThE bAr/>"
Node: br

raw	br		break; end of filled block
</FoO ThE bAr/>
dbadd troff "troffwords:bp" <<"</FoO ThE bAr/>"
Node: bp

raw	bp N		begin new page, number N
</FoO ThE bAr/>
dbadd troff "troffwords:bd" <<"</FoO ThE bAr/>"
Node: bd

raw	bd S F N	if current font is F embolden special fonts N-1
</FoO ThE bAr/>
dbadd troff "troffwords:as" <<"</FoO ThE bAr/>"
Node: as

raw	as a string	append string to string a
</FoO ThE bAr/>
dbadd troff "troffwords:am" <<"</FoO ThE bAr/>"
Node: am

raw	am a b		append to macro
</FoO ThE bAr/>
dbadd troff "troffwords:af" <<"</FoO ThE bAr/>"
Node: af

raw	af R c		assign format to register R (c=1,i,I,a,A)
</FoO ThE bAr/>
dbadd troff "troffwords:ad" <<"</FoO ThE bAr/>"
Node: ad

raw	ad c		adjust output lines with mode c
</FoO ThE bAr/>
dbadd troff "troffwords:]<" <<"</FoO ThE bAr/>"
Node: ]<

ms	[<	for refer -s or -e
</FoO ThE bAr/>
dbadd troff "troffwords:]-" <<"</FoO ThE bAr/>"
Node: ]-

ms	]-	source file for refer
</FoO ThE bAr/>
dbadd troff "troffwords:XS" <<"</FoO ThE bAr/>"
Node: XS

ms	XS	table of contents
</FoO ThE bAr/>
dbadd troff "troffwords:XP" <<"</FoO ThE bAr/>"
Node: XP

ms	XP	exdented paragraph
</FoO ThE bAr/>
dbadd troff "troffwords:XK" <<"</FoO ThE bAr/>"
Node: XK

ms	XK	internal (used by keep)
</FoO ThE bAr/>
dbadd troff "troffwords:XF" <<"</FoO ThE bAr/>"
Node: XF

ms	XF	actually print footnote
</FoO ThE bAr/>
dbadd troff "troffwords:XD" <<"</FoO ThE bAr/>"
Node: XD

ms	XD	real display macro (internal)
</FoO ThE bAr/>
dbadd troff "troffwords:UX" <<"</FoO ThE bAr/>"
Node: UX

ms	UX	UNIX macro
</FoO ThE bAr/>
dbadd troff "troffwords:UL" <<"</FoO ThE bAr/>"
Node: UL

ms	UL	underline in troff
</FoO ThE bAr/>
dbadd troff "troffwords:TS" <<"</FoO ThE bAr/>"
Node: TS

ms	TS	source file for tbl
</FoO ThE bAr/>
dbadd troff "troffwords:TM" <<"</FoO ThE bAr/>"
Node: TM

ms	TM	thesis mode (sources ms.ths)
</FoO ThE bAr/>
dbadd troff "troffwords:TL" <<"</FoO ThE bAr/>"
Node: TL

ms	TL	redefs (internal)
</FoO ThE bAr/>
dbadd troff "troffwords:TA" <<"</FoO ThE bAr/>"
Node: TA

ms	TA	set default tabs
</FoO ThE bAr/>
dbadd troff "troffwords:SM" <<"</FoO ThE bAr/>"
Node: SM

ms	SM	smaller
</FoO ThE bAr/>
dbadd troff "troffwords:SH" <<"</FoO ThE bAr/>"
Node: SH

ms	SH	section header
</FoO ThE bAr/>
dbadd troff "troffwords:RT" <<"</FoO ThE bAr/>"
Node: RT

ms	RT	reset (at new paragraph)
</FoO ThE bAr/>
dbadd troff "troffwords:RS" <<"</FoO ThE bAr/>"
Node: RS

ms	RS	right shift
</FoO ThE bAr/>
dbadd troff "troffwords:RQ" <<"</FoO ThE bAr/>"
Node: RQ

ms	RQ	real keep release
</FoO ThE bAr/>
dbadd troff "troffwords:RP" <<"</FoO ThE bAr/>"
Node: RP

ms	RP	released paper format
</FoO ThE bAr/>
dbadd troff "troffwords:RE" <<"</FoO ThE bAr/>"
Node: RE

ms	RE	retreat left
</FoO ThE bAr/>
dbadd troff "troffwords:RC" <<"</FoO ThE bAr/>"
Node: RC

ms	RC	undocumented, multi-column related (internal?)
</FoO ThE bAr/>
dbadd troff "troffwords:RA" <<"</FoO ThE bAr/>"
Node: RA

ms	RA	redefine abstract
</FoO ThE bAr/>
dbadd troff "troffwords:QP" <<"</FoO ThE bAr/>"
Node: QP

ms	QP	quote paragraph
</FoO ThE bAr/>
dbadd troff "troffwords:PT" <<"</FoO ThE bAr/>"
Node: PT

ms	PT	page titles
</FoO ThE bAr/>
dbadd troff "troffwords:PP" <<"</FoO ThE bAr/>"
Node: PP

ms	PP	regular paragraph
</FoO ThE bAr/>
dbadd troff "troffwords:P1" <<"</FoO ThE bAr/>"
Node: P1

ms	P1	PT on 1st page
</FoO ThE bAr/>
dbadd troff "troffwords:OH" <<"</FoO ThE bAr/>"
Node: OH

ms	OH	odd page header
</FoO ThE bAr/>
dbadd troff "troffwords:OF" <<"</FoO ThE bAr/>"
Node: OF

ms	OF	odd page footer
</FoO ThE bAr/>
dbadd troff "troffwords:NP" <<"</FoO ThE bAr/>"
Node: NP

ms	NP	new page
</FoO ThE bAr/>
dbadd troff "troffwords:NL" <<"</FoO ThE bAr/>"
Node: NL

ms	NL	normal
</FoO ThE bAr/>
dbadd troff "troffwords:NH" <<"</FoO ThE bAr/>"
Node: NH

ms	NH	numbered header
</FoO ThE bAr/>
dbadd troff "troffwords:ND" <<"</FoO ThE bAr/>"
Node: ND

ms	ND	no date or new date
</FoO ThE bAr/>
dbadd troff "troffwords:MC" <<"</FoO ThE bAr/>"
Node: MC

ms	MC	multiple columns, arg is col width
</FoO ThE bAr/>
dbadd troff "troffwords:LP" <<"</FoO ThE bAr/>"
Node: LP

ms	LP	left paragraph
</FoO ThE bAr/>
dbadd troff "troffwords:LG" <<"</FoO ThE bAr/>"
Node: LG

ms	LG	larger
</FoO ThE bAr/>
dbadd troff "troffwords:LD" <<"</FoO ThE bAr/>"
Node: LD

ms	LD	left display with no keep
</FoO ThE bAr/>
dbadd troff "troffwords:KS" <<"</FoO ThE bAr/>"
Node: KS

ms	KS	begin regular keep
</FoO ThE bAr/>
dbadd troff "troffwords:KQ" <<"</FoO ThE bAr/>"
Node: KQ

ms	KQ	real keep processor
</FoO ThE bAr/>
dbadd troff "troffwords:KF" <<"</FoO ThE bAr/>"
Node: KF

ms	KF	begin floating keep
</FoO ThE bAr/>
dbadd troff "troffwords:KE" <<"</FoO ThE bAr/>"
Node: KE

ms	KE	end keep
</FoO ThE bAr/>
dbadd troff "troffwords:KD" <<"</FoO ThE bAr/>"
Node: KD

ms	KD	keep redivert
</FoO ThE bAr/>
dbadd troff "troffwords:IZ" <<"</FoO ThE bAr/>"
Node: IZ

ms	IZ	initialize (before text begins)
</FoO ThE bAr/>
dbadd troff "troffwords:IX" <<"</FoO ThE bAr/>"
Node: IX

ms	IX	index words to stderr
</FoO ThE bAr/>
dbadd troff "troffwords:IP" <<"</FoO ThE bAr/>"
Node: IP

ms	IP	indented paragraph
</FoO ThE bAr/>
dbadd troff "troffwords:ID" <<"</FoO ThE bAr/>"
Node: ID

ms	ID	indented display with no keep
</FoO ThE bAr/>
dbadd troff "troffwords:FX" <<"</FoO ThE bAr/>"
Node: FX

ms	FX	divert leftover footnote for next page
</FoO ThE bAr/>
dbadd troff "troffwords:FV" <<"</FoO ThE bAr/>"
Node: FV

ms	FV	get leftover footnote from previous page
</FoO ThE bAr/>
dbadd troff "troffwords:FS" <<"</FoO ThE bAr/>"
Node: FS

ms	FS	begin footnote on cover
</FoO ThE bAr/>
dbadd troff "troffwords:FQ" <<"</FoO ThE bAr/>"
Node: FQ

ms	FQ	real floating keep processor
</FoO ThE bAr/>
dbadd troff "troffwords:FP" <<"</FoO ThE bAr/>"
Node: FP

ms	FP	footnote paragraph
</FoO ThE bAr/>
dbadd troff "troffwords:FO" <<"</FoO ThE bAr/>"
Node: FO

ms	FO	footer
</FoO ThE bAr/>
dbadd troff "troffwords:FK" <<"</FoO ThE bAr/>"
Node: FK

ms	FK	replaces FE after cover
</FoO ThE bAr/>
dbadd troff "troffwords:FJ" <<"</FoO ThE bAr/>"
Node: FJ

ms	FJ	replaces FS after cover
</FoO ThE bAr/>
dbadd troff "troffwords:FE" <<"</FoO ThE bAr/>"
Node: FE

ms	FE	end footnote on cover
</FoO ThE bAr/>
dbadd troff "troffwords:FA" <<"</FoO ThE bAr/>"
Node: FA

ms	FA	print line before footnotes
</FoO ThE bAr/>
dbadd troff "troffwords:EQ" <<"</FoO ThE bAr/>"
Node: EQ

ms	EQ	source file for eqn
</FoO ThE bAr/>
dbadd troff "troffwords:EM" <<"</FoO ThE bAr/>"
Node: EM

ms	EM	end macro (process leftover keep)
</FoO ThE bAr/>
dbadd troff "troffwords:EH" <<"</FoO ThE bAr/>"
Node: EH

ms	EH	even page header
</FoO ThE bAr/>
dbadd troff "troffwords:EF" <<"</FoO ThE bAr/>"
Node: EF

ms	EF	even page footer
</FoO ThE bAr/>
dbadd troff "troffwords:DS" <<"</FoO ThE bAr/>"
Node: DS

ms	DS	display with keep (L=left I=indent C=center B=block)
</FoO ThE bAr/>
dbadd troff "troffwords:DF" <<"</FoO ThE bAr/>"
Node: DF

ms	DF	finish block display
</FoO ThE bAr/>
dbadd troff "troffwords:DE" <<"</FoO ThE bAr/>"
Node: DE

ms	DE	end display of any kind
</FoO ThE bAr/>
dbadd troff "troffwords:DA" <<"</FoO ThE bAr/>"
Node: DA

ms	DA	force date
</FoO ThE bAr/>
dbadd troff "troffwords:CM" <<"</FoO ThE bAr/>"
Node: CM

ms	CM	cut mark
</FoO ThE bAr/>
dbadd troff "troffwords:CD" <<"</FoO ThE bAr/>"
Node: CD

ms	CD	centered display with no keep
</FoO ThE bAr/>
dbadd troff "troffwords:C2" <<"</FoO ThE bAr/>"
Node: C2

ms	C2	undocumented, multi-column related (internal?)
</FoO ThE bAr/>
dbadd troff "troffwords:C1" <<"</FoO ThE bAr/>"
Node: C1

ms	C1	undocumented, multi-column related (internal?)
</FoO ThE bAr/>
dbadd troff "troffwords:BX" <<"</FoO ThE bAr/>"
Node: BX

ms	BX	word in a box
</FoO ThE bAr/>
dbadd troff "troffwords:BT" <<"</FoO ThE bAr/>"
Node: BT

ms	BT	bottom title
</FoO ThE bAr/>
dbadd troff "troffwords:BG" <<"</FoO ThE bAr/>"
Node: BG

ms	BG	begin (at first paragraph)
</FoO ThE bAr/>
dbadd troff "troffwords:BD" <<"</FoO ThE bAr/>"
Node: BD

ms	BD	block display: center entire block
</FoO ThE bAr/>
dbadd troff "troffwords:B1" <<"</FoO ThE bAr/>"
Node: B1

ms	B1	source file for boxed text
</FoO ThE bAr/>
dbadd troff "troffwords:AU" <<"</FoO ThE bAr/>"
Node: AU

ms	AU	internal
</FoO ThE bAr/>
dbadd troff "troffwords:AM" <<"</FoO ThE bAr/>"
Node: AM

ms	AM	better accent marks
</FoO ThE bAr/>
dbadd troff "troffwords:AI" <<"</FoO ThE bAr/>"
Node: AI

ms	AI	internal
</FoO ThE bAr/>
dbadd troff "troffwords:AE" <<"</FoO ThE bAr/>"
Node: AE

ms	AE	internal to RA	(redefine abstract)
</FoO ThE bAr/>
dbadd troff "troffwords:AB" <<"</FoO ThE bAr/>"
Node: AB

ms	AB	internal to RA (redefine abstract)
</FoO ThE bAr/>
dbadd troff "troffwords:2C" <<"</FoO ThE bAr/>"
Node: 2C

ms	2C	double column
</FoO ThE bAr/>
dbadd troff "troffwords:1C" <<"</FoO ThE bAr/>"
Node: 1C

ms	1C	single column
</FoO ThE bAr/>
dbadd troff "troffwords:*(" <<"</FoO ThE bAr/>"
Node: *(

raw	\*(xx		interpolate string xx
</FoO ThE bAr/>
dbadd troff "troffwords:}" <<"</FoO ThE bAr/>"
Node: }

raw	\}		end conditional block
</FoO ThE bAr/>
dbadd troff "troffwords:|" <<"</FoO ThE bAr/>"
Node: |

raw	\|		1/6 em narrow space
</FoO ThE bAr/>
dbadd troff "troffwords:{" <<"</FoO ThE bAr/>"
Node: {

raw	\{		begin conditional block
</FoO ThE bAr/>
dbadd troff "troffwords:z" <<"</FoO ThE bAr/>"
Node: z

raw	\zc		print character c with zero width (spacing)
</FoO ThE bAr/>
dbadd troff "troffwords:x" <<"</FoO ThE bAr/>"
Node: x

raw	\x'N'		extra line-space (neg. before, pos after)
</FoO ThE bAr/>
dbadd troff "troffwords:w" <<"</FoO ThE bAr/>"
Node: w

raw	\w'string'	interpolate width of string
</FoO ThE bAr/>
dbadd troff "troffwords:v" <<"</FoO ThE bAr/>"
Node: v

raw	\v'N'		local vertical motion; move down N
</FoO ThE bAr/>
dbadd troff "troffwords:u" <<"</FoO ThE bAr/>"
Node: u

raw	\u		reverse (up) 1/2 em vertical motion
</FoO ThE bAr/>
dbadd troff "troffwords:t" <<"</FoO ThE bAr/>"
Node: t

raw	\t		insert non-interpreted horizontal tab
</FoO ThE bAr/>
dbadd troff "troffwords:s" <<"</FoO ThE bAr/>"
Node: s

raw	\sN		change pointsize
</FoO ThE bAr/>
dbadd troff "troffwords:r" <<"</FoO ThE bAr/>"
Node: r

raw	\r		reverse (up) 1 em vertical motion
</FoO ThE bAr/>
dbadd troff "troffwords:p" <<"</FoO ThE bAr/>"
Node: p

raw	\p		break and spread output line
</FoO ThE bAr/>
dbadd troff "troffwords:o" <<"</FoO ThE bAr/>"
Node: o

raw	\o'abc...'	overstrike chars a,b,c
</FoO ThE bAr/>
dbadd troff "troffwords:n" <<"</FoO ThE bAr/>"
Node: n

raw	\nx \n(xx	interpolate number register x or xx
</FoO ThE bAr/>
dbadd troff "troffwords:l" <<"</FoO ThE bAr/>"
Node: l

raw	\l'Nc'		horizontal line drawing (with optional c)
</FoO ThE bAr/>
dbadd troff "troffwords:k" <<"</FoO ThE bAr/>"
Node: k

raw	\kx		mark horizontal input pos in register x
</FoO ThE bAr/>
dbadd troff "troffwords:h" <<"</FoO ThE bAr/>"
Node: h

raw	\h'N'		local horizontal motion; move right N
</FoO ThE bAr/>
dbadd troff "troffwords:f" <<"</FoO ThE bAr/>"
Node: f

raw	\fx \f(xx \fN	change font to x or xx, or position N
</FoO ThE bAr/>
dbadd troff "troffwords:e" <<"</FoO ThE bAr/>"
Node: e

raw	\e		current escape char
</FoO ThE bAr/>
dbadd troff "troffwords:d" <<"</FoO ThE bAr/>"
Node: d

raw	\d		forward (down) 1/2 em vertical motion
</FoO ThE bAr/>
dbadd troff "troffwords:c" <<"</FoO ThE bAr/>"
Node: c

raw	\c		interrupt text processing
</FoO ThE bAr/>
dbadd troff "troffwords:b" <<"</FoO ThE bAr/>"
Node: b

raw	\b'abc...'	bracket-building function
</FoO ThE bAr/>
dbadd troff "troffwords:a" <<"</FoO ThE bAr/>"
Node: a

raw	\a		non-interpolated leader
</FoO ThE bAr/>
dbadd troff "troffwords:`" <<"</FoO ThE bAr/>"
Node: `

raw	\`		grave accent
</FoO ThE bAr/>
dbadd troff "troffwords:^" <<"</FoO ThE bAr/>"
Node: ^

raw	\^		1/2 em half-narrow space
</FoO ThE bAr/>
dbadd troff "troffwords:\\" <<"</FoO ThE bAr/>"
Node: \\

raw	\\		prevent interpretation of \
</FoO ThE bAr/>
dbadd troff "troffwords:X" <<"</FoO ThE bAr/>"
Node: X

raw	\X		literal character X if X not special
</FoO ThE bAr/>
dbadd troff "troffwords:S" <<"</FoO ThE bAr/>"
Node: S

raw	\S'n'		set character slant to n degrees
</FoO ThE bAr/>
dbadd troff "troffwords:R" <<"</FoO ThE bAr/>"
Node: R

ms	R	roman font
</FoO ThE bAr/>
dbadd troff "troffwords:L" <<"</FoO ThE bAr/>"
Node: L

raw	\L'Nc'		vertical line drawing (with optional c)
</FoO ThE bAr/>
dbadd troff "troffwords:I" <<"</FoO ThE bAr/>"
Node: I

ms	I	italic
</FoO ThE bAr/>
dbadd troff "troffwords:H" <<"</FoO ThE bAr/>"
Node: H

raw	\H'n'		set character height to n
</FoO ThE bAr/>
dbadd troff "troffwords:D" <<"</FoO ThE bAr/>"
Node: D

ms	D	expands to .ID \$1
</FoO ThE bAr/>
dbadd troff "troffwords:B" <<"</FoO ThE bAr/>"
Node: B

ms	B	bold
</FoO ThE bAr/>
dbadd troff "troffwords:\0" <<"</FoO ThE bAr/>"
Node: \0

raw	\0		digit width space
</FoO ThE bAr/>
dbadd troff "troffwords:\." <<"</FoO ThE bAr/>"
Node: \.

raw	\.		period
</FoO ThE bAr/>
dbadd troff "troffwords:\-" <<"</FoO ThE bAr/>"
Node: \-

raw	\-		minus sign in current font
</FoO ThE bAr/>
dbadd troff "troffwords:\*" <<"</FoO ThE bAr/>"
Node: \*

raw	\*x		interpolate string x
</FoO ThE bAr/>
dbadd troff "troffwords:\NEWLINE" <<"</FoO ThE bAr/>"
Node: \NEWLINE

raw	\(newline)	insert an ignored newline
</FoO ThE bAr/>
dbadd troff "troffwords:\'" <<"</FoO ThE bAr/>"
Node: \'

raw	\'		acute accent
</FoO ThE bAr/>
dbadd troff "troffwords:\&" <<"</FoO ThE bAr/>"
Node: \&

raw	\&		zero-width space
</FoO ThE bAr/>
dbadd troff "troffwords:\%" <<"</FoO ThE bAr/>"
Node: %

raw	\%		hyphen-point
</FoO ThE bAr/>
dbadd troff "troffwords:\$" <<"</FoO ThE bAr/>"
Node: \$

raw	\$N		interpolate arg; N is single digit
</FoO ThE bAr/>
dbadd troff "troffwords:\!" <<"</FoO ThE bAr/>"
Node: \!

raw	\!		transparent line indicator
</FoO ThE bAr/>
dbadd troff "troffwords:\ " <<"</FoO ThE bAr/>"
Node:  

raw	\(space)	unpaddable space
</FoO ThE bAr/>
