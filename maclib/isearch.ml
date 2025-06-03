; isearch.ml (0.10) -*- mlisp -*-	incremental search
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package defines incremental search mode.	 As you type in the search
; This package defines incremental search mode.	 As you type in the search
; string, the cursor moves to the next place in the buffer where the string
; you have typed so far is found.  When you have typed enough characters to
; identify the place you want, you can stop.  Serving suggestion:
;
;       (autoload "isearch-forward" "isearch" "\^S")
;       (autoload "isearch-backward" "isearch" "\^R")
;       (autoload "re-isearch-forward" "isearch" "\e\^S")
;
; Note that ESC-^R is already taken, but ESC-^S-^R does re-isearch-backward.

;SYNOPSIS
;
;   isearch-forward		Incremental Search forward
;   isearch-backward		Incremental Search backward
;   re-isearch-forward		ditto, with regular expressions
;   re-isearch-backward		ditto, with regular expressions
;
; Default key Bindings
;   \^@	    char to exit search without executing
;   \^Q	    char to quote control keys
;   \^R	    char to search again backward
;   \^S	    char to search again forward
;   \^W	    char to gobble word into search string
;   \^Y	    char to gobble line into search string
;   \^\	    char to prefix subcommands
;   \^?	    char to undo mistakes
;   \^E     char to recursively edit [was '\^E']
;   \^T     char to toggle re-search [was '\^T']
; 
; Option settings
;   search-exit-option		1	control/meta chars exit search
;   search-yank-jumps-back	0	set to 1 for gnumacs purists.
;   pop-up-search-transient	0 or 1	enable transient search window
;					to make slow terminals bearable.
;   Isearch-slow-speed		2400	speed we consider slow
;   Isearch-slow-window-lines	2	size of transient search window
;   search-context-size		2	same as above
;   auto-push-point-option	500	distance we consider far (in chars)
;   auto-push-point-notification "^@"   message to inform user that we pushed
;                                       the search starting point so it's
;					easy to undo if it moved far away.
;
; Instead of the traditional losing ESC, search-exit-char defaults to ^@
; so now exiting with ESC commands works the same as with control commands.
; Exiting does an automatic ^@ anyhow if the search moved you far away, and
; many keyboards give you ^@ if you type control-space so it's easy to type.
;
; Maybe isearch should take prefix arguments for bounded isearch?
; e.g. ^U^S could limit searching to the current function or paragraph.
;
; Incremental Search commands:
;	^G	quit search, putting dot at original position, or
;		if failing discards characters that could not be found.
;	^G^G	is therefore guaranteed to cancel the search.
;	^Q	quote next character into search string.
;	^R	search backwards in file for current string, or
;		fetch last string searched for if current string is null.
;	^S	search forward in file for current string, or
;		fetch last string searched for if current string is null.
;	^W	add next word after search match to search string.
;	^Y	add rest of line after search match to search string.
;	^@	terminate search, or
;		enter string-search mode if current string is null.
;	DEL	undo commands you typed by mistake.
;	^*	other control keys exit search and then execute normally,
;		except if you set search-exit-option zero,
;		in which case they get searched for.
;	*	printing characters get searched for.  Tab and Return are
;		considered printing.  Return searches for newline.
;	edit	enter recursive edit.  this crock is disabled.
;	flip	toggle re-Isearch mode.	 set search-flip-char to enable this.
;	^\^T	toggle re-Isearch mode, which is a temporary kludge.
;	^\^B	search from beginning.
;	^\^E	search from end.
;
;	The regular expression commands are not yet implemented,
;	so use ESC-^S (re-search-forward) or ^\^T for now.
;	^\|	separates alternatives.
;	^\`	match when at beginning of buffer.
;	^\<	match when before dot.
;	^\=	match when at dot.
;	^\>	match when after dot.
;       ^\'     match when at end of buffer.
;	^\^	match when at the beginning of a line.	Must be first.
;	^\$	match when at the end of a line.  Must be last.
;	^\b	match when at a word boundary.
;	^\B	match when not at a word boundary.
;	^\.		match any character except newline.
;	^\w		match any word character.
;	^\W		match any non-word character.
;	^\[ STR ^\]	match any character in the string STR.
;	^\[^ STR ^\]	match any character not in the string STR.
;	^\( PAT ^\)	remembers the string matched by PAT.
;	^\1 ... ^\9	match the nth remembered string.
;	X ^\*		allow X to match zero or more times, always
;			trying for the longest match, shortening it
;			only if needed to allow the rest to match.

;DESCRIPTION
;
; NOTE:	    On slow terminals (usually, those at < 2400 baud), incremental
;	    search works in a transient window on the top of the screen by
;	    default, instead of in the window that the buffer was
;	    originally in.  The transient window shows search-context-size
;	    lines of context above and below the current search match.	If
;	    you want incremental search working in the current window
;	    regardless of the terminal speed, set the variable
;	    pop-up-search-transient to zero.
;
; The basic incremental search command, isearch-forward, is bound to ^S.
; ^S reads in characters and positions the cursor at the first occurrence
; of the characters that you have typed.  If you type ^S and then F, the
; cursor moves right after the first "F".  Type an "O", and see the cursor
; move to after the first "FO".  After another "O", the cursor is after the
; first "FOO" after the place where you started the search.  At the same
; time, the "FOO" has echoed at the bottom of the screen.
;
; If you type a mistaken character, you can rub it out.	 After the FOO,
; typing a rubout makes the "O" disappear from the bottom of the screen,
; leaving only "FO".  The cursor moves back to the "FO".  Rubbing out the
; "O" and "F" moves the cursor back to where you started the search.
;
; When you are satisfied with the place you have reached, you can type an
; ESC, which stops searching, leaving the cursor where the search brought
; it.  Also, any command not specially meaningful in searches stops the
; searching and is then executed.  Thus, typing ^A would exit the search
; and then move to the beginning of the line.  ESC is necessary only if the
; next command you want to type is a printing character, Rubout, ESC or
; another search command, since those are the characters that would not
; exit the search.
;
; Sometimes you search for "FOO" and find it, but not the one you expected
; to find.  There was a second FOO that you forgot about, before the one
; you were looking for.	 Then type another ^S and the cursor will find the
; next FOO.  This can be done any number of times.  If you overshoot, you
; can rub out the ^S's.  You can also repeat the search after exiting it,
; if the first thing you type after entering another search (when the
; argument is still empty) is a ^S.
;
; If your string is not found at all, the minibuf says "Failing I-Search".
; The cursor is after the place where Emacs found as much of your string as
; it could.  Thus, if you search for FOOT, and there is no FOOT, you might
; see the cursor after the FOO in FOOL.	 At this point there are several
; things you can do.  If your string was mistyped, you can rub some of it
; out and correct it.  If you like the place you have found, you can type
; ESC or some other Emacs command to accept what the I-search offered.	Or
; you can type ^G, which throws away the characters that could not be found
; (the "T" in "FOOT"), leaving those that were found (the "FOO" in "FOOT").
; A second ^G at that point undoes the search entirely.
;
; The ^G "quit" command does special things during searches; just what,
; depends on the status of the search.	If the search has found what you
; specified and is waiting for input, ^G cancels the entire search.  The
; cursor moves back to where you started the search.  If ^G is typed while
; the search is actually searching for something or updating the display,
; or after search failed to find some of your input (having searched all
; the way to the end of the file), then only the characters which have not
; been found are discarded.  Having discarded them, the search is now
; successful and waiting for more input, so a second ^G will cancel the
; entire search.  Make sure you wait for the first ^G to ding the bell
; before typing the second one; if typed too soon, the second ^G may be
; confused with the first and effectively lost.
;
; You can type ^R at any time to start searching backwards.  If a search
; fails because the place you started was too late in the file, you should
; do this.  Repeated ^R's keep looking for more occurrences backwards.  A
; ^S starts going forwards again.  ^R's can be rubbed out just like
; anything else.  If you know that you want to search backwards, you can
; use ^R instead of ^S to start the search, because ^R is also a command
; (isearch-backward) to search backward.
;
; ESC-^S runs re-isearch-forward, which searches for a regular expression
; instead of a literal string.	Characters such as .*\[] are special here.
; Unfortunately the command ESC-^R is already taken by reposition-window,
; so tradition has stuck us with an inconsistent user interface, but when I
; merge re-isearch with isearch there'll be no need for separate commands:
; anything not part of a regular expression is typed in normally, anything
; that is part of a regular expression has to be prefixed with ^\ and will
; be echoed in reverse video to mark it as such.

;HISTORY
;
; 16-Jan-87	Devon McCullough (Devon @ ai.ai.mit.edu) wrote this
;		to replace incr-search.ml which was not quite right.
; 13-Oct-87	Tp Brisco changed things around to use keymaps, and
;		#keymap-dispatch-on-input - as it should.
; 1-Apr-88	mg made some tweaks here and there; use setq-option-default to
;		set option default values only if the user has not already set
;		them in an init file.

;DOCUMENTATION
;
; %is-spot = current stack level
; %is-seek = desired stack level
; %is-char = character user typed, or
;	     -1 for search-exit-character
;	     -2 for string-search
;	     -3 for quit
; %is-goal = where search ended
; %is-b %is-r %is-s %is-g = future values of these 4 variables:
; %is-backward = search direction
; %is-regexp = flag regexp mode which I would like to flush
; %is-string = search string
; %is-g-spot = stack level of last winning search
; (dot) = leading end of found string
; (mark) = trailing end of found string
;
; Although %is-backward is never negative, sometimes %is-b is.
; This tells #is-found to prevent characters after mark from matching.
; ^R does this to skip completely over the current match.
; ^Q and self-quoting characters do this if the search string was empty.
; The search-reverse primitive always moves backward at least one character,
; while search-forward moves forward zero or more characters.
; Therefore #is-found has to hop forward before searching backward,
; unless %is-b is negative in which case it narrows the buffer instead.

;BUGS
;
; * slowly mode loses horribly if the thing you're searching for is
;   not already on the screen when you start searching.  It's as if
;   inside and after returning from use-transient-window the primitive
;   goto-character doesn't do anything, or acts at random.
;   Well I finally fixed this bug, but the fix is so horrible that
;   I still consider it not really fixed:  I do a (sit-for 0) before
;   each (goto-character ...) and everything works just fine.
;   Maybe we need a goto-character-really-i-mean-it-for-sure primitive?
;
; * slowly mode makes the real mode line go away while the transient
;   window is displayed.  I assume this is a bug in typeout.ml and
;   since incr-search.ml had the same bug I'm not going to worry.
;
; * slowly mode should not pop up a window until it absolutely needs to.
;   (dot-is-visible) should be able to tell us when.  Of course it might
;   not tell us if some other window is already showing the same buffer.
;   We need to be able to specify (dot-is-visible which-window) to win.
;   All this display lossage!  I sense a tarpit here somewhere.
;
; * Isearch-slow-speed is ignored in favor of terminal-is-slow,
;   because I don't know how to determine a terminal's speed.
;
; * I foolishly trust use-transient-window not to mung the mode line,
;   so I don't save mode-line-format even though incr-search.ml did.
;
; * Typing ^G while the ... is displayed should act as during a failing
;   isearch, but I don't think mlisp has this capability, and I
;   know that many un*x systems do not have the capability to get
;   interrupts from typing ^G anyhow.  Nobody will ever complain.
;
; * #string-search needs to be properly implemented.
;
; * a (search-default-string) primitive would be very nice.
;   a (buffer-is-narrowed) primitive would also be nice.  In general, there
;   are far too many data structures in this editor that can't be accessed.
; 
; THINGS TO FIX
; - in the @is-keymap, ^Q should be bound to @is-cntlq-keymap, but it doesn't
;   appear to work -- so I bound ^Q to #char-is-search-quote-char, and then call
;   #keymap-dispatch-on-input from there.
; - in the @is-keymap, similiarly, the ^\ should be bound to @is-ex-keymap,
;   but that didn't work either. So I use the #char-is-extended-command
;   instead, and in there do a #keymap-dispatch-on-input with the correct
;   keymap


; Set up the default options  
; 
(setq-option-default search-exit-option 1)
(setq-option-default search-yank-jumps-back 0)	; unlike gnumacs,
						; we stay put.
(setq-option-default case-fold-search 1)  ; disregard case when searching
(setq-option-default Isearch-re 0)
(setq-option-default pop-up-search-transient 0)
;"Isearch-slow-speed" "2400"
;"Isearch-slow-window-lines" "2"
(setq-option-default search-context-size 2)
(setq-option-default auto-push-point-option 500)
(setq-option-default Isearch-string "\"\"")
(setq-option-default auto-push-point-notification "Mark set.")

; The top-level functions are just wrappers for #is.
; 
(defun (isearch-forward (#is 0 0)))
(defun (isearch-backward (#is 1 0)))
(defun (re-isearch-forward (#is 0 1)))
(defun (re-isearch-backward (#is 1 1)))

;;
;; Below functions are for #keymap-dispatch used further below
;; These are the basis for the commands
;;
 
; Exit nicely. Saving the string. A "correct" exit.
(defun (#char-is-exit-char
    (setq %is-seek
	(setq %is-char (if (= %is-string "") -2 -1)))
))

; Stack location of last "right" match
(defun (#char-is-g-spot-char
    (setq %is-seek
	  (if (= %is-spot %is-g-spot)
	      (setq %is-char -3)
	      %is-g-spot)
    )
))

; Delete character from isearch pattern
(defun (#char-is-search-delete-char
    (setq %is-seek
	  (if %is-spot
	      (- %is-spot 1)
	      (progn (beep) 0)
	  )
    )
))

; Search again beyond this point
(defun (#char-is-search-repeat-char
    (setq %is-seek 
	  (progn
		(set-mark)
		(setq %is-b 0)
		(setq %is-s (if (& (= %is-string "")
				   (! %is-backward))
				Isearch-string
				
				%is-string))
		(+ %is-spot 1)
	  )
    )
))

; Switch to isearch-backward from this point
(defun (#char-is-search-reverse-char
    (setq %is-seek
	  (progn
		(set-mark)
		(setq %is-b -1)
		(setq %is-s (if (& (= %is-string "")
				   %is-backward)
				Isearch-string
				%is-string))
		(+ %is-spot 1)
	  )
    )
))

; Echo ^Q- first, next time called, insert the character in the search
; sequence. The "^Q" test should really be "where-is-bound"
(defun (#char-is-search-quote-char
    (if (= "\^Q" %subsys-char)
	(progn 
	    (#is-message "^Q-")
	    (#keymap-dispatch-on-input "@is-cntlq-keymap" %is-prompt
		(current-window) 0))
	(progn 
	    (setq %is-seek
		(progn 
		    (setq %is-b (if (length %is-string)
				    %is-backward
				    (- %is-backward)))
		    (setq %is-s (concat %is-string %subsys-char))
		    (+ %is-spot 1)))
	)
    )
))

; 'yank' next word from real buffer into search pattern
(defun (#char-is-search-yank-word-char
    (save-excursion
	(if %is-backward (exchange-dot-and-mark))
	(set-mark)
	(forward-word)
	(setq %is-b (if (& search-yank-jumps-back (= %is-string ""))
			(- %is-backward)
			%is-backward))
	(setq %is-s (concat %is-string (region-to-string)))
	(setq %is-seek (+ %is-spot 1))
    )
))

; 'yank' line from buffer into search pattern
(defun (#char-is-search-yank-line-char
    (save-excursion
	(if %is-backward (exchange-dot-and-mark))
	(set-mark)
	(end-of-line)
	(setq %is-b (if (& search-yank-jumps-back (= %is-string ""))
			(- %is-backward)
			%is-backward))
	(setq %is-s (concat %is-string (region-to-string)))
	(setq %is-seek (+ %is-spot 1))
    )
))

; Toggle isearch-forward/isearch-backward. Unused currently.
(defun (#char-is-search-flip-char
    (setq %is-seek
	  (progn
		(setq %is-regexp (! %is-regexp))
		(+ %is-spot 1)
	  )
    )
))

; Edit the search pattern. Currently unbound. Not guaranteed.
(defun (#char-is-search-edit-char
    (setq %is-seek (#is-crock))
))

; Invoke 'help' function.
; Currently buggy. Needs where-is-bound to work correctly.
(defun (#char-is-help-char
    (setq %is-seek (#is-help))
))

; Default routine. It will either put another char into the search string, or
; abort the search executing the key-sequence typed
(defun (#char-is-anything-else
    (setq %is-char (string-to-char %subsys-char))
    (if (&
	  search-exit-option
	  (< %is-char ' ')
	  (!= %is-char '\t')
	  (!= %is-char '\r')
	)
	(setq %is-seek -1)
	(progn
	      (setq %is-b (if (length %is-string)
			      %is-backward
			      (- %is-backward)))
	      (setq %is-s (concat %is-string
				  (if (= %is-char '\r')
				      "\n"
				      (char-to-string %is-char))))
	      (setq %is-seek (+ %is-spot 1))
	)
    )
))


; ----------------------- extended isearch commands ------------------------
; bound to keymap @is-keymap below
; 

; To invoke the extended commands
(defun (#char-is-search-special-char
    (#is-message "^\\-")
    (#keymap-dispatch-on-input "@is-ex-keymap" %is-prompt
	(current-window) 0)
))
 
; Restart search from the beginning of file
(defun (#is-beginning-of-file
    (setq %is-seek
	(progn (beginning-of-file)
	    (set-mark)
	    (setq %is-b 0)
	    (setq %is-s %is-string)
	    (+ %is-spot 1)))
))

; restart search from the end of file
(defun (#is-end-of-file
    (setq %is-seek
	(progn 
	    (end-of-file)
	    (set-mark)
	    (setq %is-b 1)
	    (setq %is-s %is-string)
	    (+ %is-spot 1)))
))

; redwraw the display
(defun (#is-redraw-display
    (redraw-display)
))

; The default routine
(defun (#is-unimplemented
    (setq %is-seek
	(progn (message "sorry, can't do this yet")
	    %is-spot))
))

; Toggle isearch/regexp-isearch
(defun (#is-toggle-re-isearch
    (setq %is-regexp (! %is-regexp))
))

; ----------------------end of extended isearch commands------------------

; 
; Set up the keymaps for #keymap-dispatch-on-input
; 
(define-keymap "@is-cntlq-keymap" "#char-is-search-quote-char")

(define-keymap "@is-ex-keymap" "#is-unimplemented")
(use-local-map "@is-ex-keymap"
    (local-bind-to-key "#is-ex-help" "\^_")
    (local-bind-to-key "#is-beginning-of-file" "\^A")
    (local-bind-to-key "#is-beginning-of-file" "\^B")
    (local-bind-to-key "#is-end-of-file" "\^E")
    (local-bind-to-key "#is-redraw-display" "\^L")
    (local-bind-to-key "#is-unimplemented" "\^R")
    (local-bind-to-key "#is-toggle-re-isearch" "\^T")
    (local-bind-to-key "#char-is-g-spot-char" "\^G")
)

(if (! (is-function-bound "@is-keymap"))
    (define-keymap "@is-keymap" "#char-is-anything-else")
)
(use-local-map "@is-keymap"
    (local-bind-to-key "#char-is-exit-char" "\^@")
    (local-bind-to-key "#char-is-g-spot-char" "\^G")
    (local-bind-to-key "#char-is-search-quote-char" "\^Q")
    (local-bind-to-key "#char-is-search-reverse-char" "\^R")
    (local-bind-to-key "#char-is-search-repeat-char" "\^S")
    (local-bind-to-key "#char-is-search-yank-word-char" "\^W")
    (local-bind-to-key "#char-is-search-yank-line-char" "\^Y")
    (local-bind-to-key "#char-is-search-special-char" "\^\")
;    (local-bind-to-key "@is-ex-keymap" "\^\")
;    (local-bind-to-key "#is-beginning-of-file" "\^\\^A")
;    (local-bind-to-key "#is-beginning-of-file" "\^\\^B")
;    (local-bind-to-key "#is-end-of-file" "\^\\^E")
;    (local-bind-to-key "#is-redraw-display" "\^\\^L")
;    (local-bind-to-key "#is-unimplemented" "\^\\^R")
;    (local-bind-to-key "#is-toggle-re-isearch" "\^\\^T")
;    (local-bind-to-key "#char-is-g-spot-char" "\^\\^G")
    (local-bind-to-key "#is-help" "\^_")
    (local-bind-to-key "#char-is-search-delete-char" _tty-erase-char "\^H" "\^?")
;   (local-bind-to-key "#char-is-search-edit-char" "\^E")
;   (local-bind-to-key "#char-is-search-flip-char" "\^T")
)

; The real search
(defun (#is %is-b %is-r %is-s %is-g
    %is-spot %is-seek %is-char %is-goal %is-prompt %is-limit
    (setq %is-limit stack-limit)
    (setq stack-limit 1000)
    (setq %is-b (arg 1))
    (setq %is-r (arg 2))
    (if pop-up-search-transient
	(save-window-excursion $is-dot $is-lines typeout-max-size
	    (setq $is-dot (dot))
	    (setq $is-lines (if (is-bound Isearch-slow-window-lines)
				Isearch-slow-window-lines
				search-context-size))
	    (setq typeout-max-size (+ 1 $is-lines $is-lines))
	    (use-transient-window (current-buffer-name) mode-line-format
		(sit-for 0)
		(goto-character $is-dot)
		(push-mark)
		(#is-step %is-b %is-r "" 0)
		(pop-mark)))
	(progn
	      (push-mark)
	      (#is-step %is-b %is-r "" 0)
	      (pop-mark)))
    (if
       (= %is-char -2)
       (#string-search (arg 1))
       
       (= %is-char -3)
       (message "Quit")
       
       (progn
	     (if (>= (abs (- %is-goal (dot))) auto-push-point-option)
		 (progn (push-mark)
			(message auto-push-point-notification)))
	     (if pop-up-search-transient (sit-for 0))
	     (goto-character %is-goal)
	     (if (>= %is-char 0) (push-back-character %is-char))))
    (setq stack-limit %is-limit)
))

(defun (#is-step %is-backward %is-regexp %is-string %is-g-spot
    (setq %is-backward (abs (arg 1)))
    (setq %is-regexp (arg 2))
    (setq %is-string (arg 3))
    (setq %is-g-spot (arg 4))
    (while (= %is-spot %is-seek)
	(#is-message)
	(setq %is-goal (dot))
	(#keymap-dispatch-on-input "@is-keymap" %is-prompt
	    (current-window) 0)
	; Above sets %is-seek to the correct value
	(if
	    (= %is-seek -1)
	    (setq Isearch-string %is-string)
	    
	    (< %is-spot %is-seek)
	    (save-excursion
		(setq %is-r %is-regexp)
		(if (! (pending-input))
		    (progn %is-string
			(setq %is-string %is-s)
			(#is-message " ...")
		    )
		)
		(++ %is-spot)
		(setq %is-g (if (#is-found) %is-spot %is-g-spot))
		(#is-step %is-b %is-r %is-s %is-g)
		(-- %is-spot))))
    (if (< %is-spot %is-seek)
	(error-message "I-Search bug: " %is-spot "<" %is-seek))
))

;---------------------------------------------------------------------------
;		From zero (.) if ^S / / / ^S / / / / moves the cursor
;.//////////	to the numbered positions, isearch-forward works.
;0 123	45678
;;;;;;;;;;*	From zero (*) if ^R ; ; ; ^R ; ; ; ; moves as shown and
;  984	3210	lingers at 4 until the 8th keystroke, isearch-backward works.
;---------------------------------------------------------------------------

(defun (#is-found
    (if (= %is-s "") (set-mark)
	
	%is-b
	(save-restriction $d
	    (setq $d (dot)) ;  save-excursion would bash region-around-mark
	    (if (< %is-b 0)
		(progn (push-mark)
		       (beginning-of-file)
		       (exchange-dot-and-mark)
		       (narrow-region)
		       (pop-mark))
		(error-occurred (forward-character)))
	    (if (error-occurred
		    (if %is-r
			(re-search-reverse %is-s)
			(search-reverse %is-s)))
		(progn (goto-character $d)
		       0)
		(progn (region-around-match 0)
		       (exchange-dot-and-mark)
		       1)))
	
	(if (error-occurred
		(exchange-dot-and-mark)
		(if %is-r
		    (re-search-forward %is-s)
		    (search-forward %is-s)))
	    (progn (exchange-dot-and-mark)
		   0)
	    (progn (region-around-match 0)
		   1)))
))


(defun (#is-message
    (setq %is-prompt
	(concat
	    (if (= %is-spot %is-g-spot) "" "Failing ")
	    (if %is-backward "Reverse " "")
	    (if %is-regexp "Regexp " "")
	    "I-Search: "
	    %is-string
	    (if (nargs) (arg 1) "")
	)
    )
    ; using message instead of message-for avoids extra redisplays for
    ; messages displayed between commands, but then the "..." status
    ; indicator does not appear.
    ; 
    (if (! (pending-input))
;	(message-for 0 %is-prompt)
	(message %is-prompt)
    )
))

; some bug in typeout-text appends a zero to every typedout window???
; should be changed to simply make this the help for the current mode.
; Also -- I cannot get where-is-bound to work correctly.
; A bug due to the nature of the buffer switching in where-is-bound
; necessitates the bogus variables below.
(defun (#is-ex-help $help $bof $eof $redraw $toggle $gspot
    (use-local-map "@is-ex-keymap"
	(setq $help (where-is-bound "#is-ex-help"))
	(setq $bof  (where-is-bound "#is-beginning-of-file"))
	(setq $eof (where-is-bound "#is-end-of-file"))
	(setq $redraw (where-is-bound "#is-redraw-display"))
	(setq $toggle (where-is-bound "#is-toggle-re-isearch"))
	(setq $gspot (where-is-bound "#char-is-g-spot-char"))
	(typeout-text 
"You are typing a search string to an incremental search command.\n"
"As you type characters, they add to the search string and are found.\n"
"	" $help
"	gets you this window\n"
"	" $bof
"	restarts the search from the beginning of the file\n"
"	" $eof
"	restarts the search from the end of the file\n"
"	" $redraw
"	redraws the display\n"
"	" $toggle
"	toggles in and out of regular expression searching\n"
"	" $gspot
"	when search is successful aborts and moves dot to starting point\n"
	))))

(defun (#is-help    $quotes $rev $sea $word $yank $expre $gspot $erase $exit
    (use-local-map "@is-keymap" 
	(setq $quotes (where-is-bound "#char-is-search-quote-char"))
	(setq $rev (where-is-bound "#char-is-search-reverse-char"))
	(setq $sea (where-is-bound "#char-is-search-repeat-char"))
	(setq $word (where-is-bound "#char-is-search-yank-word-char"))
	(setq $yank (where-is-bound "#char-is-search-yank-line-char"))
	(setq $expre (where-is-bound "#char-is-search-special-char"))
	(setq $gspot (where-is-bound "#char-is-g-spot-char"))
	(setq $erase (char-to-string _tty-erase-char))
	(setq $exit (where-is-bound "#char-is-exit-char"))
	(typeout-text
"You are typing a search string to an incremental search command.\n"
"As you type characters, they add to the search string and are found.\n"
"	" $quotes
"	quotes a control character onto end of search string.\n"
"	" $rev
"	searches again backward.\n"
"	" $sea
"	searches again forward.\n"
"	" $word
"	yanks word from buffer onto end of search string.\n"
"	" $yank
"	yanks line from buffer onto end of search string.\n"
"	" $expre
"	extended command prefix.  Type " $expre "^_ for more info.\n"
"	" $erase
"	rubs out characters you typed by mistake.\n"
"	" $gspot
"	when search has failed, cancels input back to last success,\n"
"	"
"	when search is successful aborts and moves dot to starting point,\n"
"	" $gspot $gspot
"	therefore is guaranteed to quit searching.\n"
"	" $exit
    "	exits, leaving dot at last location found.\n"
(if search-exit-option
"Other control characters exit the search and then execute normally.\n"
"")
    )
    %is-spot)))

(defun (#is-crock
    (message "Entering recursive edit...")
    (do-recursive-edit
	(progn
	    (setq @editor-description (concat
"Editing from inside Incremental Search\n"
"You got here by typing the %w#is-crock"
                " command in Isearch-forward or Isearch-backward.\n"
"Exiting will return you to incremental search where you left off.\n"
	    ))
	    %is-spot
	)
    )
))


; --------------- non incremental search ---- kludge for now ---------------

(defun (#string-search
    (if (arg 1)
	(call-interactively (search-reverse))
	(call-interactively (search-forward)))
))

; Isearch.ml ends here -----------------------------------------------------
