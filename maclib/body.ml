; body.ml	general-purpose text partitioning
;
;		Copyright (c) 1988  UniPress Software, Inc.
;
; A body is a region of characters.  The bodies form a partition of the
; buffer.  A subsystem may define what constitutes a body by specifying a
; regular expression that matches the beginning of a body.  This is sufficient
; for most purposes.
; 
; If a subsystem wants to define more complex bodies, it may set
; @mark-body-hook to name its own "body marking" function.  The subsystem
; defines this function to set dot and mark around the body around or before
; dot.
;
; A subsystem or major mode may define synonyms of its own for the body
; functions.  For instance, mail-mode may define copy-message to be a synonym
; for copy-body.
; 
; This works for
;
;   text (paragraphs)
;   diff listings
;   Unix mail files
;   termcap files
;   printcap files
;   makefiles
;   Emacs change logs
;   mail alias files
; 
;FUNCTIONS
; 
; mark-body			marks the body around or before dot.
;
; backward-body			moves dot to the beginning of the body
;				before dot.  If invoked with dot in the
;				middle of a body, moves to the beginning of
;				the body.  This is analagous to backward-word.
;
; forward-body			moves dot to the beginning of the next body.
;				This might also be called "next-body".
; 
; 
; narrow-bounds-body		narrows the virtual buffer bounds to enclose
;				the body around or before dot.  If given
;				arguments, it progns them with the bounds
;				narrowed, and restores the bounds thereafter
;				to their former location.
; 
; delete-body <buffer>		deletes the body around or before dot.
;				
; move-body <buffer>		moves the body around or before dot
;				to the given buffer, replacing that buffer''s
;				former contents.  The body is deleted
;				from the current buffer.
; 
; copy-body <buffer>		copies the body around or before dot to the
;				given buffer, replacing that buffer''s former
;				contents.  The body is left in the current
;				buffer.
; 
; append-body <buffer>		appends the body around or before dot to the
;				end of the given buffer, leaving that
;				buffer''s former otherwise alone.  The body
;				is left in the current buffer.
; 
; delete-matching-bodies <test>
;
;				Deletes the bodies that pass the test from
;				the current buffer.
;
; move-matching-bodies <buffer> <test>
;
;				Moves the bodies that match to the end of the
;				specified buffer, deleting them from the
;				current (source) buffer.
;
; copy-matching-bodies <buffer> <test>
;
;				Copies the bodies that match to the end of the
;				specified buffer.  The bodies remain,
;				untouched, in the current (source) buffer.
;
; with-this-body <args>
;
;				evaluates args with virtual buffer bounds
;				narrowed to the body around or before dot.
; 
; with-matching-bodies <test> <args>
;
;				evaluates args in each of the nodes in which
;				the test returns nonzero.
;
; with-each-body <args>
;
;				evaluates args in each of the nodes in the
;				current buffer.
;				
;----------------------------------------------------------------------


; #mark-re-body is the default @mark-body-hook action.  It considers each body
; to be a section of the buffer enclosed between occurrences of the regular
; expression given by body-regexp.  It leaves dot at the beginning of the body
; that lies around or after dot.
; 
(defun (#mark-re-body
    (if (looking-at body-regexp)
	(progn 
	    (region-around-match 0)
	    (setq body-regexp-match (region-to-string))
	)
;	(save-excursion
;	    (region-around-match 0)	; which search''s match does this get?
;	    (setq body-regexp-match (region-to-string))
;	)
    )

    ; mark is at start, dot is after body re
    ; 
    (if (error-occurred (re-search-forward ""))
	(progn
	    (end-of-file)
	    (set-mark)
	)
	(progn
	    (region-around-match 0)
	    (goto-character (mark))
	)
    )
    (if (error-occurred (re-search-reverse ""))
	(beginning-of-file)
    )
))

(defun (with-matching-bodies
    (with-each-body
	(if (arg 1)
	    (progn-args 2)
	)
    )
))

(defun (with-this-body
    (funcall @mark-body-hook)
    (narrow-bounds-region
	(save-excursion
	    (progn-args 1)
	)
    )
))

(defun (with-each-body	    	$stop	%percent
    (beginning-of-file)
    (while (& (! $stop) (! (eobp)))
	(check-for-abort "with-each-body")
	(funcall @mark-body-hook)
	(setq %percent (dot-percent))
	(narrow-bounds-region
	    (save-excursion
		(progn-args 1)
	    )
	)
	(exchange-dot-and-mark)	    ; dot at end, mark at start
    )
    (novalue)
))

;----------------------------------------------------------------------
; user-callable functions
;----------------------------------------------------------------------

; NOTE: forward-body and backward-body work only in
; buffers that set body-regexp and use the default #mark-re-body.
; THEY DO NOT ACCOUNT FOR A BUFFER'S CUSTOM @mark-body-hook.

(defun (forward-body	    $ldot
    (setq $ldot (dot))
    (if (error-occurred 
	    (end-of-line)		    
	    (re-search-forward body-regexp) 
	    (beginning-of-line)		    
	)
	(progn
	    (goto-character $ldot)
	    (error-message "No more bodies.")
	)
    )
))
	
(defun (backward-body		$ldot
    (setq $ldot (dot))
    (if (error-occurred 
	    (beginning-of-line)		    
	    (re-search-reverse body-regexp) 
	)
	(progn
	    (goto-character $ldot)
	    (error-message "No previous bodies.")
	)
    )
))				    

(defun (mark-body
    (funcall @mark-body-hook)
))

(defun (delete-body
    (with-this-body (erase-region))
))

; LATER:  These now narrow the bounds to the body while asking for the body.
; While this clearly shows the region that you are about to do something to,
; it is annoying on slow terminals.  It should really highlight the body.  In
; fact, all things that do something to a selection should, when the selection
; is null, take the default selection to be the current body (or word).
; See point.ml.
; 
(defun (move-body
    (with-this-body
	(delete-region-to-buffer
	    (save-window-excursion (arg 1 ": move-body (to buffer) "))
	)
    )
))

(defun (copy-body
    (with-this-body
	(copy-region-to-buffer
	    (save-window-excursion (arg 1 ": copy-body (to buffer) "))
	)
    )
))

(defun (append-body
    (with-this-body
	(append-region-to-buffer
	    (save-window-excursion (arg 1 ": append-body (to buffer) "))
	)
    )
))

(defun (narrow-bounds-body
    (if (> (nargs) 0)
	(save-excursion
	    (mark-body)
	    (narrow-bounds-region (progn-args 1))
	)
	(progn
	    (mark-body)
	    (narrow-bounds-region)
	)
    )
))

;----------------------------------------------------------------------

(defun (delete-matching-bodies
    (with-matching-bodies (arg 1) (erase-buffer))
))

(defun (move-matching-bodies
    (with-matching-bodies (arg 2) 
	(progn 
	    (mark-whole-buffer)
	    (delete-region-to-buffer (arg 1))
	    (erase-buffer)
	)
    )
))

(defun (copy-matching-bodies
    (with-matching-bodies (arg 2)
	(progn 
	    (mark-whole-buffer)
	    (append-region-to-buffer (arg 1))
	)
    )
))

(defun (append-matching-bodies
    (with-matching-bodies (arg 2) 
	(progn 
	    (mark-whole-buffer)
	    (append-region-to-buffer (arg 1))
	    (erase-buffer)
	)
    )
))


