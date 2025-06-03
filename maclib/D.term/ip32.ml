; ip32.ml		Interpro32 color workstation
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package
;     - sets up generic color support by loading color.ml
;     -	sets up the list of available fonts, and autoloads things from font.ml
;     - sets up the mouse by loading mouse.ml
;     - defines the InterPro menu primitive
;     -	sets up global bindings and keytop labels for the special keys
;
;-----------------------------------------------------------------------------

; generic color support
(load "color.ml")

; generic font support -- see font.ml
(setq-default font-dir "/usr/lib/fonts/fixedwidthfonts/")
; allow '.' to be part of font file name
(use-syntax-table "font-name"
    (modify-syntax-entry "w    .")
)

; generic mouse support
(load "mouse.ml")

(setq-default font-dir "/usr/ip32/resrc/rfont/")
(setq use-meta-bit 1)
(setq use-async-processes 0)	; until async processes are fixed...
(load "backdel")

; Special key bindings for Interpro32
; 
(bind-to-key "step-foreground-color"		"\e|f")	    ; right-pad c13
(bind-to-key "step-background-color"		"\e|h")	    ; right-pad c14
(bind-to-key "step-highlight-foreground-color"	"\e|j")	    ; right-pad c15
(bind-to-key "step-highlight-background-color"	"\e|l")	    ; right-pad c16

; set default color scheme
(if (< max-color 31)
    ; if not all bitplanes are available
    (progn
	(setq foreground-color		    1)
	(setq background-color		    14)
	(setq highlight-foreground-color    2)
	(setq highlight-background-color    13)
    )
    ; if all bitplanes are available.  Assumes default vlt.
    (progn
	(setq foreground-color		    29)	    ; bright yellow
	(setq background-color		    21)	    ; chalkboard green
	(setq highlight-foreground-color    3)	    ; red
	(setq highlight-background-color    23)	    ; light gray
    )
)

(if (is-bound ip32-menu-selection-number)
    (progn
	(defun (system-menu   $i $arg $title
	    (setq $title (arg 1))
	    (temp-use-buffer "*menu*"
		(erase-buffer)
		(insert-string "(ip32-menu mouse-x mouse-y \""
				     $title "\"\n")
	    )
	    (setq $i 2)
	    (while (< $i (nargs))
		(setq $arg (arg $i))
		(temp-use-buffer "*menu*"
		    (end-of-file)
		    (insert-string "\"" $arg "\"\n")
		)
		(+= $i 2)
	    )
	    (temp-use-buffer "*menu*"
		(end-of-file)
		(insert-string ")\n")
		(setq menu-selection-string (execute-mlisp-buffer))
	    )
	    (setq menu-selection-number ip32-menu-selection-number)
	    (arg (+ (* 2 ip32-menu-selection-number) 1))
	))
	(autoload "menu" "menu.ml")
	(setq-default mouse-button-number 3)
;	(mouse-to-dot)
    )
)

(declare-global
    #key-pause #key-line #key-membrane-prev #key-membrane-next
)

(bind-to-key  "delete-previous-character"	"\^h")

(#define-special-keys 
    (define-key "#key-remove" "\eOI" "DELETE" "delete-next-character")
    (define-key "#key-up" "\e\^E" "UP ARROW" "previous-line")
    (define-key "#key-down" "\e\^C" "DOWN ARROW" "next-line")
    (define-key "#key-right" "\e\^D" "RIGHT ARROW" "forward-character")
		
    ; set up standard keypad bindings
    (define-key "#keypad-7" "\e7" "KEYPAD 7" "previous-page")
    (define-key "#keypad-8" "\e8" "KEYPAD 8" "previous-line")
    (define-key "#keypad-9" "\e9" "KEYPAD 9" "next-page")
    (define-key "#keypad-4" "\e4" "KEYPAD 4" "backward-character")
    (define-key "#keypad-5" "\e5" "KEYPAD 5" "argument-prefix")
    (define-key "#keypad-6" "\e6" "KEYPAD 6" "forward-character")
    (define-key "#keypad-1" "\e1" "KEYPAD 1" "backward-word")
    (define-key "#keypad-2" "\e2" "KEYPAD 2" "next-line")
    (define-key "#keypad-3" "\e3" "KEYPAD 3" "forward-word")
    (define-key "#keypad-0" "\eO0" "KEYPAD 0" "expand-mlisp-word")
    (define-key "#keypad-period" "\eO." "KEYPAD ." "nothing")
    (define-key "#keypad-minus" "\eO-" "KEYPAD -" "nothing")
    (define-key "#keypad-comma" "\eO," "KEYPAD +" "nothing")
    (define-key "#keypad-enter" "\eOM" "KEYPAD ENTER" "newline")
    
    (define-key "#key-membrane-prev" "\e|\^B" "previous-page" "MEMBRANE PREV")
    (define-key "#key-membrane-next" "\e|\^C" "next-page" "MEMBRANE NEXT")


    ; Bind functions that make sense to the labeled special keys
    (define-key "#key-pause" "\eOP" "PAUSE" "pause-emacs")
    (define-key "#key-next" "\eOY" "NEXT WIN" "next-window")
    (define-key "#key-line" "\eOX" "NEXT LINE" "next-line")
    (define-key "#key-help" "\e|\^G" "HELP" "help")
    (define-key "#key-select" "\eON" "SHELL" "execute-shell-command")
    (declare-global &term-keypad-application-mode)
)

; #term-keypad-application-mode is a minor mode that is defined by each
; terminal-specific MLisp file.  It switches the terminal keypad between
; application mode, in which each keypad key sends an escape sequence, and
; keypad numeric mode, in which each key sends the number on its keytop.
; 
; NOTE: Is this *really* true?
; 
(defun (#term-keypad-application-mode
    (#enter-minor-mode "&term-keypad-application-mode"
	(progn 
	       (send-string-to-terminal ">")
	       (message-for 0 "Terminal keypad is now off.")
	)
	(progn 
	       (send-string-to-terminal "=")
	       (message-for 0 "Terminal keypad is now on.")
	)
    )
))

(defun (#terminal-reset-hook
    (#term-keypad-application-mode 0)
))

(defun (#terminal-setup-hook
    (#term-keypad-application-mode 1)
))

(novalue)

