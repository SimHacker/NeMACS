; wordstar.ml	    Wordstar emulator
; 
; This is the Emacs WordStar emulator which I received from Andrew Klossner
; (orca!andrew) for Gosling/Unipress Emacs.  There is a BIG problem with it,
; though:  most versions of Emacs will NOT let you rebind ^X, because that's
; used as a prefix key.  For that reason, ^J is used for next-line.  Note,
; however, that some automatic modes (C-mode, mlisp-mode) will (locally)
; rebind ^J to "newline-and-indent".  Just be careful, that's all.  For your
; convenience, ^X-^J is bound to next-line.  This is for those times when you
; hit ^X and really meant ^J:  just hit ^J.
;
; There are some other problems:  The string searching/replacing is not
; complete (it lacks the "options"), among other things.  Also, the definition
; of a "word" for ^A, ^F, and ^T is a little cockeyed.  I'm working on that
; one.  Also, paragraph reformatting loses the initial indentation of the
; paragraph; another project.
;
; It is recommended that when you start using this, you perform the following:
; 1) Invoke Emacs with the load instruction shown below.  2) Enter the
; following keystrokes:  ESC-xdescribe-bindings (plus "return")
; ESC-xwrite-named-file (emacs asks for file name) WS-keys saves the bindings
; in the file "WS-keys")
;
; Then print out WS-keys, and you'll have a handy reference for when you get
; stuck without remembering which key does what.
;
; You will not find yourself using the WordStar keys exclusively; some
; knowledge of Emacs is still tremendously helpful.  The single file
; wordstar.ml contains all you need.  Just put it in some directory and add
; that directory to your Epath environment variable.  Then include
;
;	(load "wordstar.ml")
;
; in your $HOME/.emacs_pro file.
; 
; Then, to use this wordstar emulator, just type ESC-x wordstar in the
; desired buffer.
;
;   There is nothing super-special about any of this.  You are free to rebind
;   keys however you like, with the urgent request that you not rebind ESC-x
;   unless you know what you're doing.  Otherwise, you may never make it out
;   alive.
;
;				-- Allan Pratt
;				Jan 23 1985
;		...decvax!ihnp4!inuxc!iuvax!apratt
;
;   This is a WordStar emulator for Gosling/Unipress Emacs. It is placed
;   unsupported in the public domain (implicitly) by the original author,
;   Andrew Klossner (orca!andrew), and (explicitly) by the modifier, Allan
;   Pratt (iuvax!apratt). Further distribution should, out of courtesy, at
;   least, contain this notice.
;   
;   Note that ^X is bound in emacs to a prefix key and so cannot be used for
;   down-line.  Instead, ^J is used.
; 
; 
; 20-Jul-89   joe@unipress
; 
; Fixed up code to be on a par with the rest of Emacs V2.2.  Nuked the
; overwrite functions here -- V2.20 has 'em.  Added a syntax table of
; it's very own, which includes punctuation as word-characters.  Wrapped the
; whole package in an editor subsystem.
;
; This uses the experimental goto-mark.  Don't expect to find docs for it
; anywhere, just trust in the fact that it works.

(auto-load "marks.ml" "goto-mark")

(defun (wordstar
    (WS-editor)
    (setq-default editor-subsystem "WS-editor")
    (message-for 0 "Now emulating WordStar, use ESC-x emacs to turn off.")
))

(declare-global old-mode-string)

(declare-buffer-specific &oldw-keymap)
(defun (WS-editor    %editor-subsystem
    (#enter-subsystem	"WS-editor"
	(progn	; turn it on
		(setq &oldw-keymap (current-local-keymap))
		(use-local-map "@WS-keymap")
		(setq old-mode-string global-mode-string)
		(setq global-mode-string "WordStar")

		; wordstar uses the same keymap for insert and command modes
		; since it really does not distinguish between them.
		(setq &editor-typein-keymap "nothing")
		(setq &editor-command-keymap "nothing")
;		(funcall default-major-mode)

		; avoid having the default auto-fill action
		(set-auto-fill-hook "novalue")

		(use-syntax-table "WordStar"
		    ; BUG: this dosen't do semi or dblquote.
		    (modify-syntax-entry "w    !@#$%^&*-_+=~`:'/\|,./?")
		)
		(declare-buffer-specific
		    @B-mark	    @K-mark	    @V-mark
		    
		    @m0-mark	    @m1-mark	    @m2-mark
		    @m3-mark	    @m4-mark	    @m5-mark
		    @m6-mark	    @m7-mark	    @m8-mark
		    @m9-mark

		    @insert-mode-flag
		)
	)
	(progn	; turn it off
		(use-local-map &oldw-keymap)
		(setq global-mode-string old-mode-string)
	)
    )
))

    
(defun (WS-forward-word
    (forward-word)
    (forward-character)
))

