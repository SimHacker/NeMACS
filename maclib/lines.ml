; lines.ml	delete or list lines containing specified regular expression
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; The lines package displays all lines in the buffer that contain a given
; string, deletes all such lines, or deletes all lines but those lines.
; This is handy for seeing all the uses of a variable in a given file, or for
; eliminating uninteresting files in a dired listing.
; 
;SYNOPSIS
;
;   list-lines		    display, in a typeout window, all lines in
;			    the current buffer that contain a given RE
;
;   flush-lines		    delete all lines that match the given regular
;			    expression
;
;   keep-lines		    delete all lines that do NOT match the given
;			    regular expression, i.e., retain only those
;			    lines that DO contain it
;
;   global-delete-lines	    removes all lines that match the regular
; 			    expression.  If given a prefix argument,
; 			    removes those lines that do not match it.
; 			    This is the primitive called by flush-lines and
; 			    keep-lines.
;
;DESCRIPTION
;
; flush-lines searches the buffer for all lines matching the specified
; regular expression and deletes them.  Empty lines can be removed by
; giving the regular expression ^$.
;
; keep-lines deletes all the lines that do NOT contain the regular
; expression, giving an effect similar to filtering the buffer through the
; Unix utility grep.
; 
; When in a dired directory listing buffer, flush-lines and keep-lines
; are handy for removing groups of files from consideration.
; 
; list-lines displays, in a typeout window, all the lines in the current
; buffer that contain the regular expression.  list-lines does not modify
; the current buffer in any way.  If the variable list-lines-context is
; positive (and nonzero), that many surrounding lines are displayed on
; either side of the matching line.
;
; global-delete-lines is called by flush-lines and keep-lines to do the
; work, but you can call it yourself if you want.  If given no prefix
; argument, it behaves like flush-lines, deleting the matching lines.
; If called with a prefix (e.g. as ^U-ESC-D) it will delete all
; lines NOT containing the pattern.
;
;VARIABLES
;
;   list-lines-context
; 	is a global variable that controls how many extra surrounding lines
; 	are shown by list-lines, in addition to the line containing the
; 	string found.  If this variable is 0 then NO additional lines are
; 	printed.  If this variable is greater than 0 then it will print
; 	that many lines above and below the line on which the string was
; 	found.  When printing more than one line per match in this fashion,
; 	it will also print a separator of '----------------' so you can
; 	tell where the different matches begin and end.
;
;BUGS
;
; The regular expression search pattern should not contain ^J (newline)
; since then the concept of a `line' is no longer defined.
; global-delete-lines (hence keep-lines and flush-lines) does not check for
; this.
;
;HISTORY
;
; {3}	 1-Jun-85  dick@vu44.UUCP (Dick Grune at Free University, Amsterdam)
;	Added the delete-all-lines-but feature.
;
;----------------------------------------------------------------------------

(defun (flush-lines
    (global-delete-lines (arg 1 ": flush-lines (containing RE) "))
))
(defun (keep-lines
    (provide-prefix-argument 1
	(global-delete-lines (arg 1 ": keep-lines (containing RE) "))
    )
))

(defun (global-delete-lines $inverse $target $delcnt
    (setq $inverse prefix-argument-provided)	; set by ^U {3}
    (setq $delcnt 0)
    (setq $target
	(arg 1
	    (concat ": global-delete-lines ("
		(if $inverse "NOT " "") "containing RE) ")))    ; {3}
    (save-excursion
	(beginning-of-file)
	(if $inverse
	    (while (! (eobp))
		(set-mark)
		(if (error-occurred (re-search-forward $target))
		    (end-of-file)
		)
		(beginning-of-line)
		(while (!= (dot) (mark))
		    (previous-line)
		    (if (! (eolp)) (kill-to-end-of-line))
		    (kill-to-end-of-line)
		    (++ $delcnt)
		)
		(next-line)
	    )
	; else (! $inverse)					{3}
	    (while (! (error-occurred (re-search-forward $target)))
		(kill-current-line)
		(++ $delcnt)
	    )
	)
    )
    (message (concat $delcnt " lines deleted"))
))

(setq-option-default list-lines-context 0)

; #find-matching-lines copies all the lines in the current buffer that
; match the given RE into the given buffer.  If the third arg is nonzero,
; that many lines on either side of the matching line will also be copied.
; This is not meant to be called interactively.
;
(defun (#find-matching-lines $fml-outbuf $fml-target $fml-context
	    $fml-buf $fml-bpp $fml-count $fml-l-count $fml-match 
    (setq $fml-target (arg 1 ": #find-matching-lines (RE) "))
    (setq $fml-outbuf (arg 2 ":_into buffer: "))
    (setq $fml-context
	(if (> (nargs) 2)
	    (arg 3 ":_context lines: ")
	    0
	)
    )
    (setq $fml-buf (current-buffer-name))
    (setq $fml-bpp (dot))
    (temp-use-buffer $fml-outbuf
	(erase-buffer)
    )
    (save-excursion
	(beginning-of-file)
	(while (! (error-occurred (re-search-forward $fml-target)))
	     (++ $fml-count)
	     (setq $fml-l-count $fml-context)
	     (beginning-of-line)
	     (set-mark)
	     (while (>= (-- $fml-l-count) 0)
		(previous-line)
		(beginning-of-line)
	     )
	     (exchange-dot-and-mark)
	     (setq $fml-l-count $fml-context)
	     (while (>= (-- $fml-l-count) -1)	; do $fml-l-count+1 times
		 (next-line)
		 (beginning-of-line)
	     )
	     (setq $fml-match (region-to-string))
	     (temp-use-buffer $fml-outbuf
		(end-of-file)
		 (if (< 0 $fml-context)
		    (insert-string "----------------\n")         ;  {2} 
		 )
		 (insert-string $fml-match)                  
	     )
	)	 ;;; End of while loop searching
    ) 
    (temp-use-buffer $fml-outbuf
	(end-of-file)
    )
    $fml-count
))

; interactive wrapper for #find-matching-lines
;
(defun (list-lines  $ll-target $ll-more $ll-end $ll-count
    $ll-major-mode $ll-buf

;    (if (interactive)
;	(progn 
	    (setq $ll-target (arg 1 ": list-lines (containing RE) "))
	    (setq $ll-count
		(#find-matching-lines $ll-target "occurrences" 
		    list-lines-context)
	    )

	    ; Before we present the buffer "occurrences" in the typeout
	    ; window, we put it in the proper major mode so that the word
	    ; description facility, tags, etc.  will work.
	    ; 
	    (setq $ll-major-mode major-code-mode)
	    (setq $ll-buf (current-buffer-name))

	    (progn  typeout-prompt
		(if (error-occurred (setq typeout-prompt (arg 2)))
		    (setq typeout-prompt (concat
			" occurrences of '" $ll-target "'")
		    )
		)
		(setq typeout-prompt (concat
		    "Found " $ll-count " " 
		    typeout-prompt " in: " (current-buffer-name)
		))

		(temp-use-buffer "occurrences"
		    (funcall $ll-major-mode)
		    (setq @editor-exit-description "exit")
		    (setq @editor-description
		     "Editing list of occurrences generated by list-lines.\n"
		    )
		    (setq @editor-object-name (concat
			"Lines containing " $ll-target
			" from " $ll-buf
		    ))
		)
		(#insert-or-typeout 1 "occurrences")
	    )
;	)
;	(#find-matching-lines (arg 1) (arg 2))
;    )
))

; lines.ml ends here -------------------------------------------------
