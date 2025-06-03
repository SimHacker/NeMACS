; termcap.ml	a major mode for editing Berkeley termcap files
; 
;		Copyright (c) 1988 UniPress Software, Inc.
;
; termcap-mode		    sets up the current buffer for editing termcap
;			    entries.  Emacs automatically does this for any
;			    file whose name ends with "termcap".
;			    describe-word-in-buffer (^X-^D) will
;			    then display descriptions of termcap capabilities.
;			    The word descriptions of termcap capability names
;			    are taken from the databases in the "termcap"
;			    search list, which initially contains the database
;			    "termcap" supplied with Emacs in the file
;			    databases/termcap.sh.
;			    
;			    In termcap-mode, the body functions (forward-body,
;			    delete-body, move-body, etc.)  will operate on
;			    termcap entries.
;
; printcap-mode		    sets up the current buffer for editing Unix
;			    printcap printer configuration files.  Emacs
;			    automatically does this for any file whose name
;			    ends with "printcap".  These are very similar to
;			    termcap files, except that the capability field
;			    names are different.  The word descriptions of
;			    printcap capability names are taken from the
;			    databases in the printcap search list, which
;			    initially contains the database printcap supplied
;			    with Emacs in the file databases/printcap.sh.
; 
;			    In printcap-mode, the body functions
;			    (forward-body, delete-body, move-body, etc.)  will
;			    operate on printcap entries.
;
; find-termcap-entry <type-name>
; 
;			    positions dot at the beginning of the entry for
;			    the given terminal type.
; 
; compare-termcap-entries <name-1> <name-2> 
; 
;			    compares two termcap entries in the current
;			    buffer.  It produces a two-column listing showing
;			    the fields that differ in the two entries.  The
;			    listing is produced in the buffer "comparison",
;			    which is then popped up in a window.  This doesn't
;			    handle entries with "tc" continuations.
;
; forward-termcap-entry	    moves to the end of the current termcap entry.
; 			    Leaves dot at end of buffer if no more termcap
; 			    entries in the buffer.
; 
; backward-termcap-entry    moves to the beginning of the current termcap
; 			    entry, or to the previous one if dot lies within a
; 			    comment.
; 
; mark-termcap-entry	    sets dot and mark around the current entry, and
; 			    returns the name of the type as a string.
; 
; with-each-termcap-entry   evaluates its arguments once for each termcap
;			    entry in the current buffer, with the virtual
;			    bounds narrowed to the entry.
; 
; normalize-termcap-entry   creates a "normalized" rendition of the entry in a
;			    scratch buffer, leaving dot in that buffer.  Each
;			    capability is placed on one line, in alphabetical
;			    order according to capability name, with no
;			    colons.  Normalizing an entry makes it easy to
;			    compare to other normalized entries.
; 
;----------------------------------------------------------------------

