; expand.ml	automatically expands MLisp functions and variables
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; These functions insert the full name of an MLisp function or variable,
; requiring you to type only as many characters of its name to distinguish
; it from the others, and allowing name completion (by typing SPACE or
; '?').  These functions are not normally invoked by name, but are bound to
; keys in elec-mlisp mode.
;
;SYNOPSIS
;
; expand-mlisp-word	    insert an MLisp function name
;
; expand-mlisp-variable	    insert an MLisp variable name
;
;DESCRIPTION
;
; These functions prompt for the name of an MLisp function or variable,
; respectively.  You can type the name using name completion (SPACE to
; complete the word, '?' to show the possible completions).  Once you have
; typed enough of the name to uniquely distinguish it from all the other
; existing names, the full name is inserted into the current buffer at dot.
;----------------------------------------------------------------------

(defun (expand-mlisp-word
	(insert-string (get-tty-command ": expand-mlisp-word "))
	(novalue)
))

(defun (expand-mlisp-variable
	(insert-string (get-tty-variable ": expand-mlisp-variable "))
	(novalue)
))

(novalue)
