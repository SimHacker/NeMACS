;	ITS/Tops-20 EMACS	-*- MockLisp -*-
;
;	for ITS mode:  (load "its")
;	for Tops20 mode:  (load "its") (ITS-20X)
;
; BUGS
; incr-search:	^S^G doesn't abort until second ^G
;		Rubout doesn't do the right thing in incremental search.
;	        In ITS TECO and Gnu EMACS, ^S keeps a list of places you
;		have been, and  rubout really undoes the last command.
;		This is important, because otherwise you can end up
;	        missing occurrences of words.
; HISTORY
; {6}	27-Mar-85  Mike Gallaher (mg) at unipress
; 	Applied fix from hga/devon, correcting  binding to  DEL twice and
; 	adding backward-kill-character.
; 
; {5}	18-Mar-85 Devon - finish for V2.01
; 
; {4}	17-Mar-85 Harold Ancell - improving for shipping with V2.01
; 
; {3}	13-Mar-85 newer and cleaner, but mode line not quite right
; 
; {2}	10-Dec-84 Various items such as c-X c-O
; 
; {1}	 8-Dec-84  Devon S. McCullough
;	Fixed c-K to take a line count as an argument
;
; {0}	 4-Dec-84  Devon S. McCullough (Devon@mit-mc.arpa)
;	Emulate StUdLY EMACS, as found on ManLY Lisp Machines, ITS and 20X.
;	The other file making this claim, tops-20.ml, is a combination
;	of personal customizations and misunderstandings about EMACS.
;
;	We autoload these files:
;	incr-search
;	misc-tops
;	goto		[but does it belong here ???]
;	transp
;	tags
;	find-file
;	undo
;	new-comment	[doesn't seem to work quite right ???]
;	dired		[m-X dired]
;	info
;	ind-region	[no longer autoloaded ???]
;	find-file	[should c-X c-F do completion ???]
;	srccom		[m-X compare-windows]
;	...various others...
;
;	THINGS TO FIX (* for TO DO, . for DONE)
;
;	* think of a binding for "indent-lisp-function" not c-m-G???
; 	* make C code for mark-and-use
;	  eg:  (defun (kill-sexp (mark-and-use forward-sexp kill-region)))
; 	* m-; broken for arg=2 ?
; 	* c-X ( with an arg should append to last macro, replaying it first.
; 	* HELP or DOC or whatever *
; 	** fix c-S and c-R to eliminate silly patch and make ^G work ok **
; 	*** fix forward-sexp ***
; 	* make scribe mode font and underline commands work.
; 	? does spell-check-work in spell.ml take % to read a digit and do
;		query-replace through the whole buffer?  it should.
; 	? does mark-ring.ml Set/Pop-Mark hack ^U and ^U^U correctly?
; 		no arg push ., ^U pop ., ^U^U pop to void.
; 	* new-coment breaks comment-begin-string to be "#" not ";"
; 	* semi-elec-lisp is aggravating.  oh well.
; 	* should support documentation-string, source-pathname properties.
; 	* atom-word mode is wired on now.  should default to off.
; 	* get-tty-mumble needs options to require CR confirmation and/or
; 		allowing CR to override completion.
;	* make C code to return cursor-x and cursor-y in screen coords,
; 		as an inverse of dot-to-xy
; 	* fix mail so ^] aborts instead of ^Xq
; 	* make sure ^] "exit-recursive-edit" same as Abort Recursive Edit
; 	* find-file broken - won't take an arg
; 	* need mlisp access to buffer list
; 	* and every other data structure in this dungware
; 	* need way to do meta-dot on mlisp functions
; 	  should at least be possible for those not yet autoloaded,
; 	  and could use grep for wired functions.
; 	* fix C bug in error-and-exit that displays bogus message.
;	* change C code so ScrollStep<=0 is minus Cursor Centering Point
;		(currently it always centers at 50%, I think)
; 	* find out default value of Cursor Centering Point (35% or 40%)
; 	* auto-arg mode (there is a library, BTW)
; 	* overwrite mode
;	? should kill comment save whitespace too?  I think so.
;	* note that m-A is "\ea" and m-s-A is "\eA"
; 	* do aliasing correctly, in C.
;	* DIRED loses - only one dir at a time - won't walk down tree.
;	? take modes from -*- mode list -*- line when loading file?
;	* peruse the ???'s and check them against _EMACS for ITS users_.
;	* find out if c-K should set mark, fix kill-lines if not.
;	* c-K bug:  loses if <nl><dot><space><eob>, moves, kills nothing.
;	* c-X H should push mark and dot if no arg.
;	? m-H maybe should too?  Look it up.
; 	* many more should be clever about pushing point...
;	* fix m-% to skip over text it just inserted.
;	  ie, fix C code for "query-replace-string"
;	? should c-X c-O treat apparently blank lines as blank?  Bug if not?
;	? put code inline next to key bindings.  what about variable inits?
;	. m-Rubout should be kill-previous-word, not delete-previous-word.
;	. m-D similarly
;	* m-F, m-B lose with neg args
; 	* m-R broken for neg args
;	. c-W should be kill-region.
; 	. c-K should take its arg as a line count.
; 	. c-V likewise
; 	. m-V likewise
; 	. c-L should take it's arg as a window-relative line number.
; 		and it should center the window without an arg.
;	. c-C should be control-meta-prefix
;	. c-Z should be pause-emacs.  (use c-V with an arg for scrolling)
;	. c-X Tab should be indent-region.
;	. c-X O should get the "other" window with one window, or next-window.
;	. c-X 2 should get the "other" window if any, or else a fresh window.
; 	* c-X 2 with no arg should do nothing if already 2 windows.
;		ITS EMACS uses c-U c-X 2 for gosling-style c-X 2.
;	* c-X B Return should default instead of barfing.  See select-buffer.
;	* m-(, m-) should be fixed.  leave mlisp mode alone, hack a lisp mode.
; 	? c-m-F, c-m-B, can be forward-paren, backward-paren, for now.
;	*	Need to define a forward-sexp, backward-sexp, that win.
;	*	as well as forward-c-expr, backward-c-expr for C mode.
;	. c-S Esc, c-R Esc, should switch from I-Search to RE-Search for now.
;	? decide if implementing String-Search is better than using RE-Search.
;	* something is rebinding c-S and c-R improperly, maybe in DIRED?
;	* Help C should be describe-key.
;	* Help D should be describe-function, and should work.
;	* Help H should gobble and ignore the H as in tops-20
;		ie, define both c-_ and c-_ H as Help.
;	? Help " should toggle SAIL mode, as if c-_ were ITS BackNext key???
;		no such mode, but see the variable ctlchar-with-^ (vs \000)
;	* define some LispM c-s- functions someday
;	* c-s-A to show arglist
;	* c-s-D to document function
;	* c-s-E to execute function
;	. c-s-U to undo
;	* c-s-R to redo
;

