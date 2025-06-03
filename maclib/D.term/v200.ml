;--------------------------------------------------------------------
;
;		Copyright (c) 1988 UniPress Software, Inc.
; v200.ml		Terminal specific package for Visual 200
; v55.ml		and Visual 55
;

(#define-special-keys 
    (define-key "#keypad-1" "\e?q" "KEYPAD 1" "backward-word")
    (define-key "#keypad-2" "\e?r" "KEYPAD 2" "next-line")
    (define-key "#keypad-3" "\e?s" "KEYPAD 3" "forward-word")
    (define-key "#keypad-4" "\e?t" "KEYPAD 4" "backward-character")
    (define-key "#keypad-5" "\e?u" "KEYPAD 5" "argument-prefix")
    (define-key "#keypad-6" "\e?v" "KEYPAD 6" "forward-character")
    (define-key "#keypad-7" "\e?w" "KEYPAD 7" "previous-page")
    (define-key "#keypad-8" "\e?x" "KEYPAD 8" "previous-line")
    (define-key "#keypad-9" "\e?y" "KEYPAD 9" "next-page")
)

(declare-global &term-keypad-application-mode)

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

; v200.ml ends here ---------------------------------------------------------
