; editvar.ml	edit values of Emacs options, environment vars, etc.
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; These are convenient ways to change the values of variables simply by
; editing the existing values.  edit-variable offers the current value of an
; Emacs variable in a transient recursive edit window, and updates its value
; with what you leave in the buffer when you exit the recursive edit.
; edit-environment-variable similarly edits the value of an environment
; variable, as inherited from the invoking SHELL and passed on to child
; processes (e.g.  shell windows).  edit-options presents a list of many
; variables along with their values, and permits you to change any or all of
; them at once.
; 
;SYNOPSIS
;   edit-variable		interactively edits an Emacs variable
;   edit-environment-variable	interactively edits an environment variable
;   edit-options		interactively edits many variables at once
;
;DESCRIPTION
;
; edit-variable     prompts for the name of a variable, which must already
; 		    exist.  It then starts a recursive edit, in a transient
; 		    window, on the contents of that variable.  The current
; 		    value of that variable will be placed in a buffer,
; 		    which you can then edit.  When you are done editing,
; 		    type ^C (or otherwise exit the recursive edit).
; 		    Whatever you left in that buffer will be assigned to
; 		    the variable as its new value.  If you abort the
; 		    recursive edit (via ^]), the variable will be
; 		    unchanged.
;
; edit-environment-variable
; 		    prompts for the name of an environment variable, which
; 		    need not already exist.  It then starts a recursive
; 		    edit, in a transient window, on the value of that
; 		    environment variable.  The current value of that
; 		    variable, if any, will be placed in a buffer, which you
; 		    can then edit.  When you are done editing, type ^C (or
; 		    otherwise exit the recursive edit).  Whatever you left
; 		    in that buffer will be assigned to the variable as its
; 		    new value.  If you abort the recursive edit (via ^]),
; 		    the variable will be unchanged.  The new value will
; 		    thereafter be returned by the Emacs function getenv,
; 		    and will be placed in the environment of new processes
; 		    started by Emacs.  This is handy for editing the value
; 		    of PATH.
;
; edit-options	    prompts for a string and enters a recursive edit on a list
; 		    of all variables whose names contain that string and their
; 		    values.  You can use normal editing commands to change the
; 		    value of any or all the variables.  When you exit the
; 		    recursive edit, the variables will be set to the values you
; 		    leave in the buffer.  You can avoid changing a variables
; 		    value by deleting it from the listing, e.g.  with
; 		    kill-to-end-of-line.  When invoked non-interactively,
; 		    accepts more than one string argument, and edits all
; 		    variables whose names contain any of those strings.
; 
;BUGS
; 
; edit-variable coerces the variable to be a string.  If it is really an
; integer, it will be coerced back to integer the next time something
; references it.  so this won't normally cause a problem.
; 
; There is no easy way to edit the default value of a buffer-specific
; variable.
; 
;SEE ALSO
;   typeout.ml	for #start-editor-window
;----------------------------------------------------------------------

(defun (edit-variable $vname $value
    (setq $vname (if (interactive)
		    (get-tty-variable ": edit-variable ")
		    (arg 1)))
    (if (error-occurred (setq $value (execute-mlisp-string $vname)))
       (error-message
	   "Can't edit unbound variable \"" $vname "\"")
    )
    (#start-editor-window "*edit-variable*"
	(setq @editor-class-name	"variable")
	(setq @editor-object-name	$vname)
	(setq @editor-save-action	"#editvar-update-variable")
	(setq @editor-description	(concat
"This recursive edit was called from the function edit-variable.\n"
"You are editing the value of the variable " @editor-object-name ".\n"
"When you exit the edit via %w" @editor-exit-action
" , the variable will\n"
"be set to the string that you leave in the buffer.\n"
	))
	(erase-buffer)
	(insert-string $value)
	(beginning-of-file)
    )
    (novalue)
))					; end of edit-var