;;; avoid BOGUS! messages by predefining new keymaps
(define-keymap "control-meta-prefix")
(bind-to-key "control-meta-prefix"	"\^C")
(define-keymap "control-prefix")
(bind-to-key "control-prefix"		"\^^")
 

;;; --- incr-search.ml ---
(setq-default search-exit-character "\e")	;exits I-Search & is gobbled
(setq-default case-fold-search 1)		;ignore case in search (f???)
(setq-default replace-case 1)			;m-% clever about case (f???)
(setq-default auto-push-point-option 500)	;should be implemented later

; should be fixed to ding bell on first ^G in failing search.
; low priority:  super-losing ^H-only keyboard problem should be addressed.

(load "incr-search.ml")	; has to be preloaded to define search-exit-char

; R.E. Search is called from I-Search, invoked by "\^S\e" and "\^R\e".
; c-U c-S doesn't do anything special - make it a customization option?
; bug currently -- ^S^G doesn't abort until second ^G.

(bind-to-key "i-search"			"\^S")
(defun (i-search c
	   (message "I-Search: ")
	   (if (= (setq c (get-tty-character)) search-exit-char)
	       (incremental-re-search)
	       (progn
		     (push-back-character c)
		     (incremental-search)))))

(bind-to-key "reverse-i-search"		"\^R")
(defun (reverse-i-search c
	   (message "Reverse I-Search: ")
	   (if (= (setq c (get-tty-character)) search-exit-char)
	       (reverse-incremental-re-search)
	       (progn
		     (push-back-character c)
		     (reverse-incremental-search)))))
;;; --- end load and patch of incr-search.ml ---

;;; killring.ml
;	binds c-W, m-W, c-m-W, c-K, m-K, m-D, m-Rubout, c-Y, m-Y,
;	defines backward-kill-char, kill-char, but fails to bind Rubout, c-D,
;	improperly binds m-H, m-K
;	also binds m-s-W, m-s-K, m-s-D, same as unshifted.
; sometimes fails to define m-Rubout.  What is global-rebind ???

(setq-default nrings 8)
(setq-default &kill-lines-magic 0)	; no weirdness
(if (! (is-bound &killring-is-loaded))	; ??? fix file so we can autoload ???
    (load "killring.ml"))

;;; --- patch to killring.ml ---
; The variable &kill-lines-magic is used by forward-lines, which is
;	used by the functions kill-lines (c-K) and copy-lines (m-K).
; Unfortunately forward-lines works incorrectly, so we need a new one:

(defun
    (forward-lines
	(if prefix-argument-provided		; kill lines
	    (if (> prefix-argument 0)
		(if (error-occurred		; kill +<n> lines, or to eof.
			(prefix-argument-loop (search-forward "\n")))
		    (end-of-file))
		(if (error-occurred		; kill 1-<n> lines, or to bof.
			(progn
			      (setq prefix-argument (- 1 prefix-argument))
			      (prefix-argument-loop (search-reverse "\n"))
			      (forward-character)))
		    (beginning-of-file)))
	    (progn				; kill eol
		  (while (| (= (following-char) ' ')
			    (= (following-char) '\t'))
			 (forward-character))
		  (if (eolp)
		      (forward-character)	; kill through eol
		      (end-of-line))))))	; kill to eol

; to append to killbuffer, set dot before killing ???
(defun (kill-lines
	   (set-mark)		;  do set mark ???
	   (if prefix-argument-provided
	       (provide-prefix-argument prefix-argument (forward-lines))
	       (forward-lines))
	   (kill-region)))

(defun (copy-lines		; is this bound in normal EMACS ???
	(set-mark)		; do set mark ???
	(if prefix-argument-provided
	    (provide-prefix-argument prefix-argument (forward-lines))
	    (forward-lines))
	(copy-region)))

(bind-to-key "kill-character"			"\^D")
(defun (kill-character
	   (if prefix-argument-provided
	       (provide-prefix-argument prefix-argument (kill-char))
	       (delete-next-character))))
;  {6}
 
(bind-to-key "backward-kill-word"			"\e\177")
;;; --- end patch to killring.ml ---

;;; misc-tops.ml
; c-X =, c-= "what-cursor-position" -- broken, use "what-cursor-pos"
; c-X F "set-right-margin" -- maybe broken ???
; m-C "uppercase-initial"
; m-L "lowercase-word"
; m-R "move-to-screen-edge" -- broken for neg args
; m-U "uppercase-word"
; ^] exit-recursive-edit  ?same as abort?
; c-^ "delete-indentation" ???

;;; should not autoload the library goto.ml
;(autoload "goto-percent" "goto.ml" "\^X%")
;(bind-to-key "goto-line" "\^Xg")		; wired
; c-X L bound to wired fn goto-line by some losing file somewhere!

;;; mark-ring.ml -- broken, patches below.
; c-@, m-@
; does (set-mark) do the right thing with this,  
; or should it be replaced in .ml files everywhere???

;;; transp.ml
; c-T, m-T, c-X T
; c-m-T "transpose-sexpr" hairy, esp with arg of zero.  later.

;;; srccom.ml
; m-X COMPARE-WINDOWS
(defun (compare-windows (srccom)))
(autoload "srccom" "srccom.ml")

;;; tags.ml
; m-. "goto-tag"
(autoload "tag-files" "tags.ml")
(autoload "tag-file" "tags.ml")
(autoload "add-tag" "tags.ml")
(autoload "visit-function" "tags.ml")

;;; find-file.ml
; c-X B "toggle-buffers"
; c-X c-F "find-file"
(autoload "insert-buffer" "find-file.ml")
;(autoload "new-visit-file" "find-file.ml")
(autoload "buffer-file-path" "find-file.ml")
(autoload "revert-file" "find-file.ml")

