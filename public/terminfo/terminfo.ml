; terminfo.ml	    terminfo entry manipulation
;
; This Emacs MLisp file provides functions to aid in decoding a terminfo
; description entry, in source (uncompiled) form, as produced by untic.
; They use an Emacs database, named terminfo, which resides in this
; directory.  It contains a one-line description of each of the terminfo
; capabilities indexed by field name.  You should set the variable
; description-search-list to "terminfo" within any buffer that contains a
; terminfo entry.  Thereafter, you can type ^X-^D to see the description of
; the field around or before dot.
;
; The functions annotate-terminfo-entry and annotate-terminfo-capability
; insert pieces of the field's description from the database right into the
; entry.
; 

(extend-database-search-list "terminfo" "terminfo")

; terminfo-mode prepares the current buffer for editing a terminfo entry
; 
(defun (terminfo-mode
    (use-syntax-table "terminfo")
    (modify-syntax-entry "w    _")
    (setq description-search-list "terminfo")
))

; Annotates each capability in a terminfo entry.
;
(defun (annotate-terminfo-entry
	(terminfo-mode)
	(beginning-of-file)
	(search-forward ",")
	(while (& (! (error-occurred (annotate-terminfo-capability)))
		   (! (eobp))
	       )
	    (check-for-abort)
	    (sit-for 0)
	)
))

; Annotates the next capability after dot.
;
(defun (annotate-terminfo-capability	$capname
	(forward-word)
	(set-mark)
	(backward-word)
	(setq $capname (region-to-string))
	(delete-white-space)
	(to-col 2)
	(search-forward ",")
	(to-col 12)
	(insert-string " #")
	(if (! (error-occurred (fetch-database-entry "terminfo" $capname)))
	    (progn 
		(delete-next-word)
		(delete-white-space)
		(insert-string " ")
		(forward-word)		    ; past equiv. termcap fieldname
		(forward-word)		    ; past full name
		(delete-next-word)	    ; delete field type
	    )
	)
	(insert-string " ")
	(end-of-line)
	(forward-character)
	(if (looking-at "[ \t]*$")
	    (kill-current-line))
))
