; transp.ml	transpose (i.e., switch) quantities of text
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;
;   transpose-line		switches two lines
;   transpose-word		switches two words
;
;DESCRIPTION
;
; The following options may be set to control the behavior of the
; transposition functions.
;
; transpose-direction		Tells transpose-line which other line to
; 				transpose with the current one.  If this is
; 				nonzero then transpose-line will
; 				use the line above the current one and if
; 				it is 0 transpose-line will use the line
; 				below the current one.  Default is 1.
;
; transpose-follow		If this is set non-zero transpose-line will
; 				leave the cursor (dot) on the line that got
; 				transposed, and if this is set to zero it
; 				will stay at the same place in the file.
;				Default is 0.
; 
; transpose-drag-at-bol/eol	This forces transpose-line to "drag"
; 				a line through the buffer if dot is at the
; 				beginning or end of a line, regardless of
; 				the settings of transpose-direction and
; 				transpose-follow.  If it is set to zero,
; 				transpose-line will always behave as
; 				dictated by the settings of those
; 				variables.  If it is non-zero, then
; 				transpose-line will obey those variables
; 				only if the cursor (dot) is somewhere in
; 				the middle of a line.  However, if the
; 				cursor is at the beginning of the line
; 				transpose line will transpose with the line
; 				above and follow the line you were on.  If
; 				the cursor is at the end of a line it will
; 				transpose with the next line and follow the
; 				line you were on.  Default is 1.
;
;BUGS
;
;   No transpose sentence!
;
;   When one of the words is enclosed in punctuation, transpose-word doesn't
;   move the punctuation.  In other words, when you have the words "edible"
;   panties, it gets switched to "panties" edible.
; 
;
;HISTORY
;
;{2}	17-Sep-84  David Medinets (dm) at unipress
;	There  are only  3 differences between this file and the
;	standard one:
;	
;		1> default value for transpose-drag-at-bol/eol is changed to 1.
;		2> a block of code has been added to transpose-word.
;		3> new-transpose-char has been written.
;
; {1}	08-Aug-84  Scott Weikart (sw) at cdp
;	Make transpose  word  work on  surrounding words  unless at eol.
;	make transpose character work on surrounding chars unless at
;	eol.
;
;----------------------------------------------------------------------
; user-settable options
;----------------------------------------------------------------------

(setq-option-default	transpose-direction		1)
(setq-option-default	transpose-follow		0)
(setq-option-default	transpose-drag-at-bol/eol	1)

;----------------------------------------------------------------------
(setq-default &transp-dest-col		1)

(defun (transpose-line	 $transpose-up $follow $EMS
	;     ^- Zero - down, NonZero - up
      (setq $EMS "")
      (setq $follow transpose-follow)
      (setq $transpose-up transpose-direction)
      (if transpose-drag-at-bol/eol
	 (if (bolp)
	    (progn (setq $transpose-up 1) (setq $follow 1))
             (eolp)
	    (progn (setq $transpose-up 0) (setq $follow 1))
	 )
      )
      (save-excursion
         (setq &transp-dest-col (current-column))
	 (beginning-of-line)
	 (if (& (bobp) $transpose-up)
	    (setq $EMS "Error - Can't transpose up here.")
	    (progn (set-mark)
                   (next-line)(beginning-of-line)
		   (if (! (bolp))
			(progn
			    (message "transpose-line: couldn't get to bol")
			    (sit-for 5)))
		   (if (& (eobp) (! $transpose-up))
		      (setq $EMS "Error - Can't transpose down here.")
		      (delete-region-to-buffer "*transpose*")
		   )
	    )
	 )
      )
      (if (!= $EMS "") (error-message $EMS))
      (if $transpose-up (previous-line) (next-line))
      (beginning-of-line)
      (yank-buffer "*transpose*")
      (if (& $transpose-up $follow)
	 (previous-line)
; if $transpose-up and not $follow - condition
	  $transpose-up
	 (progn (move-to-column  &transp-dest-col)
		(if (& transpose-drag-at-bol/eol (eolp))
		   (backward-character))
	 )
; if not $transpose-up and $follow - condition
	  $follow
	 (backward-character)
; if not $transpose-up and not $follow
	 (progn	(previous-line)
		(previous-line)
		(move-to-column &transp-dest-col)
		(if (& transpose-drag-at-bol/eol (eolp))
                   (backward-character))          
	 )
      )
))    
    
(defun (transpose-word $CurrentWord $punc $EMS
      (setq $EMS "")
      (save-excursion
; if we are at the end-of-line then backward-word          ; {2}
	 (if (eolp)                                        ; {1}
	    (backward-word))				   ; {1}
	 (backward-character)		                   ; {1}
; if we are now on a word char then forward-char           ; {2}
	 (if (looking-at "\\w")	                           ; {1}
	    (forward-character))                           ; {1}
; if we are in the middle of a word                        ; {1}
; then goto the front of it else to the front of the next  ; {2}
	 (if (looking-at "\\w")                            ; {1}
	    (backward-word)                                ; {1}
	    (progn                                         ; {1}
	       (error-occurred (re-search-forward "\\w"))  ; {1}
	       (backward-character)                        ; {1}
	    )						   ; {1}
	 )						   ; {1}
	 (if (bobp)					   
	    (setq $EMS "Can't Transpose here!")
	    (progn (set-mark)
                   (forward-word)
		   (setq $CurrentWord (region-to-string))
		   (backward-word)(backward-word)(forward-word)
		   (setq $punc (region-to-string))(delete-next-word)
		   (backward-word)
		   (insert-string (concat $CurrentWord $punc))
	    )
	 )
      )
      (if (!= "" $EMS) (error-message $EMS))
))
    
; use move-to-column from columns.ml now
;(defun (move-to-column
;      (beginning-of-line)
;      (while (& (! (eolp)) (< (current-column) &transp-dest-col))
;         (forward-character)
;      )
;))

; This is a emulation of the Tops-20 version of transpose-chars
; This was written uder the auspices of edit tag {1}.
; 
(defun (new-transpose-characters  $char
      (if (eolp)			;at end of line?
	 (backward-character))		;then work like old one
      (setq $char (following-char))	;get the "following" char
      (delete-next-character)		;then delete it
      (backward-character)		;back over "previous" char
      (insert-character $char)		;insert "following" char
      (forward-character)		;cross over old "previous"
   )
)

(temp-use-buffer "*transpose*"
    (setq needs-checkpointing 0)
)


(novalue)
