; altosIII.ml 		altosIII terminal support package
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;   function-key    returns key-sequence value of nth function key
;
;DESCRIPTION
; 
; This package, when loaded, sets up nice global bindings for the special
; keys on a VT100 terminal or lookalike.  It also provides an easy way to
; generate the values of the remaining (numbered) function keys for use in
; the remainder of the user's profile.
;
;-----------------------------------------------------------------------------

(defun (insert-space
    (insert-character ' ')
))

(#define-special-keys

    ; standard keys defined for all terminals
    (define-key "#key-up"	"\e[A"	"UpArrow")
    (define-key "#key-down"	"\e[B"	"DownArrow")
    (define-key "#key-right"    "\e[C"	"RightArrow")
    (define-key "#key-left"	"\e[D"	"LeftArrow")
    (define-key "#key-home"	"\e[f"	"Home")
    (define-key "#keypad-0"	"\eOp"	"Keypad-0")
    (define-key "#keypad-1"	"\eOq"	"Keypad-1")
    (define-key "#keypad-2"	"\eOr"	"Keypad-2")
    (define-key "#keypad-3"	"\eOs"	"Keypad-3")
    (define-key "#keypad-4"	"\eOt"	"Keypad-4")
    (define-key "#keypad-5"	"\eOu"	"Keypad-5")
    (define-key "#keypad-6"	"\eOv"	"Keypad-6")
    (define-key "#keypad-7"	"\eOw"	"Keypad-7")
    (define-key "#keypad-8"	"\eOx"	"Keypad-8")
    (define-key "#keypad-9"	"\eOy"	"Keypad-9")
    (define-key "#keypad-comma"	"\eOl"	"Keypad-Comma")
    (define-key "#keypad-minus"	"\eOm"	"Keypad-Minus")
    (define-key "#keypad-period" "\eOn" "Keypad-Period")
    (define-key "#key-F1"	"\e[224z" "F1")
    (define-key "#key-F2"	"\e[225z" "F2")

    ; nonstandard keys -- if you bind these in your profile you'll have
    ; to make sure they exist first
    (define-key "#key-delete"   "\e[P"	"Del Char" "delete-next-character")
    (define-key "#key-inschar"  "\e[@"	"Ins Char" "insert-space")
    (define-key "#key-insline"  "\e[L"	"Ins Line" "newline-and-backup")
    (define-key "#key-delline"  "\e[M"	"Del Line" "kill-current-line")
    (define-key "#key-prevscreen" "\e[T" "Prev Screen" "previous-page")
    (define-key "#key-nextscreen" "\e[S" "Next Screen" "next-page")
)

(declare-global &term-keypad-application-mode)

; #term-keypad-application-mode is a minor mode that is defined by each
; terminal-specific MLisp file.  It switches the terminal keypad between
; application mode, in which each keypad key sends an escape sequence, and
; keypad numeric mode, in which each key sends the number on its keytop.

(defun (#term-keypad-application-mode
    (#enter-minor-mode "&term-keypad-application-mode"
	(progn
	       (send-string-to-terminal "/e>")
	       (message-for 0 "Terminal keypad is now off.")
	)
	(progn 
	       (send-string-to-terminal "/e=")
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
; altosIII.ml ends here -----------------------------------------------------

