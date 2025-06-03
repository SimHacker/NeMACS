dbadd termcap "termcapwords:xt" <<"</FoO ThE bAr/>"
Node: xt

     xt	    bool	Tabs are destructive, magic so char (Teleray 1061)
</FoO ThE bAr/>
dbadd termcap "termcapwords:xs" <<"</FoO ThE bAr/>"
Node: xs

     xs	    bool	Standout not erased by writing over it (HP 264?)
</FoO ThE bAr/>
dbadd termcap "termcapwords:xr" <<"</FoO ThE bAr/>"
Node: xr

     xr	    bool	Return acts like ce \r \n (Delta Data)
</FoO ThE bAr/>
dbadd termcap "termcapwords:xn" <<"</FoO ThE bAr/>"
Node: xn

     xn	    bool	A newline is ignored after a wrap (Concept)
</FoO ThE bAr/>
dbadd termcap "termcapwords:xb" <<"</FoO ThE bAr/>"
Node: xb

     xb	    bool	Beehive	(f1=escape, f2=ctrl C)
</FoO ThE bAr/>
dbadd termcap "termcapwords:vs" <<"</FoO ThE bAr/>"
Node: vs

     vs	    str		Sequence to start open/visual mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:ve" <<"</FoO ThE bAr/>"
Node: ve

     ve	    str		Sequence to end	open/visual mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:vb" <<"</FoO ThE bAr/>"
Node: vb

     vb	    str		Visible	bell (may not move cursor)
</FoO ThE bAr/>
dbadd termcap "termcapwords:us" <<"</FoO ThE bAr/>"
Node: us

     us	    str		Start underscore mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:up" <<"</FoO ThE bAr/>"
Node: up

     up	    str		Upline (cursor up)
</FoO ThE bAr/>
dbadd termcap "termcapwords:ul" <<"</FoO ThE bAr/>"
Node: ul

     ul	    bool	Terminal underlines even though	it doesn't overstrike
</FoO ThE bAr/>
dbadd termcap "termcapwords:ug" <<"</FoO ThE bAr/>"
Node: ug

     ug	    num		Number of blank	chars left by us or ue
</FoO ThE bAr/>
dbadd termcap "termcapwords:ue" <<"</FoO ThE bAr/>"
Node: ue

     ue	    str		End underscore mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:uc" <<"</FoO ThE bAr/>"
Node: uc

     uc	    str		Underscore one char and	move past it
</FoO ThE bAr/>
dbadd termcap "termcapwords:ts" <<"</FoO ThE bAr/>"
Node: ts

     ts	    str		Go to status line
</FoO ThE bAr/>
dbadd termcap "termcapwords:ti" <<"</FoO ThE bAr/>"
Node: ti

     ti	    str		String to begin	programs that use cm
</FoO ThE bAr/>
dbadd termcap "termcapwords:te" <<"</FoO ThE bAr/>"
Node: te

     te	    str		String to end programs that use	cm
</FoO ThE bAr/>
dbadd termcap "termcapwords:tc" <<"</FoO ThE bAr/>"
Node: tc

     tc	    str		Entry of similar terminal - must be last
</FoO ThE bAr/>
dbadd termcap "termcapwords:ta" <<"</FoO ThE bAr/>"
Node: ta

     ta	    str	  (P)	Tab (other than	^I or with padding)
</FoO ThE bAr/>
dbadd termcap "termcapwords:sr" <<"</FoO ThE bAr/>"
Node: sr

     sr	    str	  (P)	Scroll reverse (backwards)
</FoO ThE bAr/>
dbadd termcap "termcapwords:so" <<"</FoO ThE bAr/>"
Node: so

     so	    str		Begin stand out	mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:sg" <<"</FoO ThE bAr/>"
Node: sg

     sg	    num		Number of blank	chars left by so or se
</FoO ThE bAr/>
dbadd termcap "termcapwords:sf" <<"</FoO ThE bAr/>"
Node: sf

     sf	    str	  (P)	Scroll forwards
</FoO ThE bAr/>
dbadd termcap "termcapwords:se" <<"</FoO ThE bAr/>"
Node: se

     se	    str		End stand out mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:pt" <<"</FoO ThE bAr/>"
Node: pt

     pt	    bool	Has hardware tabs (may need to be set with is)
</FoO ThE bAr/>
dbadd termcap "termcapwords:pc" <<"</FoO ThE bAr/>"
Node: pc

     pc	    str		Pad character (rather than null)
</FoO ThE bAr/>
dbadd termcap "termcapwords:os" <<"</FoO ThE bAr/>"
Node: os

     os	    bool	Terminal overstrikes
