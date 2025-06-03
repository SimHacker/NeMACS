.bp
.PP
This manual offers detailed descriptions of Emacs functions,
variables, and libraries.  A function is described as an executable
command predefined for you, such as
.MT end-of-line . 
A variable has a value that can be set to
affect the text-editing environment, such as whether Emacs
should "flash" the matching open parenthesis when you type
a close parenthesis, or to indicate some condition.  For example, Emacs
sets the variable
.MT buffer-is-modified
to some non-zero value if the current buffer is modified.  A library is
a collection of functions or variables designed to meet the requirements
of some special application.

.PP
The greater part of this manual is devoted to descriptions of functions and
variables.
The functions are first, followed by the variables,
with each section in alphabetical order.

.PP
Read this introduction before you use the manual for the first time.
The next part of this section
tells you how to load Emacs.  The rest of the introduction summarizes 
the graphic and linguistic
conventions used throughout this manual.

.PP
First, graphic conventions are discussed relating to standard keystrokes.
Standard keystrokes generally insert characters
into the buffer.

.PP
Second, graphic conventions are discussed relating to default bindings.
A default binding offers a shorthand way of invoking
a function;  most heavily-used functions are bound to keystrokes
by default.

.PP
Third, the graphic conventions are discussed which relate to function
invocation and variable settings.  Most functions
are not bound by default and are invoked by typing in their full
names.  Bound functions may be similarly invoked.  Variables
will be set to some value in much the same way.

.PP
Fourth, the remainder of the graphic conventions are dicussed
which pertain
to function invocation and variable setting.
Knowledge of these is essential in order to make full use of the functions and
variables described by this manual.

.PP
Finally, the linguistic conventions used throughout this
manual are defined.  This section is divided into three
subsections:  physical objects created for you by Emacs, Emacs
entities such as functions and regions, and a list of related
terms.



.DS C
.B
Loading Emacs and Command Line Options
.R
.DE

.LP
To load Emacs under the UNIX operating system, just wait for a prompt, then
type 
.DS C
emacs <filename>...
.DE
and Emacs will come up with the given file or files on display
in buffers associated with windows.  If you don't name a file,
you'll see either a buffer you used during your last Emacs
session or a buffer called "main."  
.PP
Additionally, there are a number of command line switches
you can use when invoking Emacs.  They are fully described in
the 
.MT command-line-options
function entry.



.DS C
.B
Graphic Conventions:  Standard Keystrokes
.R
.DE

.PP
Any ordinary keyboard character is inserted into the buffer
when you press its key.  This section shows you how those
characters are represented.  Context will tell you whether to
press the key.

.IP "LINEFEED" 18
The LINEFEED key.  This key is also printed as [LINEFEED].

.IP "RETURN" 18
The RETURN key.  This key is also printed as [RETURN] or [RET].

.IP "SPACE" 18
One blank space, inserted by pressing the space bar. This key is also printed
as [SPACE].

.PP
Most keys are represented in the usual way: for example, q denotes
the lower-case letter "q".  Sometimes angle brackets are used,
e.g., <q>.  


.DS C
.B
Graphic Conventions:  Default Bindings

.R
.DE
.PP
A default binding is a keystroke or a series of keystrokes
that invokes a function for execution;  the keystrokes are not
inserted into the buffer.


.IP "^<character>" 18
A control character, which is considered one
keystroke.  The character "^" indicates the
CONTROL key;  hold down the CONTROL key and the
indicated character simultaneously.  For
example, ^F means to press the CONTROL key and
then the f key:  both must be depressed for the
command to work.  All control characters are
printed in upper case, but you don't have to
type them as such.  To repeat a command, just
continue to hold down both keys.


.IP "ESC-<keystroke>" 18
A two-keystroke sequence.  Press the ESCAPE
key, then release it.  Next, press the
character key.  For example, ESC-f means to
press and release the ESCAPE key, then press the 
f key.  The second character may be a
character, a control character or ESCAPE.
Note that ESC-f and ESC-F can often mean
entirely different things.

.IP "^X-<keystroke>" 18
A two-keystroke sequence.  The second keystroke
may be a character or a control character.  For
example, ^X-^F means press ^X, then press ^F.
Don't use the SHIFT key on the standard
characters (such as ^X-f).
.PP
Any of the bindings listed in this reference manual can
be changed; the ones shown are the defaults to which
Emacs is initially configured.

.LP

.DS C
.B
Graphic Conventions:  Function Invocation
and Variable Setting
.R
.DE


.IP "ESC-x <string>" 18
For commands not bound to keystrokes.  For
example, to use the 
.MT execute-mlisp-buffer
command, type ESC-x and wait for the ": " 
prompt to appear in the minibuffer, then enter 
"execute-mlisp-buffer" and press RETURN.  To
set the tab-size variable to five spaces, type
ESC-x and wait for the prompt, then enter 
"set tab-size 5" and press RETURN.

.LP

.DS C
.B
Graphic Conventions: Options and Essentials
.R
.DE

.PP
All function and variable synopses list keystrokes used to
invoke a function or set a variable.  Many synopses may be typed
as printed, but many functions and all of the variables give you
choices to make.  In that case, at least one of the following 
symbols will appear in the synopsis.