(defun (termcap-mode
    (pass-prefix-argument (#enter-major-mode "termcap-mode"
	(progn
	    (provide-prefix-argument 1 (text-mode))
	    (setq body-regexp "^[^ \t#]")
	    (setq description-search-list "termcap")
	    (setq mode-string "termcap")
	    (setq major-code-mode "termcap-mode")
	    (setq major-comment-mode "termcap-comment-mode")

	    (set-comment-delimiters "# ")
	    (set-paragraph-delimiters)
	    (setq &use-prefix-string 0)
	    (setq @fill-comment-action "fill-paragraph")
	    (#termcap-keybind)
	)
    ))
))

(defun (printcap-mode
    (pass-prefix-argument (#enter-major-mode "printcap-mode"
	(progn
	    (provide-prefix-argument 1 (text-mode))
	    (setq body-regexp "^[^ \t#]")
	    (setq description-search-list "printcap")
	    (setq mode-string "printcap")
	    (setq major-code-mode "printcap-mode")
	    (setq major-comment-mode "termcap-comment-mode")

	    (set-comment-delimiters "# ")
	    (set-paragraph-delimiters)
	    (setq &use-prefix-string 0)
	    (setq @fill-comment-action "fill-paragraph")
	    (#termcap-keybind)
	)
    ))
))

(defun (termcap-comment-mode
    (pass-prefix-argument (#enter-major-mode "termcap-comment-mode"
	(progn 
	    (setq mode-string "termcap comment")
	    (setq &use-prefix-string 1)
	)
    ))
))

(defun (#termcap-keybind
    (local-bind-to-key "#termcap-hash"	    "#")
    (local-rebind "#fill-for-context"	"fill-paragraph")
))

;----------------------------------------------------------------------
; magic characters
;----------------------------------------------------------------------

(defun (#termcap-hash
    (pass-prefix-argument (insert-character '#'))
    (examine-context)
))

;----------------------------------------------------------------------
; moving over termcap entries
;----------------------------------------------------------------------

(defun (forward-termcap-entry	    (forward-body)))
(defun (backward-termcap-entry	    (backward-body)))
(defun (mark-termcap-entry	    (mark-body)))
(defun (with-each-termcap-entry	    (with-each-body (progn-args 1))))

(defun (find-termcap-entry
    (beginning-of-file)
    (re-search-forward (concat "^[^	#].*"
	(arg 1 ": find-termcap-entry (name) ")))
))


;-----------------------------------------------------------------------
; comparing termcap entries
;-----------------------------------------------------------------------

(defun (compare-termcap-entries	$name1 $name2
    (setq $name1 (arg 1 ": compare-termcap-entries (first name) "))
    (setq $name2 (arg 2 ": compare-termcap-entries (second name) "))
    (find-termcap-entry $name1)
    (save-excursion
	(normalize-termcap-entry)
	(write-current-file (concat "/tmp/" $name1))
    )
    (find-termcap-entry $name2)
    (save-excursion
	(normalize-termcap-entry)
	(write-current-file (concat "/tmp/" $name2))
    )
    (pop-to-buffer "comparison")
    (erase-buffer)
    (set-mark)
    (message-for 0 "Running comm utility...")
    (filter-region (concat "comm -3 /tmp/" $name1 " /tmp/" $name2))
    (beginning-of-file)
    (#beautify-termcap-comm-listing)
    (beginning-of-file)
    (insert-string $name1 "\t" $name2 "\n\n")
    (message "Done!")
))

; #beautify-termcap-comm-listing converts the comm listing from dot to the end
; of the buffer into two-column format.  It assumes that fields with the same
; name (first two characters) are on adjacent lines, with the indented one
; first.  Thus
; 
;	    AL=two
;   AL=one
;
; becomes
;
;   AL=one  AL=two
; 
(defun (#beautify-termcap-comm-listing	$b
    (setq displayed-tab-size 16)
    (while (! (error-occurred (re-search-forward "^\t\t*")))
	(set-mark) (forward-character) (forward-character)
	(setq $b (region-to-string))
	(next-line) (beginning-of-line) (skip-blanks-forward)
	(set-mark) (forward-character) (forward-character)
	(if (= (region-to-string) $b)
	    (progn
		(kill-current-line)
		(previous-line)
		(beginning-of-line)
		(yank-from-killbuffer)
		(delete-previous-character) ; newline
	    )
	)
	(beginning-of-line)
    )
))

(defun (normalize-termcap-entry	$termname
	(setq $termname (concat (mark-termcap-entry) "-normalized"))
	(copy-region-to-buffer $termname)
	(temp-use-buffer  $termname
	    (mark-whole-buffer)
	    (re-replace-string "[ \^I]" "")
	    (re-replace-string "\\\\\^J" "")
	    (error-occurred (re-replace-string "::" ":"))
	    (re-replace-string ":" "\^J")
	    (mark-whole-buffer)
	    (kill-current-line)	; eliminate name, which is first
	    (filter-region "sort")
	    (mark-whole-buffer)
	    (error-occurred (re-replace-string "^\^J" ""))
	)
	(if (interactive)
	    (split-to-buffer $termname)
	    (temp-use-buffer $termname)
	)
))

;----------------------------------------------------------------------
; load-time initialization
;----------------------------------------------------------------------

(error-occurred (extend-database-search-list "termcap"
				(concat database-directory "termcap")))
(error-occurred (extend-database-search-list "printcap"
				(concat database-directory "printcap")))