</FoO ThE bAr/>
dbadd termcap "termcapwords:ns" <<"</FoO ThE bAr/>"
Node: ns

     ns	    bool	Terminal is a CRT but doesn't scroll.
</FoO ThE bAr/>
dbadd termcap "termcapwords:nl" <<"</FoO ThE bAr/>"
Node: nl

     nl	    str	  (P*)	Newline	character (default \n)
</FoO ThE bAr/>
dbadd termcap "termcapwords:nd" <<"</FoO ThE bAr/>"
Node: nd

     nd	    str		Non-destructive	space (cursor right)
</FoO ThE bAr/>
dbadd termcap "termcapwords:nc" <<"</FoO ThE bAr/>"
Node: nc

     nc	    bool	No correctly working carriage return (DM2500,H2000)
</FoO ThE bAr/>
dbadd termcap "termcapwords:mu" <<"</FoO ThE bAr/>"
Node: mu

     mu	    str		Memory unlock (turn off	memory lock).
</FoO ThE bAr/>
dbadd termcap "termcapwords:ms" <<"</FoO ThE bAr/>"
Node: ms

     ms	    bool	Safe to	move while in standout and underline mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:ml" <<"</FoO ThE bAr/>"
Node: ml

     ml	    str		Memory lock on above cursor.
</FoO ThE bAr/>
dbadd termcap "termcapwords:mi" <<"</FoO ThE bAr/>"
Node: mi

     mi	    bool	Safe to	move while in insert mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:ma" <<"</FoO ThE bAr/>"
Node: ma

     ma	    str		Arrow key map, used by vi version 2 only
</FoO ThE bAr/>
dbadd termcap "termcapwords:ll" <<"</FoO ThE bAr/>"
Node: ll

     ll	    str		Last line, first column	(if no cm)
</FoO ThE bAr/>
dbadd termcap "termcapwords:li" <<"</FoO ThE bAr/>"
Node: li

     li	    num		Number of lines	on screen or page
</FoO ThE bAr/>
dbadd termcap "termcapwords:l0" <<"</FoO ThE bAr/>"
Node: l0

     l0-l9  str		Labels on"other" function keys
</FoO ThE bAr/>
dbadd termcap "termcapwords:ku" <<"</FoO ThE bAr/>"
Node: ku

     ku	    str		Sent by	terminal up arrow key
</FoO ThE bAr/>
dbadd termcap "termcapwords:ks" <<"</FoO ThE bAr/>"
Node: ks

     ks	    str		Put terminal in	"keypad	transmit" mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:kr" <<"</FoO ThE bAr/>"
Node: kr

     kr	    str		Sent by	terminal right arrow key
</FoO ThE bAr/>
dbadd termcap "termcapwords:ko" <<"</FoO ThE bAr/>"
Node: ko

     ko	    str		Termcap	entries	for other non-function keys
</FoO ThE bAr/>
dbadd termcap "termcapwords:kn" <<"</FoO ThE bAr/>"
Node: kn

     kn	    num		Number of"other" keys
</FoO ThE bAr/>
dbadd termcap "termcapwords:kl" <<"</FoO ThE bAr/>"
Node: kl

     kl	    str		Sent by	terminal left arrow key
</FoO ThE bAr/>
dbadd termcap "termcapwords:kh" <<"</FoO ThE bAr/>"
Node: kh

     kh	    str		Sent by	home key
</FoO ThE bAr/>
dbadd termcap "termcapwords:ke" <<"</FoO ThE bAr/>"
Node: ke

     ke	    str		Out of"keypad transmit" mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:kd" <<"</FoO ThE bAr/>"
Node: kd

     kd	    str		Sent by	terminal down arrow key
</FoO ThE bAr/>
dbadd termcap "termcapwords:kb" <<"</FoO ThE bAr/>"
Node: kb

     kb	    str		Sent by	backspace key
</FoO ThE bAr/>
dbadd termcap "termcapwords:k0" <<"</FoO ThE bAr/>"
Node: k0

     k0-k9  str		Sent by	"other"	function keys 0-9
</FoO ThE bAr/>
dbadd termcap "termcapwords:is" <<"</FoO ThE bAr/>"
Node: is

     is	    str		Terminal initialization	string
</FoO ThE bAr/>
dbadd termcap "termcapwords:ip" <<"</FoO ThE bAr/>"
Node: ip

     ip	    str	  (P*)	Insert pad after character inserted
</FoO ThE bAr/>
dbadd termcap "termcapwords:in" <<"</FoO ThE bAr/>"
Node: in

     in	    bool	Insert mode distinguishes nulls	on display
