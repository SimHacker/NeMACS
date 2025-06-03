; abbrev.ml	front end for local-abbreviation facility
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;   abbrev-word-in-buffer	define local abbreviation for word in buffer
;
;DESCRIPTION
; abbrev-word-in-buffer notes the word containing the cursor,
; prompts for an abbreviation to use for that word, and installs
; that abbreviation in the local abbrev table.  Thereafter (if you
; have turned abbrev-mode on), whenever you type the abbreviation phrase
; it will be replaced by the expansion.  If given a prefix argument, uses
; that number of words before dot for the phrase to be abbreviated.
;
; VARIABLES
;   auto-write-abbrev-file  File where abbrevs are written on exit.
; 
;-----------------------------------------------------------------------------

(defun (abbrev-word-in-buffer $w
      (save-excursion
	 (error-occurred (forward-character))
	 (provide-prefix-argument prefix-argument (backward-word))
	 (set-mark)
	 (provide-prefix-argument prefix-argument (forward-word))
	 (setq $w (region-to-string)))
         (define-local-abbrev
	   	(get-tty-string (concat ": abbrev-word-in-buffer \""
    	    	    	    	    	$w "\" (by) ")) $w)
	 (novalue)
   )
)

;----------------------------------------------------------------------
; Abbrev list editing
;----------------------------------------------------------------------

; list-abbrevs [<abbrev-list>] inserts into the current buffer a list of
; abbrevs in one or more abbrev tables.  If given an abbrev-list as an arg,
; lists only that one.  If given no arg, or a null arg, lists only the current
; local abbrev list.  If given an argument of "*", lists them all.
; 
(defun (list-abbrevs    $alm-al
    (setq $alm-al
	(if (| (interactive) (> (nargs) 0))
	    (arg 1 (concat ": list-abbrevs (table, * for all) ["
		       (current-local-abbrev-table) "] "
	    ))
	    ""
	)
    )
    (if (= $alm-al "")
	(setq $alm-al (current-local-abbrev-table))
    )

    (#insert-or-typeout (interactive)	"*abbrev-list*"
	(setq @subsys-start-program	"(list-abbrevs)")
	(#abbrev-list-editor)
	(erase-buffer)
	(&list-abbrevs 1)
	(beginning-of-file)

	(if (!= $alm-al "*")
	    ; if no such abbrev table already, create empty entry
	    (if (error-occurred (re-search-forward (concat "^" $alm-al "\n")))
		(progn
		    (erase-buffer)
		    (insert-string $alm-al "\n ")
		)
		; else remove all others
		(progn
		    (previous-line)
		    (beginning-of-line)
		    (set-mark)
		    (beginning-of-file)
		    (erase-region)
		    (end-of-line)
		    (if (error-occurred (re-search-forward "^[^ \t]"))
			(end-of-file)
			(backward-character)
		    )
		    (set-mark)
		    (end-of-file)
		    (erase-region)
		)
	    )
	)
    )
))

; edit-abbrev-list offers the given abbrev list to the user for editing.
; If given an abbrev-list name as argument, edits only that list.
; If given no argument, edits only the local abbrev list of the current
; buffer.  If given an argument of "*", edits all abbrev lists.
; If dot is left in the definition of an abbrev list other than the buffer's
; own, the user is asked if they want to switch to that search list.
; 
(defun (edit-abbrev-list    $eal-al
    (setq $eal-al
	(if (| (interactive) (> (nargs) 0))
	    (arg 1 (concat ": edit-abbrev-list (* for all) ["
		       (current-local-abbrev-table) "] "
	    ))
	    ""
	)
    )
    (if (= $eal-al "")
	(setq $eal-al (current-local-abbrev-table))
    )
    (#start-editor-window "*abbrev-list*"
	(erase-buffer)
	(list-abbrevs $eal-al)
	(beginning-of-file)
    )
))

; #abbrev-list-editor sets up the current buffer for editing a list of
; abbrevs.  This is used internally by edit-abbrev-list, which is probably
; what you want to use if you want to edit the list of existing abbrevs.
; 
(defun (#abbrev-list-editor
    (#enter-subsystem "#abbrev-list-editor"
	(progn
	    (setq @editor-object-name	"abbrev list ")
	    (setq @editor-object-description	"abbrev list")
	    (setq @editor-class-name	"list")
	    (setq @editor-save-description "update abbrev list")
	    (setq @editor-save-action "#alm-update-from-list")

	    (setq @editor-description (concat
"Editing abbrev list(s).\n"
"This buffer contains a list of abbrev tables,\n"
"which initially reflects their current contents.  You can add, delete, or\n"
"change any or all of the abbrevs.   When you exit, \n"
"the abbrevs will be updated to contain exactly the abbrevs\n"
"you leave in the abbrev list buffer.\n"
"If you write the list buffer to a file, you can read it later with\n"
"read-abbrev-table.\n"
"The listings are of the form\n"
"<abbrev-table-name-1>\n"
"	<abbrev-1><tab><expansion-1>\n"
"	<abbrev-2><tab><expansion-2>\n"
"	<abbrev-3><tab><expansion-3>\n"
"<abbrev-table-name-2>\n"
"	<abbrev-1><tab><expansion-1>\n"
"	<abbrev-2><tab><expansion-2>\n"
"	<abbrev-3><tab><expansion-3>\n"
"where the <abbrev-table-name> must appear in column 1, the\n"
"<abbrev-n> must be preceded by whitespace, and <abbrev-n> and\n"
"<expansion-n> must be separated by a single TAB character.\n"
	    ))
	)
    )
))

; #alm-update-from-list updates the abbrev tables of the @editor-client-buffer
; from the description in the current buffer, which is in the format produced
; by &list-abbrevs.  This is installed as the @editor-save-action in
; #abbrev-list-editor buffers.  If the current buffer has an associated file,
; this writes the file and reads it as an abbrev table.  If it has no
; associated file, it writes the buffer to a temp file.
;
(defun (#alm-update-from-list	$al $abbrev %selected-abbrev-table
    (message-for 0 "Updating abbrev tables...")
    (end-of-line)
    (error-occurred (re-search-reverse (concat "^[^ \t]"))
	(set-mark)
	(end-of-line)
	(setq %selected-abbrev-table (region-to-string))
    )
    (temp-use-buffer @editor-client-buffer
	(if (&  (!= %selected-abbrev-table 0)
		(!= (current-local-abbrev-table)
		     %selected-abbrev-table)
		(confirm (concat
		    "use abbrev table " %selected-abbrev-table
		    " in buffer " (current-buffer-name) "? "))
	    )
	    (use-abbrev-table %selected-abbrev-table)
	)
    )
    
    ; this assumes that abbrevs do not contain leading or trailing blanks
    ; and that expansions contain no leading blanks.
    ; 
    (error-occurred (re-replace-string
	"^[ \t][ \t]*\\([^\t][^\t]*\\)\t[ \t]*\\(.*\\)$"
	" \\1\t\\2"
    ))

    (end-of-file)
    (set-mark)
    (span-string-reverse "\r\n\t ")
    (erase-region)
    (insert-string "\n")
    (if (length (current-file-name))
	(write-current-file)
	(write-named-file (#scratch-file-name "abbr"))
    )
    (read-abbrev-file (current-file-name))
    (message "Updated abbrev tables")
))


; abbrev.ml ends here --------------------------------------------------------