(synonym-function "backward-word" "WS-backward-word")

(defun (WS-delete-to-next-word
    (prefix-argument-loop
	(set-mark)
	(WS-forward-word)
	(erase-region)
    )
))

(defun (WS-newline
    (if (! (is-bound @insert-mode-flag))
	(newline)
	(if (= @insert-mode-flag 0)
	    (progn
		  (end-of-line)
		  (if (eobp) (newline) (forward-character))
	    )
	    (newline)
	)
    )
))

; ----------------------------------------------------------------------
; Wordstar-like searching (not completely implemented).
; ----------------------------------------------------------------------

(declare-global
    WS-search-string
    WS-replace-string
    WS-replace-flag
)

(setq WS-search-string "")
(setq WS-replace-string "")
(setq WS-replace-flag 2)

(defun (WS-search-again
    (setq @V-mark (dot))
    (prefix-argument-loop
	(search-forward WS-search-string)
    )
))

(defun (WS-re-search
    (if (= WS-replace-flag 0)
	(WS-search-again)
	(if (= WS-replace-flag 1)
	    (WS-replace-again)
	    (error-message "No search yet")
	)
    )
    (novalue)
))

(defun (WS-search
    (setq WS-search-string (arg 1 "Search for: "))
    (setq WS-replace-flag 0)
    (WS-search-again)
    (novalue)
))

(defun (WS-replace-again
    (setq @V-mark (dot))
    (prefix-argument-loop
	(search-forward WS-search-string)
	(if (!= @V-mark (dot))
	    (progn
		  (set-mark)
		  (goto-character (- (dot)
				     (length WS-search-string)))
		  (erase-region)
		  (insert-string WS-replace-string)
	    )
	)
    )
))

(defun (WS-replace
    (setq WS-search-string (arg 1 "Search for: "))
    (setq WS-replace-string (arg 2 "Replace with: "))
    (setq WS-replace-flag 1)
    (WS-replace-again)
    (novalue)
))

; ----------------------------------------------------------------------
; WordStar line-kill commands
; ----------------------------------------------------------------------

; There are three of these:
; ^Y   -- delete entire line including newline
; ^Q^H -- delete from start of line to cursor
; ^Q^Y -- delete from cursor to end of line, not including newline

(defun (WS-kill-to-start-of-line
    (set-mark)
    (beginning-of-line)
    (erase-region)
    (novalue)
))

(defun (WS-kill-to-end-of-line
    (set-mark)
    (end-of-line)
    (erase-region)
    (novalue)
))

; the following was modified (written, really) by Allan Pratt, 1/18/84.
(defun (WS-kill-line
    (prefix-argument-loop
	(beginning-of-line)
	(set-mark)
	(end-of-line)
	(if (eobp)
	    (progn (erase-region)
		   (delete-previous-character)
	    )
	    (progn (forward-character)
		   (erase-region)
	    )
    ))
    (novalue)
))

; ----------------------------------------------------------------------
; WordStar-like buffer pointer manipulation.
; ----------------------------------------------------------------------
; 
; Pointers are named B K V 0 1 2 3 4 5 6 7 8 9
; ^Kx sets pointer x to dot; ^Qx moves to pointer x.
; 
; This is quite obvioiusly not the way to do it, but works fine.
; 

(defun (WS-goto-mark $mark
    (setq $mark (arg 1 "Mark: "))
    (pop-to-buffer $mark)
    (goto-character $mark)
    (novalue)
))

(defun
	(WS-goto-B-mark (goto-mark @B-mark))
	(WS-goto-K-mark (goto-mark @K-mark))
	(WS-goto-V-mark (goto-mark @V-mark))
	(WS-goto-0-mark (goto-mark @m0-mark))
	(WS-goto-1-mark (goto-mark @m1-mark))
	(WS-goto-2-mark (goto-mark @m2-mark))
	(WS-goto-3-mark (goto-mark @m3-mark))
	(WS-goto-4-mark (goto-mark @m4-mark))
	(WS-goto-5-mark (goto-mark @m5-mark))
	(WS-goto-6-mark (goto-mark @m6-mark))
	(WS-goto-7-mark (goto-mark @m7-mark))
	(WS-goto-8-mark (goto-mark @m8-mark))
	(WS-goto-9-mark (goto-mark @m9-mark))
)

