; ind-region.ml	    slide block of text right or left
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package defines the function indent-region, which slides a region
; left or right by "argument prefix" spaces.  It is useful in manually
; meddling with indentation in C, Pascal, and other block-structured
; languages.
;
;SYNOPSIS
;
;   indent-region	slide region right or left n columns
;
;KEY BINDINGS
;   None, but ^X-^I is recommended for this function.
;
;DESCRIPTION
; 
; indent-region slides the text in the region right or left by the number
; of spaces given by its prefix argument.  A positive prefix argument
; shifts right; a negative prefix shifts left.  The prefix-argument
; defaults to 4 if not provided.  To pass a prefix argument, invoke the
; function argument-prefix, bound to ^U.
;
;HISTORY
; {3}	23-Dec-85   unipress!mg (Mike Gallaher @ Unipress Software)
;	Use new primitives, fixed problems caused by blank lines.
; {2}	4-Jul-84    Eric S. Raymond
; 	Added this documentation.
; {1}	15-Mar-82   Brian Reid
;	Created.
;-------------------------------------------------------------------------

(defun (indent-region $n
    (if prefix-argument-provided
	(setq $n prefix-argument)
	(setq $n 4))
    (save-excursion
	(if (> (dot) (mark))
	    (exchange-dot-and-mark))
	(beginning-of-line)
	(exchange-dot-and-mark)
;;;;	    (end-of-line)
	(save-restriction
	    (narrow-region)
	    (beginning-of-file)
	    (while (! (eobp))
		   (#indent-line $n)
		   (next-line)
	    )
	)
    )
))

(defun (#indent-line	$col
    (beginning-of-line)
    (skip-blanks-forward)
    (setq $col (+ (current-column) (arg 1)))
    (delete-white-space)
    (if (! (eolp))
	(slide-to-column $col)
    )
))

; This code used to be where the to-col is now in indent-line
;		(progn $oc $oq $or
;		       (setq $oc (+ (current-column)
;				   (- (arg 1) 1)))
;		       (if (< $oc 0) (setq $oc 0))
;		       (beginning-of-line)
;		       (delete-white-space)
;		       (setq $oq (/ $oc 8))
;		       (setq $or (- $oc (* $oq 8)))
;		       (while $oq
;			      (insert-string "\t")
;			      (-- $oq)
;		       )
;		       (while $or
;			      (insert-character ' ')
;			      (-- $or)
;		       )
;		)
; ind-region.ml ends here ------------------------------------------------
