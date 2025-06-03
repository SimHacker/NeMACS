; samplepro.ml		Sample Emacs profile
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; You can use this as a guide for writing your own Emacs profile to
; customize Emacs to your taste.  Copy this file into your directory,
; naming it ${HOME}/.emacs_pro, and make the changes you want...
;
; required-files: backdel.ml xonxoff.ml 

(setq-default &V2 (is-bound xon/xoff-flow-control))
(if (! &V2)
    (progn
	(defun (full-emacs-version (emacs-version)))
    )
)
(setq-default xon/xoff-flow-control 0)

(if &V2
    (progn
	(bind-to-key "push-mark"		"\000")
	(setq use-memory-file			0)
	(setq ignore-hangup			0)
	(setq display-file-percentage		1)
	(setq show-filename-in-mode-line	0)
    )
)


; uncomment the following to get incremental search from isearch.ml
; 
(bind-to-key "re-isearch-forward"	    "\^S")	; C-S
(bind-to-key "re-isearch-backward"	    "\^R")	; C-R
(bind-to-key "isearch-forward"		    "\e\^S")	; C-M-S
; Note that ESC-^R is already taken, but ESC-^S-^R does isearch-backward.

; uncomment to get raw re-search
;(bind-to-key "re-search-forward"		"\^s")
;(bind-to-key "re-search-reverse"		"\^r")

(bind-to-key "pop-to-buffer"			"\^Xo")
(bind-to-key "delete-previous-word"		"\e\177" "\e\^H")
(bind-to-key "idelete-buffer"			"\^Xk")
(bind-to-key "return-to-shell"			"\e\^C")
(bind-to-key "exit-emacs-immediately"		"\^X\^C")
(bind-to-key "expand-mlisp-variable"		"\^Xv")
(bind-to-key "expand-mlisp-word"		"\^Xc")
(bind-to-key "widen-region"			"\^Xw")


; Set up special bindings if we're on the IBM-PC/AT Crosstalk
; vt100 emulator.  The "backarrow" key sends backspace, so
; change the bindings involving DEL to use backspace instead.
;
(if (| (= (getenv "TERM") "vt100-x")	; xtalk
       (= (getenv "TERM") "vt100-i")	; 32 line Interpro32 tty emulator
       (= (getenv "TERM") "tws")	; NBI U! workstation
       (= (getenv "TERM") "ansi")	; xenix 286 console
    )
    (error-occurred (load "backdel.ml"))
)

(if xon/xoff-flow-control
    (if 0
	;Use these if the network is typing spurious ^S and ^Q at Emacs.
	(progn    
	    (bind-to-key (global-binding-of-key "\^S")	    "\es")
	    (bind-to-key (global-binding-of-key "\^Q")	    "\eq")
	    (bind-to-key (global-binding-of-key "\^X\^S")   "\^Xs")
	    (remove-binding "\^S")
	    (remove-binding "\^Q")
	)
	; Use this if you can't type ^S or ^Q.
	(progn
	     (map-input-character '\^\' '\^s')
	     (map-input-character '\^`' '\^q')
	)
    )
)

(setq talk-answer-automatically		0)
(setq ask-about-buffer-names		1)
(setq backup-before-writing		1)
(setq backup-by-copying-when-linked	1)
(setq unlink-checkpoint-files		1)
(setq ctlchar-with-^			1)
(setq files-should-end-with-newline	-1)
(setq help-on-command-completion-error	0)
(setq mark-insertions			1)
(setq quick-redisplay			1)
(setq silently-kill-processes		1)

; MLisp style variables
(setq-default lisp-hanging-indent	0)
(setq-default lisp-funcname-with-defun  1)
(setq-default lisp-double-defun-paren	1)

(setq-default expert-user		1)
(setq-default fixed-tab-width		4)
(setq-default wrap-long-lines		1)
;(setq-default mode-line-format	    "%S%[Buffer: %b%* %L %M (%m) %f %p%] ")
(setq-default case-fold-search		0)
(setq-default dired-visit-recursively	0)

(error-occurred (delete-buffer "main")) ; force main to be recreated so the
					; variable settings above will take
					; effect
(setq-default elec-c-indent-style 	1)	; kernel style

;(setq-default interactive-shell-prompt-re
;    (concat "^" (system-name) " [0-9]*[%$] "))

(autoload "forth-mode"			"forth.ml")
(autoload "forth"			"forth.ml")

; install actions to be executed when files are created
;
(auto-major-mode "forth-mode"	    "*.f")

;(auto-minor-mode "auto-fill-mode" "*")

(for-each-minibuffer-keymap
    (local-bind-to-key (global-binding-of-key "\e") "\e")
)

;----------------------------------------------------------------------
; cmacs customizations
;----------------------------------------------------------------------

(defun (elec-c-mode-hook
    (setq-default preserve-comment-style    0)
    (setq-default &lone-comment-begin	    0) 
    (setq-default &lone-comment-end	    0)
    (setq-default &use-prefix-string	    1)
))

;----------------------------------------------------------------------
; special shell window handling
;----------------------------------------------------------------------

(defun (#shell-hook
    (setq process-buffer-size 100000)
    (setq process-history-limit 200)	; keep last 200 shell commands
    (setq process-tty-editing-chars 1)	; enable bsd-tty-driver editing chars
    (setq shell-cd-follows 0)		; cd in shell won''t drag emacs along
))


;----------------------------------------------------------------------
; Miscellaneous cruft 
;----------------------------------------------------------------------

(defun (idelete-buffer	$idb
	(setq $idb (arg 1 ": delete-buffer "))
	(delete-buffer (if (length $idb) $idb (current-buffer-name)))
))

; reads a command keystroke, kills from dot to wherever that command leaves
; dot, something like vi 'd' command
(defun (kill-to-pos
	(push-mark)
	(pass-prefix-argument
	    (funcall
		(binding-of-key (get-tty-keys ""))))
	(delete-to-killbuffer)
	(pop-mark)
))

; act like the +/ command line switch
; 
(defun (+/	$fn $re
    (setq $fn (if (interactive)
		    (get-tty-file ": +/ (file) ")
		    (expand-file-name (arg 1))))
    (setq $re (arg 2 (concat ": +/ (file) " $fn " (at RE) ")))
    (visit-file $fn)
    (re-search-forward $re)
))

;----------------------------------------------------------------------
; window-related functions
;----------------------------------------------------------------------

; window commands that don't gratuitously move text
; Bind these to the keys that had had the "normal" window functions on them,
; or to the given keys if none had those bindings.
; 
(global-rebind "split-window-nicely"	    "split-current-window"  "\^X2")
(global-rebind "delete-window-nicely"	    "delete-window"	    "\^Xd")
(global-rebind "delete-other-windows-nicely" "delete-other-windows"  "\^X1")

(bind-to-key "split-to-buffer"		"\^Xs")

