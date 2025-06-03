; Functions.ml	Support functions for the Gnu emulation
; (see Gnu.ml)
; 
; Gnu Functions that are not mapped directly into Unipress Emacs.
; 

;
; First, some error messages for things not implemented
;

; Registers really won't be that hard to implment, but I haven't the time
; now ...
(setq-default &NoRegistersError "Register operations not currently supported")
; These are a hopeful for Emacs 2.2.
(setq-default &NoHorizWindowsError "Horizontal windows not supported (yet)")
; This is for some of the harder transposition stuff
(setq-default &TransposeBuffer "*TransBuf*")


(defun (repeat-complex-command
    (pass-mlisp-args 1 -1 (provide-prefix-argument (eval-mlisp)))))
(defun (eval-last-sexp
    (pass-mlisp-args 1 -1 (provide-prefix-argument (eval-mlisp)))))

(defun (view-lossage ; display last 100 input keystrokes -- see last-keys-struck
    (pass-mlisp-args 1 -1 (last-keys-struck))))

(defun (describe-key-briefly ;  list only the function name -- see describe-key
    (pass-mlisp-args 1 -1 (describe-key))))

(defun (describe-distribution ; display on how to obtain the lastest emacs
    (use-typeout-window
	(insert-string (concat
			   "To get the latest distribution of UniPress Emacs,\n"
			   "contact our business office at 201-985-8000\n"
    )))
))

(defun (describe-copying ; display copy policy
    (use-typeout-window
	(insert-string
	    (concat
		"Copying UniPress Emacs is governed by your agreement\n"
		"with UniPress Software -- please contact your local\n"
		"systems administrator for details.\n"
	))
	(setq needs-checkpointing 0)
	(setq buffer-is-modified 0)
	(beginning-of-file)
    )
))

(defun (help-for-help ; similiar to #help-list-choices
    (use-typeout-window "*HelpHelp*"
	(erase-buffer)
	(insert-string
	    (concat
		"You have typed \"" (where-is-bound "point-help") "\""
		", the help character.\n"
		"You are at top level.    Type a key (q to quit):\n"
		"   a	list all functions or variables Apropos a keyword\n"
		"   b	describe current Buffer\n"
		"   c	describe function bound to Character(s)\n"
		"   d	Describe a function\n"
		"   i	run Info program to learn Emacs features\n"
		"   k	display Key bindings, i.e. all the command characters\n"
		"   l	display Last keystrokes typed\n"
		"   m	describe current major Mode\n"
		"   n	visit a file of emacs News\n"
		"   r	describe current Recursive edit\n"
		"   t	edit Emacs Tutorial file to learn how to use Emacs\n"
		"   v	describe meaning of a Variable\n"
		"   w	Whereis (i.e., to what keys is) a function bound\n"
		"   z	pause emacs\n"
		"   !	spawn subshell to run Unix commands\n"
	    )
	)
	(setq needs-checkpointing 0)
	(setq buffer-is-modified 0)
	(beginning-of-file)
    )
))

(defun (recenter $place $winlen %newplace  ; ^L - redraw current line
    (setq %place (dot-is-visible))	   ; in center of window
    (setq %winlen (window-height))
    (setq %newplace (/ %winlen 2))
    (setq %newplace (- %newplace %place))
    (provide-prefix-argument %newplace (scroll-one-line-down))
))

; define mode-specific abbrev (arg is how many words before
				  ; point are the expansion) -- define-local-abbrev?
(defun (add-mode-abbrev
    (provide-prefix-argument 1 -1 (define-local-abbrev))
))

(defun (list-directory ; help! how to do a directory?
    (setq $output (expand-file-name *))
))

(defun (inverse-add-mode-abbrev ; define word before point as abbrev. w/ arg Nth word before
    (pass-mlisp-args 1 -1 (abbrev-word-in-buffer))   ; see abbrev-word-in-buffer
))

(defun (indent-rigidly	; indent all lines in the region sideways by arg columns
    (pass-mlisp-args (indent-region))
))

(defun (set-goal-column ; set the current column as a goal for ^N ^P
    (pass-mlisp-args (setq track-eol-on-^N-^P 0))
))

(defun (delete-blank-lines  ; delete surrounding blank lines
))

(defun (mark-page $sd ; mark window ...
    (setq $sd (dot))
    (beginning-of-window)
    (set-mark)
    (end-of-window)
    (mouse-mark-region)
    (goto-marker $sd)
))

(defun (transpose-lines
    (beginning-of-line)
    (set-mark)
    (end-of-line)
    (temp-use-buffer &TransposeBuffer
	(erase-buffer))
    (delete-region-to-buffer &TransposeBuffer) ; 1
    (previous-line)       ; 2
    (beginning-of-line)
    (yank-buffer &TransposeBuffer)
    (newline)
    (end-of-line)
    (delete-next-character)
))

