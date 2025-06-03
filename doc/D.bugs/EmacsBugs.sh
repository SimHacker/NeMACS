dbadd info "emacsbugs:setq-default case-fold-search has no effect when in .emacs_pro" <<"</FoO ThE bAr/>"
Node: setq-default case-fold-search has no effect when in .emacs_pro,  Up: Miscellaneous problems

neither (setq-default case-fold-search (value)) nor
(setq default-case-fold-search (value)) has any effect on the
default value of case-fold-search when in .emacs_pro.  This
seems to be the only such variable... 
also seems to affect overwrite-mode.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:03 1988	598330503
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:esc-x stop-remembering does not work interactively" <<"</FoO ThE bAr/>"
Node: ESC-x stop-remembering does not work interactively,  Up: Miscellaneous problems

It appears the "stop-remembering" command is not functioning properly
when run stand alone and not from a bound key i.e. ^X).

repeat with:

^X( aaaaaaaaaaaaaa(return)
ESC-X stop-remembering
^Xe	will put the a's in the buffer, the message
": stop-remembering" will appear in the minibuffer.
^Xe	will not execute, the message "you can't call a keyboard
macro within itself" will appear in the minibuffer.
*********************
this always works:
	
^X( aaaaaaaaaaaaaa(return)
^X)
^Xe		works correctly without the message
^Xe		works also and no message.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:03 1988	598330503
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:edit-macro always complains about procedures" <<"</FoO ThE bAr/>"
Node: edit-macro always complains about procedures,  Up: Miscellaneous problems

edit-macro always complains "<foobar> is a procedure, not a macro!"
as long as <foobar> is not a macro, even if <foobar> is not a procedure
(MLisp function) name.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:04 1988	598330504
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:files ending with newline & compile-it woes" <<"</FoO ThE bAr/>"
Node: files ending with newline & compile-it woes,  Up: report from Sjoerd Mullender

The files-should-end-with-newline message is not given when the
write is a consequence of ^X^E.
[This could be fixed by having compile-it use
(call-interactively (write-modified-files)) -mg

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:13 1988	598330513
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:handling abbrevs when filling a paragraph" <<"</FoO ThE bAr/>"
Node: Handling abbrevs when filling a paragraph,  Up: Miscellaneous problems

When "filling"  a paragraph,  every period is made to have two spaces
following it.   There's  a problem  here -- what about abbreviations,
such as "vs.", and so on?

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:01 1988	598330501
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:stupid behavior on non-existing filename" <<"</FoO ThE bAr/>"
Node: stupid behavior on non-existing filename,  Up: report from Sjoerd Mullender

Emacs behaves very stupidly on a non-existing file name in the Error log
window upon parse-error-messages-in-region.  I have to clean out the entire
window for parse-error-messages-in-region to do anything useful for me.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:12 1988	598330512
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:local-bind-to-key to ^x-something fails" <<"</FoO ThE bAr/>"
Node: local-bind-to-key to ^X-something fails,  Up: Miscellaneous problems

trying to local-bind-to-key something to ^X-<anything>
interactively fails because the keymap walk stops
after the ^X, since it is not yet locally bound to its keymap.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:02 1988	598330502
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:writing when the file system is full" <<"</FoO ThE bAr/>"
Node: Writing when the file system is full,  Up: Files

I had a large file (>100K). I deleted much of it, so that it became approx
50K. I then wrote the new version (^X-^S) and got a message stating that the
file system was full. 

I found that emacs had left me a zero byte file!!!  I didn't even have the
original version!!! This is not a good feature, you know? - fhp

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:52 1988	598330492
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:typeout windows failing to come up" <<"</FoO ThE bAr/>"
Node: Typeout windows failing to come up,  Up: Typeout windows


Typeout windows sometimes fail to come up, but hang until aborted by control-G
when there are several small top windows to be overlayed.  This is actually a
bug in overlay-top-window.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:40 1988	598330480
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:is-function-bound returns nonzero" <<"</FoO ThE bAr/>"
Node: is-function-bound returns nonzero,  Up: Miscellaneous problems

is-function-bound returns nonzero when the function is merely
autoloaded...

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:57 1988	598330497
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:undoing while generating mlisp" <<"</FoO ThE bAr/>"
Node: Undoing while generating MLisp,  Up: Undo

Undo sometimes undoes deletions incorrectly so that text goes into
the minibuffer instead of the buffer it was supposed to, at least while
generating MLisp.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:50 1988	598330490
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:typeout/minibuffer interaction" <<"</FoO ThE bAr/>"
Node: Typeout/Minibuffer interaction,  Up: Typeout windows

The interaction of typeout windows with the commands that read input from
the minibuffer still is unpolished (to be polite).  Though the minibuffer
input no longer disappears when the typeout window is displayed, the
typeout window goes away as soon as you type something.  I think the
typeout window should at least stay around until all the input has been
read.  That would require that getword, GetFileName, and maybe other things
be re-written so that once a typeout window is displayed, they leave it up
until the input has been read (or aborted).
Perhaps it would be useful if, once a typeout window has been
invoked by ?, it would continue to incrementally display all the choices
that match the input?  (Of course this could be optionally turned off.)
[mg]

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:40 1988	598330480
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:sending mail if you are su'ed" <<"</FoO ThE bAr/>"
Node: Sending mail if you are su'ed,  Up: Miscellaneous problems

berkmail.ml sends outgoing mail from root, rather than from
me, if I'm su'ed at the time of sending. -- this is quite bad!

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:55 1988	598330495
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:searching regular expressions" <<"</FoO ThE bAr/>"
Node: Searching regular expressions,  Up: Body, Next: Undo, Previous: Syntax tables

* menu:

* RegExpr bracket matching::
* RegExprs that are incorrect::

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:55 1989	608240815
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:frame input focus mishandling" <<"</FoO ThE bAr/>"
Node: Frame input focus mishandling,  Up: Frame handling bugs

* menu:

* Frames and Input focus::
* Command line args and views::
* Command line args and labels::
* Next frame fails::
* Mlisp debugger and pop-up-frames::


; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 22:00:06 1988	598330806
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:terminfo/termcap driver bugs" <<"</FoO ThE bAr/>"
Node: Terminfo/termcap driver bugs,  Up: Body, Next: NeWS driver bugs, Previous: Frame handling bugs

No bugs were mentioned in $doc/BUGS.

* menu:

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:43 1989	608240803
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:report from sjoerd mullender" <<"</FoO ThE bAr/>"
Node: report from Sjoerd Mullender,  Up: Miscellaneous problems

* menu:

* stupid behavior on non-existing filename::
* files ending with newline & compile-it woes::
* next-error updating::

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 22:03:13 1988	598330993
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:overwrite an existing window" <<"</FoO ThE bAr/>"
Node: overwrite an existing window,  Up: Miscellaneous problems

pop-to-buffer and visit-file should not overwrite an existing window if
the window is empty.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:07 1988	598330507
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:indent and switch statements" <<"</FoO ThE bAr/>"
Node: Indent and Switch statements,  Up: Helper utilities


Indent (the program that controls the indenting of C programs) has trouble
formatting C switch statements -- if you have braces alone on separate lines
and use a case indent of 1/2 tab stop, Indent botches the braces around the
switch statement.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:37 1988	598330477
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:get-tty-buffer gives no list" <<"</FoO ThE bAr/>"
Node: Get-tty-buffer gives no list,  Up: Miscellaneous problems

Typing '?' at a get-tty-buffer beeps without giving the list of buffers.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:56 1988	598330496
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:command line args and labels" <<"</FoO ThE bAr/>"
Node: Command line args and labels,  Up: Frame input focus mishandling

If pop-up-frames is nonzero, then visiting the files given as command line
arguments pops up frames with labels that do not match the buffers.  You can
fix such frames up by invoking setup-frame within them.


* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:24 1988	598330464
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:report from luigi semenzato" <<"</FoO ThE bAr/>"
Node: report from Luigi Semenzato,  Up: Miscellaneous problems

* menu:

* Long lines::
* Auto MLisp generation::

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 22:02:58 1988	598330978
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:regexprs that are incorrect" <<"</FoO ThE bAr/>"
Node: RegExprs that are incorrect,  Up: Searching regular expressions


The MLisp code is littered with places where regular expressions are
used wrong.  The most common wrong assumption is that * doesn't
match newline, while it really does.  This broke tags in the first
release, and seems to be responsible for at least some of the
rmail/smail problems.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:47 1988	598330487
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:painting in the wrong frame" <<"</FoO ThE bAr/>"
Node: Painting in the wrong frame,  Up: NeWS driver bugs

Once in a while when a new frame is created its image will be painted in the
frame that was most recently current, rather than in the new frame.  This may
be fixed by typing ^L in the new frame.  This doesn't happen very often.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:29 1988	598330469
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:unundoable - bug in emacs" <<"</FoO ThE bAr/>"
Node: Unundoable - bug in Emacs,  Up: Undo


Undo is sick.  I am looking into why it suddenly has started
saying Unundoable - bug in Emacs.  If this happens to you, please
try to recall exactly what you were doing and tell me about it. -mg

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:48 1988	598330488
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:undoing in overwrite mode" <<"</FoO ThE bAr/>"
Node: Undoing in Overwrite mode,  Up: Undo

The undo facility does not know how to undo changes made to the
text while in overwrite-mode.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:50 1988	598330490
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:regexpr bracket matching" <<"</FoO ThE bAr/>"
Node: RegExpr bracket matching,  Up: Searching regular expressions


From: Scott Comer <sunrise!sun!wert%rice.ARPA>

The * construct in regular expressions matches strings of zero or
more elements, not one or more.  See item 15, section 6.2, page 24,
"Unix Emacs", dated January 1983.

(pop-to-buffer "Silly demonstration")
(erase-buffer)
(insert-string "before <middle>")
(beginning-of-file)
(re-replace-string "\\(.*\\)<.*>\\(.*\\)" "\\1\\2")

This should leave "before " in the buffer, but it doesn't.  Putting any
character after the ">" in the buffer causes this to work as advertised.
Also, this works fine:

(pop-to-buffer "Silly demonstration")
(erase-buffer)
(insert-string "before <> ")
(beginning-of-file)
(re-replace-string "\\(.*\\)<.*>\\(.*\\)" "\\1\\2")

The "<>" is correctly matched, and eliminated from the string, even though
a ".*" part of the expression matches the null string. I suspect that what
is happening here is that when using the bracketing something gets screwed
up with the string matching stuff.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:46 1988	598330486
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:loadst always shows 0.00" <<"</FoO ThE bAr/>"
Node: loadst always shows 0.00,  Up: Helper utilities

loadst (-a option) always shows load as 0.00, when /dev/kmem is
unreadable.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:37 1988	598330477
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:hanging directory frames" <<"</FoO ThE bAr/>"
Node: Hanging directory frames,  Up: NeWS driver bugs

Sometimes a new pop-up frame resulting from visiting a directory with
visit-file will hang (apparently because of the ls) until it is redisplayed
from the frame menu.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:30 1988	598330470
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:expanding the ~ in emacs" <<"</FoO ThE bAr/>"
Node: Expanding the ~ in Emacs,  Up: Files


When I 'cd ~' in Emacs 2.2, it correctly expands this to /usr/u1/fhp.
Yet, if I issue the 'cd ~' from within a shell window, it expands to 
/usr/u2/fhp.  What's up????

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:52 1988	598330492
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:zapping the wrong frame" <<"</FoO ThE bAr/>"
Node: Zapping the wrong frame,  Up: NeWS driver bugs

Zapping an frame via its frame or icon menu or often zaps some other frame.
This seems to be due to a bug in LiteMenu that causes ThisWindow to misinform
the menu action procedure as to which frame is to get the /destroy message.
It turns out to be delivered to the frame that last got a message from anyone.
(This is because ThisWindow dredges the send stack for the most recent window
object and returns that.)  This is usually the frame that was last updated or
touched by the mouse.  One way to avoid the problem is to stroke the frame's
client canvas with the mouse a few times before killing it with the "Zap" menu
item.  There is no such way to appease iconified frames.  It's better to open
icons and zap them from the frame menu.  You can always kill the frame you
want by switching to it and doing delete-current-frame (^X-K), or by using
delete-frame or edit-frame-list.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:30 1988	598330470
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:print truncates strings" <<"</FoO ThE bAr/>"
Node: print truncates strings,  Up: Miscellaneous problems

print truncates displayed strings at the first null.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:59 1988	598330499
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:pausing wedged channels" <<"</FoO ThE bAr/>"
Node: Pausing Wedged channels,  Up: Subprocess code

Pausing and resuming an Emacs session causes its channels to be left in a
state where they will not respond to any input, and generate no output, even
though Emacs thinks the channel is running.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:43 1988	598330483
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:miscellaneous problems" <<"</FoO ThE bAr/>"
Node: Miscellaneous problems,  Up: Body, Next: Frame handling bugs, Previous: Files

* menu:

* Sending mail if you are su'ed::
* ^U-^Q% inserting::
* Get-tty-buffer gives no list::
* is-function-bound returns nonzero::
* set-paragraph-style does not set right-margin:: 
* print truncates strings::
* adjusting markers::
* Shall I kill it?::
* Handling abbrevs when filling a paragraph::
* local-bind-to-key to ^X-something fails::
* setq-default case-fold-search has no effect when in .emacs_pro::
* ESC-x stop-remembering does not work interactively::
* edit-macro always complains about procedures::
* ParenScan confusion::
* keys-to-string \000::
* parse-error-messages-in-region returning number of errors::
* overwrite an existing window::
* query-replace reports the wrong number::
* report from Luigi Semenzato::
* report from Sjoerd Mullender::



; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:58 1989	608240818
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:frames and input focus" <<"</FoO ThE bAr/>"
Node: Frames and Input focus,  Up: Frame input focus mishandling

Frames should not be given input focus just because they have received a
damage event.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:22 1988	598330462
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:x driver under x2.20" <<"</FoO ThE bAr/>"
Node: X driver under X2.20,  Up: X driver bugs

The X driver does not work yet under X2.20.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:33 1988	598330473
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:parenscan confusion" <<"</FoO ThE bAr/>"
Node: ParenScan confusion,  Up: Miscellaneous problems

ParenScan does not ignore parens in quotes, and is confused by single
quotes inside of comments.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:05 1988	598330505
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:next-error updating" <<"</FoO ThE bAr/>"
Node: next-error updating,  Up: report from Sjoerd Mullender

next-error does no longer update the line numbers of the errors
when lines are inserted in or removed from the file. [I didn't
think it ever did? - mg]

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:13 1988	598330513
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:new frames annoying" <<"</FoO ThE bAr/>"
Node: New frames annoying,  Up: NeWS driver bugs

When a new frame is created, it is sometimes painted with the image of the
frame that was most recently current before it is painted with its own
image.  This leaves the frame in the proper state, but it may be annoying.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:29 1988	598330469
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:frame handling bugs" <<"</FoO ThE bAr/>"
Node: Frame handling bugs,  Up: Body, Next: Terminfo/termcap driver bugs, Previous: Miscellaneous problems

* menu:

* restore-window-layout::
* Frame input focus mishandling::

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:42 1989	608240802
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:keys-to-string 000" <<"</FoO ThE bAr/>"
dbprint: key emacsbugs:keys-to-string 000 not found in database info
</FoO ThE bAr/>
dbadd info "emacsbugs:bogus setmark to n" <<"</FoO ThE bAr/>"
Node: Bogus setmark to n,  Up: Subprocess code

When a process generates output rapidly, small parts get lost, especially if
you do other things while the output is being placed in the buffer.  This
results in "Bogus setmark to n" errors, where n is negative.


* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:42 1988	598330482
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:what drivers work" <<"</FoO ThE bAr/>"
Node: What drivers work,  Up: X driver bugs

X10 works, X11 doesn't.  What has DECWRL done to help in this area?

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:33 1988	598330473
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:string to process" <<"</FoO ThE bAr/>"
Node: String to process,  Up: Subprocess code

string-to-process fails on very large output strings.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:42 1988	598330482
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:read only buffers" <<"</FoO ThE bAr/>"
Node: Read only buffers,  Up: Files

The installation of the set read-only buffer for read-only files left
some unfilled holes:

write-named-file fails on read-only buffers.

Try visiting a file into a buffer that is read-only.  (e.g. visit a file
that would go into a buffer that already exists with ask-about-buffer-names
on, and give the name of the read-only buffer.)  It changes the filename
associated with the buffer but does not do anything further before
complaining "buffer n is read-only, you cannot change it".

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:53 1988	598330493
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:adjusting markers" <<"</FoO ThE bAr/>"
Node: adjusting markers,  Up: Miscellaneous problems

replace-string et al do not adjust markers properly if the target string
encloses a marker and the replacement string is of different length.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:59 1988	598330499
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:shall i kill it?" <<"</FoO ThE bAr/>"
Node: Shall I kill it?,  Up: Miscellaneous problems

"you still have 1 process running. shall i kill them? "
should be "shall i kill it? "

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:55:00 1988	598330500
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:next frame fails" <<"</FoO ThE bAr/>"
Node: Next frame fails,  Up: Frame input focus mishandling

After a frame has been deleted, next-frame and previous-frame sometimes fail
when invoked in the deleted frame's neighboring frames.  For instance, if
there are frames 0, 1, and 2, and frame 1 is deleted, then invoking
next-frame in frame 0 will sometimes have no effect.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:25 1988	598330465
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:news driver bugs" <<"</FoO ThE bAr/>"
Node: NeWS driver bugs,  Up: Body, Next: X11 bugs, Previous: Terminfo/termcap driver bugs


* menu:

* No guarantee under NeWS 1.0::
* New frames annoying::
* Painting in the wrong frame::
* Hanging directory frames::
* Zapping the wrong frame::

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:44 1989	608240804
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:^u-^q% inserting" <<"</FoO ThE bAr/>"
Node: ^U-^Q% inserting,  Up: Miscellaneous problems

^U-^Q%  inserts only one % not 4 as it should.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:56 1988	598330496
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:typeout windows" <<"</FoO ThE bAr/>"
Node: Typeout windows,  Up: Body, Next: Subprocess code, Previous: Display code

* menu:

* Typeout windows failing to come up::
* Typeout/Minibuffer interaction::

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:50 1989	608240810
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:subprocess code" <<"</FoO ThE bAr/>"
Node: Subprocess code,  Up: Body, Next: Text editor, Previous: Typeout windows

* menu:

* Bogus setmark to n::
* String to process::
* Pausing Wedged channels::
; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:51 1989	608240811
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:undoing ^un^xe" <<"</FoO ThE bAr/>"
Node: Undoing ^Un^Xe,  Up: Undo

Undo has some problem associated with trying to undo ^Un^Xe, however.  It
seems not to be able to undo things it used to undo, and when it can't
undo, instead of saying something graceful, it beeps and says its a bug in
emacs.  Perhaps this is only in the case of macros that have aborted.

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:49 1988	598330489
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:naming buffers" <<"</FoO ThE bAr/>"
Node: Naming buffers,  Up: Files


Visit-file does not properly handle the case where a buffer used to be
visiting a file but has had the associated file name changed by write
file (maybe also read-file, I haven't tried that).  If you visit
/etc/group, write-named-file "/tmp/q", then do visit-file "/etc/group"
it will put you back into the buffer that had supposedly been /tmp/q.
[mg]

* menu:

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 21:54:54 1988	598330494
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:x driver bugs" <<"</FoO ThE bAr/>"
Node: X driver bugs,  Up: Body, Next: System V bugs, Previous: X11 bugs

* menu:

* X driver under X2.20::
* What drivers work::

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:46 1989	608240806
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:system v bugs" <<"</FoO ThE bAr/>"
Node: System V bugs,  Up: Body, Next: Helper utilities, Previous: X driver bugs


* menu:

* X2.20 under SYSV::
* Screen update pauses::

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:47 1989	608240807
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:syntax tables" <<"</FoO ThE bAr/>"
Node: Syntax tables, Next: Searching regular expressions, Previous: Text editor, Up: Body

No bugs were mentioned in $doc/BUGS.

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:53 1989	608240813
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:display code" <<"</FoO ThE bAr/>"
Node: Display code,  Up: Body, Next: Typeout windows, Previous: Helper utilities

There is a problem in when overwrite-mode is set to 1 and the function
newline-and-backup (normally bound to control-O) is executed.  The display
appears as if the rest of the line in which the cursor was situated has
disappear, but moving the cursor off the line or repainting the screen
makes the line reappear in the proper place (i.e.  after the inserted
newline).

I believe this is yet another manifestation of the display bug 
we have seen before, where the update algorithm "optimizes"
away a change within a single line. - hutch!barber (Steve Barber)

* menu:

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:49 1989	608240809
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:text editor" <<"</FoO ThE bAr/>"
Node: Text editor,  Up: Body, Next: Syntax tables, Previous: Subprocess code

Emacs 2.15 - text-mode doesn't auto-fill

From: Matt Landau <rutgers!diamond.bbn.com!mlandau>

  There's something about 2.15 that's been bugging me for a long time,
which I just cannot seem to track down.  It appears that text-mode is
supposed to turn on auto-fill-mode, but when a new text-mode buffer
is created (with default-auto-major-mode set to text-mode), autofill
isn't in effect.

  I've tried activating it in every way I can think of from my own
#text-mode-hook, but nothing seems to work.  Moreover, the first 
time I try to turn it on MANUALLY (^U 1 Meta-X auto-fill-mode) nothing
happens.  The second time, it works.

  Any known problems with the 2.15 auto-fill-mode?  If not, you can
add this one to the "weird things that only happen to one person" file.

* menu:

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:52 1989	608240812
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:definitions" <<"</FoO ThE bAr/>"
Node: Definitions,  Up: Top, Next: Titlepage, Previous: BugsBody

.ds EV V2.20
.ds ]L "Bugs List"


; Emacs

LastUpdateBegin
broderic@dot,	Mon Dec 19 14:43:21 1988	598563801
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:x11 bugs" <<"</FoO ThE bAr/>"
Node: X11 bugs,  Up: Body, Next: X driver bugs, Previous: NeWS driver bugs

No appropriate bugs found in $doc/BUGS.

* menu:

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:45 1989	608240805
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:contents" <<"</FoO ThE bAr/>"
Node: Contents, Up: Bugs

Table of contents from node (EmacsBugs)Bugs

* menu:
* Rebuild::
----
*     Titlepage::
*     BugsBody::
* 	Frame handling bugs::
* 	    restore-window-layout::
* 	    Frame input focus mishandling::
* 		Frames and Input focus::
* 		Command line args and views::
* 		Command line args and labels::
* 		Next frame fails::
* 		Mlisp debugger and pop-up-frames::
* 	Terminfo/termcap driver bugs::
* 	NeWS driver bugs::
* 	    No guarantee under NeWS 1.0::
* 	    New frames annoying::
* 	    Painting in the wrong frame::
* 	    Hanging directory frames::
* 	    Zapping the wrong frame::
* 	X11 bugs::
* 	X driver bugs::
* 	    X driver under X2.20::
* 	    What drivers work::
* 	System V bugs::
* 	    X2.20 under SYSV::
* 	    Screen update pauses::
* 	Helper utilities::
* 	    Indent and Switch statements::
* 	    loadst always shows 0.00::
* 	Display code::
* 	Typeout windows::
* 	    Typeout windows failing to come up::
* 	    Typeout/Minibuffer interaction::
* 	Subprocess code::
* 	    Bogus setmark to n::
* 	    String to process::
* 	    Pausing Wedged channels::
* 	Text editor::
* 	Syntax tables::
* 	Searching regular expressions::
* 	    RegExpr bracket matching::
* 	    RegExprs that are incorrect::
* 	Undo::
* 	    Unundoable - bug in Emacs::
* 	    Undoing ^Un^Xe::
* 	    Undoing while generating MLisp::
* 	    Undoing in Overwrite mode::
* 	Files::
* 	    Expanding the ~ in Emacs::
* 	    Writing when the file system is full::
* 	    Read only buffers::
* 	    Naming buffers::
* 	Miscellaneous problems::
* 	    Sending mail if you are su'ed::
* 	    ^U-^Q% inserting::
* 	    Get-tty-buffer gives no list::
* 	    is-function-bound returns nonzero::
* 	    set-paragraph-style does not set right-margin::
* 	    print truncates strings::
* 	    adjusting markers::
* 	    Shall I kill it?::
* 	    Handling abbrevs when filling a paragraph::
* 	    local-bind-to-key to ^X-something fails::
* 	    setq-default case-fold-search has no effect when in .emacs_pro::
* 	    ESC-x stop-remembering does not work interactively::
* 	    edit-macro always complains about procedures::
* 	    ParenScan confusion::
* 	    keys-to-string \000::
* 	    parse-error-messages-in-region returning number of errors::
* 	    overwrite an existing window::
* 	    query-replace reports the wrong number::
* 	    report from Luigi Semenzato::
* 		Long lines::
* 		Auto MLisp generation::
* 	    report from Sjoerd Mullender::
* 		stupid behavior on non-existing filename::
* 		files ending with newline & compile-it woes::
* 		next-error updating::
-----

; Emacs

LastUpdateBegin
broderic@dot,	Fri Dec 16 22:06:34 1988	598331195
LastUpdateEnd

RebuildBegin
(save-node (info-go-up) (table-of-contents "Contents"))
RebuildEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:to do" <<"</FoO ThE bAr/>"
Node: To Do,  Up: Top

1) Perfect the Original Form resource::

2) somehow fix the trailing " in the headers::
    I think that this is a 'troff' problem.

