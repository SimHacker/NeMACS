; masscomp.ml 		masscomp bitmap terminal package
;
;		Copyright (c) 1989 UniPress Software, Inc.
;
;DESCRIPTION
; 
; This package, when loaded, sets up nice global bindings and defines
; keytop label abbrevs for the special keys on a masscomp bitmap terminal.
;
;-----------------------------------------------------------------------------

(setq use-ins/del-line/char 0)	    ; get around bug in ins. line padding
(setq use-meta-bit 1)

; Named motion and editing keys
(bind-to-key "delete-previous-character"	"\^h")	; BACKSPACE

; special keys common.ml dosen't know about.
(declare-global #key-pause #key-adv-wind #key-adv-line)

(#define-special-keys 
    (define-key "#key-remove"	"\eOI" "DELETE"	     "delete-next-character")
    (define-key "#key-left"	"\eOD" "LEFT ARROW"  "backward-character")
    (define-key "#key-up"	"\eOA" "UP ARROW"    "previous-line")
    (define-key "#key-down"	"\eOB" "DOWN ARROW"  "next-line")
    (define-key "#key-right"	"\eOC" "RIGHT ARROW" "forward-character")

    ; set up standard keypad bindings
    (define-key "#keypad-7" "\eO7" "KEYPAD 7" "previous-page")
    (define-key "#keypad-8" "\eO8" "KEYPAD 8" "previous-line")
    (define-key "#keypad-9" "\eO9" "KEYPAD 6" "next-page")
    (define-key "#keypad-4" "\eO4" "KEYPAD 4" "backward-character")
    (define-key "#keypad-5" "\eO5" "KEYPAD 5" "argument-prefix")
    (define-key "#keypad-6" "\eO6" "KEYPAD 6" "forward-character")
    (define-key "#keypad-1" "\eO1" "KEYPAD 1" "backward-word")
    (define-key "#keypad-2" "\eO2" "KEYPAD 2" "next-line")
    (define-key "#keypad-3" "\eO3" "KEYPAD 3" "forward-word")
    (define-key "#keypad-0" "\eO0" "KEYPAD 0" "expand-mlisp-word")
    (define-key "#keypad-period" "\eO." "KEYPAD PERIOD" "nothing")
    (define-key "#keypad-minus" "\eO-" "KEYPAD MINUS" "nothing")
    (define-key "#keypad-comma" "\eO," "KEYPAD COMMA" "nothing")
    (define-key "#keypad-enter" "\eOM" "KEYPAD ENTER" "newline")

    ; Bind functions that make sense to the labeled special keys
    (define-key "#key-pause"	"\eOP" "PAUSE"	    "pause-emacs")
    (define-key "#key-adv-wind" "\eOY" "ADV WIND"   "next-window")
    (define-key "#key-adv-line" "\eOX" "ADV LINE"   "next-line")
    (define-key "#key-help"	"\eOH" "HELP"	    "help")
    (define-key "#key-do"	"\eON" "EXEC"	    "execute-shell-command")
)

(declare-global &term-keypad-application-mode)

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

; masscomp.ml ends here -----------------------------------------------------