(defun
	(WS-set-B-mark (setq @B-mark (dot)) (novalue))
	(WS-set-K-mark (setq @K-mark (dot)) (novalue))
	(WS-set-V-mark (setq @V-mark (dot)) (novalue))
	(WS-set-0-mark (setq @m0-mark (dot)) (novalue))
	(WS-set-1-mark (setq @m1-mark (dot)) (novalue))
	(WS-set-2-mark (setq @m2-mark (dot)) (novalue))
	(WS-set-3-mark (setq @m3-mark (dot)) (novalue))
	(WS-set-4-mark (setq @m4-mark (dot)) (novalue))
	(WS-set-5-mark (setq @m5-mark (dot)) (novalue))
	(WS-set-6-mark (setq @m6-mark (dot)) (novalue))
	(WS-set-7-mark (setq @m7-mark (dot)) (novalue))
	(WS-set-8-mark (setq @m8-mark (dot)) (novalue))
	(WS-set-9-mark (setq @m9-mark (dot)) (novalue))
)

; ----------------------------------------------------------------------
; WordStar-like block commands.
; ----------------------------------------------------------------------
; 
; The marked block is between mB-mark and mK-mark.
; ^K^C copies the marked block to dot.
; ^K^V moves the marked block to dot (copies it then deletes it).
; ^K^Y deletes the marked block.
; ^K^W writes the marked block to a file.
; Note that ^K^C and ^K^V move B-mark and K-mark to bound the
;   block after movement, and position V-mark to the block's old
;   position.
;   
(defun (WS-copy-block $olddot
    (setq $olddot (dot))
    (save-window-excursion
	(WS-goto-mark @B-mark)
	(setq @V-mark (dot))
	(set-mark)
	(WS-goto-mark @K-mark)
	(copy-region-to-buffer "block-buffer")
    )
    (goto-mark $olddot)
    (prefix-argument-loop
	(setq @B-mark (dot))
	(yank-buffer "block-buffer")
	(setq @K-mark (dot))
    )
    (delete-buffer "block-buffer")
    (novalue)
))

(defun (WS-move-block $olddot
    (setq $olddot (dot))
    (save-window-excursion
	(WS-goto-mark @B-mark)
	(setq @V-mark (dot))
	(set-mark)
	(WS-goto-mark @K-mark)
	(delete-region-to-buffer "block-buffer")
    )
    (goto-mark $olddot)
    (setq @B-mark (dot))
    (yank-buffer "block-buffer")
    (setq @K-mark (dot))
    (delete-buffer "block-buffer")
    (novalue)
))

(defun (WS-delete-block
    (save-window-excursion
	(WS-goto-mark @B-mark)
	(set-mark)
	(WS-goto-mark @K-mark)
	(delete-region-to-buffer "block-buffer")
    )
    (delete-buffer "block-buffer")
    (novalue)
))

(defun (WS-write-block $file-name
    (setq $file-name (arg 1 "File to write: "))
    (save-window-excursion
	(WS-goto-mark @B-mark)
	(set-mark)
	(WS-goto-mark @K-mark)
	(copy-region-to-buffer "block-buffer")
	(pop-to-buffer "block-buffer")
	(write-named-file $file-name)
    )
    (delete-buffer "block-buffer")
    (novalue)
))

(defun (WS-write-file-exit
    (write-current-file)
    (exit-emacs)
))

; ----------------------------------------------------------------------
; WS Keymaps
; ----------------------------------------------------------------------

; This should make things more readable.
(synonym-function "local-bind-to-key" "#lb")