;;; undo.ml
; c-X U "new-undo" -- autoloaded ^X^U by Global.ml
; c-s-U "new-undo" for LispMachine ZEmacs users
; m-X UNDO doesn't work. Since gosling misuses c-X c-U to undo,
;	I hacked c-X c-U "uppercase-region" to advertise c-X U.

;;; new-comment.ml
; c-;, m-; "indent-for-comment"
; c-m-; "kill-comment"
; c-X ; "set-comment-column"
(setq-default comment-begin-string ";")
(setq comment-begin-string ";")

;;; dired.ml
; c-X D and m-X Dired

;;; info.ml
; "describe-command" autoloaded in Globalpro.ml
; "describe-variable" autoloaded in Globalpro.ml

;;; ind-region.ml no longer autoloaded
; c-X Tab "indent-region"

;;; berkmail.ml
; c-X R "mail"
; c-X M "send-mail"

;;; common.ml
; revert-file and name-keyboard-macro in common.ml loaded by Globalpro.ml

;;; describe.ml
(autoload "describe-command" "describe.ml")
(autoload "describe-variable" "describe.ml")

;;; random autoloads
(autoload "bb" "bboard.ml")
(autoload "checkboards" "bboard.ml")
; May 26, 1989  broderic@unipress   buffer-edit is obsolete and all its
; functionality is included in buffer.ml's edit-buffer-list.
;(autoload "buffer-edit" "buffer-edit.ml")
(autoload "post" "post.ml")
(autoload "scribe-mode" "scribe.ml")
(autoload "add-change-log-entry" "add-log.ml")
(autoload "new-electric" "new-el-mode.ml")

;;; Switch between ITS and Tops-20 bindings by interchanging ^Z and ^C keys

(defun (ITS-20X cZ cmZ cXcZ
	      (setq cZ (global-binding-of "\^Z"))
	      (setq cmZ (global-binding-of "\e\^Z"))
	      (setq cXcZ (global-binding-of "\^X\^Z"))
	      (bind-to-key (global-binding-of "\^C") "\^Z")
	      (bind-to-key (global-binding-of "\e\^C") "\e\^Z")
	      (bind-to-key (global-binding-of "\^X\^C") "\^X\^Z")
	      (bind-to-key cZ "\^C")
	      (bind-to-key cmZ "\e\^C")
	      (bind-to-key cXcZ "\^X\^C")))

