; desword.ml	maintains database of descriptions of arbitrary words
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package allows you to maintain a database containing descriptions of
; words.  For example, the "words" might be the names of functions in your
; program, and the description of a word might be the calling sequence of
; that function.  Each buffer can have its own description database.  A
; system-wide default database is set up initially, but you can create your
; own; in fact, you must if you want to add your own descriptions to it.
; The description database is implemented using the Emacs database facility
; (see the "databases" entry in the Emacs Reference Manual for more
; information.)
;
;SYNOPSIS
;
; describe-word-in-buffer    ^X-^D	calls describe-word on the word in
; 					the current buffer in which dot
; 					lies.  If given a prefix argument,
; 					calls edit-word-description on that
; 					word.
;
; describe-word	    			displays the description of a given
; 					word
;
; edit-word-description			presents for editing the description
;					of a given word
;
;VARIABLES
; 
; enable-description-editing	if nonzero, whenever you ask describe-word for
;				the description of something that doesn't have
;				one, it will offer to create a description
;				entry that you can fill in.
;   
;DESCRIPTION
;
; The function describe-word-in-buffer looks up the description of the word
; in which dot lies and displays it in the minibuffer if it is one line
; long, or in a typeout window if it is longer than that.  A "word" is a
; string of non-delimiter characters, as defined by the current syntax
; table.  This is useful when you have just typed a function name, and want
; to see the calling sequence so you can type in its arguments, for
; instance.  If given a prefix argument, describe-word-in-buffer presents
; the description of the word in which dot lies so that you may edit it.  When
; you exit the transient edit, the description in the database is replaced
; by whatever text you leave in the buffer.
; 
; The function describe-word asks for a word in the minibuffer, and
; displays that word's description.  This is useful if you want to see a
; word's description but don't have the word already handy somewhere in a
; buffer.
; 
; The function edit-word-description asks for a word in the minibuffer, and
; edits that word's description.
; 
; The search list used to find descriptions of words in a buffer is given
; by the buffer-specific variable description-search-list.  By default, the
; search list "describe" will be used, which initially contains the
; databases "quickinfo" and your own database "~/describe", if you have
; created one.
;
; "quickinfo" is a system-wide database installed by the Emacs maintainer
; for use by everyone.  "~/describe" is your own description database, if
; you have one, in your home directory.  Your database will be placed on
; the search list ahead of the system-wide one, so your descriptions will
; be found first.  If you edit the description of a word, the new
; description is placed in the last database you added to the search list,
; which will normally be your "~/describe" database.  Thus, as far as you
; can tell, your descriptions replace those for the same word that might be
; in the system-wide database.  The system-wide database, of course, is not
; actually modified when you do this.
; 
; You can add another database at the head of the search list, so that it
; will be searched first and new descriptions will be added to it, by using
; move-to-head-of-search-list.
; 
;
;SEE ALSO
;   extend-database-search-list
;   databases	entry in Emacs Reference Manual
;
;BUGS
; 
; strange things happen when ^X-^D invoked on "^".  It seems to find the
; help entry properly, but thereafter newline is considered a word
; character!
; 
;LATER
; 
; provide a subsystem to allow easy dired-style editing of database
; entries.  Should use a general wordlist-editing mode that would be shared
; by dired, buffer-edit, and desword.  It, in turn, should use a subsystem
; manager that allows switching a buffer between a subsystem and a major
; mode, by remembering the buffer's subsystem and allowing the user to
; temporarily suspend it, returning the buffer to its previous major mode.
; 
;HISTORY
;----------------------------------------------------------------------

(setq-option-default &describe-show-full-key 0)

;----------------------------------------------------------------------
; functions that are possibly of general use
;----------------------------------------------------------------------

; returns as a string the word around or before dot in the current buffer
; 
(defun (get-word-in-buffer
    (save-excursion 
;	(end-of-word)
	(error-occurred (forward-character))
	(backward-word)
;	(if (error-occurred (re-search-reverse "[ \t]"))
;	    (beginning-of-file)
;	    (forward-character)
;	)
	(set-mark)
	(forward-word)
;	(if (error-occurred (re-search-forward "[ \t]"))
;	    (end-of-file)
;	    (backward-character)
;	)
	(region-to-string)
    )
))