(defun (set-selective-display ; set display-collapse-column
    (if prefix-argument-provided
	(setq display-collapse-column prefix-argument)
	(setq display-collapse-column (current-column))
    )
))

(defun (inverse-add-global-abbrev ; define last ARG words as an abbrev
    (pass-mlisp-args 1 -1 (abbrev-word-in-buffer))
))

; set the fill-prefix to the current line up to point.
; Filling expects lines to start with the fill prefix,
; and reinserts the fill prefix in each resulting line.
(defun (set-fill-prefix %new-fill-prefix $save-dot
    (if (! (is-bound &fill-prefix))
	(progn
	    (declare-buffer-specific &fill-prefix)
	    (setq &fill-prefix ""))
    )
    (setq $save-dot (dot))
    (if prefix-argument-provided
	(setq %new-fill-prefix prefix-argument)
	(setq %new-fill-prefix (get-tty-string ": set-fill-prefix to :")))
    (set-mark)
    (beginning-of-file)
    (narrow-region)
    (re-replace-string (concat "^" &fill-prefix) %new-fill-prefix)
    (goto-character (+ $save-dot 0))
    (widen-region)
))

(defun (find-file-other-window $path $new-file
    (if (interactive)
	(setq $path (file-directory-name (current-file-name))))
    (if (& (< (window-height) split-height-threshold) ; not a split window
	    (! (length (current-file-name)))) ; & not in buffer without file?
	(next-window))
    (if (interactive)
	(progn
	    (push-back-string $path)
	    (setq $new-file (get-tty-file ": find-file-other-window "))
	    (setq &last-visited-buffer (current-buffer-name))
	    (next-window)
	    (visit-file $new-file))
	(progn
	    (setq &last-visited-buffer (current-buffer-name))
	    (next-window)
	    (visit-file (arg 1))))
    (novalue)
))

(defun (find-tag-other-window
    (next-window)
    (if (error-occurred
	    (pass-mlisp-args 1 -1 (goto-tag)))
	(previous-window))
))

(defun (dired-other-window $TheDir
    (setq $TheDir
	(if (interactive)
	    (get-tty-file
		(concat ": dired-other-window (on directory) ["
		    (working-directory) "] "))
	    (arg 1))
    )
    (next-window)
    (if (error-occurred
	    (dired $TheDir))
	(previous-window))
))

(defun (mail-other-window
    (next-window)
    (if (error-occurred
	    (mail))
	(previous-window))
))

(defun (scroll-left $NVal $By
    (if prefix-argument-provided
	(setq $By prefix-argument)
	(setq $By 1)
    )
    (if (! (is-bound &local-shift))
	(declare-buffer-specific &local-shift))
    (setq $NVal (+ &local-shift $By))
    (if (<= 0 $NVal)
	(progn 
	    (set-left-offset $NVal)
	    (setq &local-shift $NVal))
	(error-message
	    "No further left!"))
))

(defun (what-cursor-position $mssg
    (setq $mssg (concat
		    "Dot: File: " (dot) ", character "
		    (+ (dot) 0) ", line number "
		    (current-line-number)))
    (message $mssg)
    (novalue)
))

(defun (scroll-right $NVal $By
    (if prefix-argument-provided
	(setq $By prefix-argument)
	(setq $By 1))
    (if (! (is-bound &local-shift))
	(declare-buffer-specific &local-shift))
    (setq $NVal (- &local-shift $By))
    (if (<= 0 $NVal)
	(progn 
	    (set-left-offset $NVal)
	    (setq &local-shift $NVal))
	(error-message
	    "No further left!"))
))

(defun (append-to-buffer $buffername $savedot
    (if (interactive)
	(setq $buffername (get-tty-string ": append-to-buffer :"))
	(setq $buffername (arg 1)))
    (temp-use-buffer "*appbuf*" (erase-buffer))
    (copy-region-to-buffer "*appbuf*")
    (temp-use-buffer $buffername
	(setq $savedot (dot))
	(end-of-file)
	(yank-buffer "*appbuf*")
	(goto-character $savedot)
    )
))

(defun (set-fill-column
    (if prefix-argument-provided
	(setq right-margin (+ (dot) 0))
	(setq right-margin prefix-argument))
))

; Here, we start kludging up registers ...
; Shame. I can't really figure out why Gnu
; has this concept of registers....

;insert-register -- register is a one character var. usu. puts point before and
;			mark after inserted text 
;(defun (insert-register
;    (if (interactive)
;	(error-message
;	    "Sorry. This command cannot be used interactively"))
;    (if (! (is-bound &GlobalRegisterVector))
;	(declare-global &GlobalRegisterVector))
;))