; #editvar-update-variable updates the value of the variable named by
; @editor-object-name in the buffer named by @editor-client-buffer.  The new
; value will be the contents of the current buffer.  This is installed as
; the editor-save-action in edit-variable buffers.
; 
(defun (#editvar-update-variable	$vname $value
    (message "Updating definition of " @editor-object-name)
    (mark-whole-buffer)
    (setq $vname @editor-object-name)
    (setq $value (region-to-string))
    (temp-use-buffer @editor-client-buffer
	(set $vname $value)
    )
    (make-buffer-unmodified)
))

(defun (edit-environment-variable   $vname
    (setq $vname (arg 1 ": edit-environment-variable (named) "))
    (#start-editor-window "*var-scratch*"
	(setq @editor-class-name	"environment variable")
	(setq @editor-object-name	$vname)
	(setq @editor-save-action	"#editvar-update-env-var")
	(setq @editor-description (concat
"Editing environment variable " @editor-object-name "\n"
"You got here by invoking the function edit-environment-variable.\n"
"You are editing the value of the environment variable "
@editor-object-name ".\n"
"When you exit the edit via %w" @editor-exit-action
" , its value will be set to the string\n"
"that you leave in the buffer.  Thereafter, that value will be accessible\n"
"within Emacs via the getenv function, and will be placed in the\n"
"environment of subprocesses started by Emacs.\n"
	))
	(erase-buffer)
	(error-occurred (insert-string (getenv @editor-object-name)))
	(beginning-of-file)
    )
))

; #editvar-update-env-var updates the value of the environment variable
; given by @editor-object-name to be the string in the current buffer.
; This is installed as the editor-save-action in edit-environment-variable
; buffers.
; 
(defun (#editvar-update-env-var
    (message "Updating definition of " @editor-object-name)
    (mark-whole-buffer)
    (putenv @editor-object-name (region-to-string))
    (make-buffer-unmodified)
))

;----------------------------------------------------------------------
; edit-options edits the values of many variables at once
;----------------------------------------------------------------------