.IP "|" 18
The vertical bar signifies an "OR";  you must type one 
of the characters separated by the bar.  For example,
"1|0" means you can type a 1 or a 0:  no other options 
are available.  Bars may be repeated:  for example, "1|0|t|f"
means you must type a 1, 0, t, or an f.

.IP "< >" 18
These two symbols indicate a choice which must be
entered.  For example, "<syntax-table-name>" means you
must enter the name of a syntax table:  if you don't,
the function containing this choice will not execute.

.IP "[ ]" 18
These two symbols indicate an option.  You don't have to
type anything.  For example, "[syntax-table-name]" means
you may type in the name of a syntax table.  You don't
have to; the function that contains this option will
still execute.

.IP "..." 18
An ellipsis, which means repetition is allowed.  For
example, "<function-name>..." means that the name of one
function must be entered;  more names may be entered if
you choose.  "[function-name...]" means that the name of
one or more functions may be entered.  Sometimes the
ellipsis is used to define a range, as in
"[<MLisp-statement-1>...<MLisp-statement-n>]", which is
a fancier way of saying "[<MLisp-statement>...]".  The
ellipsis may appear as a horizontal string, "...", or as
a vertical string, as in
.LP
.nf
                             "[<MLisp-statement-1>
                                       .
                                       .
                                       .
                               <MLisp-statement-n>]"
.fi
.LP

.DS C
.B
Linguistic Conventions
.R
.DE


.PP
This section is divided into three parts.  The first part
names the objects created by Emacs, the objects with which and
in which you'll edit text.  The second part names the Emacs
entities you'll call on for editing.  The last part is a list of
related terms.

.DS C
.B
Physical Objects
.R
.DE

.IP "cursor" 18
The rectangular object on the screen, which is
displayed in reverse video.  
It may also appear as an underscore or may be flashing,
depending upon the setup of your terminal.  The cursor shows
you your position within some block of text.

.IP "dot" 18
An invisible point occurring between the cursor
and the character to the cursor's left.

.IP "window" 18
A part of the screen occurring either between
two mode lines or between the top of the screen
and a mode line.  It is used for displaying text.

.IP "minibuffer" 18
A one-line window at the bottom of the screen.
System messages are displayed there.  ESC-x
commands are entered there (after typing ESC-x).

.IP "mode line" 18
A one-line object that separates windows and
provides you with information concerning the
text in the window.

.IP "buffer" 18
A default workspace seen through a window.
Buffers disappear when you leave Emacs.

.IP "file" 18
A saved buffer, stored on your system.

.IP "display" 18
Encompasses everything you see on the screen:
windows, mode lines, parts of buffers, and so
on.  "Screen" is often a synonym for "display".

.IP "mark" 18
An invisible position you set in the buffer
with the [ESC]-[SPACE] keystroke.

.IP "region" 18
The area of the buffer between the mark and
the dot.

.LP

.DS C
.B
Emacs Entities
.R
.DE

.IP "function" 18
A function is either a command predefined for
you within Emacs or a command you create
yourself with a keyboard macro or by using the
MLisp language.

.IP "variable" 18
A variable affects either the editing
environment or the operation of some function.
Variables must be set.

.IP "library" 18
A collection of functions or variables housed
in a file;  libraries are designed for special
editing applications.  Libraries must be loaded. 
Also known as a package.

.LP

.DS C
.B
Related Terms
.R
.DE

.IP "current" 18
Refers to the present position of the cursor.
The current buffer contains the cursor.  The
current character is "beneath" the cursor;
the current word is the word around or before
the dot, etc.

.IP "old" 18
Refers to a previous position of the cursor,
usually the postion occupied by the cursor
before some function was executed.  An old
window is the window that housed the cursor
before the cursor was moved from that window.

.IP "new" 18
Refers to the position the cursor occupies
after execution of a function requiring cursor 
movement.  The window to which the cursor is
moved is the new window.  "New" is sometimes
synonymous with "current".

.IP "associated" 18
Describes relationships between some objects in
Emacs.  A window and the buffer it makes
visible are associated.  A buffer that has been
saved into a file is associated with that file;
conversely, that file is associated with that
buffer.
.bp
.DS C
\"|'Acknowlegements|'
.DE

.PP
James Gosling created this version of Emacs, and he was the first to begin
its documentation:  his work formed the basis for all that followed.  Parts of
this manual reflect his sense of organization.
.PP
Liz Martin checked and reviewed many of the variable
and function listings.  Her observations often resulted in complete revisions
or more comprehensive descriptions.
.PP
David Medinets worked through and wrote or rewrote many of the variable and
library listings.  He finished an incredible amount of work in a short
amount of time.
.PP
Matthew Thompson rewrote enormous portions of this documentation,
adding new sections where needed, unifying the writing style and
providing most of the nifty adjectives and synonyms.  His literary
touch gave the manual its refinement.
.PP
David Temkin's help was beyond measure in proofreading both this Manual
and the User's Guide during its final stages of production.
.PP
Mike Gallaher created data bases to house all the listings and the routines
to extract them.  
The accuracy of this manual,
as well as the quality of the editor itself,
are due to his continuous development of Emacs and
impressively thorough knowledge of its deepest
secrets.
.PP
The above contributions were invaluable and needed little
improvement; I simply documented the new Emacs features,
edited and reformatted the manuscript,
and added more nifty adjectives.

.DS
 				     --Wendy P. Nather
.DE