3) make sure that the correct 'version' number pops up in
    the footer and the title page

* menu:


; Emacs

LastUpdateBegin
broderic@dot,	Mon Dec 19 14:34:22 1988	598563262
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:files" <<"</FoO ThE bAr/>"
Node: Files,  Up: Body, Next: Miscellaneous problems, Previous: Undo

* menu:

* Expanding the ~ in Emacs::
* Writing when the file system is full::
* Read only buffers::
* Naming buffers::

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:57 1989	608240817
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:body" <<"</FoO ThE bAr/>"
Node: Body,  Up: Top, Next: Definitions, Previous: Titlepage

* menu:

* Frame handling bugs::
* Terminfo/termcap driver bugs::
* NeWS driver bugs::
* X11 bugs::
* X driver bugs::
* System V bugs::
* Helper utilities::
* Display code::
* Typeout windows::
* Subprocess code::
* Text editor::
* Syntax tables::
* Searching regular expressions::
* Undo::
* Files::
* Miscellaneous problems::

; Emacs

LastUpdateBegin
mg@dot,	Mon Apr 10 15:46:31 1989	608240791
LastUpdateEnd

</FoO ThE bAr/>
dbadd info "emacsbugs:top" <<"</FoO ThE bAr/>"
Node: Top, Up: (DevoDoc)Top