(defun (insert-register
    (error-message &NoRegistersError)
))

(defun (register-to-dot
;   (goto-marker (array &GlobalRegisterVector (arg 1)))
    (error-message &NoRegistersError)
)) 


(defun (test
  10-20  (insert-string prefix-argument)
))

(defun (narrow-to-page $sd $np
    (if prefix-argument-provided
	(progn
	    (setq $np prefix-argument)
	    (if (< 0 $np)
		(prefix-argument-loop 
		    (next-page)))
 	    (if (> 0 $np)
		(progn 
		    ; prefix-argument-loop will not handle
		    ; negative arguments
		    (while (> 0 $np)
			(++ $np)
			(previous-page)))
	    )
	)
    )
    (setq $sd (dot))
    (beginning-of-window)
    (set-mark)
    (end-of-window)
    (narrow-region)
    (goto-character $sd)
))

; For real rectangle region manipulation, see $mac/rectangle.ml
(defun (copy-rectangle-to-register ; copy rectangular region to register
    (error-message &NoRegistersError)
))

(defun (copy-to-register ; copy region to register
    (error-message &NoRegistersError)
))

(defun (shrink-window-horizontally ; make current window ARG columns narrower
    (error-message &NoHorizWindowsError)
))

(defun (enlarge-window-horizontally ;  make current window ARG columns wider
    (error-message &NoHorizWindowsError)
))


; what is a sexp? - a paren balanced expression
(defun (mark-sexp
    (forward-paren)
    (set-mark)
    (backward-paren)
))

(defun (backward-sexp
    (pass-mlisp-args 1 -1 (backward-paren))
))

;
; 
(defun (down-list
    (pass-mlisp-args 1 -1 (forward-paren))
))

(defun (end-of-defun
    (mark-paragraph)
    (forward-paren)
))

(defun (forward-sexp
    (prefix-argument-loop (forward-paren))
))

(defun (kill-sexp ; if in a sexp, kills it - otherwise kills previous
    (backward-paren)
    (set-mark)
    (forward-paren)
    (delete-to-killbuffer)
))

(defun (forward-list
    (prefix-argument-loop (forward-paren))
))

(defun (split-line $curdot
    (setq $curdot (current-column))
    (newline)
    (slide-to-column $curdot)
))

(defun (backward-list
    (prefix-argument-loop (backward-paren))
))

(defun (transpose-sexps
    (temp-use-buffer &TransposeBuffer
	(erase-buffer))
    (backward-paren)
    (beginning-of-line)
    (set-mark)
    (forward-paren)
    (end-of-line)
    (delete-region-to-buffer &TransposeBuffer)
    (delete-previous-character)
    (backward-paren)
    (beginning-of-line) ; 1
    (yank-buffer &TransposeBuffer) ; 2
    (newline)
))

(defun (backward-up-list
    (backward-paren)
))

(defun (spell-word
    (error-message "spell-word not implemented yet")
))

(defun (abbrev-prefix-mark
    (set-mark)
))

(defun (tags-loop-continue ; continue last tags-search or tags-query-replace
    (error-message "tags-loop-continue not implemented yet")
))

(defun (delete-indentation ; join this line to the previous and fixup
			   ; whitespace
    (previous-line)
    (end-of-line) 
    (delete-next-character)
    (delete-white-space)
    (insert-character ' ')
    (novalue)
))

(defun (move-to-window-line $lno
    (beginning-of-window)
    (if prefix-argument-provided
	(setq $lno prefix-argument)
	(setq $lno (arg 1 ": move-to-window-line :")))
    (while (< 0 $lno)
	(-- $lno)
	(next-line))
    (novalue)
))

; delete up to but not including the ARG'th ocurrance of char
(defun (zap-to-char $nchar $char $schar $bm $em
    (if prefix-argument-provided
	(setq $nchar prefix-argument)
	(setq $nchar 1))
    (setq $bm (dot))
    (setq $char (get-tty-character))
    (setq $schar (char-to-string $char))
    (while (< 0 $nchar)
	(-- $nchar)
	(search-forward $schar))
    (backward-character)
    (set-mark)
    (goto-character $bm)
    (delete-to-killbuffer)
))
    
(defun (shell-command-on-region
    (copy-region-to-buffer "*SREx*")
    (temp-use-buffer "*SREx*"
	(write-named-file "/tmp/xyzX")
	(execute-shell-command
	    "chmod +x /tmp/xyzX; $SHELL < /tmp/xyzX"
	    "*SRExO*")
    )
    (switch-to-buffer "*SRExO*")
    (novalue)
))
(novalue)
