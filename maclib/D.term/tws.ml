;-----------------------------------------------------------------------------
;
;		Copyright (c) 1988 UniPress Software, Inc.
; tws.ml 		NBI U! Workstation Virtual Terminal
;			vt100/Ansi X3.64 based
;
;DESCRIPTION
;   This package, when loaded, sets up nice global bindings for the special
;keys.  It also provides several special keys.
;
;HISTORY
;  {5}  28-Jul-89  Joe Miklojcik at Unipress
;	Changed to use #define-special-keys.  Removed function-key.
;  {4}	26-Apr-85  David Medinets (dm) at unipress
;	I added the abbrevs for the special function keys.
;
;  {3}	22-Nov-84  Mike Gallaher at unipress
;	Added standard keypad and labeled key definitions.
;  {2}	07-Aug-84  Eric S. Raymond
;	Fixed a documentation bug.
;  {1}	12-Jul-84  Eric S. Raymond and Dave Langdon at Rabbit Software
;	Created.
;-----------------------------------------------------------------------------

; declare keys common.ml dosen't know about
(declare-global
    #key-delete-char #key-enter
)

; Named motion and editing keys
(bind-to-key "delete-previous-character" "\^h")

(#define-special-keys 
    (define-key "#key-delete" "\e[P" "DELETE" "delete-next-character")
    (define-key "#key-left" "\e[D" "LEFT ARROW" "backward-character")
    (define-key "#key-up" "\e[A" "UP ARROW" "previous-line")
    (define-key "#key-down" "\e[B" "DOWN ARROW" "next-line")
    (define-key "#key-right" "\e[C" "RIGHT ARROW" "forward-character")

    ; keypad keys
    (define-key "#keypad-7" "\eOw" "KEYPAD 7" "previous-page")
    (define-key "#keypad-8" "\eOx" "KEYPAD 8" "previous-line")
    (define-key "#keypad-9" "\eOy" "KEYPAD 9" "next-page")
    (define-key "#keypad-4" "\eOt" "KEYPAD 4" "backward-character")
    (define-key "#keypad-5" "\eOu" "KEYPAD 5" "argument-prefix")
    (define-key "#keypad-6" "\eOv" "KEYPAD 6" "forward-character")
    (define-key "#keypad-1" "\eOq" "KEYPAD 1" "backward-word")
    (define-key "#keypad-2" "\eOr" "KEYPAD 2" "next-line")
    (define-key "#keypad-3" "\eOs" "KEYPAD 3" "forward-word")
    (define-key "#keypad-0" "\eOp" "KEYPAD 0" "expand-mlisp-word")
    (define-key "#keypad-period" "\eOn" "KEYPAD PERIOD" "nothing")
    (define-key "#keypad-minus" "\eOm" "KEYPAD MINUS" "nothing")
    (define-key "#keypad-comma" "\eOl" "KEYPAD COMMA" "nothing")

    ; Bind functions that make sense to the labeled special keys
    (define-key "#key-insert" "\e[L" "INSERT" "newline-and-backup")
  (define-key "#key-delete-char" "\e[P" "DELETE CHAR" "delete-next-character")
    (define-key "#key-delete" "\e[M" "DELETE LINE" "kill-to-end-of-line")
    (define-key "#key-prev" "\e[T" "PREV PAGE" "previous-page")
    (define-key "#key-next" "\e[S" "NEXT PAGE" "next-page")
    (define-key "#key-home" "\e[f" "HOME" "beginning-of-window")
    (define-key "#key-enter" "\eOM" "ENTER" "newline")

    ; function keys
    (define-key "#key-f0" "OO" "FUNCTION 0")
    (define-key "#key-f1" "OP" "FUNCTION 1")
    (define-key "#key-f2" "OQ" "FUNCTION 2")
    (define-key "#key-f3" "OR" "FUNCTION 3")
    (define-key "#key-f4" "OS" "FUNCTION 4")
    (define-key "#key-f5" "OT" "FUNCTION 5")
    (define-key "#key-f6" "OU" "FUNCTION 6")
    (define-key "#key-f7" "OV" "FUNCTION 7")
    (define-key "#key-f8" "OW" "FUNCTION 8")
    (define-key "#key-f9" "OX" "FUNCTION 9")
    (define-key "#key-f10" "OY" "FUNCTION 10")
    (define-key "#key-f11" "OZ" "FUNCTION 11")
    (define-key "#key-f12" "O[" "FUNCTION 12")
    (define-key "#key-f13" "O\" "FUNCTION 13")
    (define-key "#key-f14" "O]" "FUNCTION 14")
    (define-key "#key-f15" "O^" "FUNCTION 15")
    (define-key "#key-f16" "O_" "FUNCTION 16")
    (define-key "#key-f17" "O`" "FUNCTION 17")
    (define-key "#key-f18" "Oa" "FUNCTION 18")
    (define-key "#key-f19" "Ob" "FUNCTION 19")
    (define-key "#key-f20" "Oc" "FUNCTION 20")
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

; tws.ml ends here -----------------------------------------------------