Known problems still outstanding in pre-alpha X2.20 Emacs:

* menu:

* To Do::			Stuff still to do to the bugs list

* Flatten:: 			generate linear document of troff source
* Print::			print linear document
* Plain::			create linear document without troff codes

* Visit flat document::		edit the linear document
* Delete flat document::	delete the linear document buffer
* TROFF macros::		Visit the troff macros used in this document
* Index header::		troff header for index
* TOC header::			troff header for table of contents

* Contents::			List of nodes in this tree, in doc. order
* Index::			Alphabetical list of all nodes in this tree
* Unreferenced nodes::		Nodes in this nodeset not in the contents

* Makefile::			Makefile to generate this doc

* Obsolete::
-----
* Definitions::			troff definitions
* Titlepage::

* Body::
-----


; Emacs

;----------------------------------------------------------------------
; These are things that will be different for different documents.
;----------------------------------------------------------------------

; Title of entire document is given in Title resource of this top node
TitleBegin
Emacs V2.20 Bugs
TitleEnd

; Makefile, troff libraries live in this directory
DocDirectoryBegin
/hoard/master/doc/D.bugs/
DocDirectoryEnd

; Flattened document will be placed in buffer named by FlatBuffer
FlatBufferBegin
Bugs.nr
FlatBufferEnd

