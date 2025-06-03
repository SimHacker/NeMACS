; undo.ml   interactive front end for the undo facility
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package implements the undo command, which is the user-callable
; interface to the Emacs undo facility.  undo permits the user to
; interactively roll back as many of the most recent buffer modifications
; as desired.  undo is usually bound to ^X-^U by Globalpro.ml.
; 
;SYNOPSIS
;
;   undo	interactively undo buffer modifications
;
;DESCRIPTION
;
; Invoking undo causes the last modification to a buffer to be undone -
; the buffer is restored to the way it was before the command that modified
; it was issued.  After undoing the last modification, undo prompts
; "Hit <space> to undo more" and waits for another character.  Typing SPACE
; at this point will undo the penultimate buffer-modification, and so on.
; Typing RETURN or NEWLINE will exit undo.  Typing anything else will
; also exit undo, but whatever it was will be re-read by Emacs as a
; command.
; 
; The number of modifications that can be undone is limited to a fixed
; number by the internals of Emacs, but this number is usually large (on
; the order of 1000 in most implementations).  However, certain commands
; inherently cannot be undone.
;
; Note that undo undoes ALL modifications to ALL buffers, not just
; those made to the current buffer.  In particular, if an asynchronous
; process generated output into a buffer while you are typing things into
; another buffer, if you were to undo your modifications to the latter
; buffer you might also end up undoing the process output!  (This is a
; bug...)
;
;BUGS
;   Modifications made to a buffer with overwrite-mode non-zero cannot be
;   undone.  This is scheduled to be fixed in release 2.20.
;----------------------------------------------------------------------------

(defun (undo $c
    (undo-last)
    (while (progn (message "Hit <space> to undo more")
		  (= (setq $c (get-tty-character)) ' '))
	   (undo-boundary)
	   (undo-more))
    (message "Finished undoing.")
    (if (& (!= $c '\n')
	   (!= $c '\r'))
	(push-back-character $c))
))

;----------------------------------------------------------------------------