(defun (list-options	    $i	$substr  %show-internal-variables
    (setq %show-internal-variables prefix-argument-provided)
    (#insert-or-typeout (interactive) "*options*"
	(#option-list-editor)
        (erase-buffer)
	(setq $i 1)	    ; skip first arg
	(while
	    (progn
		(setq $substr (arg $i ": list-options (containing string) "))

		(set-variable-apropos-hook "#edopt-variable-apropos-hook"
		    (variable-apropos $substr)
		)
		(<= (++ $i) (nargs))    ; do while this is true; it is
		; not if interactive 
	    )
	)
    )
))

; edit-options presents a list of the option variables whose names contain the
; given string
; 
(defun (edit-options	$substr	    %show-internal-variables $i $edopt-buf
    (setq %show-internal-variables prefix-argument-provided)
    (setq $edopt-buf (current-buffer-name))
    (temp-use-buffer "*options*"
        (erase-buffer)
    )
    (setq $i 1)	    ; skip first arg
    (while
        (progn
            (setq $substr (arg $i ": edit-options (containing string) "))
           
	    (set-variable-apropos-hook "#edopt-variable-apropos-hook"
		(variable-apropos $substr)  ; collects list in *options*
	    )
            (<= (++ $i) (nargs))    ; do while this is true; it is
				    ; not if interactive 
        )
    )

    (#start-editor-window "*options*"
	(#option-list-editor)
	(beginning-of-file)
    )
))


(defun (#edopt-variable-apropos-hook
	$evah-str
    (if (|  %show-internal-variables
	    (! (index "_@#%$&" (substr (_apropos-match) 1 1))))
	(temp-use-buffer "*options*"
	    (insert-string (_apropos-match))
	    (slide-to-column 28)
	    (insert-character ' ')
	    (set-mark)
	    (setq $evah-str (_apropos-auxiliary))
	    (if (= """" (substr $evah-str 3 1))
		(insert-string
		    """" 
		    (quote-mlisp-string
			(substr $evah-str 4 (- (length $evah-str) 4)))
		    """"
		)
		(insert-string $evah-str)
	    )
;	    (insert-string (_apropos-auxiliary))
            ; TpB Fix for carriage returns in variable values
            (narrow-region)
            (beginning-of-file)
            (error-occurred (replace-string "\n" "\\n"))
            (end-of-file)
            (widen-region)
	    (exchange-dot-and-mark)
	    (if (looking-at "[BG] ")
		(provide-prefix-argument 2 (delete-next-character)))
	    (end-of-line)
	    (newline)
	)
    )
))

;----------------------------------------------------------------------
; option list editor
;----------------------------------------------------------------------

; #option-list-editor sets up the current buffer to edit a list of option
; variable settings, as produced by variable-apropos.  This is used internally
; by edit-options.  It is not usually invoked directly by users.
; 
(defun (#option-list-editor
    (#enter-subsystem "#option-list-editor"
	(progn
	    (make-emacs-description-buffer) ; this sets point-select-hook!
	    (set-point-select-hook	"#edopt-select")
;	    (set-point-delete-hook	"kill-current-line")
	    (set-point-delete-hook	"#edopt-revert-to-default")
	    (local-rebind "#edopt-revert-to-default" "make-buffer-unmodified")

	    (setq @editor-save-action	"#update-option-values")
	    (setq @editor-class-name	"option variables")
	    (setq @editor-object-name	(concat
		"options of buffer " @editor-client-buffer
	    ))
	    (setq @editor-description (concat
"You are editing the values of the variables shown in the buffer.\n"
"When you exit the edit via %w" @editor-exit-action
" , their values will be set to the ones\n"
"that you leave in the buffer.\n"
	    ))
	    (setq wrap-long-lines 0)
	)
    )
))

(defun (#update-option-values	$edopt-buf
    (setq $edopt-buf @editor-client-buffer)
    (copy-current-buffer "*scratch*")
    (temp-use-buffer "*scratch*"
	(beginning-of-file)
	(if (buffer-size)
	    (progn
		(insert-string
		    "(temp-use-buffer \"" $edopt-buf "\")\n")
		(re-replace-string "^." "(setq &")
		(re-replace-string ".$" "&)")
		(execute-mlisp-buffer)
	    )
	)
    )
    (make-buffer-unmodified)
    (message "Updated option values of buffer " @editor-client-buffer)
))

; This is installed as the point-select action in option list editor buffers.
; When invoked with dot on the name of an option variable, it shows a
; description of the option.  When invoked on an option value, it toggles it
; if it is a boolean (1 or 0).
; 
(defun (#edopt-select	$n $orig-dot
    (setq $orig-dot (dot))
    (end-of-line)
    (set-mark)
    (beginning-of-line)
    (re-search-forward "[ \t]")
    (skip-blanks-forward)
    (if (>= $orig-dot (dot))
	(if (looking-at "\"*\\([0-1]\\)")
	    ; toggle numeric variable
	    (progn
		(region-around-match 1)
		(setq $n (region-to-string))
		(erase-region)
		(insert-string (- 1 $n))
	    )
	)
	(progn 
	    (beginning-of-line)
	    (pass-prefix-argument (describe-word-in-buffer))
	)
    )
    (goto-character $orig-dot)
))

; #edopt-revert-to-default replaces the value shown in the
; option-list-editor buffer with the default value of the variable.
; 
(defun (#edopt-revert-to-default	$varname    $orig-dot
    (setq $orig-dot (dot))
    (beginning-of-line)
    (set-mark)
    (break-string-forward " \t")
    (setq $varname (region-to-string))
    (skip-blanks-forward)
    (set-mark)
    (end-of-line)
    (erase-region)
    (insert-string (get-default $varname))
    (goto-character $orig-dot)
))

