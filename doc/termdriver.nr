'#output is from a preprocessor, so there's probably a lot
'#of extra junk):
.ta 5n 10n 15n 20n 25n 30n 35n 40n 45n 50n 55n 60n
.if n .po 1.25i
.if t .po 1.25i
.if n .fp 1 R
.if n .fp 2 I
.if n .fp 3 B
.if n .fp 4 R
.if n .fp 5 I
.if n .fp 6 B
.if n .fp 7 R
.if n .fp 8 R
.if t .fp 1 R
.if t .fp 2 I
.if t .fp 3 B
.if t .fp 4 R
'#.if t .fp 5 HR
'#.if t .fp 6 HI
'#.if t .fp 7 HB
'#.if t .fp 8 HR
.if t .cs 8 25
'#.fp 9 S
.hy 14
.de hd
'sp 3
'if \\n%-1 'tl ''- % -''
'sp 2
.if \\n(vq>0 .xj
.nr vq 0
..
.de fo
.nr vk 0
.nr dn 0
.nr wf \\n(.pu-\\n(nlu-\\n(vmu-1v
.if \\n(vs>0 .if \\n(wf>0 .xn
.if \\n(vs>0 .if \\n(wf<=0 .xo
.ch fo -\\n(vmu
.nr vs 0
.nr vo \\n(vmu
'bp
..
.de fe
.br
.di
.ev
.if \\n(vs=1 .nr dn +1v
.nr vo +\\n(dnu
.nr dn 0
.if \\n(vou>=\\n(.pu-\\n(nlu-.5v .nr vo \\n(.pu-\\n(nlu-.5v
.if \\n(vou<\\n(vmu .nr vo \\n(vmu
.ch fo -\\n(vou
..
.de xj
.nr vs 1
.nr vn 1
.di
.ev 1
.da zb
.ns
.za
.zc
.fe
.rm za
.rm zc
..
.de xn
.ev 1
'in 0
'ti 0
.ie \\n(vn \l\|6.0i\(ru\|
.el \l\|15\(ru\|
.nr vn 0
.br
.ns
.zb
.br
.di
.rm zb
.nr vq \\n(dnu
.nr dn 0
.nr vs 0
.ev
..
.de xo
.ev 1
.di zc
.zb
.br
.di
.rm zb
.nr vq \\n(dnu
.nr dn 0
.nr vs 0
.nr vn 1
.ev
..
.de xp
.di za
..
.nr vm 6v
.nr vo \n(vmu
.wh 0 hd
.wh -1.0i fo
.ch fo 15i
.wh -\n(vmu xp
.ch fo -\n(vmu
.if n .ll 6i
.if t .ll 6i
.if n .lt 6i
.if t .lt 6i
.ev 1
.if n .ll 6i
.if t .ll 6i
.if n .lt 6i
.if t .lt 6i
.ev
.nr ap 1
.af ap A
.nr ch 0
.ds se\"	null initial section string
.sp 6
.ps +2
.ce
\f3Writing Terminal Drivers for EMACS\fP
.ps -2
.sp 1.5
.ce
\f2Chris Torek\fP
.sp .7cm
.ce 3
Department of Computer Science
University of Maryland
College Park, Maryland 20742
.sp .5cm
.br
.nr wg 2v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 6
.ce
\f3Copyright 1984 Chris Torek\fP
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti +0n
.sp 1cm
.br
.nr wg 2v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 6
\f3Overview\fP
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti +0n
This document is intended to explain what all the funny fields in the
\f3Emacs\fP include file \f2Trm.h\fP are, and how to use them.  This is not
a tutorial on bizarre terminals, nor on screen update algorithms, but
simply a short document to describe how to write an \f3Emacs\fP terminal
driver.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
\f3Emacs\fP requires only three things of a terminal.  \f2Primus\fP, it
must be capable of clearing its screen.  \f2Secundus\fP, it must be
able to position its cursor anywhere within its screen.  \f2Tertius\fP,
it must be able to destructively write text anywhere on its screen.
(This may sound silly, but not all terminals can do all three!)  If the
terminal has other features, they will come in handy, but nothing else
is required.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
The \f3Emacs\fP display driver has a table of ``known'' terminal names and
initialization routines.  These are invariably named ``Trm\f2X\fP''
(where \f2X\fP is a short form of the actual name of the terminal).
This routine should fill in the relevant fields in \f3tt\fP and return.
To accomodate similar terminals that are nonetheless not entirely
compatible, the initialization routine is given the name of the
terminal as an argument.  (The value is simply that returned by
\f3getenv("TERM")\fP.)
.br
.nr wg 2v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 6
\f3Terminal Driver Routines\fP
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti +0n
The following is a short explanation of each field in the
\f3struct TrmControl\fP structure \f3tt\fP.  All function parameters are of
type \f3int\fP unless otherwise specified.
.in +10n
.ta +10n
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&topos (\f2row\fP, \f2col\fP)
.br
\c
This routine should move the cursor to row \f2row\fP, column
\f2col\fP.  (1,-1) is the upper left corner of the screen.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&reset ()
.br
\c
The terminal is in an unknown state (i.e., the user has just started
\f3Emacs\fP or just hit control-L).  Insert mode (if any) should be set to
a known state (usually off), highlighting (if any) should be
set to a known state, and the screen should
be cleared (usually by calling the \f3wipescreen\fP routine).
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&INSmode (\f2on\fP)
.br
\c
If \f2on\fP is true (nonzero), turn insert mode on; otherwise, turn
insert mode off.  Insert mode may already be correctly set; it is the
responsibility of the terminal driver to do any desired optimization.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
This routine must be set, even if the terminal does not have insert
mode.  It may be set to the external function \f3NoOperation\fP in this
case.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&HLmode (\f2on\fP)
.br
\c
If \f2on\fP is true (nonzero), turn highlight mode on (and this
should affect all characters written via \f3writechars\fP and
\f3blanks\fP until the next call to \f3HLmode\fP).  If \f2on\fP is zero,
turn highlight mode off.  Like \f3INSmode\fP, \f3HLmode\fP must be set
even if it not being used, and it must do its own optimization.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&inslines (\f2n\fP)
.br
\c
If the terminal supports line insert, this function should insert \f2n\fP
lines at the current cursor position (the cursor will always be at the
beginning of a line).  The new lines should be completely blank (and
thus the line containing the cursor should be blank).  If the terminal
retains lines that are forced off the bottom of the screen, this
routine may have to arrange that any such lines will \f2not\fP be so
held, so that future calls to \f3dellines\fP will bring up completely
blank lines.  Note that \f3Emacs\fP won't care if the cursor is
repositioned by this routine.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&dellines (\f2n\fP)
.br
\c
If the terminal supports line delete, this function should delete \f2n\fP
lines at the current cursor position (the cursor will always be at the
beginning of a line).  The new lines at the bottom of the screen should
be completely blank.  Note that \f3Emacs\fP won't care if the cursor is
repositioned by this routine.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&blanks (\f2n\fP)
.br
\c
This routine should write \f2n\fP blanks (spaces) at the current cursor
position.  The blanks should be inserted if the last call to
\f3INSmode\fP said so, and should overwrite (i.e., blank out) otherwise.
The cursor should move right \f2n\fP columns.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&init (\f2baudrate\fP, \f2tabok\fP)
.br
\c
This routine is called after \f3reset\fP to finish initializing the
terminal.  The \f2baudrate\fP parameter contains the terminal's baud
rate (e.g., for 9600 baud, \f2baudrate\fP is simply 9600).  The
\f2tabok\fP parameter is true (nonzero) if the original ``stty'' settings
were such that tabs were sent directly to the terminal.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
If the terminal requires baud-rate-dependent padding, \f3init\fP should
compute the required delays and initialize the relevant cost factors
(see below).  If the terminal does not require any padding whatsoever,
the cost factors can either be initialized here or in the main terminal
initialization routine (\f3Trm\fP\f2X\fP).
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
If the terminal has settable autowrap, wrapping should be turned off
here.  Otherwise, the last column of the screen cannot be used, because
\f3Emacs\fP might try to write a character in the last column of the last
line, which would scroll the top line of the screen away.  (If the
terminal driver can restore the ``lost line'' then it should do so, to
allow the last column to be used.  But beware of cursor positioning
optimizations that are invalid after line wraps.)
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&cleanup ()
.br
\c
This routine should undo anything done by \f3init\fP; e.g., turn
autowrap back on or take the terminal out of ``full-screen'' mode.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&wipeline (\f2h\fP, \f2n\fP)
.br
\c
This routine is called to erase to the end of the current line.  The
\f2h\fP parameter is true if and only if the highlight status for the
current line is about to change (only complete lines are ever
highlighted).  The \f2n\fP parameter is provided for terminals which lack
clear-to-end-of-line codes, and is the last position in the current
line that contains a nonblank character.  All characters from the
current cursor position to the end of the line (or the character in
column \f2n\fP) should be erased.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&wipescreen ()
.br
\c
This routine is never actually called from the display driver, but it
should erase the entire screen and should normally be called from
\f3reset\fP.  The cursor should be left in the upper left corner, though
\f3Emacs\fP itself won't care.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&delchars (\f2n\fP)
.br
\c
This routine is called to delete \f2n\fP characters at the current cursor
position.  The cursor position should not be changed after the
characters are deleted.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&writechars (\f2start\fP, \f2end\fP) char *\f2start\fP, *\f2end\fP;
.br
\c
This routine should write to the terminal the characters beginning at
\f3start\fP and up to and including \f3end\fP.  The
characters should be inserted if the last call to \f3INSmode\fP said
so, and should overwrite otherwise.  The cursor should moved right
\f2end\fP-\f2start\fP+1 columns.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&window (\f2n\fP)
.br
\c
If the terminal supports ``windowed'' line insert and delete
operations, this routine may be set up.  It will be called with the line
number of the last line that should be allowed to participate in line
insertion and deletion (1 being the topmost line on the screen).  The
cursor position may change.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&flash
.br
\c
If the terminal can flash the screen or provide an otherwise more
attractive bell than that provided by printing an ASCII 7 (BEL), this
routine should be set up to do so.  The cursor position should not
change.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&UpdateBegin ()
.br
\c
This routine, if set, is called by the display driver before changing
the display.  This is used on terminals like the Sun, 
where it is helpful to remove the cursor before displaying
text.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&UpdateEnd ()
.br
\c
This routine, if set, is called by the display driver after finishing a
display update.  This is used on terminals like the Sun, to restore the
cursor.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&ReSize ()
.br
\c
The \f3ReSize\fP routine is, if set, called by the window manager
before beginning to lay out and display a screen.  If the screen can
change size, for example in windows on a Sun, this routine should
decide whether it needs to resize the screen, and if so, call the
external routine \f3ChangeScreenSize\fP(\f2l\fP,\f2w\fP\f3)\fP where \f2l\fP is
the new screen length and \f2w\fP is the new width.  (Both parameters are
integers.)  \f3ChangeScreenSize\fP will rearrange the windows and fix
\f3tt.t_length\fP and \f3tt.t_width\fP as appropriate.
.in -10n
.ta 5n 10n 15n 20n 25n 30n 35n 40n 45n 50n 55n 60n
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.br
.nr wg 2v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 6
\f3Cost Factors\fP
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti +0n
Any operation on a terminal takes a certain amount of time.  In \f3Emacs\fP,
the time is measured in characters to be transmitted.  \f3Emacs\fP needs to
know how expensive the various operations are in order to compute the
most optimal screen update sequence.  So for each the operations
\f2insert line, delete line, insert character,\fP and \f2delete character\fP, 
the \f3TrmControl\fP structure has an associated cost
field.  (Insertion and deletion costs are computed the same way; as far
as \f3Emacs\fP is concerned, the only differences are the routines called
to do the work and the names of the cost fields used in the
computations.  Wherever it says ``insert'' below, the word ``delete''
may be substituted.)
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
Character insertion costs are computed as follows.  Assume that there
is a constant overhead \f2k\fP and a variable cost factor \f2f\fP.  The cost
for an insertion (as far as \f3Emacs\fP is concerned) is \f2n \(mu f + k\fP,
where \f2n\fP is the number of character being inserted.  So if a terminal
requires no padding, and has an insert mode which is turned on (or off)
by writing four characters, you should set \f2k = 4\fP and \f2f = 0.0\fP.  Many
terminals either require padding or have an escape sequence that
inserts one empty character space (and thus must be sent for each
character to be inserted); for these \f2f\fP would be some positive value.
If a terminal has an insert mode, but requires 5 milliseconds of
padding per character inserted, then at 9600 baud \f2f\fP would be 
\f29600 \(mu 5.0 / 10000.0\fP.  (This figure is arrived at as follows:  9600
bits per second, times \f25/1000\fP seconds, divided by 10 bits per
character.)  These last calculations show why the \f3init\fP routine is
given the terminal's baud rate:  it may be an integral part of the cost
factors.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
The computations for line insert and delete factors are not as simple
as those for characters.
.nr vs +1
.di
.ev 1
.da zb
.ps -1
.if \n(vs>1 'sp 1
.ds jt 1
'in 2n
'ti -1n
\*(jt\&\c
In fact, when used properly, the
line costs can represent the exact cost for almost any terminal, while
the character costs cannot.  The reason for the dichotomy is twofold.
First, the line costs are more important in determining the most
optimal update.  Second, the basic algorithm used when computing the
best sequence of line insertions and deletions is \f2O(n^2)\fP, and the
computations used happen to fit into that algorithm fairly painlessly;
the algorithm used to compute the ``best'' character I/D operations
when updating a line is linear, and a table lookup is used.  To
implement exact character costs would further reduce the speed with
which \f3Emacs\fP redraws the screen, and it is already slow enough.
.ps +1
.br
.di
.ev
.if \n(vs=1 .nr dn +1v
.nr vo +\n(dnu
.nr dn 0
.if \n(vou>=\n(.pu-\n(nlu-.5v .nr vo \n(.pu-\n(nlu-.5v
.if \n(vou<\n(vmu .nr vo \n(vmu
.ch fo -\n(vou
Here is the formula that is used:
.EQ
    [ n \(mu ( k' + a \(mu p' ) ] +
    [            k  + a \(mu p ] ,
.EN
.ta 5n 10n 15n 20n 25n 30n 35n 40n 45n 50n 55n 60n
where
.EQ
    a = L + 1 - l 
.EN
.ta 5n 10n 15n 20n 25n 30n 35n 40n 45n 50n 55n 60n
(but see below).
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
Here, \f2L\fP is the screen length (\f3tt.t_length\fP), \f2l\fP is the current
row (\f21 \(<= l \(<= L\fP), \f2n\fP is the number of lines being inserted, \f2k\fP
is the basic insert overhead, \f2p\fP is the padding requirement, \f2k'\fP is
the per-line insert overhead, and \f2p'\fP is the per-line padding
requirement.  The idea is that the padding requirements are based on
the number of screen lines \f2a\fP that are being moved (normally 
\f2L + 1 - l\fP lines are affected) times some constant (\f2p\fP or \f2p'\fP).  The
two bracketed expressions represent the two typical kinds of terminals:
those that can insert \f2n\fP lines at once (most ANSI standard terminals
can), and those that must insert one line repeatedly until \f2n\fP lines
have been inserted.  For an ANSI style terminal, \f2k'\fP and \f2p'\fP will
both be 0, and \f2k\fP and \f2p\fP will contain the overhead and pad factors;
for the other style, \f2k'\fP and \f2p'\fP will contain the overhead and pad
factors, and \f2k\fP and \f2p\fP will be zero.
.nr vs +1
.di
.ev 1
.da zb
.ps -1
.if \n(vs>1 'sp 1
.ds jt 2
'in 2n
'ti -1n
\*(jt\&\c
There exist
terminals which do not fit either of these analogies.  The Heath/Zenith
H19 is a particularly good (bad?) example.  In ANSI
mode, the H19 needs only four characters to tell it to insert 9 lines,
but it works internally by inserting one line 9 times.  However, the
equation still works with \f2k\fP set to 4 and \f2p'\fP being about 100
milliseconds.
.ps +1
.br
.di
.ev
.if \n(vs=1 .nr dn +1v
.nr vo +\n(dnu
.nr dn 0
.if \n(vou>=\n(.pu-\n(nlu-.5v .nr vo \n(.pu-\n(nlu-.5v
.if \n(vou<\n(vmu .nr vo \n(vmu
.ch fo -\n(vou
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
If the terminal driver has a \f3window\fP routine, the same formula is
used, except \f2a\fP becomes \f2w + 1 - l\fP, where \f2w\fP is the current window
size.  (In other words, the last line of the window is effectively the
last line of the screen.)
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 3
.ti +0n
As with character insert and delete, the pad values should be converted
from a number in milliseconds---or at least, usually in
milliseconds!---to characters, by multiplying by the baud rate and
dividing by 10000.0.  (Don't forget to do this in floating point!)
Terminal manufacturures are usually reluctant to reveal just how slow
their terminals really are; the pad values are, for the most part,
derived by trial and error.
.br
.nr wg 2v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 6
\f3If You Don't Have Insertion and Deletion\fP
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti +0n
If the terminal doesn't have a particular feature, the overheads
\f3ILov\fP, \f3DLov\fP, \f3ICov\fP, and \f3DCov\fP
should be set to \f3MissingFeature\fP.  This will ensure that
\f3Emacs\fP never tries to make use of that feature.
.in +10n
.ta +10n
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&ILnpf
.br
\c
This is the \f2p'\fP factor discussed above, for line insertion.  (The name
stands for Insert Line N-times Pad Factor.)  Note that this is a
\f3double\fP, not an \f3int\fP.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&ILnov
.br
\c
This is the \f2k'\fP factor discussed above, for line insertion.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&ILpf
.br
\c
This is the \f2p\fP factor discussed above, for line insertion.
(Type is \f3double\fP.)
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&ILov
.br
\c
This is the \f2k\fP factor discussed above, for line insertion.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&DLnpf
.br
\c
\&... and \f3DLnov\fP, \f3DLpf\fP, and \f3DLov\fP are the
factors for line deletion.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&ICmf
.br
\c
This is the \f2f\fP factor discussed in the paragraph on character
insertion.
(Type is \f3double\fP.)
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&ICov
.br
\c
This is the \f2k\fP factor discussed in the paragraph on character
insertion.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&DCmf
.br
\c
\&... and \f3DCov\fP are the factors for character deletion.
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&length
.br
\c
This should be set to the number of lines on the terminal screen.  (If
the number is variable, use the current value if known, or the
``optimal'' value otherwise.)
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&width
.br
\c
This should be set to the number of columns on the terminal screen
(minus one if autowrap from the last line will lose a line from the top
of the screen).
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&needspaces
.br
\c
This should be set true (any nonzero value will do) if the terminal
distinguishes spaces from unwritten screen locations when inserting
text.  (This is true on the Concept 100, for example.)
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti -10n
\&padc
.br
\c
If the terminal needs a character other than NUL for padding (assuming
that the terminal needs padding), \f3padc\fP should be changed to
that character.  This \f3char\fP variable defaults to ASCII NUL (0).
.in -10n
.ta 5n 10n 15n 20n 25n 30n 35n 40n 45n 50n 55n 60n
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.br
.nr wg 2v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 6
\f3More on Padding\fP
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti +0n
In order that each terminal driver not have to duplicate the code in
another, there is an external routine called \f3pad\fP which should
suffice for most applications.  This routine takes two arguments.  The
first is a repeat value \f2n\fP, and should be an integer.  The second is
the length of time, in microseconds, during which the terminal should
be kept idle (aside from receiving \f3padc\fP padding characters).
This should be a \f3long\fP.  For example, after deleting 32
characters, a terminal might invoke \f3pad\fP with the parameters 32
and 1000L, which would cause a delay of 32 milliseconds.  The second
value is typically a constant (how long the terminal takes to do one
operation), and the first is usually a variable (the number of
operations performed).
.br
.nr wg 2v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 6
\f3Meta Key\fP
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti +0n
If the terminal has a meta key, it should be enabled and the external
variable \f3MetaFlag\fP---which is defined in the include file
\f3keyboard.h\fP---should be set.  (The meta-key-enabling should be in the
\f3reset\fP routine, if this is under program control.)  If
\f3MetaFlag\fP is not set, \f3Emacs\fP will strip off incoming parity (meta)
bits.  \f3Emacs\fP never generates parity on output; the terminal driver
must do this if it is required.
.br
.nr wg 2v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 6
\f3Getting Things Started\fP
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti +0n
Once the terminal driver is written, the display code must be told
about it.  The table of terminal drivers is contained in the file
\f3Trm.c\fP; it should be relatively obvious how to add a terminal name to
this file.  I recommend that case \f2not\fP be ignored for two
character names (or even some three character names) as the termcap
file has names that don't mix.  For example, termcap calls ``D5'' a
Datamedia (VT100 lookalike) but ``d5'' a VT50.
.br
.nr wg 2v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ne 6
\f3Some Final Words\fP
.br
.nr wg 1v
.ie \n(.h=\n(vk .nr wg -\n(vhu
.el .nr vh 0
.if \n(wg>0 \{\
.sp \n(wgu
.nr vh +\n(wgu \}
.nr vk \n(.h
.ti +0n
You are now armed with enough information to write a terminal driver.
It will probably help to read one or more of the existing drivers.  I
would recommend that you look at \f3TrmBG.c\fP first.  While the VT100
is ``very standard,'' the driver itself can be confusing because the
VT100 does not have line insert and delete, but can be made to perform
windowed line I/D by using scrolling regions.  The H19 driver would be
a good one to look at if you can ignore the odd values given to the
insert and delete line costs.  Finally, if you're masochistic, look at
\f3TrmTERM.c\fP to find out how termcap is used within Emacs.