</FoO ThE bAr/>
dbadd termcap "termcapwords:im" <<"</FoO ThE bAr/>"
Node: im

     im	    bool	Insert mode (enter); give":im=:" if ic
</FoO ThE bAr/>
dbadd termcap "termcapwords:if" <<"</FoO ThE bAr/>"
Node: if

     if	    str		Name of	file containing	is
</FoO ThE bAr/>
dbadd termcap "termcapwords:ic" <<"</FoO ThE bAr/>"
Node: ic

     ic	    str	  (P)	Insert character
</FoO ThE bAr/>
dbadd termcap "termcapwords:i2" <<"</FoO ThE bAr/>"
Node: i2

     i2	    str		Supplemental initialization string (for	status)
</FoO ThE bAr/>
dbadd termcap "termcapwords:hz" <<"</FoO ThE bAr/>"
Node: hz

     hz	    str		Hazeltine; can't print ~'s
</FoO ThE bAr/>
dbadd termcap "termcapwords:hu" <<"</FoO ThE bAr/>"
Node: hu

     hu	    str		Half-line up (reverse 1/2 linefeed)
</FoO ThE bAr/>
dbadd termcap "termcapwords:hs" <<"</FoO ThE bAr/>"
Node: hs

     hs	    bool	Has status line
</FoO ThE bAr/>
dbadd termcap "termcapwords:ho" <<"</FoO ThE bAr/>"
Node: ho

     ho	    str		Home cursor (if	no cm)
</FoO ThE bAr/>
dbadd termcap "termcapwords:hd" <<"</FoO ThE bAr/>"
Node: hd

     hd	    str		Half-line down (forward	1/2 linefeed)
</FoO ThE bAr/>
dbadd termcap "termcapwords:hc" <<"</FoO ThE bAr/>"
Node: hc

     hc	    bool	Hardcopy terminal
</FoO ThE bAr/>
dbadd termcap "termcapwords:fs" <<"</FoO ThE bAr/>"
Node: fs

     fs	    str		Return from status line
</FoO ThE bAr/>
dbadd termcap "termcapwords:ff" <<"</FoO ThE bAr/>"
Node: ff

     ff	    str	  (P*)	Hardcopy terminal page eject (default ^L)
</FoO ThE bAr/>
dbadd termcap "termcapwords:es" <<"</FoO ThE bAr/>"
Node: es

     es	    bool	OK to use escape codes on status line
</FoO ThE bAr/>
dbadd termcap "termcapwords:eo" <<"</FoO ThE bAr/>"
Node: eo

     eo	    str		Can erase overstrikes with a blank
</FoO ThE bAr/>
dbadd termcap "termcapwords:ei" <<"</FoO ThE bAr/>"
Node: ei

     ei	    str		End insert mode; give":ei=:" if ic
</FoO ThE bAr/>
dbadd termcap "termcapwords:ed" <<"</FoO ThE bAr/>"
Node: ed

     ed	    str		End delete mode
</FoO ThE bAr/>
dbadd termcap "termcapwords:ds" <<"</FoO ThE bAr/>"
Node: ds

     ds	    str		Disable	status line
</FoO ThE bAr/>
dbadd termcap "termcapwords:do" <<"</FoO ThE bAr/>"
Node: do

     do	    str		Down one line
</FoO ThE bAr/>
dbadd termcap "termcapwords:dm" <<"</FoO ThE bAr/>"
Node: dm

     dm	    str		Delete mode (enter)
</FoO ThE bAr/>
dbadd termcap "termcapwords:dl" <<"</FoO ThE bAr/>"
Node: dl

     dl	    str	  (P*)	Delete line
</FoO ThE bAr/>
dbadd termcap "termcapwords:dc" <<"</FoO ThE bAr/>"
Node: dc

     dc	    str	  (P*)	Delete character
</FoO ThE bAr/>
dbadd termcap "termcapwords:db" <<"</FoO ThE bAr/>"
Node: db

     db	    bool	Display	may be retained	below
</FoO ThE bAr/>
dbadd termcap "termcapwords:da" <<"</FoO ThE bAr/>"
Node: da

     da	    bool	Display	may be retained	above
</FoO ThE bAr/>
dbadd termcap "termcapwords:dT" <<"</FoO ThE bAr/>"
Node: dT

     dT	    num		Number of millisec of tab delay	needed
</FoO ThE bAr/>
dbadd termcap "termcapwords:dN" <<"</FoO ThE bAr/>"
Node: dN

     dN	    num		Number of millisec of nl delay needed
