; auto-arg.ml	convenient way to enter prefix arguments
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package implements auto-arg-mode, a minor mode that allows you to
; give prefix arguments to functions without having to first type ^U.  All
; digit characters are remembered as a potential prefix argument, but are
; all inserted as text if the next non-digit character is self-inserting.
; Otherwise, that character is a command, and the accumulated number is
; given to it as a prefix argument.
;
;DESCRIPTION
;
; auto-arg-mode allows you to quickly enter prefix arguments simply by
; typing the numbers, without having to type ^U (argument-prefix) first.
; To enable auto-arg-mode, invoke the command auto-arg-mode.  To disable
; it, invoke auto-arg-mode again.  auto-arg-mode is initially disabled by
; default.  auto-arg-mode is buffer-specific: you have to enable it within
; each buffer in which you want to use it.
;
; While auto-arg-mode is enabled, each digit you type is tacked onto the
; end of the accumulated number, which is displayed in the minibuffer.
; When you next type a non-digit character, one of two things happens
; depending on what that character is:
;
;    -	If the non-digit character is a command character (e.g., ^B for
;	backward-character), that command is executed with a prefix
;	argument given by the accumulated digits.
; 
;    -	If that character is self-inserting, the digits you typed are just
; 	inserted into the buffer, followed by the non-digit character; the
; 	digits are not used as a prefix argument.
;
; Thus you can type some digits followed by a command to give that command
; a prefix argument, or you can type some digits followed by, say, a SPACE
; to insert those digits into the buffer (followed by a SPACE).
;
;BUGS
; Turning on auto-arg-mode within certain major modes will force characters
; to self-insert even if they were already locally bound to something else.
; For example, in elec-mlisp-mode, '(' is bound to #elec-mlisp-open-paren,
; but turning on auto-arg-mode will make it self-inserting instead,
; because '(' is bound to self-insert in the global map.  The "remedy" is
; to re-invoke the major mode after enabling auto-arg-mode.  If only
; local-rebind did not stomp on already-made local bindings...  This will
; have to wait for a smarter rebind facility.
;
; HISTORY
;   26-Feb-86 Mike Gallaher (mg) at Unipress Software
;	implemented as a minor mode with toggle, use rebinds to do the
;	bindings, conventionalize variable/function names.  '-' now inserts
;	itself the same way digits do.  The "stomp-on-local-bindings" bug
;	still remains, sigh.
;   26-Aug-84 mcl (John S Mc Laughlin at Unipress Software)
;	Added no-auto-arg to turn off the package.
;	Made everything local-bindings.
;   ??-Aug-84 mcl (John S Mc Laughlin at Unipress Software)
;	Made the progn at the end of this file (defun (auto-arg ... ) )
;	added defuns for each procedure insted of one big defun
;   05-Jul-84  Eric S. Raymond at Rabbit Software
;	Added this documentation.
;---------------------------------------------------------------------------

(setq-default &auto-arg-is-neg 0)

(defun (#auto-arg-minus
    (setq &auto-arg-is-neg 1)
    (message "Arg: -")
    (return-prefix-argument 0)
))

(defun (#auto-arg-insert
    (if prefix-argument-provided
	(if (& &auto-arg-is-neg (! prefix-argument))	; to allow '-' to
	    (insert-character '-')			; insert itself
	    (insert-string prefix-argument)
	)
    )
    (self-insert)
))

(defun (#auto-arg-digit	    $n
    (if (! prefix-argument-provided)
	(setq &auto-arg-is-neg 0)
    )
    (if &auto-arg-is-neg
	(setq $n (- (* (if prefix-argument-provided prefix-argument 0) 10)
		      (% (last-key-struck) 16)))
	(setq $n (+ (* (if prefix-argument-provided prefix-argument 0) 10)
		      (% (last-key-struck) 16)))
    )
    (message "Arg: " $n)
    (return-prefix-argument $n)
))

(defun (#auto-arg-on
    ; if only local-rebind did not stomp on already-made local bindings...
    ; as it is, it will force characters to self-insert even if they were
    ; already locally bound to something else; this screws
    ; #elec-mlisp-close-paren, among others
    (local-rebind "#auto-arg-insert"	"self-insert")
    (local-rebind "#auto-arg-digit"		"digit")
    (local-bind-to-key "#auto-arg-minus"	"-")
    (message ": auto-arg-mode enabled")
))

; we turn off auto-arg-mode by removing the local bindings to the magic
; functions
(defun (#auto-arg-off
    ; the use-global-map kludge is to avoid stomping on bindings that are
    ; not supposed to self-insert in the local mode, but do in the global
    ; keymap, such as ')' in elec-mlisp-mode.
    (use-global-map (current-local-keymap)
	(local-rebind "nothing"	"#auto-arg-insert")
	(local-rebind "nothing"	"#auto-arg-digit")
    )
    (local-bind-to-key "minus"		"-")
    (message ": auto-arg-mode disabled")
))

(defun (auto-arg-mode
    (if (= "" (where-is-bound "#auto-arg-digit"))
	(#auto-arg-on)
	(#auto-arg-off)
    )
))