;;; give us the studly mode line we're used to
;;; (plus an extra * flag before the file name in case it's too long)

(declare-global its-mode-string)
(setq its-mode-string
    "%[EMACS  (%m%<n Narrow%>)  %b: %*%S %f%<r (RO)%> %<f%<L--TOP--%>%>%<l%<F--BOT--%>%>%<F%<L--%p--%>%>%] %* %M")

(setq-default mode-line-format its-mode-string)
(setq mode-line-format its-mode-string)


;;; try to weed out crud here that really belongs with various autoloads...

; for new narrow code (where does this belong ???)
(declare-buffer-specific &buffer-is-narrowed)
(setq-default &buffer-is-narrowed 0)

(setq-default help-on-command-completion-error 0)	; no @#%% pop-ups!
(setq-default right-margin 79)			;;; what's this for ???
(setq track-eol-on-^N-^P 0)
(setq quick-redisplay 1)			;;;ignore other window
(setq scroll-step 0)				;;;center cursor on new screen
; (setq cursor-centering-pt 40)			;;;or is it 35% ???
(setq wrap-long-lines 1)			;;;long lines go to next line
(setq ctlchar-with-^ 1)				;;;show control char as "^F"

(setq ask-about-buffer-names 1)			;;;ask user for unique name
(setq silently-kill-processes 1)
(setq backup-by-copying-when-linked 1)
(setq backup-by-copying 0)		;backup with link/unlink
(setq backup-before-writing 1)		;do backup on 1st save

;;; in general, should alias "\^Cx" and "\^CX" into "\e\^X"

;(defun (ESC-^alias				; ESC-prefix and controlify
;	   (ESC-prefix)
;	   (push-back-character
;	       (bit& (last-key-struck) 31))
;	   (novalue)))
; 
;(defun (alias-^C key last
;	   (setq key (arg 1))
;	   (setq last (arg 2))
;	   (while (<= key last)
;		  (bind-to-key
;		      "ESC-^alias"
;		      (concat "\^C" (char-to-string key)))
;		  (setq key (+ key 1)))))
;(alias-^C '\^@' '\^_')
;(alias-^C '@' '~')

;;; ITS EMACS key bindings in alphabetic order (disregarding Control & Meta)

; Backspace is c-H "backward-character"
; c-m-Backspace is c-m-H "mark-defun" not implemented

; Tab is c-I

; m-Linefeed, c-m-Linefeed are m-J, c-m-J "indent-new-comment-line"

; m-Return, c-m-Return are m-M, c-m-M "back-to-indentation"

; m-Altmode would be nice ?execute-mlisp-minibuffer?
; c-Altmode "exit" is untypable?  (same as c-m-C or <end> key on lispms)
; c-X Altmode (^R Re-execute minibuffer) should do something.

; c-Space in mark-ring.ml, or our patch therof.

; m-# should be change-font-word
; c-X # "change-font-region"
; neg arg removes font changes, arg n makes ^Fn...^F*, default to last n.

; m-$ "spell-check-word"

(bind-to-key "replace-string"		"\^^%")
(bind-to-key "query-replace-string"	"\e%")

;(bind-to-key "upcase-digit"		"\e'")
;(declare-global digit-shift-table)	; shifted 1234567890 on your keyboard
;(defun (upcase-digit
;	   (message "upcase-digit to be implemented later")))

(bind-to-key "make-parens"		"\e(")
(defun (make-parens
	(if (! (| (bolp)
		  (c= (preceding-char) ' ')
		  (c= (preceding-char) '\t')
		  (c= (preceding-char) '(')))
	    (insert-character ' '))
	(insert-character '(')
	(set-mark)
	(if prefix-argument-provided
	    (prefix-argument-loop (forward-sexp)))
	(insert-character ')')	   
	(exchange-dot-and-mark)))
; ??? arg to (??? c-m-( ???) temp sets lisp indent offset ???
(bind-to-key "backward-up-list"		"\^C(")
(defun (backward-up-list
	   (provide-prefix-argument (- prefix-argument) (forward-up-list))))
; c-X ( agreed on, in what lib ?
; check move-over-paren for correct behavior ???
(bind-to-key "move-over-paren"		"\e)")
(defun (move-over-paren
	   (prefix-argument-loop (forward-paren))
	   (backward-character)
	   (save-excursion
	       (delete-indentation))
	   (forward-character)
	   (indent-new-line)))
; should c-m-) take an arg?
(bind-to-key "forward-up-list"		"\^C)")
(defun (forward-up-list
	(message "Up-List not supported yet")))

(bind-to-key "obnox-meta-comma"		"\e,")
(defun (obnox-meta-comma (message "Use m-0 m-R for beginning-of-window")))
(bind-to-key "meta-minus"		"\^^-" "\e-" "\^C-")

(autoload "goto-tag" "tags.ml"		"\e.")
(bind-to-key "set-fill-prefix"		"\^X.")
(defun (set-fill-prefix
	(message "Fill prefix not supported."))) ; needed by autofill, ^J.

; m-/ see m-? below

(bind-to-key "meta-digit"	"\^C0" "\^C1" "\^C2" "\^C3" "\^C4"
				"\^C5" "\^C6" "\^C7" "\^C8" "\^C9"
				"\^^0" "\^^1" "\^^2" "\^^3" "\^^4"
				"\^^5" "\^^6" "\^^7" "\^^8" "\^^9")
; can't do this right without new primitives in the C code, so do it wrong.
(declare-global &other-window)
(setq-default &other-window "*W2*")
(bind-to-key "one-window"		"\^X1")
(defun (one-window w
	(setq w (current-buffer-name)) 
	(if (! prefix-argument-provided)
	    (top-window))
	(if (!= w (current-buffer-name))
	    (setq &other-window w))
	(delete-other-windows)))
; c-X 2 should do nothing if already two windows
(bind-to-key "two-windows"		"\^X2")
(defun (two-windows w
	(if prefix-argument-provided ; should be (> prefix-argument 1)
	    (split-current-window)
	    (progn
		  (setq w (current-buffer-name))
		  (if (= w &other-window)
		      (error-occurred
			  (setq &other-window &last-visited-buffer)))
		  (if (= w &other-window)
		      (setq &other-window "*W2*"))
		  (if (= w &other-window)		; crock
		      (setq &other-window "main"))			    
		  (pop-to-buffer &other-window)
		  (setq &other-window w)))))
(bind-to-key "view-two-windows"	"\^X3")
(defun (view-two-windows
	(if prefix-argument-provided
	    (provide-prefix-argument prefix-argument (two-windows))
	    (two-windows))
	(previous-window)))
(bind-to-key "visit-in-other-window"	"\^X4")
(defun (visit-in-other-window c
	(message  "(Buffer, File or Tag):")
	(setq c (get-tty-character))
	(if (c= c '\^G')
	    (illegal-operation))
	(two-windows)
	(if (| (c= c 'b')
	       (c= c '\^B')) (toggle-buffers)
	    (| (c= c 'f')
	       (c= c '\^F')) (execute-string "\^X\^F") ; (find-file) buggy ???
	    (| (c= c 't')
	       (c= c '.')) (goto-tag))))

; must check this lib out for correctness...
; m-; arg n should line up n lines' comments, 
;	and ;; should line up like code, ;;; should not be moved.
; check variables comment-begin comment-end (make) comment-start (search)
; comment-rounding (default +1 to place comments pushed to the right)
; 
(autoload "indent-for-comment" "new-comment.ml"	"\^^;" "\e;")
(autoload "kill-comment" "new-comment.ml"	"\^C;")
; c-X ; arg n should set the value, but here's hair:
; c-U c-X ; should take previous line's comment-column and do m-;
;	since 4 is an unlikely value we can do it.
(autoload "set-comment-column" "new-comment.ml"	"\^X;")

; c-X ; agreed on in what lib?  hooks broken for new-comment

(bind-to-key "mark-beginning"		"\^^<")
(defun (mark-beginning
	(goto-beginning)
	(exchange-dot-and-mark)))

(bind-to-key "goto-beginning"		"\e<")
(defun (goto-beginning
	(set-mark)
	(beginning-of-file)
	(if prefix-argument-provided
	    (provide-prefix-argument
		(+ 1 (/ (* prefix-argument (buffer-size)) 10))
		(forward-character)))))

; c-= see c-X = below
(bind-to-key "count-lines-region"	"\e=")
(defun (count-lines-region n
	(save-restriction
	    (save-excursion
		(narrow-region)
		(setq n 0)
		(beginning-of-file)
		(end-of-line)
		(while (! (eobp))
		       (setq n (+ 1 n))
		       (next-line))
		(message n)))))
;(autoload"what-cursor-position" "misc-tops.ml" "\^X=" "\^^=") -- broken
(bind-to-key "what-cursor-pos"			"\^X=" "\^^=") ; fixed
(defun
    (what-cursor-pos pos
	(setq pos  (- (dot) 1))
	(message "Column="  (- (current-column) 1)
	    " Line=" (- (current-line) 1)
	    " CH=" (oct (following-char)) "=" (following-char)
	    ".   .="  pos
	    " (" (/ (* pos 100)
		    (+ (buffer-size)
		       (! (buffer-size)))) "% of " (buffer-size) ")"
	    (if &buffer-is-narrowed
		(concat "  H=<" 0 "+" 0 ">")	; fix later ???
		""))))
    (defun (current-line err	; until fix C bug in line-number
	       (setq err (& (eobp) (bolp)))
	       (save-excursion
		   (if (eobp)
		       (error-occurred (backward-character)))
		   (+ (line-number) err))))
    (defun (oct (concat "0" (oct0 (arg 1 "Convert to octal: "))))) ;this too
    (defun (oct0
		(if (arg 1)
		    (concat (oct0 (/ (arg 1) 8))
			    (% (arg 1) 8))
		    "")))
    
    (bind-to-key "mark-end"			"\^^>")
    (defun (mark-end
	       (goto-end)
	       (exchange-dot-and-mark)))
    (bind-to-key "goto-end"			"\e>")
    (defun (goto-end
	       (set-mark)
	       (end-of-file)
	       (if prefix-argument-provided
		   (provide-prefix-argument
		       (/ (* prefix-argument (buffer-size)) 10)
		       (backward-character)))))
    
; c-m-? see c-_ which is the <Help> key.
(bind-to-key "describe-key"		"\e/" "\e?")

(bind-to-key "set/pop-mark"		"\^@" "\^^@" "\^^\ ")
(declare-global mark-number top-mark mark-ring-size
    Mark-0 Mark-1 Mark-2 Mark-3 Mark-4 Mark-5 Mark-6 Mark-7 Mark-8 Mark-9)
(setq mark-number 0)
(setq top-mark "Mark-0")
(setq mark-ring-size 10)	; should be 16, oh well???
(defun
    (mark-cycle-ring
	(setq top-mark
	      (concat "Mark-"
		  (setq mark-number
		      (% (+ mark-number (arg 1)) mark-ring-size))))))
(defun
    (mark-push
	(error-occurred
	    (execute-mlisp-string
		(concat "(setq  " (mark-cycle-ring 1) " (mark))")))
	(set-mark)))
(defun
    (mark-pop n
	(setq n (execute-mlisp-string top-mark))
	(if n
	    (progn
		(pop-to-buffer n)
		(goto-character n)
		(exchange-dot-and-mark)
		(mark-cycle-ring -1))
	    (goto-character (mark)))))
(defun
    (set/pop-mark
	(if prefix-argument-provided
	    (mark-pop)
	    (if prefix-argument-provided
		(mark-pop)
		(mark-push)))))
(bind-to-key "mark-word"		"\e@")
(defun (mark-word
	(set-mark)
	(provide-prefix-argument prefix-argument (forward-word))
	(exchange-dot-and-mark)))
;  mlisp bug in bind-to-key make following die horribly:
;(bind-to-key "mark-sexp"		"\^C\^@" "\e\^@" "\^C@")
	(use-global-map "ESC-prefix")
	(bind-to-key "mark-sexp" "\^@")		; "\e\^@"
	(use-global-map "control-meta-prefix")
	(bind-to-key "mark-sexp" "\^@" "@")	; "\^C\^@"
	(use-global-map "@normal-mode-keymap")
(defun (mark-sexp
	(set-mark)
	(provide-prefix-argument prefix-argument (forward-sexp))
	(exchange-dot-and-mark)))

; c-A agreed on.
; c-m-A "beginning-of-defun" finds "\n(" backwards.
; 	should hack "\n(defun " specially in mlisp mode.
; m-A backward-sentence autoloaded by Globalpro.ml
;(bind-to-key "define-global-abbrev"	"\^X\")	; wired. goslingoid?

; c-X A should append region at point instead of at eob.  debug later???
; 	also should prepend at point if there's an arg.
(bind-to-key "append-region-to-buffer"	"\^Xa")
;(bind-to-key "insert-to-buffer"	"\^Xa")
;(defun (append-into-buffer c b
;	   (setq c (current-buffer-name))
;	   (setq b (arg 1 "Append region into what buffer: "))
;	   (save-excursion
;	       (switch-to-buffer b)
;	       (save-restriction
;		   (set-mark)
;		   (narrow-region)
;		   (temp-use-buffer c)
;		   (append-region-to-buffer b)))))

; c-B, m-B agreed on.
(bind-to-key "backward-sexp"		"\^C\^B" "\e\^B" "\^Cb")
(defun (backward-sexp
	   (provide-prefix-argument (- prefix-argument) (forward-sexp))))
(autoload "toggle-buffers" "find-file.ml"	"\^Xb")

; c-C "control-meta-prefix" keymap
(autoload "uppercase-initial" "misc-tops.ml"	"\ec")
; c-m-C pops a recursive edit level
(autoload "exit-recursive-edit"	"misc-tops.ml"	"\^C\^C" "\e\^C" "\^Cc")
; c-X c-C exit-emacs wired

; c-D, m-D in killring.ml -- we patch here
; c-m-D "down-list" hairy, later.
(autoload "dired" "dired.ml"		"\^Xd")		;V, E, ^S buggy ???
; autoload "describe-word-in-buffer" autoloaded ^X^D in Globalpro.ml
(bind-to-key "directory-display"	"\^X\^D")
; c-X c-D "directory-display" missing ???

; c-E agreed on.
; c-m-E "end-of-defun" is like c-m-A c-m-F c-E c-F (without args)
; an end of sentence is [.?!] {")]'}* ["  " "\n"] or end of para
; but where should the cursor be left, eh???
; m-E forward-sentence autoloaded by Globalpro.ml
; c-X c-E "new-compile-it" autoloaded in Globalpro.ml

; c-F, m-F agreed on.
; this definition of forward-sexp is WRONG, it should stop on atoms!
; **** fix me ****
(bind-to-key "forward-sexp"		"\^C\^F" "\e\^F" "\^Cf")
(defun (forward-sexp
	(prefix-argument-loop (forward-paren))
	(setq prefix-argument (- prefix-argument))
	(prefix-argument-loop (backward-paren))))
(autoload "set-right-margin" "misc-tops.ml"	"\^Xf")
(autoload "find-file" "find-file.ml"		"\^X\^F")

; c-G agreed on.
; m-G "fill-region" think about later.
;	if arg provided, m-G adjusts instead of filling.
;	the variable fill-extra-space-list says who gets two spaces.
; c-m-G "format-code" really too hairy to think about now.
;	in lisp mode is "grind-sexp" using miser-column and fill-column.
;	it doesn't touch indentation, only line length.
;	does it take page width as an arg?
;(bind-to-key "indent-lisp-function"	"\^Cg") ; wrong, but vaguely close.
;(bind-to-key "get-mlisp-variable"	"\^Xg")	; nothing like a Q-reg.
;(defun (get-mlisp-variable v
;	(setq v (get-tty-variable "c-X G "))
; 	(set-mark)
;	(insert-string (execute-mlisp-string v))
;	(if (! prefix-argument-provided) (exchange-dot-and-mark))))

(bind-to-key "mark-whole-buffer"	"\^Xh")	; defined in common.ml

; c-m-H "mark-defun" too hairy for now.
(bind-to-key "backward-character"	"\^H" "\^^\^H" "\^^h")
(bind-to-key "mark-paragraph"		"\eh")
(defun (mark-paragraph
	   (forward-paragraph)
	   (set-mark)
	   (backward-paragraph)))

; c-I "indent-according-to-mode"
;	normal = self-insert, text = ?, mlisp = indent-for-lisp?
; m-I "tab-to-tab-stop" later.
; c-m-I "indent-for-lisp" also later.
(bind-to-key "re-indent-line"		"\^C\^I" "\e\^I" "\^Ci") ; what lib?
; c-X I "info" autoloaded ^Xi in Globalpro.ml
; c-X c-I -- one of these should be flushed ???
;(autoload "indent-region" "ind-region.ml"	"\^X\^I") -- is this okay???
(bind-to-key "indent-rigidly"		"\^X\^I")
(defun
    (indent-rigidly
	(save-excursion
	    (save-restriction
		(narrow-region)
		(end-of-file)
		(set-mark)
		(beginning-of-file)
		(widen-region)
		(if (! (bolp))
		    (error-occurred
			(end-of-line)
			(forward-character)))
		(narrow-region)
		(while (! (eobp))
		       (while (| (= (following-char) ' ')
				 (= (following-char) '\^I'))
			      (forward-character))
		       (if (eolp)
			   (delete-white-space)
			   (progn
			     (prefix-argument-loop (insert-character ' '))
			     (setq prefix-argument (- prefix-argument))
			     (prefix-argument-loop
				 (if (! (bolp))
				     (if (!= (preceding-char) '\^I')
					 (delete-previous-character)
					 (progn
					  (delete-previous-character)
					  (while (% (current-column)
						    displayed-tab-size)
						 (insert-character ' '))))))
			     (setq prefix-argument (- prefix-argument))))
		       (error-occurred
			   (end-of-line)
			   (forward-character)))))))


; m-J, c-m-J "indent-new-comment-line" later.
; m-J autoloaded "justify-paragraph" in Globalpro.ml
(bind-to-key "indent-new-comment-line" "\ej" "\^Cj") ; mlisp mode bashes ???
(bind-to-key "indent-new-line"		"\^J" "\^^\^J" "\^^j")
(defun (indent-new-line
	(delete-white-space)
	(execute-string "\^M\^I"))) ; tab wrong in mlisp mode???

; c-K in our patch to  killring.ml
; m-K "kill-to-end-of-sentence"	wrong in sentences.ml
(bind-to-key "kill-sentence"		"\ek")
(defun (kill-sentence
	   (set-mark)
	   (if prefix-argument-provided
	       (provide-prefix-argument prefix-argument (forward-sentence))
	       (forward-sentence))
	   (kill-region)))
(bind-to-key "kill-sexp"		"\^C\^K" "\e\^K" "\^Ck")
(defun (kill-sexp
	   (set-mark)
	   (provide-prefix-argument prefix-argument (forward-sexp))
	   (kill-region)))
(bind-to-key "delete-buffer"		"\^Xk") ; wired
;(defun (kill-buffer
;	(save-excursion
;	 (temp-use-buffer (get-tty-buffer "Kill buffer: "))
;	 (if buffer-is-modified
;	     (if (get-tty-y-or-n
;		     (concat "buffer """
;			     (current-buffer-name)
;			     """ is modified.  save? ")))
;	      ???)
; 	 (if ??? "killing current buffer.  switch to (" &??? "): ")
;	 (delete-buffer (current-buffer-name)))))
;(defun (get-tty-y-or-n answer
;	(message (arg 1))
;	(setq answer -1)
;	(while (< answer 0)
;	       (???))))

; c-L should do range checking or not?
(bind-to-key "new-window"		"\^L" "\^^\^L" "\^^l")
(declare-global cursor-centering-point)
(setq-default cursor-centering-point 40)
(defun (new-window
	(if (! prefix-argument-provided)
	    (progn (setq prefix-argument
			 (/ (* (window-height) cursor-centering-point) 100))
		   (redraw-display)))
	(if (< prefix-argument 0)
	    (setq prefix-argument
		  (+ prefix-argument (window-height))))
;	(setq prefix-argument
;	      (if (< prefix-argument 0) 0
;		  (>= prefix-argument (window-height)) (- (window-height) 1)
;		  prefix-argument))
	(line-to-top-of-window)
	(provide-prefix-argument prefix-argument (scroll-one-line-down))))
(bind-to-key "^L"				"\^C\^L" "\e\^L" "\^Cl")
(defun (^L (insert-character '\^L')))
(bind-to-key "count-lines-page"			"\^Xl")
(defun (count-lines-page
	(save-restriction
	    (if (! prefix-argument-provided)
		(narrow-bounds-to-page))
	    (message
		    (if prefix-argument-provided "Buffer: " "Page has ") 
		    (save-excursion
			(end-of-file)
			(current-line)) " lines ("
		    (+ 0 (dot)) "+" (- (buffer-size) (dot)) ")"))))
(autoload "lowercase-word" "misc-tops.ml"	"\el")
(bind-to-key "case-region-lower"		"\^X\^L")	;wired

(autoload "back-to-indentation" "misc-tops.ml" "\^C\^M" "\^Cm" "\e\^M" "\em")
; c-X M send-mail autoloaded by Globalpro.ml

;(bind-to-key "down-real-line"			"\^^n" "\^N")
;(defun (down-real-line
;	(if (eobp) (newline) (next-line))))
(autoload "down-comment-line" "new-comment.ml"	"\en")
; c-m-N (and c-m-P) should have local bindings in SCRIBE and MIDAS modes ???
; ie, midas: goto-next-label, scribe: forward-environment (to next if in one)
(bind-to-key "forward-list"		"\^C\^N" "\e\^N" "\^Cn")
(defun (forward-list
	(prefix-argument-loop (forward-paren))
	(setq prefix-argument (- prefix-argument))
	(prefix-argument-loop (backward-paren))))
(bind-to-key "new-narrow-region"	"\^Xn")
(defun
   (new-narrow-region
      (setq &buffer-is-narrowed 1)
      (narrow-region)))
; c-X c-N "set-goal-column" what is that ???

; c-O "open-line" agreed on.
; c-m-O "split-line" verify behavior later ???
(bind-to-key "split-line"		"\^C\^O" "\e\^O" "\^Co")
(defun (split-line c
	(save-excursion
	    (setq c (current-column))
	    (prefix-argument-loop (newline))
	    (while (< (current-column) c)
		   (insert-character ' ')))))
; think how to make &other-window never be one of those inane pop-ups?
; think about saving (dot) in &other-marker so ^X1^Xo works after ^U^X2
;  if there is some way of extracting the string...?  grump.
(bind-to-key "other-window"		"\^Xo")
(defun (other-window w
	(setq w (current-buffer-name))
	(if (error-occurred		; crock test for only-one-window
		(provide-prefix-argument 0 (enlarge-window)))
	    (switch-to-buffer &other-window)
	    (next-window))
	(if (!= w (current-buffer-name))
	    (setq &other-window w))))
(bind-to-key "delete-blank-lines"	"\^X\^O")
; not trivial to fix this to ignore spaces and tabs.
; first write a good functional spec for the right thing...
; ie goto-eol kill-whitespace if now blank kill all prior blank lines
; 	in any case kill all following blank lines,
;	but never kill this line unless it's a lone blank line.
; ie (save-excursion
;     first make sure to delete at least one blank line
; 	 (end-of-line)
; 	 (delete-white-space)
; 	 (if (& (bolp) (eolp)) (delete-next-character))
;     later make sure to delete all but one blank line
;	 (while (= (current-indent)
;		   (progn (end-of-line) (current-column)))
;		(delete-white-space)
;		(delete-next-character)))
; 
;	   (while (| (c= (following-char) ' ')
;		     (c= (following-char) '\^I'))
;		  (forward-character))
(defun (delete-blank-lines prev next
	   (if (| (eolp) (bolp))
	       (progn
		     (while (& (eolp) (! (eobp)))
			    (setq next (+ next 1))
			    (delete-next-character))
		     (while (& (bolp) (! (bobp)))
			    (setq prev (+ prev 1))
			    (delete-previous-character))
		     (if
			(| (bobp) (eobp)) 0
			(! prev) (newline-and-backup)
			(progn
			      (newline)
			      (if (> (+ prev next) 2)
				  (if next
				      (newline-and-backup)
				      (newline)))))))))

(bind-to-key "backward-list"		"\^C\^P" "\e\^P" "\^Cp")
(defun (backward-list
	(provide-prefix-argument (- prefix-argument) (forward-list))))
(autoload "up-comment-line" "new-comment.ml"	"\ep")
; c-X P args: 1=next 0=this -1=prev, no arg: narrow=next wide=this
(bind-to-key "narrow-bounds-to-page"		"\^Xp")
(defun (narrow-bounds-to-page
	(if (! (| &buffer-is-narrowed prefix-argument-provided))
	    (setq prefix-argument 0))
	(widen-region)
	(provide-prefix-argument prefix-argument (mark-page))
	(narrow-region)))
(bind-to-key "mark-page" "\^X\^P")
; c-X c-P same args as c-X P, no arg = this, fix it to work right later ????
(defun (mark-page
	(search-forward "\^L")
	(backward-character)
	(set-mark)
	(search-reverse "\^L")
	(forward-character)))

; c-Q agreed on.
; c-m-Q "indent-sexp" hairy, later.  for now use indent-defun.
; m-Q fill 
; c-U m-Q adjust instead of fill (fix later if need be ???)
(bind-to-key "fill-paragraph"		"\eq") ; what lib????
(defun (obnox-meta-Q		; in mlisp mode
	(message "You don't want to fill-paragraph in this mode!")))
(bind-to-key "indent-lisp-function"	"\e\^Q" "\^C\^Q" "\^Cq") ; wrong, but.
(bind-to-key "set-read-only"		"\^X\^Q")
(defun (set-read-only
	(setq read-only
	      (if prefix-argument-provided
		  prefix-argument
		  (! read-only)))))

(autoload "move-to-screen-edge" "misc-tops.ml" "\er")
; c-R in incr-search.ml
; c-m-R tries to get as much as possible of current defun or paragraph
;	on screen, preferring beginning to end, without moving point.
(bind-to-key "reposition-window"		"\^C\^R" "\e\^R" "\^Cr")
(defun (reposition-window (message "Reposition-Window not implemented")))
; c-X R mail autoloaded by Globalpro.ml
; c-X c-R agreed on?  should take an arg like c-X c-Q ... ???

; c-S in incr-search.ml
; m-S "center-line" later. ???
; c-X c-S agreed on?  with arg does it ask if file much smaller?

; c-X T in transp.ml
; these don't even accept arguments!  what a loss.
; does m-1 m-T differ from plain m-T treating separators?  yow???
; zero args leave mark&dot before the ojbects, else dot is after.
(autoload "new-transpose-characters" "transp.ml"	"\^t")
(autoload "transpose-word" "transp.ml"			"\et")
; "transpose-sexp" "\^Ct"
; "transpose-regions" "\^Xt" takes dot and top 3 marks...
(autoload "transpose-line" "transp.ml"			"\^X\^T")

; c-U agreed on
(autoload "uppercase-word" "misc-tops.ml"	"\eu")
(bind-to-key "backward-up-list"			"\^C\^U" "\e\^U" "\^Cu")
(bind-to-key "case-region-upper"		"\^X\^U")
; ---------------- non standard key bindings here ----------------
; m-X UNDO unusable due to Goslingoid lossage, so hack in c-X U and c-s-U
; c-X c-U was set to autoload "new-undo" by Globalpro.ml
(autoload "undo" "undo.ml"		"\^^U" "\^XU" "\^Xu")
; ---------------- end of non standard key bindings ----------------

; only 1 minor loss here, in real emacs m-- m-V scrolls a whole page.
(bind-to-key "scroll-forward"			"\^V" "\^^v")
(defun (scroll-forward
	   (if prefix-argument-provided
	       (provide-prefix-argument
		   prefix-argument
		   (scroll-one-line-up))
	       (next-page))))
(bind-to-key "uppercase-region"		"\^X\^U")
(defun (uppercase-region
	(case-region-upper)
	(message "undo with c-X U or m-X NEW-UNDO")))

(bind-to-key "scroll-backward"			"\ev")
(defun (scroll-backward
	   (if prefix-argument-provided
	       (provide-prefix-argument
		   prefix-argument
		   (scroll-one-line-down))
	       (previous-page))))
(bind-to-key "page-next-window"			"\^C\^V" "\e\^V" "\^Cv")
; c-X c-V should take an arg like c-X c-Q ... ???
(bind-to-key "new-visit-file"		"\^X\^V")
(defun
    (new-visit-file
	(push-back-string (buffer-file-path)) ;help user
	(read-file (get-tty-file "new-visit-file (use SPACE, ^W, ^U): "))))

; c-W, m-W, c-m-W in killring.ml ???
(bind-to-key "new-widen-region"		"\^Xw")
(defun
   (new-widen-region 
      (setq &buffer-is-narrowed 0)
      (widen-region)))

; c-X "^X-prefix" keymap
; m-X "execute-extended-command"
; c-X X "put-q-reg" ???  think of some mlisp equivalent ???

; c-Y, m-Y in killring.ml
; does m-1 c-Y yank most recent kill?
; does m-0 m-Y delete the most recent yank?
(remove-binding "\e\^Y")	; supposed to yank message in mail-reply ???

(bind-to-key "pause-emacs"		"\^Z" "\^^z")
;(bind-to-key "exit-emacs"		"\^X\^Z")	; 20X

; m-[ "backward-paragraph" paragraphs.ml in Globalpro.ml
; blank lines or lines with fill-prefix or para-delim,
; or .\-@/ if in para-delim, count as blank lines.
; m-- c-m-[ should go to beginning of next defun.
;(bind-to-key "beginning-of-defun"	"\^C[")
;(defun (beginning-of-defun
;	(message "defun-hacking not implemented")))
; c-X [ previous-page

(bind-to-key "ESC-prefix"		"\^\")
(bind-to-key "delete-white-space"	"\e\\")
; c-m-\ "indent-region" later.  see code for indent-rigidly?
(bind-to-key "indent-region"		"\^C\^\" "\e\^\" "\^C\\")
(defun (indent-region
	(save-restriction
	    (narrow-region)
	    (end-of-file)
	    (set-mark)
	    (beginning-of-file)
	    (widen-region)
	    (if (! (bolp))
		(error-occurred
		    (end-of-line)
		    (forward-character)))
	    (narrow-region)
	    (while (! (eobp))
		   (if prefix-argument-provided
		       (progn (delete-white-space)
			      (prefix-argument-loop (insert-character ' ')))
		       (execute-string "\^I"))
		   (error-occurred
		       (end-of-line)
		       (forward-character)))
	    (set-mark)
	    (beginning-of-file))))

; abort-recursive-edit doesn't exist, everyone does it themselves. ???
; could write a fn that knows about various packages... ???
(bind-to-key "mail-abort"		"\^^]" "\^]") ; most popular use.
; c-] should also print abort-resumption-message
; m-] "forward-paragraph" Globalpro.ml -> paragraphs.ml
; c-m-] "end-of-defun", later.
; 2=next defun's end, 1=0=no arg=this defun's end, -1=next defun's end.
; c-X ] next-page

; c-^ "control-prefix" keymap
(autoload "delete-indentation" "misc-tops.ml" "\^C\^^" "\^C^" "\e\^^" "\e^")
(bind-to-key "enlarge-window"		"\^X^") ; wired

; c-_ is hereby the <Help> key.  see c-m-? and c-? above.
(autoload "help"
	  "help.ml"	"\^C\^_" "\e\^_" "\^^\^_" "\^^_" "\^_" "\^C?")
;(defun (documentation c
;	(message "Doc (? for help): ")
;	(setq c 'H')
;	(while (| (c= (setq c (get-tty-character)) 'H')
;		  (c= c '\^_')))
;	(if (c= c '\^G') (illegal-operation)
;	    (c= c '?') (message "Apropos, Character, Describe."))))
; Char Descr Apropos Last Recursive News Info Quit ^?uit
; Tecdoc Varlist Whereis Mode-line-for-printing <Space>=repeat-prev-DATVW
;
; m-_ "underline-word" later.
; c-X _ "underline-region" later.
(bind-to-key "^_"			"\^C_")
(defun (^_ (insert-character '\^_')))

; m-{ "backward-paragraph"	Globalpro.ml -> paragraphs.ml
; m-} "forward-paragraph"	Globalpro.ml -> paragraphs.ml

(bind-to-key "make-buffer-unmodified"	"\e~")
(bind-to-key "backward-kill-character"			"\177")	;  {6} 
(defun (backward-kill-character
	   (if prefix-argument-provided
	       (provide-prefix-argument prefix-argument (backward-kill-char))
	       (delete-previous-character))))
(bind-to-key "backward-delete-hacking-tabs"	"\^^\177")
(defun (backward-delete-hacking-tabs
	   (if (!= (preceding-char) '\^I')
	       (delete-previous-character)
	       (progn
		     (delete-previous-character)
		     (while (% (current-column) displayed-tab-size)
			    (insert-character ' '))))))
; m-Rubout in killring.ml
; c-m-Rubout
(bind-to-key "backward-kill-sexp"	"\^C\177")
(defun (backward-kill-sexp
	(provide-prefix-argument (- prefix-argument) (kill-sexp))))
(bind-to-key "backward-kill-sentence"	"\^X\177")
(defun (backward-kill-sentence
	(set-mark)
	(if prefix-argument-provided
	    (provide-prefix-argument prefix-argument (backward-sentence))
	    (backward-sentence))
	(kill-region)))

;;; mode hooks

(defun (elec-mlisp-mode-hook
	(local-bind-to-key "ESC-prefix"		"\^\") ; not exp-ml-var
	(local-bind-to-key "obnox-meta-Q"	"\eq")
	(local-bind-to-key "re-indent-line"	"\^I")
	(local-bind-to-key "indent-new-line"	"\^J") ; needlessly ???
	(local-bind-to-key "backward-delete-hacking-tabs"	"\177")
	(local-bind-to-key "delete-previous-character"	"\^^\177")
	(setq comment-begin-string ";")))

;;; random functions

(defun (push (return-to-monitor))) ; 20X users wanna m-X Push
(autoload "Occurrences" "occur.ml") ; does this lib exist???

;;; ??? ;;;

(defun (date (current-time)))

;;; modes look at file names, not at -*- line in text.
(auto-execute "address-mode" "*.ppl")
(auto-execute "address-mode" "*.lbl")
(auto-execute "elec-c-mode" "*.c")
(auto-execute "elec-c-mode" "*.h")
;(auto-execute "text-mode" "/tmp/*")
(auto-execute "scribe-mode" "*.mss")
(auto-execute "elec-mlisp-mode" "*.ml")
(auto-execute "elec-mlisp-mode" "*.emacs_pro")
(auto-execute "new-electric" "*.nwl")
(auto-execute "text-mode" "*")		;for shells, etc

(message "Using ITS/Tops-20 key bindings (not entirely compatible).")

(novalue)