;----------------------------------------------------------------------
; These are things that are the same for all documents
;----------------------------------------------------------------------

PrintBegin
(execute-resource "Flatten")
(execute-shell-command
    (concat
	"cd " (resource-to-string "DocDirectory") ";"
	"make print 'NRSRC="
	    (buffer-to-temp-file (resource-to-string "FlatBuffer")) "'"
    )
    "print"
)
0
PrintEnd

FlattenBegin
(flatten-troff-document (resource-to-string "FlatBuffer"))
0
FlattenEnd

Visit flat documentBegin
    (pop-to-buffer (resource-to-string "FlatBuffer"))
    (beginning-of-file)
    0
Visit flat documentEnd

Delete flat documentBegin
    (delete-buffer (resource-to-string "FlatBuffer"))
    (message "buffer "(resource-to-string "FlatBuffer") " deleted")
    0
Delete flat documentEnd

MakefileBegin
    (visit-file (concat (resource-to-string "DocDirectory") "Makefile"))
    0
MakefileEnd

----------------------------------------------------------------------

PlainBufferBegin
BUGS
PlainBufferEnd

PlainBegin
(flatten-text-document (resource-to-string "PlainBuffer"))
(pop-to-buffer (resource-to-string "PlainBuffer"))
(beginning-of-file)
0
PlainEnd


LastUpdateBegin
mg@dot,	Fri Apr 21 17:15:25 1989	609196525
LastUpdateEnd

</FoO ThE bAr/>
