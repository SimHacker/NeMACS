; elec-lisp.ml	    major mode for editing Lisp and MLisp code
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This is the major mode for editing Lisp and MLisp source.  It provides
; basic functions such as parenthesis matching, automatic code formatting,
; and automatic completion of MLisp keywords.  These modes understand the
; distinction between text inside of comments and program code.  They use
; the generic comment facility in comments.ml -- for instance, ESC-j fills
; paragraphs inside of comments while leaving the ';' prefix intact at the
; beginning of the line.  In elec-mlisp-mode, the word description database
; (^X-^D) is set up to display descriptions of Emacs functions and
; variables from the info database (see describe.ml).
;
;SYNOPSIS
;
;   elec-lisp-mode	sets up current buffer for editing lisp source code.
; 
;   elec-mlisp-mode	sets up current buffer for editing MLisp source code.
;
;   list-defuns		finds all the defuns in the current buffer
;			and makes a list of the function names
;
;   lisp-comment-mode	sets up current buffer for editing large blocks of
;			text inside a lisp comment.
;
;KEY BINDINGS
;
; ^J	    In general, creates a new line and inserts whitespace to move
; 	    the cursor to the proper indentation column for that line.  In
; 	    lisp code, this is determined by examining the line containing
; 	    the nearest as-yet-unclosed parenthesis, or the previous line.
; 	    In a comment, inserts the comment prefix at the same column
; 	    that it is in on the current line, and moves to the same
; 	    indentation as the current line.  (For behavior that is closer
; 	    to pure text mode, see lisp-comment-mode.)
; 
; ESC-a	    In lisp code, moves backward past the nearest opening paren on the
; 	    same nesting level as dot is now (backward-paren).  In a
; 	    comment, moves to the last beginning of a sentence
; 	    (backward-sentence).
;
; ESC-e     In lisp code, moves forward past the nearest closing paren on
; 	    the same nesting level as dot is now (forward-paren).  In a
; 	    comment, moves to the next end of sentence (forward-sentence).
;
; ESC-j	    In lisp code, indents each line of the Lisp or MLisp function
; 	    definition in which dot now lies to make the code appear as
; 	    specified by the code style variables lisp-hanging-indent,
; 	    lisp-funcname-with-defun, and lisp-double-defun-paren.
;	    In a comment, invokes fill-paragraph on the current paragraph.
;
; ESC-i	    fixes the indentation of the current line as dictated by the
; 	    style variables, leaving dot at its first non-blank character.
; 	    If the line is blank, inserts whitespace to move dot to the
; 	    proper indentation column for that line.
;
; ^X-^D	    In elec-mlisp-mode, this will show the description of the MLisp
; 	    function or variable name at or around dot.  This is done by
; 	    setting the description-search-list is set to "emacs".  You can
; 	    modify an existing description of an Emacs function, or create
; 	    a new description of your own functions and variables, by
; 	    supplying a prefix argument (^U-^X-^D).  To create your own
; 	    personal database of such descriptions, use the command
;
;		    cd $HOME; dbcreate emacs
; 
; 	    Thereafter, descriptions you create will be placed in that
; 	    database, which will be searched before the system-wide info
; 	    database.  See the desword.ml and describe.ml libraries for
; 	    more details on how to use this word description mechanism.
; 
; The following command characters behave differently in Lisp and MLisp
; modes.
;
; ^X-^L     In elec-lisp-mode, looks for a function definition starting on
; 	    the current line and passes it to a lisp process for execution.
;
;
; ^X-^L     In elec-mlisp-mode, executes the MLisp in the current buffer by
; 	    writing out the current file and loading it.  If the buffer has
; 	    no associated file, invokes execute-mlisp-buffer to execute its
; 	    contents.  You can force it to execute the buffer without
; 	    writing out the file by supplying a prefix argument, i.e.,
; 	    typing ^U-^X-^L.
; 
; ^X-v	    Prompts for the name of an MLisp variable in the minibuffer.
; 	    You can use SPACE and ?  to complete the name as far as
; 	    possible and to see the possible completions for what you have
; 	    typed so far.  When you have specified enough of the name to
; 	    distinguish it from the other variables, it is inserted into
; 	    the buffer at dot.
; 
; The following command characters are not specific to Lisp or MLisp, but
; are still useful in those modes.
;
; ^X-j	    joins the next line onto the end of the current line, removing
;	    the ';' prefix string if any, and removing all but one space.
; 	    Leaves dot at the point that had been the beginning of the next
; 	    line.
; 
; ESC-;	    moves to the beginning of the comment on this line, or creates
; 	    one if one does not already exist.
;
; ESC-n	    moves to next line and does the same as ESC-;.  If there is an
;	    empty comment on the line, removes it first.
;
; ESC-p	    similar to ESC-n, but opens comment on previous line
; 
; ^X->	    shifts comment on this line prefix-argument (default 4) columns to
;	    the right
;
; ^X-<	    shifts comment on this line prefix-argument (default 4) columns
; 	    to the left
;
;VARIABLES
;
;   lisp-hanging-indent 	If zero, the mode will simply indent every
; 				4 spaces (using tabs where possible).  If
; 				nonzero, each level of braces will be
; 				indented to hang directly underneath the
; 				second token in its enclosing statement.
; 				Default is zero.
;
;   lisp-funcname-with-defun	If nonzero, function names will endeavor to
; 				be on the same line as their defun.  Note
; 				that this only makes sense if the code has
; 				one function definition per defun, as
; 				recommended by the MLisp coding
; 				conventions.  (See the info node
; 				"(emacs)MLisp conventions".)  If you do not
; 				use this style, this variable has no
; 				effect.
;   
;   lisp-double-defun-paren	If nonzero, the pair of parentheses that
; 				close a defun will endeavor to reside on a
; 				single line by themselves (perhaps followed
; 				by a comment).
;
;DESCRIPTION
; 
; To set up a buffer for editing MLisp source code, invoke the function
; elec-mlisp-mode; for lisp code, use elec-lisp-mode.  These modes are very
; similar, because of the similar syntax of lisp and MLisp programs.  The
; difference is that MLisp mode gives access to the on-line documentation
; for MLisp functions that is already built into Emacs, along with
; automatic MLisp function and variable completion.  Also, the command
; execute-mlisp (^X-^L) is available in elec-mlisp-mode to execute MLisp
; expressions directly from a buffer or file.  We use the phrase "lisp
; code" to refer to both MLisp code and lisp code.
;
; Many commands behave differently depending on whether they are invoked
; from within a comment or from within lisp code.  For example, typing
; ESC-j inside a comment justifies the current paragraph, whereas typing it
; outside a comment reformats the current function definition.  Where
; possible, these commands draw analogies between quantities of lisp code
; (statements, blocks, and defuns) and quantities of text (sentences,
; paragraphs, and pages).
; 
; Within lisp code, paren-blocks are treated analogously to sentences --
; for instance, ESC-e invokes forward-paren.  Inside of a comment, this
; just invokes forward-sentence.  Inside of lisp code, it invokes a
; function that moves forward past the next matching close parenthesis.
; Similarly, defuns are treated analogously to paragraphs.
;
; While the lisp modes behave similarly to text mode when inside of
; comments, they do not behave identically.  (This inconsistency will be
; corrected in a future release, where comments will effectively be "in
; text-mode").  To edit large blocks of comment text, you may want to
; invoke lisp-comment-mode.  This mode is nearly identical to text mode,
; except that some of the lisp-mode specific commands still work.  In
; particular, the word-description database (^X-^D) is still set up to
; describe Emacs functions and variables.  To revert to editing lisp code
; again, invoke elec-mlisp-mode or elec-lisp-mode.
;
; 
; The Lisp (MLisp) code-formatting functions try to maintain a uniform code
; indentation style.  You can specify how you would like your code to look
; by setting the indentation style variables lisp-hanging-indent,
; lisp-funcname-with-defun, and lisp-double-defun-paren.  You can set these
; variables in your .emacs_pro using setq-default, or you can set them in
; your #elec-mlisp-mode-hook or #elec-lisp-mode-hook.  Thereafter, each
; time you invoke a formatting function, it will try to make the code look
; the way you have specified.
;
; Typing a semicolon outside of a comment begins a new comment, and
; automatically inserts a space after the semicolon.  Inside a comment,
; typing semicolon simply inserts a semicolon.
;
; Typing a closing paren will "flash" the matching open paren, except in
; comments or quoted strings.  (The mechanism for figuring out whether you
; are inside a string is quite simple-minded, and is easy to fool by
; strings containing \".)
;
;LATER
; have ESC-{ and ESC-} move to beginning and end of next outer paren block.
; With prefix arg, moves to beginning or end of the nth block.
; Prefix arg of zero moves to beginning of block at level zero.
; 
;-----------------------------------------------------------------------------

(autoload "#paren-alignment"	    "paren.ml")

(setq-option-default	lisp-hanging-indent		1)
(setq-option-default	lisp-funcname-with-defun	1)
(setq-option-default	lisp-double-defun-paren		1)
(setq-option-default	&auto-right-paren		0)
(setq-option-default	elec-mlisp-mode-icon		"clown")

;======================================================================
; functions to compute indent for lisp code and comment contexts
;----------------------------------------------------------------------

;----------------------------------------------------------------------
; lisp code indentation
;----------------------------------------------------------------------

; #lisp-code-indentation is set up as the buffer-specific indent function to
; compute the indentation.  #newline-and-indent, which is bound to ^J and is
; also invoked by the auto-fill-hook in justify.ml, will call this to compute
; the proper indentation column.  #newline-and-indent will insert a newline
; and then slide to that column.  Note that this hook is called with dot on
; the line at the point where the line is about to be broken.
;
(defun (#lisp-code-indentation
    (save-excursion
	(if (looking-at "))*")
	    (re-search-forward "")
	)
	(error-occurred (backward-balanced-paren-line))
	(if (bolp)
	    (current-indent)
	    (#lisp-next-code-indentation)
	)
    )
))

; returns nonzero if the current line is to be considered to be at indentation
; level zero (that is, it is to be kept in column 1)
;
(defun (#lisp-line-is-level-0
; the "(" fails because callers first remove leading whitespace...
;   (save-excursion (beginning-of-line) (looking-at "("))
    (save-excursion (beginning-of-line) (looking-at "(def"))
))

; compute indentation for current code line
;
(defun (#lisp-current-code-indentation	$lci-column
    (save-excursion
	(if (#lisp-line-is-level-0)
	    (setq $lci-column 1)
	    (= (following-char) ')')
	    (progn
		(forward-character)
		(setq $lci-column (#paren-alignment))
	    )
	    (| (looking-at "else") (looking-at "then"))
	    (progn
		(insert-character ')')
		(set-mark)
		(backward-paren)
		(setq $lci-column (+ (current-column) 1))
		(exchange-dot-and-mark)
		(delete-previous-character)
	    )
	    (progn
		(backward-character)
		(backward-balanced-paren-line)
		(setq $lci-column
		    (if (bolp)
			(if (| (looking-at "[ \t]*else")
				(looking-at "[ \t]*then"))
			    (+ (current-indent) 4)
			    (current-indent)
			)
			(#lisp-next-code-indentation)
		    )
		)
		(if (< $lci-column 5)
		    (setq $lci-column 5))
	    )
	)
    )
    $lci-column
))

; compute indentation for the next line.  Assumes dot is at end of line.
; (This is the depth of the next inner indent.)
;
(defun (#lisp-next-code-indentation
    (if (#lisp-line-is-level-0)
	5
	(if lisp-hanging-indent
	    (progn $lim $here		; found a left paren, do fancy stuff
		(setq $lim (+ (current-column) 8))
		(error-occurred
		    (re-search-forward "([ \t]*\\w*[ \t]*"))
		(if (> (setq $here (current-column)) $lim)
		    (- $lim 4)
		    $here
		)
	    )
	    (+ (current-column) 4)
	)
    )
))

;----------------------------------------------------------------------
; context-sensitive text quantities
;----------------------------------------------------------------------

; move forward past next matching close paren, or forward sentence if
; inside a comment.
;
(defun (#lisp-forward-sentence
    (if (dot-in-code)
	(forward-paren)
	(forward-sentence)
    )
))

; move backward past next matching open paren, or backward sentence if inside a
; comment.
;
(defun (#lisp-backward-sentence
    (if (dot-in-code)
	(backward-paren)
	(backward-sentence)
    )
))

;======================================================================
; magic characters
;----------------------------------------------------------------------

; #elec-lisp-semi if not at end of line, just inserts '; '.  Otherwise,
; if at beginning of line insert '; '
; else goto column where last ';' that occurred in the file is,
; or to comment-column if no previous ';'.
; 
(defun (#elec-lisp-semi
    (if (&  (eolp)
	    (! (sense-dot-in-comment))
	)
	(progn
	    (if (! (eolp))
		(slide-to-column (#set-prefix-column-from-current-line))
	    )
	    (insert-string "; ")
	)
	(insert-character ';')
    )
    (examine-context)
))

; #elec-mlisp-open-paren inserts a paren.  If invoked in code context, reads
; the name of an existing function as typein and inserts that name.  It will
; not do this if the preceding word is "defun", however, since function names
; typed after a defun are those of new functions and hence are not in the
; tables.  If invoked in any other context, just inserts an open paren.
; 
(defun (#elec-mlisp-open-paren $func
    (insert-character '(')
    (if (&  (dot-in-code)
	    (! (dot-in-quote))
	    (save-excursion (backward-word) (! (looking-at "defun")))
	)
	(progn
	    (setq $func (if (= (current-buffer-name) (mini-buffer))
			    (buffer-to-string (mini-buffer))
			    "  ("
			)
	    )
	    (insert-string (setq $func (get-tty-command $func)))
	    (insert-character ' ')
	)
    )
    (novalue)
))

; #elec-mlisp-setq is the hook for the local abbrev "setq".  If the trigger
; character was a return, prompts for and inserts the name of an existing
; variable.  Thus, if you know you are about to type the name of an existing
; variable to setq, end it with RETURN instead of SPACE.
; 
(defun (#elec-mlisp-setq $var
    (insert-character ' ')
    (if (&  (= (last-key-struck) '\r')
	    (dot-in-code)
	    (! (dot-in-quote))
	)
	(progn
	    (setq $var (if (= (current-buffer-name) (mini-buffer))
			    (buffer-to-string (mini-buffer))
			    "  (setq "
		)
	    )
	    (insert-string (setq $var (get-tty-variable $var)) " ")
	)
    )
    0
))

;======================================================================
; indenting regions and defuns
;----------------------------------------------------------------------

; sets dot and mark at beginning and end of defun before or containing dot
;
(defun (mark-defun
; let''s try marking the top-level form, which is the general case...
    (if (error-occurred (end-of-line) (re-search-reverse "^("))
;    (if (error-occurred (end-of-line) (re-search-reverse "^(def"))
	(error-message "Can't find beginning of function definition"))
    (set-mark)
    (forward-paren)
    (exchange-dot-and-mark)
))	

(defun (narrow-bounds-defun
    (mark-defun)
    (pass-mlisp-args 1 -1 (narrow-bounds-region))
))

(defun (indent-lisp-region  %multi-filling
    (save-excursion
	(if (< (mark) (dot))
	    (exchange-dot-and-mark))
	(narrow-bounds-region
	    (error-occurred (re-replace-string "elseif\n[ \t]*" "elseif "))
	    (error-occurred (re-replace-string "\n[\t ]*then" " then"))
	)
	(if (#lisp-line-is-level-0)
	    (progn 
		(beginning-of-line)
		(delete-white-space)
		(next-line)
	    )
	)
	; we cannot do everything in a narrowed region because we may need to
	; look at the line before the region start
	(while (& (! (eobp)) (< (dot) (mark)))
	    (beginning-of-line)
	    (if (! (looking-at "^\""))
		(indent-line)
	    )
	    (next-line)
	)
    )
))

; this function fixes up the indentation of
; an entire lisp function: (defXX to )
;
(defun (indent-lisp-function
    (save-excursion
	(mark-defun)
	(if (looking-at "^(defun")
	    (save-excursion
		(if (&  lisp-funcname-with-defun
			(progn (forward-word)	; past the word "defXX"
			    (looking-at "[ \t]*$")); skrod if comment on defun
			(save-excursion		; join only if function name
			    (next-line)
			    (beginning-of-line)
			    (looking-at "[ \t]*(")
			)
		    )
		    (join-lines)
		)
		(exchange-dot-and-mark)
		(if lisp-double-defun-paren
		    (progn
			(provide-prefix-argument 2 (search-reverse ")"))
			(delete-white-space)
			(if (! (bolp))
			    (newline))
			(forward-character)
			(delete-white-space)
			(if (eolp) (delete-next-character))	; nuke newline
			(delete-white-space)
		    )
		)
	    )
	)
	(indent-lisp-region)
    )
    (message "Done!")
))

;----------------------------------------------------------------------
; mlisp evaluation
;----------------------------------------------------------------------

(defun (execute-mlisp	$hasfile $exml-fn   $rv
    (setq $exml-fn (current-file-name))
    (setq $hasfile (& (! prefix-argument-provided) (length $exml-fn)))
    (if (error-occurred
	    (if $hasfile
		(progn (write-current-file) (load $exml-fn))
		(setq $rv (execute-mlisp-buffer))
	    )
	)
	(message (last-error-message))
	(message "Executed "
	     (if $hasfile
		 (concat "file " (current-file-name))
		 (concat "buffer " (current-buffer-name))
	     )
	     " => " $rv
	)
    )
))


(defun (execute-defun	$name
    (save-excursion 
	(save-restriction 
	    (narrow-bounds-defun)
	    (mark-line)
	    (setq $name (region-to-string))
	    (execute-mlisp-buffer)
	    (widen-region)
	)
    )
    (message "Executed " $name)
))

; &last-evaled-mlisp holds the last expression that was evaluated by
; eval-mlisp
; 
(setq-default &last-evaled-mlisp "(full-emacs-version)")

; eval-mlisp reads a line of mlisp from the user and evaluates it.
; If given a prefix argument, offers the last such expression evaluated
; for editing.  If given a null string, evaluates the last expression given
; to it.
; 
; LATER: generalize the command-history mechanism now used in interactive
; process windows and apply it here to minibuffer input.
; 
(defun (eval-mlisp  $em-expr
    (if (& (interactive) prefix-argument-provided)
	(simulate-minibuf-input &last-evaled-mlisp
	    (setq $em-expr (get-tty-string ": eval-mlisp "))
	)
	(setq $em-expr (arg 1 ": eval-mlisp "))
    )
    (if (= "" $em-expr)
	(setq $em-expr &last-evaled-mlisp)
    )
    (setq &last-evaled-mlisp $em-expr)
    (message (execute-mlisp-string $em-expr))
    ; if an error occurred we won't get here
))

; start-mlisp-listener pops up a window (or frame) on the given buffer,
; places it in elec-mlisp-mode, and sets it up as an input listener to an
; MLisp engine.  It acts like a shell window, except that input lines are
; evaluated as MLisp expressions, and the result is inserted.
; LATER: designate an "target buffer" in which expression are evaluated.
; 
(defun (start-mlisp-listener
    (pop-to-buffer (arg 1 ": start-mlisp-listener (in buffer) "))
    (provide-prefix-argument 1 (listener-mode))
    (elec-mlisp-mode)
    (setq @process-input-filter "#mlisp-input-filter")
))
(defun (#mlisp-input-filter	$result
    (setq $result (execute-mlisp-string (region-to-string)))
    (set-mark)
    (insert-string $result "\n")
    (funcall @process-output-filter)
))

(defun (mlisp (start-mlisp-listener "mlisp")))

;----------------------------------------------------------------------
; elec-lisp-mode and elec-mlisp-mode entry functions
;----------------------------------------------------------------------

(defun (elec-lisp-mode		; elec-lisp mode entry function
    (#enter-major-mode "elec-lisp-mode"
	(progn
	    (setq mode-string	"lisp")

	    ; set up our context-specific modes
	    (setq major-comment-mode	"lisp-comment-mode")
	    (setq major-code-mode	"elec-lisp-mode")
	    (setq tag-regexp "^(def")

	    (#elec-lisp-keybind)
	    (use-abbrev-table		    "lisp")
	    (use-syntax-table		    "lisp")
	    (set-comment-delimiters	    "; " "\n")
	    (set-paragraph-delimiters)
	    (set-indent-hook		    "#lisp-code-indentation")

	    (setq &use-prefix-string	    0)
	    (setq auto-align-close-paren    1)
	    (setq close-paren-deletes-space 1)
	    (error-occurred (#elec-lisp-mode-hook))
	)
    )
))


(defun (elec-mlisp-mode			; elec-mlisp mode initialization
    (#enter-major-mode "elec-mlisp-mode"
	(progn
	    (setq mode-string "mlisp")
	    (set-buffer-icon-image elec-mlisp-mode-icon)

	    ; set up our context-specific modes
	    (setq major-comment-mode	"lisp-comment-mode")
	    (setq major-code-mode	"elec-mlisp-mode")
	    (setq tag-regexp		"^(defun[ \t\n]*(")

	    (setq @fill-code-action 	"indent-lisp-function")
	    (setq @fill-comment-action	"fill-paragraph")

	    (#elec-mlisp-keybind)
	    (use-abbrev-table "mlisp")
	    (define-hooked-local-abbrev "setq" "setq" "#elec-mlisp-setq")
	    (use-syntax-table "mlisp")
	    (set-comment-delimiters	    "; " "\n")
	    (set-paragraph-delimiters)
	    (set-indent-hook		    "#lisp-code-indentation")

	    (setq &use-prefix-string	    0)
	    (setq auto-align-close-paren    1)
	    (setq close-paren-deletes-space 1)
	    (setq fixed-tab-width	    -4)
	    (setq description-search-list   "emacs")

	    (error-occurred (#elec-mlisp-mode-hook))
	)
    )
))

; lisp-comment-mode is a context-specific major mode for editing lisp comments.
; It looks like text mode except that it maintains the comment begin string at
; the start of each line.
; 
(defun (lisp-comment-mode
    (#enter-major-mode "lisp-comment-mode"
	; turn on lisp comment mode
	; We "mix in" text-mode and make some modifications to it.
	; retain old description-search-list by letting text-mode set a
	; binding for it that we then discard
	(progn	description-search-list fixed-tab-width
	    (provide-prefix-argument 1 (text-mode))
	    (setq mode-string "lisp comment")

	    ; since text mode uses its own syntax table we have to re-install
	    ; our own so we know what comments look like.
	    (use-syntax-table "mlisp")
;	    (setq &prefix-column	    1)
	    (setq &use-prefix-string	    1)
	    (setq auto-align-close-paren    0)
	)
	; turn it off
	(progn 
	    (setq &prefix-column	    0)
	)
    )
))

(defun (menu-elec-mlisp-mode
    (point-menu "Electric MLisp Mode Menu"
	"Edit MLisp Options"	    (edit-elec-mlisp-mode-options)
	"Execute Current Defun"	    (execute-defun)
	"Execute Buffer"	    (provide-prefix-argument 1 (execute-mlisp))
	"Execute File"		    (execute-mlisp)
	"Indent Current Function"   (indent-lisp-function)
	"Help"			    (call-interactively (describe-major-mode))
    )
))

(defun (edit-elec-mlisp-mode-options
    (provide-prefix-argument 1 (edit-options "lisp" "paren"))
))


;----------------------------------------------------------------------
; miscellaneous cruft 
;----------------------------------------------------------------------

; Take the current "(defXX" to ")" region and stuff it as input to the
; "lisp" process then whip into the lisp buffer to interact.  NOTE:  The
; direct use of region-to-process is highly unfriendly.  This should use
; some function from the interactive-process facility in process.ml.

(defun     (zap-defun
      (save-excursion
        (end-of-line)
        (search-reverse "(def")
        (set-mark)
        (forward-paren)
        (end-of-line)
        (forward-character)
        (region-to-process "lisp")
      )
      (pop-to-buffer "lisp")
      (end-of-file)
    )
)

; list-defuns lists the names of functions defun'ed after dot, with the
; line numbers of the definition within the file.  The list has the format
;   file-name
;   ------------
;   defun-1	line-number
; 
(defun (list-defuns	$listbuf $bname $fname $line
    (setq $listbuf "*defun-list*")
    (setq $bname (current-buffer-name))
    (setq $fname "")			; was (current-file-name))
    (temp-use-buffer $listbuf
	(if (! prefix-argument-provided) (erase-buffer))
	(end-of-file)
	(insert-string (if (length $fname) $fname $bname)
	    "\n--------------\n"
	)
    )
    (save-excursion $more
	(beginning-of-file)
	(while (! (error-occurred (re-search-forward "(defun[ \t\n]*(")))
	    (setq $more 1)
	    (while $more
	       (set-mark) (forward-word) (setq $fname (region-to-string))
	       (setq $line (current-line-number))
	       (temp-use-buffer $listbuf
		   (end-of-file)
		   (insert-string $fname)
		   (slide-to-column 25)
		   (insert-string " " $line "\n")
	       )
	       (exchange-dot-and-mark) (backward-character)
	       (forward-paren)
	       (setq $more (progn (re-search-forward "(\\|)")
				  (= (preceding-char) '(')
			   ))
	    )
	)
    )
    (use-typeout-window $listbuf
	(beginning-of-file)
	(setq @editor-object-name (concat
	    "defuns of buffer " @editor-client-buffer
	))
	(setq @editor-description (concat
	    "MLisp functions defined in " @editor-client-buffer
	))
    )
    (novalue)
))

;----------------------------------------------------------------------
; define syntax and abbrev tables
; 
(use-syntax-table "lisp"
    (modify-syntax-entry "()   (")
    (modify-syntax-entry ")(   )")
    (modify-syntax-entry """    |")
    (modify-syntax-entry """    """)
    (modify-syntax-entry "\\    \\")
    (modify-syntax-entry "w    -+!$%^&=_~:/?*<>")
    (modify-syntax-entry "  {  ;")
    (modify-syntax-entry "   } \^j")
    (set-comment-delimiters "; " "\n")	    ; forces comment.ml to load

)
(use-syntax-table "mlisp"
    (modify-syntax-entry "()   (")
    (modify-syntax-entry ")(   )")
    (modify-syntax-entry "\"    '")
    (modify-syntax-entry "\"    \"")
    (modify-syntax-entry "\\    \\")	    ; ")
    (modify-syntax-entry "w    -+!$%^&=_.'~:/?*|a-z@A-Z0-9<>#[]")
    (modify-syntax-entry "  {  ;")
    (modify-syntax-entry "   } \^j")
;   (set-comment-delimiters "; " "\n")	; we use the direct modifies above
					; for speed, instead of this, since
					; this was already done by the code
					; in the last block.
)

(defun (#elec-mlisp-keybind
    (local-rebind "#lisp-forward-sentence"   "forward-sentence"	    "\ea")
    (local-rebind "#lisp-backward-sentence"  "backward-sentence"    "\ee")
    (local-rebind "#fill-for-context"	     "fill-paragraph"	    "\ej")
    (local-bind-to-key "forward-paren"		    "\e)")
    (local-bind-to-key "backward-paren"		    "\e(")

    ; magic characters
    ; 
    (local-bind-to-key "#elec-mlisp-open-paren"	    "(")
    (local-bind-to-key "#elec-lisp-semi"	    ";")
    (local-bind-to-key "flash-close-paren"	    ")")

    ; special mlisp support functions
    ; 
    (local-bind-to-key "expand-mlisp-variable"	    "\^\" "\^Xv")
    (local-bind-to-key "execute-mlisp"		    "\^X\^L")   ;{5}
    (local-bind-to-key "execute-defun"		    "\e\^E")
))

(defun (#elec-lisp-keybind
    (local-rebind "indent-lisp-function"    "fill-paragraph")
    (local-rebind "forward-paren"	    "forward-sentence"	    "\e)")
    (local-rebind "backward-paren"	    "backward-sentence"	    "\e(")

    ; magic characters
    ; 
    (local-bind-to-key "#elec-lisp-semi"	    ";")
    (local-bind-to-key "flash-close-paren"	    ")")
    (local-bind-to-key "forward-paren"		    "\e)")
    (local-bind-to-key "backward-paren"		    "\e(")

    ; lisp-specific functions
    ;
    (local-bind-to-key "zap-defun"		    "\^X\^L")
))

(novalue)


; elec-lisp.ml ends here ----------------------------------------------------
