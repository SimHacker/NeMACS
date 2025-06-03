; shift.ml  shift the current buffer left or right in the window
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;	This package provides a way to cause the current buffer to slide
;	left or right under the window.  The buffer is not modified in any
;	way; the window just looks at a different vertical stripe of it.
;
; SYNOPSIS
;	dot-to-left-margin	shift the window leftwards
;	dot-to-right-margin	shift the window rightwards
;	dot-to-centre		center dot's buffer position in the window
;
; KEY BINDINGS
;	The following bindings are conventional, but are not set here.
;
;	dot-to-left-margin		^X-<
;	dot-to-right-margin		^X->
;	dot-to-center			^X-=
;
; DESCRIPTION
;	These functions shift the window's view of the buffer left or right
;	by twiddling the window's left-offset value.
;
;	When invoked with a prefix argument, they record the shift amount in
;	the buffer's left-offset variable, so that newly-created windows
;	viewing the buffer are shifted by the same amount.
;----------------------------------------------------------------------

; scroll-left scrolls the view in the current window to the left
; by the number of columns given as its prefix argument.
; 
(defun (scroll-left
    (set-left-offset (+ (set-left-offset) prefix-argument))
))

; scroll-right scrolls the view in the current window to the right 
; by the number of columns given as its prefix argument.
; 
(defun (scroll-right
    (set-left-offset (- (set-left-offset) prefix-argument))
))


(defun (dot-to-left-margin
    (pass-prefix-argument
	(#set-left-offset (- (current-column) 1))
    )
))

(defun (dot-to-right-margin
    (pass-prefix-argument
	(#set-left-offset (- (current-column) (window-width)))
    )
))

(defun (dot-to-center
    (pass-prefix-argument
	(#set-left-offset (- (current-column) (/ (window-width) 2)))
    )
))

; #set-left-offset <column> scrolls the view in the current window left or
; right so that the given text column is the first visible in the leftmost
; display column.  If given a prefix argument (its
; value is ignored), records the shift in the buffer's left-offset variable.
; so that new windows popped up viewing that buffer will start out with that
; same shift.
; 
(defun (#set-left-offset	$shift
    (setq $shift (arg 1 ": #shift-window "))
    (set-left-offset $shift)
    (if prefix-argument-provided
	(setq left-offset $shift)
    )
    (novalue)
))

; scroll-text-up scrolls the text, leaving the cursor on the same screen
; line, so the text appears to slide past the cursor.
; 
(defun (scroll-text-up
    (beginning-of-line)
    (next-line)
    (scroll-one-line-up)
))

; scroll-text-down scrolls the text, leaving the cursor on the same screen
; line, so the text appears to slide past the cursor.
; 
(defun (scroll-text-down
    (beginning-of-line)
    (previous-line)
    (scroll-one-line-down)
))


(novalue)
