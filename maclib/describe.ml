; describe.ml	    describe Emacs commands, variables, and recursive edits
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package gives access to on-line documentation for Emacs functions
; (i.e., interactive commands and MLisp functions) and variables
; by using the describe-word facility (desword.ml).
;
;SYNOPSIS
;
;   describe-function		describe an Emacs function
;
;   describe-variable		describe an Emacs variable
;
;   describe-major-mode		describe the current buffer's major mode
;
;   make-emacs-description-buffer   set up current buffer so that the
;				    describe-word functions look in the
;				    "emacs" database search list
;				    which contains the Emacs function and
;				    variable descriptions
;
;DESCRIPTION
;
; This package uses the describe-word facility provided by desword.ml to
; maintain and display documentation on Emacs commands and variables.
; Existing descriptions can be displayed by everyone.  Users with write
; permission on the description databases can edit the existing
; descriptions and add descriptions for new functions or variables.  Each
; user can also create their own private database to hold descriptions of
; functions and variables that they create.
;
; The search list called "emacs" is set up to point to databases that
; contain these descriptions.  The system-wide info database, which is also
; used by the info command (see info.ml) is distributed with Emacs and
; is installed in a system directory where it is accessible by all users.
; If the user has a database called "emacs" in their home directory, that
; directory will be placed at the head of the emacs search list, so that
; descriptions will be fetched from there rather than from the system-wide
; database, if possible, and new descriptions will be added to ~/emacs.
;
; Buffers in elec-mlisp-mode are set up so that the describe-word functions
; (such as describe-word-in-buffer, bound to ^X-^D) will look in the emacs
; database.  Help buffers created by apropos are also set up this way,
; so you can type ^R at the typeout window to edit the help buffer,
; move to a function or variable you are interested in, and type ^X-^D to
; see its description.  When you are done, type ^C to exit the recursive
; edit on the typeout window.  
; 
; If you have a mouse, you can also get a description of a word just by
; pointing at it and clicking the "select" button (middle).  This invokes
; the buffer's "point-select" hook function, which has been set up to be
; describe-word-in-buffer with the "emacs" description database.  See
; point.ml for more details.
; 
; To set up a buffer so that ^X-^D describes Emacs words, switch to that
; buffer and invoke make-emacs-description-buffer.  This sets the
; description-search-list to "emacs" and sets up the current syntax table
; so that characters that can make up MLisp token names are
; word-constituents.  It also makes sure that  describe-word-in-buffer
; is installed as the point-select hook.
; 
;SEE ALSO
;   desword.ml
;   info.ml
;   point.ml
;
;FILES
;   (concat database-directory "info")
;		    the system-wide info database
;   ~/emacs.???	    database "emacs" in user's home directory
;   
;-----------------------------------------------------------------------------

;----------------------------------------------------------------------
; major mode descriptions
;----------------------------------------------------------------------