</FoO ThE bAr/>
dbadd termcap "termcapwords:dF" <<"</FoO ThE bAr/>"
Node: dF

     dF	    num		Number of millisec of ff delay needed
</FoO ThE bAr/>
dbadd termcap "termcapwords:dC" <<"</FoO ThE bAr/>"
Node: dC

     dC	    num		Number of millisec of cr delay needed
</FoO ThE bAr/>
dbadd termcap "termcapwords:dB" <<"</FoO ThE bAr/>"
Node: dB

     dB	    num		Number of millisec of bs delay needed
</FoO ThE bAr/>
dbadd termcap "termcapwords:cv" <<"</FoO ThE bAr/>"
Node: cv

     cv	    str	  (P)	Like ch	but vertical only.
</FoO ThE bAr/>
dbadd termcap "termcapwords:cs" <<"</FoO ThE bAr/>"
Node: cs

     cs	    str	  (P)	Change scrolling region	(vt100), like cm
</FoO ThE bAr/>
dbadd termcap "termcapwords:cr" <<"</FoO ThE bAr/>"
Node: cr

     cr	    str	  (P*)	Carriage return, (default ^M)
</FoO ThE bAr/>
dbadd termcap "termcapwords:co" <<"</FoO ThE bAr/>"
Node: co

     co	    num		Number of columns in a line
</FoO ThE bAr/>
dbadd termcap "termcapwords:cm" <<"</FoO ThE bAr/>"
Node: cm

     cm	    str	  (P)	Cursor motion
</FoO ThE bAr/>
dbadd termcap "termcapwords:cl" <<"</FoO ThE bAr/>"
Node: cl

     cl	    str	  (P*)	Clear screen
</FoO ThE bAr/>
dbadd termcap "termcapwords:ch" <<"</FoO ThE bAr/>"
Node: ch

     ch	    str	  (P)	Like cm	but horizontal motion only, line stays same
</FoO ThE bAr/>
dbadd termcap "termcapwords:cg" <<"</FoO ThE bAr/>"
Node: cg

     cg	    num		Number of columns less in status line
</FoO ThE bAr/>
dbadd termcap "termcapwords:ce" <<"</FoO ThE bAr/>"
Node: ce

     ce	    str	  (P)	Clear to end of	line
</FoO ThE bAr/>
dbadd termcap "termcapwords:cd" <<"</FoO ThE bAr/>"
Node: cd

     cd	    str	  (P*)	Clear to end of	display
</FoO ThE bAr/>
dbadd termcap "termcapwords:bw" <<"</FoO ThE bAr/>"
Node: bw

     bw	    bool	Backspace wraps	from column 0 to last column
</FoO ThE bAr/>
dbadd termcap "termcapwords:bt" <<"</FoO ThE bAr/>"
Node: bt

     bt	    str	  (P)	Back tab
</FoO ThE bAr/>
dbadd termcap "termcapwords:bs" <<"</FoO ThE bAr/>"
Node: bs

     bs	    bool	Terminal can backspace with ^H
</FoO ThE bAr/>
dbadd termcap "termcapwords:bc" <<"</FoO ThE bAr/>"
Node: bc

     bc	    str		Backspace if not ^H
</FoO ThE bAr/>
dbadd termcap "termcapwords:as" <<"</FoO ThE bAr/>"
Node: as

     as	    str	  (P)	Start alternate	character set
</FoO ThE bAr/>
dbadd termcap "termcapwords:am" <<"</FoO ThE bAr/>"
Node: am

     am	    bool	Terminal has automatic margins
</FoO ThE bAr/>
dbadd termcap "termcapwords:al" <<"</FoO ThE bAr/>"
Node: al

     al	    str	  (P*)	Add new	blank line
</FoO ThE bAr/>
dbadd termcap "termcapwords:ae" <<"</FoO ThE bAr/>"
Node: ae

     ae	    str	  (P)	End alternate character	set
</FoO ThE bAr/>
dbadd termcap "termcapwords:DL" <<"</FoO ThE bAr/>"
Node: DL

     DL	    str	  (P*)	Delete multiple lines (use %d for number)
</FoO ThE bAr/>
dbadd termcap "termcapwords:CC" <<"</FoO ThE bAr/>"
Node: CC

     CC	    str		Command	character in prototype if terminal settable
</FoO ThE bAr/>
dbadd termcap "termcapwords:AL" <<"</FoO ThE bAr/>"
Node: AL

     AL	    str	  (P*)	Add multiple new blank lines (use %d for number)
</FoO ThE bAr/>