; @WS-^K-keymap
(define-keymap "@WS-^K-keymap")
(with-local-map "@WS-^K-keymap"
    (#lb "WS-set-0-mark"		"0")
    (#lb "WS-set-1-mark"		"1")
    (#lb "WS-set-2-mark"		"2")
    (#lb "WS-set-3-mark"		"3")
    (#lb "WS-set-4-mark"		"4")
    (#lb "WS-set-5-mark"		"5")
    (#lb "WS-set-6-mark"		"6")
    (#lb "WS-set-7-mark"		"7")
    (#lb "WS-set-8-mark"		"8")
    (#lb "WS-set-9-mark"		"9")
    (#lb "WS-set-B-mark"		"b")
    (#lb "WS-set-B-mark"		"B")
    (#lb "WS-copy-block"		"\^C")
    (#lb "WS-copy-block"		"c")
    (#lb "WS-copy-block"		"C")
    (#lb "WS-write-file-exit"		"\^D")
    (#lb "WS-write-file-exit"		"d")
    (#lb "WS-write-file-exit"		"D")
    (#lb "WS-set-K-mark"		"\^K")
    (#lb "WS-set-K-mark"		"k")
    (#lb "WS-set-K-mark"		"K")
    (#lb "exit-emacs"			"\^Q")
    (#lb "exit-emacs"			"q")
    (#lb "exit-emacs"			"Q")
    (#lb "insert-file"			"\^R")
    (#lb "insert-file"			"r")
    (#lb "insert-file"			"R")
    (#lb "write-current-file"		"\^S")
    (#lb "write-current-file"		"s")
    (#lb "write-current-file"		"S")
    (#lb "WS-move-block"		"\^V")
    (#lb "WS-move-block"		"v")
    (#lb "WS-move-block"		"V")
    (#lb "WS-write-block"		"\^W")
    (#lb "WS-write-block"		"w")
    (#lb "WS-write-block"		"W")
    (#lb "WS-write-file-exit"		"\^X")
    (#lb "WS-write-file-exit"		"x")
    (#lb "WS-write-file-exit"		"X")
    (#lb "WS-delete-block"		"\^Y")
    (#lb "WS-delete-block"		"y")
    (#lb "WS-delete-block"		"Y")
)

; @WS-^O-keymap
(define-keymap "@WS-^O-keymap")
(with-local-map "@WS-^O-keymap" 
    (#lb "WS-center-line"		"\^C")
    (#lb "WS-center-line"		"c")
    (#lb "WS-center-line"		"C")
    (#lb "WS-set-left-margin"		"\^L")
    (#lb "WS-set-left-margin"		"l")
    (#lb "WS-set-left-margin"		"L")
    (#lb "WS-set-right-margin"		"\^R")
    (#lb "WS-set-right-margin"		"r")
    (#lb "WS-set-right-margin"		"R")
    (#lb "WS-toggle-word-fill"		"\^W")
    (#lb "WS-toggle-word-fill"		"w")
    (#lb "WS-toggle-word-fill"		"W")
)

; @WS-^Q-keymap
(define-keymap "@WS-^Q-keymap")
(with-local-map "@WS-^Q-keymap"
    (#lb "WS-goto-0-mark"			"0")
    (#lb "WS-goto-1-mark"			"1")
    (#lb "WS-goto-2-mark"			"2")
    (#lb "WS-goto-3-mark"			"3")
    (#lb "WS-goto-4-mark"			"4")
    (#lb "WS-goto-5-mark"			"5")
    (#lb "WS-goto-6-mark"			"6")
    (#lb "WS-goto-7-mark"			"7")
    (#lb "WS-goto-8-mark"			"8")
    (#lb "WS-goto-9-mark"			"9")
    (#lb "WS-replace"				"\^A")
    (#lb "WS-replace"				"a")
    (#lb "WS-replace"				"A")
    (#lb "WS-goto-B-mark"			"\^B")
    (#lb "WS-goto-B-mark"			"b")
    (#lb "WS-goto-B-mark"			"B")
    (#lb "end-of-file"				"\^C")
    (#lb "end-of-file"				"c")
    (#lb "end-of-file"				"C")
    (#lb "end-of-line"				"\^D")
    (#lb "end-of-line"				"d")
    (#lb "end-of-line"				"D")
    (#lb "beginning-of-window"			"\^E")
    (#lb "beginning-of-window"			"e")
    (#lb "beginning-of-window"			"E")
    (#lb "WS-search"				"\^F")
    (#lb "WS-search"				"f")
    (#lb "WS-search"				"F")
    (#lb "WS-kill-to-start-of-line"		"\^H")
    (#lb "WS-kill-to-start-of-line"		"h")
    (#lb "WS-kill-to-start-of-line"		"H")
    (#lb "end-of-window"			"\^J")
    (#lb "end-of-window"			"j")
    (#lb "end-of-window"			"J")
    (#lb "WS-goto-K-mark"			"\^K")
    (#lb "WS-goto-K-mark"			"k")
    (#lb "WS-goto-K-mark"			"K")
    (#lb "undo"					"\^P")
    (#lb "undo"					"p")
    (#lb "undo"					"P")
    (#lb "beginning-of-file"			"\^R")
    (#lb "beginning-of-file"			"r")
    (#lb "beginning-of-file"			"R")
    (#lb "beginning-of-line"			"\^S")
    (#lb "beginning-of-line"			"s")
    (#lb "beginning-of-line"			"S")
    (#lb "WS-goto-V-mark"			"\^V")
    (#lb "WS-goto-V-mark"			"v")
    (#lb "WS-goto-V-mark"			"V")
    (#lb "end-of-window"			"\^X")
    (#lb "end-of-window"			"x")
    (#lb "end-of-window"			"X")
    (#lb "WS-kill-to-end-of-line"		"\^Y")
    (#lb "WS-kill-to-end-of-line"		"y")
    (#lb "WS-kill-to-end-of-line"		"Y")
)
    
; @WS-^X-keymap
(define-keymap "@WS-^X-keymap")
(with-local-map "@WS-^X-keymap"
    (#lb "backward-character"		"s")
    (#lb "backward-character"		"S")
    (#lb "next-line"			"\^J")
    (#lb "next-line"			"j")
    (#lb "next-line"			"J")
    (#lb "@WS-^Q-keymap"		"\^Q")
    (#lb "@WS-^Q-keymap"		"q")
    (#lb "@WS-^Q-keymap"		"Q")
)

; WS-keymap
(define-keymap "@WS-keymap")
(with-local-map "@WS-keymap"
    (#lb "WS-backward-word"		"\^A")
    (#lb "WS-justify-paragraph"		"\^B")
    (#lb "next-page"			"\^C")
    (#lb "forward-character"		"\^D")
    (#lb "previous-line"		"\^E")
    (#lb "WS-forward-word"		"\^F")
    (#lb "delete-next-character"	"\^G")
    (#lb "backward-character"		"\^H")
    (#lb "next-line"			"\^J")
    (#lb "@WS-^K-keymap"		"\^K")
    (#lb "WS-re-search"			"\^L")
    (#lb "WS-newline"			"\^M")
    (#lb "newline-and-backup"		"\^N")
    (#lb "@WS-^O-keymap"		"\^O")
    (#lb "quote-character"		"\^P")
    (#lb "@WS-^Q-keymap"		"\^Q")
    (#lb "previous-page"		"\^R")
    (#lb "backward-character"		"\^S")
    (#lb "WS-delete-to-next-word"	"\^T")
    (#lb "overwrite-mode"		"\^V")
    (#lb "scroll-one-line-down"		"\^W")
    (#lb "@WS-^X-keymap"		"\^X")
    (#lb "WS-kill-line"			"\^Y")
    (#lb "scroll-one-line-up"		"\^Z")
)

; ----------------------------------------------------------------------
; Wordstar-like text support
; ----------------------------------------------------------------------
; 
; line center, left/right-margin set, toggle auto word fill, paragraphn
; justify, that sort of thing.
; 
; Recommended key bindings:
; ^O-c   WS-center-line  (center current line)
; ^O-l   WS-set-left-margin  (prompts for and sets left margin)
; ^O-r   WS-set-right margin  (prompts for and sets right margin)
; ^O-w   WS-toggle-word-fill  (toggle auto-wrap)
; ^B     WS-justify-paragraph  (reformat current paragraph)
; ESC-^B WS-justify-paragraph-indent (reformat with extra tab indentation)

(defun (WS-center-line $current-mark $end-mark $spaces
    (setq $current-mark (dot))
    (beginning-of-line)
    (while (= ' ' (following-char))
	   (delete-next-character)
    )
    (end-of-line)
    (setq $end-mark (dot))
    (beginning-of-line)
    (setq $spaces
	  (/ (-
	       (if (= right-margin 10000) 72 right-margin)
	       (- $end-mark (dot))
	     ) 2)
    )
    (while (> $spaces 0)
	   (insert-character ' ')
	   (setq $spaces (- $spaces 1))
    )
    (goto-character $current-mark)
    (novalue)
))

(defun (WS-set-left-margin
    (setq left-margin (arg 1 "Left margin: "))
    (novalue)
))

(defun (WS-set-right-margin
    (setq right-margin (arg 1 "Right margin: "))
    (novalue)
))

(defun (WS-toggle-word-fill
    (if (= 10000 right-margin)
	(progn
	      (setq right-margin 72)
	      (setq mode-string "Fill mode")
	)
	(progn
	      (setq right-margin 10000)
	      (setq mode-string "Normal")
	)
    )
    (novalue)
))

(defun (WS-justify-paragraph $old-right-margin $old-dot
    (if (= 10000 right-margin)
	(progn
	      (setq $old-right-margin right-margin)
	      (setq right-margin 72)
	      (justify-paragraph)
	      (setq right-margin $old-right-margin)
	)
	(justify-paragraph)
    )
    (message-for 0 "Paragraph reformatted.")
    (novalue)
))

(defun (WS-justify-paragraph-indent $old-left-margin
    (setq $old-left-margin left-margin)
    (setq left-margin (+ 8 left-margin))
    (WS-justify-paragraph)
    (setq left-margin $old-left-margin)
    (novalue)
))

; Fire it up!
(message-for 0 "WordStar emulator loaded. Use ESC-x wordstar to turn on.")
(novalue)