(defun (describe-major-mode
    $major-mode	$major-comment-mode $local-map
    $comment-begin $comment-end $prefix-string $buf
    
    ; uncomment these two lines to have describe-major-mode show the short
    ; descriptions of all the local keybindings
    ;    bindings-show-description
    ;    (setq bindings-show-description 1)
    
    ; make copies of the buffer-specific variables before leaving buffer
    (setq $major-mode major-mode)
    (setq $major-comment-mode major-comment-mode)
    (setq $local-map (current-local-keymap))
    (setq $comment-begin comment-begin)
    (setq $comment-end comment-end)
    (setq $prefix-string prefix-string)
    (setq $buf (current-buffer-name))
    (temp-use-buffer "*key-bindings*"
	(erase-buffer)
	(&list-local-bindings $buf)
    )
    
    (message-for 0 "Getting description of major mode " $major-mode "...")
    (use-typeout-window  "*major-mode*"
	(setq @editor-object-name "description of major mode")
	(erase-buffer)
	(insert-string
"The buffer " $buf " is editing text using the major mode " $major-mode ".\n"
"Comments are edited in the sub-mode " $major-comment-mode ".\n"
"(The proper sub-mode is selected automatically.)\n"
;"Invoking " (how-to-invoke "switch-context") 
;" will select the proper one of these.\n"
	)
	(if (length $comment-begin)
	    (insert-string 
		"Comment delimiters are '" 
		(quote-mlisp-string $comment-begin)
		"' and '" 
		(quote-mlisp-string $comment-end)
		"'\n"
	    )
	)
	(if (length $prefix-string)
	    (insert-string
"Prefix string is " $prefix-string "\n"
	    )
	)
	(insert-string "\n"
	    (#full-function-description $major-mode) "\n"
	)
	(if (!= $local-map "nothing")
	    (progn 
		(yank-buffer "*key-bindings*")
		(make-emacs-description-buffer)
	    )
	)
	(beginning-of-file)
    )
))

(defun (how-to-invoke	    $where
    (if (= "" (setq $where (where-is-bound (arg 1))))
	(arg 1)
	(concat (arg 1) " (" $where ")")
    )
))

;----------------------------------------------------------------------
; database-specific functions for describe-word
;----------------------------------------------------------------------

; #emacs-generate-key constructs an initial guess as to what the key for the
; given word will be.  It would probably be more efficient to guess "function"
; instead of "emacs" since the latter almost always loses.
;

; This version is for old-style word description in a typeout window.
(defun (#emacs-generate-key (concat "emacs:" %desword-word)))

; This version presents the description in an info browser.
; (defun (#emacs-generate-key $set
;     (temp-use-buffer "*scratch*"
; 	(&  (error-occurred (fetch-database-entry %desword-sl
; 		    (concat (setq $set "function") ":" %desword-word)))
; 	    (error-occurred (fetch-database-entry %desword-sl
; 		    (concat (setq $set "variable") ":" %desword-word)))
; 	    (error-occurred
; 		(if (= ".ml" (substr %desword-word -3 4))
; 		    (setq %desword-word
; 			(substr %desword-word 1 -3)))
; 		(fetch-database-entry %desword-sl
; 		    (concat (setq $set "library") ":" %desword-word)))
; 	)
;     )
;     (concat "(" $set ")" %desword-word)
; ))

; This is invoked to fetch the entry from the database.  Upon entry,
; %desword-key will have been set via #emacs-generate-key.  Here we try
; various partitions ("function:", "variable:", "library:") until we find
; the entry, and set %desword-key to the key under which we actually found
; it.  Return zero if success, nonzero if failure.
; 
(defun (#emacs-fetch-entry
    (&	(error-occurred (fetch-database-entry %desword-sl %desword-key))
	(error-occurred (fetch-database-entry %desword-sl
		    (setq %desword-key (concat "function:" %desword-word))))
	(error-occurred (fetch-database-entry %desword-sl
		    (setq %desword-key (concat "variable:" %desword-word))))
	(error-occurred
	    (if (= ".ml" (substr %desword-word -3 4))
		(setq %desword-word
		    (substr %desword-word 1 -3)))
	    (fetch-database-entry %desword-sl
		    (setq %desword-key (concat "library:" %desword-word))))
    )
))

; Here we assume that %desword-key has already been properly set by
; the fetch-entry or entry-creation hook.
; 
(defun (#emacs-put-entry
    (widen-region)
    (error-occurred (put-database-entry %desword-sl %desword-key))
))

; This is invoked when a new entry is created.  The current buffer will be
; the one in which the entry is being edited.  Whatever we leave in the
; buffer here will be the initial contents of the entry to be edited.
; Note that we are free to change %desword-key.
;
(defun (#emacs-entry-creation-hook  $ech-type
	(text-mode)
	(make-emacs-description-buffer)
	(setq $ech-type (substr (get-tty-string 
		       (concat "is " %desword-word 
				" a function, variable, or library? "))
		    1 1))
	(setq $ech-type
	    (if (= $ech-type "v") "variable"
		(= $ech-type "l") "library"
		"function"
	    )
	)
	(setq %desword-key (concat $ech-type ":" %desword-word))
;	(fetch-database-entry %desword-sl (concat "template:" $ech-type))
	(insert-string "Node: " %desword-word "\n\n")
))

; #emacs-entry-display-hook is now the same as the default
; #describe-entry-display-hook.
; 
; (defun (#emacs-entry-display-hook
;     (mark-node-body)
;     (#info-fill-bindings @editor-client-buffer)
;     (span-string-forward "\n")
;     (if (& (is-bound &describe-briefly) &describe-briefly)
; 	(mark-line)
;     )
;     (narrow-region)
; ))

(defun (#emacs-entry-edit-hook
	(progn (next-line) (next-line) (beginning-of-line))
	(text-mode)
	(make-emacs-description-buffer)
))

; set up the current buffer so describe-word looks in "emacs" database
; for emacs function and variable descriptions
(defun (make-emacs-description-buffer
    (use-syntax-table "mlisp")
    (modify-syntax-entry "w    -&#_%^|!@$*.")
    (modify-syntax-entry "     :")
    (setq description-search-list "emacs")
    (set-point-delete-hook "execute-mlisp-word-in-buffer")
    (set-point-select-hook "describe-word-in-buffer")
))

; executes the mlisp function whose name lies around dot
; 
(defun (execute-mlisp-word-in-buffer
    (funcall (get-word-in-buffer))
))


;----------------------------------------------------------------------
; display function and variable descriptions
;----------------------------------------------------------------------
(defun (describe-function $df-word  $df-key description-search-list
	   &describe-briefly
    ; use our own local binding to avoid trashing current buffer's own
    (setq description-search-list "emacs")
    (setq $df-word
	(if (interactive)
	     (get-tty-command ": describe-function ")
	     (arg 1))
    )
    (if prefix-argument-provided
	(if (> 0 prefix-argument)
	    (info-describe-function $df-word)
	    (pass-prefix-argument (describe-word $df-word))
	)
	(progn 
	    (setq $df-key (where-is-bound $df-word))
	    (describe-word $df-word
		(if (length $df-key)
		    (progn
			(beginning-of-file)
			(insert-string
			    $df-word " may be invoked by " $df-key " :\n"
			)
		    )
		)
	    )
	)
    )
    (novalue)
))
(synonym-function "describe-function" "describe-command")

(defun (describe-variable	    $dv-value  $dv-default
	   &describe-briefly  $dv-word description-search-list
    (setq description-search-list "emacs")
    (setq $dv-word
	(if (interactive)
	    (get-tty-variable ": describe-variable ")
	    (arg 1)))
    (setq &describe-briefly prefix-argument-provided)
    (setq $dv-value (execute-mlisp-string $dv-word))
    (setq $dv-default (get-default $dv-word))
    (if prefix-argument-provided
	(info-describe-variable $dv-word)
	(describe-word $dv-word
	    (beginning-of-file)
	    (insert-string $dv-word " is now set to " $dv-value
		" , default " $dv-default " .\n"
	    )
	)
    )
    (novalue)
))

(defun (describe-library	$buf
    (save-window-excursion
	(edit-library (arg 1 ": describe-library "))
	(setq $buf (current-buffer-name))
	(save-restriction
	    (#insert-or-typeout (interactive)  (current-buffer-name)
		(beginning-of-file)
		(set-mark)
		(re-search-forward "^[^;]")
		(beginning-of-line)
		(narrow-bounds-region)
		(exchange-dot-and-mark)
	    )
	)
    )
))

;----------------------------------------------------------------------
; Editing function definitions
;----------------------------------------------------------------------

; edit-function-definition presents the source code that defines the given
; Emacs function.  If you change the function definition, you may store the
; updated version so that others at your site will see it.  Later, you will be
; able to store it so that only you will see the new definition.
; 
; NOTE: for now this uses the default tag table, so you have to tag the
; files in the MLisp library directory for this to work.
; 
(defun (edit-function-definition    $efd-func
    (setq $efd-func (if (interactive) 
			(get-tty-command ": edit-function-definition ")
			(arg 1)
		    )
    )
    (goto-tag $efd-func 1)
))


; get-function-comment returns, as a string, the comment that precedes the
; definition of the given Emacs function in the source code that defines it.
; 
(defun (get-function-comment	$func
    (setq $func (arg 1 ": get-function-comment "))
    (switch-to-frame (current-frame)
	(save-excursion
	    (goto-tag $func 1)
	    (set-mark)
	    (while (& (! (bobp))
			  (progn 
			    (previous-line)
			    (beginning-of-line)
			    (looking-at ";")	;
			)
		   )
	    )
	    (next-line)
	    (beginning-of-line)
	    (if (looking-at ";")	;
		(progn
		    (copy-region-to-buffer "*scratch-1*")
		    (temp-use-buffer "*scratch-1*"
			(elec-mlisp-mode)
			(mark-whole-buffer)
			(uncomment-region)
			(region-to-string)
		    )
		)
		(concat "Sorry, no description for " $func)
	    )
	)
    )
))

;----------------------------------------------------------------------
; Functions that return description strings.  These are used mainly by hook
; functions (e.g. #function-apropos-hook).
;----------------------------------------------------------------------

(defun (#full-function-description   description-search-list
    (setq description-search-list "emacs")
    (#full-word-description  (arg 1 ": full-function-description "))
))

(defun (#brief-function-description  description-search-list
    (setq description-search-list "emacs")
    (#brief-word-description (arg 1 ": brief-function-description "))
))

; variable description

(defun (#full-variable-description   description-search-list
    (setq description-search-list "emacs")
    (#full-word-description  (arg 1 ": #full-function-description "))
))

(defun (#brief-variable-description  description-search-list
    (setq description-search-list "emacs")
    (#brief-word-description (arg 1 ": #brief-function-description "))
))

(novalue)