;----------------------------------------------------------------------
; functions to invoke "search-list specific" functions (ugh).
;----------------------------------------------------------------------
(defun (#invoke-generate-key	$igk-name
    (setq $igk-name (concat "#" %desword-sl "-generate-key"))
    (if (error-occurred (function-type $igk-name))
	(#describe-generate-key (arg 1))
	(execute-mlisp-string (concat "(" $igk-name " \"" (arg 1) "\")" ))
    )
))
(defun (#invoke-fetch-entry	$ife-name
    (setq $ife-name (concat "#" %desword-sl "-fetch-entry"))
    (if (error-occurred (function-type $ife-name))
	(#describe-fetch-entry)
	(funcall $ife-name)
    )
))
(defun (#invoke-put-entry	$ipe-name
    (setq $ipe-name (concat "#" %desword-sl "-put-entry"))
    (if (error-occurred (function-type $ipe-name))
	(#describe-put-entry)
	(funcall $ipe-name)
    )
))
(defun (#invoke-entry-display-hook $idh-name
    (setq $idh-name (concat "#" %desword-sl "-entry-display-hook"))
    (if (error-occurred (function-type $idh-name))
	(#describe-entry-display-hook)
	(funcall $idh-name)
    )
))
(defun (#invoke-entry-edit-hook	    $ieh-name
    (setq $ieh-name (concat "#" %desword-sl "-entry-edit-hook"))
    (if (error-occurred (function-type $ieh-name))
	(#describe-entry-edit-hook)
	(funcall $ieh-name)
    )
))
(defun (#invoke-entry-creation-hook	    $ich-name
    (setq $ich-name (concat "#" %desword-sl "-entry-creation-hook"))
    (if (error-occurred (function-type $ich-name))
	(#describe-entry-creation-hook)
	(funcall $ich-name)
    )
))
(defun (#invoke-entry-presentation-hook	    $iph-name
    (setq $iph-name (concat "#" %desword-sl "-entry-presentation-hook"))
    (if (error-occurred (function-type $iph-name))
	(#describe-entry-presentation-hook)
	(funcall $iph-name)
    )
))
;----------------------------------------------------------------------
; default description database functions
;----------------------------------------------------------------------
(defun (#describe-generate-key
    (concat %desword-word)
))

; fetch-entry and put-entry return non-zero if error, zero if ok
(defun (#describe-fetch-entry
    (& 	(error-occurred (fetch-database-entry %desword-sl %desword-key))
	(error-occurred (fetch-database-entry %desword-sl
		(concat %desword-sl "words:" %desword-word)
			)
	)
    )
))

(defun (#describe-put-entry
    (widen-region)
    (error-occurred (put-database-entry %desword-sl %desword-key))
))

(defun (#describe-entry-display-hook
    (mark-node-body)
    (#info-fill-bindings @editor-client-buffer)
    (span-string-forward "\n")
    (if (& (is-bound &describe-briefly) &describe-briefly)
	(mark-line)
    )
    (narrow-region)
))

(defun (#describe-entry-edit-hook
    (beginning-of-file)
    (text-mode)
))

(defun (#describe-entry-creation-hook
    (erase-buffer)
    (widen-region)  ; do it in this order so we'll see if a bug causes us
		    ; to be called on a narrowed buffer with important text
    (text-mode)
))

; #describe-entry-presentation-hook is called to display the word description
; in the current buffer to the user.  An alternate presentation mechanism may
; be installed by replacing this definition.  Such an alternate mechanism can
; invoke #default-present-entry to perform the default presentation action.
;
(defun (#describe-entry-presentation-hook
    (#default-present-entry)
))

; #default-present-entry shows the given word description to the user in a
; typeout browser window.
; 
(defun (#default-present-entry
    (#insert-or-typeout 1 (current-buffer-name)
	(beginning-of-file)
	(if (& (buffer-size) (! (looking-at "[ \t\n]+")))
	    (line-to-top-of-window)
	    (insert-string "-- Empty --")
	)
    )
))

;----------------------------------------------------------------------
; General functions, used in all buffers
;----------------------------------------------------------------------

; return "pretty-print" representation of full entry key, including search 
; list and key.
(defun (#describe-pretty-key
    (if &describe-show-full-key
	(concat " (" (arg 1) "|" (arg 2) ")")
	""
    )
))
;----------------------------------------------------------------------
; return description strings of given words
;----------------------------------------------------------------------
(defun (#full-word-description	&describe-briefly
    (#word-description (arg 1 ": #full-word-description "))
))

(defun (#brief-word-description  &describe-briefly
    (setq &describe-briefly 1)
    (#word-description (arg 1 ": #brief-word-description "))
))

;----------------------------------------------------------------------
; display word descriptions
;----------------------------------------------------------------------


;======================================================================
; This version uses old-style describe-word, presenting it in a typeout
; window.  The descriptions are kept in databases that are not necessarily
; info databases.

; describe-word <word> [<body>]
; 
; presents a description of the given word to the user in a browser or
; editor window.  If given arguments, they are executed in the buffer after
; the description has been constructed but before it has been presented.
; This gives the caller a chance to augment or modify the description.
; 
(defun (describe-word	%desword-word    %desword-key	%desword-sl
	   $dw-buff
    (setq %desword-word  (arg 1 ": describe-word "))
    (setq %desword-sl    description-search-list)
    (setq %desword-key   (#invoke-generate-key %desword-word))
    (setq $dw-buff (#scratch-buffer-name "desword"))
    (temp-use-buffer $dw-buff
	(erase-buffer)
	(if prefix-argument-provided
	    (#edit-description-entry %desword-sl %desword-key)
	    (if (#invoke-fetch-entry)
		(if (&  enable-description-editing
			(confirm (concat "No description entry for "
					    %desword-word ", create? " )))
		    (#edit-description-entry %desword-sl %desword-key)
		    (progn
			(error-message 
			    (concat "No description for " %desword-word
				(#describe-pretty-key %desword-sl
				    %desword-key)))
		    )
		)
		(progn ;save-restriction
		    (beginning-of-file)
		    (set-mark)
		    (end-of-line)
		    (#invoke-entry-display-hook)
		    (progn-args 2)
		    (make-buffer-unmodified)
		    (#word-description-editor 1)
		    (#invoke-entry-presentation-hook)
		    (#word-description-editor 1)
		)
	    )
	)
    )
))

(defun (#word-description   %desword-word %desword-sl %desword-key $wd-buff
	   $rv
    (temp-use-buffer (current-buffer-name)
	(setq %desword-word (arg 1 ": #word-description "))
	(setq %desword-sl description-search-list)
	(setq %desword-key (#invoke-generate-key %desword-word))
	(setq $wd-buff (#scratch-buffer-name "desword"))
	(setq $rv
	    (temp-use-buffer $wd-buff
		(erase-buffer)
		(if (#invoke-fetch-entry)
		    ""
		    (progn
			(#invoke-entry-display-hook)
			(region-to-string)
		    )
		)
	    )
	)
	(delete-buffer $wd-buff)
	$rv
    )
))


;======================================================================
; This version presents the description in an info browser, and keeps all
; descriptions in info databases.
; It doesn't fully work yet.  See also describe.ml$#emacs-generate-key.
; 
; (defun (describe-word	%desword-word    %desword-key	%desword-sl
; 	   $dw-height
;     (setq %desword-word  (arg 1 ": describe-word "))
;     (setq %desword-sl    description-search-list)
;     (setq %desword-key   (#invoke-generate-key %desword-word))
; 
;     (save-window-layout "*info-saved-context*")
;     (info-go-node (#invoke-generate-key %desword-word))
;     (setq $dw-height (- (save-excursion (forward-paragraph)
; 			    (current-line-number))
; 			 (current-line-number)
; 		     )
;     )
;     (restore-window-layout "*info-saved-context*")
;     (overlay-top-window $dw-height)
;     (switch-to-buffer info-buffer)
;     (setq mode-string "type q to return")
;     (line-to-top-of-window)
; ))
; 
; (defun (#word-description   %desword-word %desword-sl %desword-key $wd-buff
; 	   $rv
;     (setq %desword-word (arg 1 ": #word-description "))
;     (setq %desword-sl description-search-list)
; 
;     (temp-use-buffer "*desword*"
; 	(info-fetch-node (#invoke-generate-key %desword-word))
; 	(error-occurred (info-execute-resource "OnEntry"))
; 	(#info-fill-bindings)
; 	(mark-node-body)
; 	(region-to-string)
;     )
; ))
;

;----------------------------------------------------------------------
; edit the description of the given word in the current buffer's
; description database
; 
(defun (edit-word-description	%desword-word %desword-sl %desword-key
    (setq %desword-sl description-search-list)
    (setq %desword-word (arg 1 ": edit-word-description (of word) "))
    (setq %desword-key (#invoke-generate-key %desword-word))
    (#edit-description-entry)
))

; edit the description named by search list and key
(defun (#edit-description-entry typeout-max-size
    (setq typeout-max-size -10)	    ; force window to 10 lines
    (#start-editor-window  "*word-description*"
		%preparing-to-edit
	(widen-region)
	(erase-buffer)
	(if (#invoke-fetch-entry)
	    (progn (#invoke-entry-creation-hook)
		    (message "New entry " (#describe-pretty-key
				    %desword-sl %desword-key))
	    )
	    (progn (if (& (! (interactive)) (>= (nargs) 3))
		       (#invoke-entry-edit-hook))
	    )
	)
	(line-to-top-of-window)
	; we set the description after fetching the entry because
	; the fetch-entry hook might change the key
	(#word-description-editor)
    )
    (novalue)
))

(declare-buffer-specific
    @desword-sl
    @desword-key
)

; #word-description-editor sets up the current-buffer for editing a word
; description.  This is used by edit-word-description and by describe-word.
; 
(defun (#word-description-editor
    (#enter-subsystem "#word-description-editor"
	(progn
	    (make-emacs-description-buffer)
	    (setq @desword-sl	%desword-sl)
	    (setq @desword-key	%desword-key)

	    (setq @editor-save-action	"#desword-update-entry")
	    (setq @editor-class-name	"word description")
	    (setq @editor-object-name	(concat 
		"description of " %desword-word
	    ))
	    (setq @editor-delete-buffer-on-exit 1)
	    (setq @editor-description (concat 
"You are editing the description of this word.  You got here by executing\n"
"the function edit-word-description.  When you exit this transient edit, the\n"
"description you leave in the buffer will be entered in the database.  It\n"
"will thereafter be displayed by describe-word-in-buffer when you ask it to\n"
"describe that word.  If you abort it, the description will not be updated.\n"
"Type %w" @editor-save-action " to update the entry\n"
"at any time without exiting the recursive edit.\n"
	    ))
	)
    )
))

; #desword-update-entry writes the word description in the current buffer to
; the database entry associated with the word.  This is installed as the
; @editor-save-action in word description buffers.
; 
(defun (#desword-update-entry	%desword-sl %desword-key
    (widen-region)
    (message "Updating " @editor-object-name)
    (setq %desword-sl @desword-sl)
    (setq %desword-key @desword-key)
    ; write the description to the entry %desword-key in the database
    ; %desword-sl
    (if (#invoke-put-entry)
	(error-message (last-error-message))
    )
))

(defun (describe-word-in-buffer	 $dwb-word
    (setq $dwb-word (get-word-in-buffer))
    (if prefix-argument-provided
	(edit-word-description $dwb-word)
	(describe-word $dwb-word)
    )
    (novalue)
))
    
(defun (set-description-search-list
    (setq description-search-list
	(get-tty-string ": set-description-search-list ")
    )
))

;----------------------------------------------------------------------
; search list editing.  This is generally useful for all databases, not
; just those used by the desword facility.
;----------------------------------------------------------------------

(defun (edit-description-search-list
    (edit-search-lists description-search-list)
))

(defun (list-search-lists   $lsl-sl
    (setq $lsl-sl (if (> (nargs) 0) (arg 1) ""))    
    (#insert-or-typeout (interactive) "*database-list*"
	(setq needs-checkpointing 0)
	(#search-list-editor)
	(&list-databases)
	; if given arg, remove all other lists
	(beginning-of-file)
	(if (length $lsl-sl)
	    ; if no such search list already, create empty entry
	    (if (error-occurred (re-search-forward (concat "^" $lsl-sl ":$")))
		(progn
		    (erase-buffer)
		    (insert-string $lsl-sl ":\n    ")
		)
		; else remove all others
		(progn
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
	(make-buffer-unmodified)
    )
))

; if given arg, edit that search list.  If given no args, edit all of them.
(defun (edit-search-lists    $esl-sl
    (setq $esl-sl (if (> (nargs) 0) (arg 1) ""))
    (#start-editor-window "*database-list*"
	(erase-buffer)
	(list-search-lists $esl-sl)
	(beginning-of-file)
    )
))

(defun (#search-list-editor
    (#enter-subsystem "#search-list-editor"
	(progn
	    (use-syntax-table "file-name")
	    (set-point-delete-hook		"#esl-delete-from-list")
	    (setq @editor-save-action		"#esl-update-from-list")
	    (setq @editor-class-name		"search lists")
	    (setq @editor-object-name		"search lists")
	    (setq @editor-description (concat
"This buffer contains a listing of one or more database search lists,\n"
"which initially reflects their current contents.  You can add or delete\n"
"files from any or all of the search lists.  When you exit, the \n"
"search lists will be updated to contain exactly the database\n"
"files you specified.\n"
"The listings are of the form\n"
"<search-list-name-1>\n"
"	<database-file-name-1>\n"
"	<database-file-name-2>\n"
"	<database-file-name-3>\n"
"<search-list-name-2>\n"
"	<database-file-name-1>\n"
"	<database-file-name-2>\n"
"	<database-file-name-3>\n"
"where the <search-list-name> must appear in column 1, and the\n"
"<database-file-name> must be preceded by whitespace.\n"
	    ))
	)
    )
))

; #esl-update-from-list is installed as the editor-save-action in
; #search-list-editor buffers.  It updates the search lists from the
; description in the buffer.
; This generates and executes MLisp code to build the search lists as given
; by the listing in the current buffer.
;
(defun (#esl-update-from-list	$sl $db
    (copy-current-buffer "*scratch*")
    (temp-use-buffer "*mlisp*" 	(setq needs-checkpointing 0) (erase-buffer))
    (temp-use-buffer "*scratch*"
	(setq needs-checkpointing 0)
	(beginning-of-file)
	(error-occurred (re-replace-string "[ \t]*(read only)[ \t]*" ""))
	; for each search list shown in the listing buffer
	(while (! (error-occurred (re-search-forward "^[^ \t]")))
	    (backward-character)
	    (set-mark)
	    (end-of-line)
	    (if (= (preceding-char) ':')
		(delete-previous-character))
	    (setq $sl (region-to-string))
	    (forward-character)
	    ; for each database in this search list
	    (while (looking-at "[ \t]+[^ \t\n]")
		(skip-blanks-forward)
		(set-mark)
		(end-of-line)
		(setq $db (region-to-string))
		(prepend-string-to-buffer "*mlisp*"
		    (concat "(move-to-head-of-search-list \""
					$sl "\" \"" $db "\")\n")
		)
		(error-occurred (forward-character))
	    )
	    (prepend-string-to-buffer "*mlisp*"
		(concat "(delete-search-list \"" $sl "\")\n")
	    )
	)
    )
    (temp-use-buffer "*mlisp*"
	(execute-mlisp-buffer)
    )
    (make-buffer-unmodified)
    (message "Updated search lists")
))

; #esl-current-search-list returns the name of the search list in which dot
; lies.
; 
(defun (#esl-current-search-list
    (save-excursion
	(if (! (looking-at "^[^ \t]"))
	    (re-search-reverse "^[^ \t]")
	)
	(get-word-in-buffer)
    )
))

(defun (#esl-delete-from-list
    (remove-from-search-list (#esl-current-search-list) (get-word-in-buffer))
    (kill-current-line)
    (message "Deleted " (get-word-in-buffer)
	    " from search list " (#esl-current-search-list )
    )
))


;----------------------------------------------------------------------
; database editing
;----------------------------------------------------------------------

; edit-database <database-file> presents the list of keys in the database that
; is currently on top of the given search list in an editor window.  You can
; examine and modify an entry in the database by moving dot onto the name
; of the entry and typing 'e' to edit it, or 'v' to view it.
; 
(defun (edit-database	$db
    (setq $db (arg 1 ": edit-database (database file) "))
    (#start-editor-window "*database-key-list*"
	(erase-buffer)
	(list-database-keys $db)

	(setq @editor-object-name $db)
	(#database-editor)
    )
))

; #database-editor sets up the current buffer for perusing the database whose
; keys are in the buffer.  This is called only from the edit-database object
; editor, and is not normally invoked directly by users.
; 
(defun (#database-editor
    (#enter-subsystem "#database-editor"
	(progn
	    (move-to-head-of-search-list "dbeditor" @editor-object-name)
	    (setq description-search-list "dbeditor")

	    (use-local-map	"@database-keymap")
	    (use-syntax-table	"database-key")		; not saved/restored!

	    (set-point-select-hook		"#dbedit-edit-entry")
	    (set-point-delete-hook		"#dbedit-delete-entry")

	    (setq @editor-class-name		"database entries")
	    (setq @editor-object-description	(concat
		"database " @editor-object-name
	    ))
	    (#do-point-keybindings)

	    (setq @editor-description (concat
"You are editing the keys in the database " @editor-object-name ".\n"
"You can examine or modify the contents of an entry in the database\n"
"by moving the cursor onto its name (using arrow keys, etc.) and\n"
"typing one of the following commands:\n\n"
"   e	edit the contents of the entry\n"
"   v	browse the contents of the entry without modifying\n"
"   d	delete this entry from the database\n"
	    ))
	)
    )
))

(defun (#dbedit-edit-entry
    (edit-word-description (get-word-in-buffer))
))

(defun (#dbedit-browse-entry
    (describe-word-in-buffer)
))

(defun (#dbedit-delete-entry
    (remove-database-entry description-search-list (get-word-in-buffer))
))

(with-local-map "@database-keymap"
    (local-bind-to-key "#dbedit-edit-entry"		"e")
    (local-bind-to-key "#dbedit-browse-entry"		"v")
    (local-bind-to-key "#dbedit-delete-entry"		"d")
    (local-bind-to-key "describe-editor-subsystem"	"?")
)

;----------------------------------------------------------------------
; obsolete code
;----------------------------------------------------------------------

; (defun (#desword-complain    typeout-more-prompt typeout-end-prompt
; 	(setq typeout-more-prompt "--Type space to see more--")
; 	(setq typeout-end-prompt "--Type space to continue--")
; 	(typeout-text
; "The default word description database "
; (concat database-directory "quickinfo") "\n"
; "has not been installed.  This was supposed to be done as part of the\n"
; "installation procedure.  Either the variable database-directory has not\n"
; "been set properly, or the 'quickinfo' database files have\n"
; "not been moved into that directory. See the Emacs Installation Guide\n"
; "for details.  A quick fix might be to set database-directory yourself\n"
; "to be the name of the directory where you know the database to be\n"
; "and load desword.ml."
; "You can safely ignore this error for now, but beware that describe-word\n"
; "and describe-word-in-buffer (^X-^D) may not work.\n\n"
; 	)
; ))

;----------------------------------------------------------------------
; setup code executed at load time
;----------------------------------------------------------------------


; Setup code is executed in Globalpro.ml

(novalue)
