; vi-tags.ml	vi tags functionality in mlisp
; 
; This package implements ctags/vi-compatible tags searching.
; You can specify a tag on the command line, give the tag name as
; an argument, or consider the tag to start under the current cursor
; position.
;
; The search algorithm is rather simple:  Do a binary search of the
; tags file for the tag.  If it exists, visit the indicated file and
; do a search-forward from the beginning of the file.  If the tag
; is not found, use look(1) to search through a system-wide tags
; file.
;
; HISTORY
; {2}	14-Jan-87  Rehmi Post (rehmi) at repo
; 	general sanitization and reformatting
; 
; {1}	4-Apr-86, mirror!rs
;	This is a mild edit of code submitted to net.emacs by zeus!bobr
; 

; Remember the last tag specified so we can re-use it.
; 
(declare-global tag-last-text)

; The tag search pattern may start with /, for forward search, or ?, for
; backward search.
; 
(declare-global tag-search-forward)

; If there is no tags file in the current directory, go to a system-wide
; one.
; 
(declare-global tag-system-tags)

(setq-default   tag-last-text	    "")
(setq-default   tag-system-tags	    "/usr/lib/tags")

; Find function that starts under the cursor.  This is the vi "CTRL/]"
; function.
; 
(defun (tag-visit-function fn str back-one
    (save-excursion
	(forward-word)
	(set-mark)
	(backward-word)
	(tag-search (region-to-string))
    )
    (save-window-excursion
	(if (error-occurred (visit-file fn))
	    (message "tag not found")
	    (progn
		(if (error-occurred (search-forward str))
		    (progn
			(beginning-of-file)
			(error-occurred (search-forward str))
		    )
		)
		(beginning-of-line)
		(if (= back-one 1)
		    (previous-line))
		(message "Type ^C to go back")
		(recursive-edit)
	    )
	)
    )
))

; Go to user-specified tag.  If give numeric prefix argument, re-use
; the last tag specified.  This is the vi ":tag" function.
; 
(defun (tag-goto fn str back-one arg
    (if (! prefix-argument-provided)
	(setq arg (arg 1 ": goto tag "))
	(setq arg "")
    )
    (if (!= arg "")
	(setq tag-last-text arg)
    )
    (save-excursion
	(tag-search tag-last-text)
    )
    (visit-file fn)
    (if (error-occurred (search-forward str))
	(progn 
	       (beginning-of-file)
	       (error-occurred (search-forward str))
	)
    )
    (beginning-of-line)
    (if (= back-one 1)
	(previous-line))
    (line-to-top-of-window)
))

; Go to tag specified on the command line.  This is the vi "vi -t" function.
; 
(defun (tag
    (if (= (argc) 3)
	(goto-tag (argv 2))
	(error-message "tags requires exactly one tag argument."))))

; Main search function.
; 
(defun (tag-search tag-str search-result
    (setq tag-str (arg 1))
    (tag-to-buffer
	(setq search-result (tag-binary-search tag-str))
	
	(if (!= search-result -1)
	    (temp-use-buffer "*SYSTAG*"
		(tag-extract-search-fields)
	    )
	    
	    (progn 
		   (temp-use-buffer "*SYSTAG*"
		       (setq needs-checkpointing 0)
		       (setq search-result (tag-system-lookup tag-str))
		       (!= search-result -1)
		   )
	    )
	    (temp-use-buffer "*SYSTAG*"
		(tag-extract-search-fields)
		(delete-buffer "*SYSTAG*")
	    )
	    
	    (error-message (concat "Cannot locate \"" tag-str "\""))
	)
    )
))


;;  Do a binary search.  Return -1 if failed, else (mark).
(defun (tag-binary-search tag-matched tagstring first-position
	last-position middle-position matchstring
    (setq tagstring (arg 1))
    (beginning-of-file)
    (set-mark)
    (setq first-position 1)
    (setq last-position (- (buffer-size) 1))
    (setq tag-matched 0)

    (while (& (! tag-matched)
	      (<= first-position last-position))
	(setq middle-position (/ (+ first-position last-position) 2))
	(goto-character middle-position)
	(beginning-of-line)
	(set-mark)
	(forward-word)
	(setq matchstring (region-to-string))
	(if (> matchstring tagstring)
	    (progn 
		   (beginning-of-line)
		   (backward-character)
		   (set-mark)
		   (setq last-position (mark))
	    )

	    (< matchstring tagstring)
	    (progn 
		   (end-of-line)
		   (forward-character)
		   (set-mark)
		   (setq first-position (mark))
	    )

	    (setq tag-matched 1)
	)
    )

    (set-mark)
    (if (= tag-matched 1)
	(mark)
	(- 0 1)
    )
))

(defun (tag-extract-search-fields
	(beginning-of-line)
	(set-mark)
	(end-of-line)
	(goto-character search-result)

	; get file name
	(skip-blanks-forward)
	(set-mark)
	(forward-word)
	(setq fn (region-to-string))
	(message "searching " fn)
	(sit-for 0)
	(skip-blanks-forward)

	(if (eolp)
	    (setq str "")	; No search pattern -- just do a visit-file.
	    (progn re-expr string-length
		   (setq tag-search-forward (= (following-char) '/'))
		   (forward-character)
		   (forward-character)
		   (set-mark)
		   (end-of-line)
		   (setq re-expr (region-to-string))
		   (setq string-length (length re-expr))

		   ; the matching pattern is followed by "?" or
		   ; "\\$/" or "$/" or "/"
		   ; 
		   (setq back-one 0)
		   (if (= (substr re-expr -1 1) "?")
		       (setq str (substr re-expr 1 (- string-length 1)))

		       (= (substr re-expr -3 3) "\\$/")
		       (progn 
			      (setq str
				    (concat (substr re-expr 1
						    (- string-length 3))
					    "\n"
				    )
			      )
			      (setq back-one 1)
		       )

		       (= (substr re-expr -2 2) "$/")
		       (progn 
			      (setq str
				    (concat (substr re-expr 1
						    (- string-length 2))
					   "\n"
				    )
			      )
			      (setq back-one 1)
		       )

		       (= (substr re-expr -1 1) "/")
		       (setq str (substr re-expr 1 (- string-length 1)))

		       (setq str "@@@@")
		   )
	    )
	)
))
    
    
; Try to find a tag in the system-wide tagfile.
; 
(defun (tag-system-lookup
    (use-syntax-table "TAG")
    (set-mark)
    (fast-filter-region
	(concat "look " tag-str " "tag-system-tags)
    )
    (exchange-dot-and-mark)

    (if (& (!= (buffer-size) 0)
	   (! (looking-at "look: can't")))
	(progn 
	       (forward-word)
	       (set-mark)
	       (mark)
	)

	(setq search-result -1)
    )
))
	
; Set up a temporary buffer that doesn't get checkpointed and that
; has its own syntax table.
; 
(defun (tag-to-buffer
    (temp-use-buffer "*TAG*"
	(if (& (= (buffer-size) 0)
	       (= (current-file-name) ""))
	    (progn 
		   (setq needs-checkpointing 0)
		   (if (error-occurred (read-file "tags"))
		       (progn 
			      (write-named-file "tags")
			      (message "New tag file")
			      (sit-for 5)
		       )
		       (beginning-of-file)
		   )
		   (use-syntax-table "TAG")
		   (modify-syntax-entry "w    .")
		   (modify-syntax-entry "w    _")
		   (modify-syntax-entry "w    /")
	    )	    
	)
	
	(progn-args 1)		; execute args starting with first one
    )
))
