; paren.ml	matching paren support
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package contains primitives for automatically aligning closing
; parens according to their matching open parens, and implements paren
; "flashing", wherein typing a close paren causes the cursor to
; momentarily move back to the matching open paren.  Most major modes load
; this package automatically, although some of them disable paren flashing,
; automatic alignment, or both.
;
;DESCRIPTION
;
; flash-close-paren	is bound to close paren characters ), }, and ].  If
; 			paren-flash-interval is positive, it flashes the
; 			matching open paren for the number of tenths of
; 			seconds given by that variable.  If
; 			auto-align-close-paren is nonzero, then closing
; 			parens typed on a fresh line will be automatically
; 			moved to the column corresponding to the matching
; 			open paren.  If align-close-paren-with-open is
; 			nonzero, that column will simply be the column in
; 			which the matching open paren lies.  If
; 			align-close-paren-with-open is zero, the close
; 			paren will be moved to the column in which lies the
; 			first character of the line containing the open
; 			paren.
;
;VARIABLES
;
; paren-flash-interval		Gives the time, in tenths of seconds, that
; 				the cursor is to sit on the matching open
; 				paren.  To disable paren flashing, set
; 				paren-flash-interval to zero.
; 
; auto-align-close-paren	If 0, don't automatically align close paren
; 				when it is typed.
;
; align-close-paren-with-open	If 1, align close paren in same column as
; 				matching paren.  Otherwise, align close
; 				paren with indentation (i.e., first
; 				non-blank character) of the line containing
; 				the matching close paren.  This affects
; 				flash-close-paren.
;				
(setq-option-default	auto-align-close-paren		1)
(setq-option-default	&auto-right-paren		0)
(setq-option-default	align-close-paren-with-open	1)
(setq-option-default	paren-flash-interval		5)
(setq-option-default	close-paren-deletes-space	0)

(declare-buffer-specific
    paren-flash-interval
    auto-align-close-paren
    close-paren-deletes-space
    &auto-right-paren
    align-close-paren-with-open
)

(defun (flash-close-paren $dot $instabs
;   (setq $instabs (! (bolp)))	; dont align if at bol or ...
    (setq $instabs 1)		; always align
    (if (& (eolp) close-paren-deletes-space)
	(delete-white-space)
    )
    (setq $dot (dot))
    (setq $instabs
	(& auto-align-close-paren $instabs
	    (save-excursion (beginning-of-line) (looking-at "[ \t]*$"))))
    (pass-prefix-argument (insert-character (last-key-struck)))
    (if &auto-right-paren
	(#newline-and-indent)   	; insert newline, indent next line.
    )
    (if (! (| (dot-in-quote) (dot-in-comment)))
	(save-excursion
	    (backward-paren)
	    (if $instabs
		(save-excursion 	$col
		    (setq $col (#paren-alignment-aux))
		    (goto-character $dot)
		    (delete-white-space)
		    (slide-to-column $col)
		)
	    )
	    (if (& paren-flash-interval (! (replaying-keyboard-macro)))
		(if (dot-is-visible)
		    (sit-for paren-flash-interval)
		    (progn
			  (mark-line)
			  (message (region-to-string))
		    )
		)
	    )
	)
    )
))

; return the column where the last close paren should lie, as dictated by
; the column of the matching open and align-close-paren-with-open.
;
(defun (#paren-alignment
    (save-excursion
	(backward-paren)
	(#paren-alignment-aux)
    )
))

; invoked while at matching open.  exists so flash-close-paren needn't do
; the backward-paren twice (once itself, once in #paren-alignment).
;
(defun (#paren-alignment-aux
	(if (> align-close-paren-with-open 0)
	    (current-column)
	    (#current-indent))
))
