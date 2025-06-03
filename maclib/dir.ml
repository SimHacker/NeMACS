; dir.ml    a directory stack editor
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;   This could be called a directory editor, except that it makes no
;   pretense of manipulating directory contents themselves.  Rather,
;   it aids movement around from one directory to another.
;
;   The "Directory list" buffer serves as the analog of the C shell's
;   directory stack.  The current working directory always appears as
;   the first entry of this buffer.
;
;   Primary entry points:
;	#dir-shell-cd	A replacement for the #shell-default-cd function of
;			process.ml.  See below for details.
;
;	dir-delete-directory
;	dir-cd		These two are locally bound in the "Directory list"
;			buffer.  The first removes the directory given by the
;			current line from the list.  The second changes emacs's
;			working directory to the current line's entry.
;
;   Dependencies:
;	cd				from pwd.ml
;	kill-current-line		from common.ml
;	#process-newline		from process.ml
;	use-typeout-window		from typeout.ml
;
;	@shell-cd-abbrev-hook		from process.ml
;
;   Configuration:
;	dir-edit-discard
;			Affects the behavior of the pushback subcommand of
;			the #dir-shell-cd function.  When nonzero, when an
;			entry is pushed back as input for further editing
;			it is also removed from the directory list.  When
;			zero, the entry is retained in the directory list.
;
;	#dir-hook	This function is invoked after setup is complete,
;			while in the "Directory list" buffer and with the
;			"dir-local-keymap" keymap in effect.  (For
;			compatibility with previous versions, the name
;			`dir-hook' is also accepted.)
; 
;   To install #dir-shell-cd in place of #process-shell-default-cd, add the
;   following line to your #shell-hook function.
;	(setq @shell-cd-abbrev-hook "#dir-shell-cd")
;   Alternatively, make sure that dir.ml is loaded before process.ml.
;
; Make sure the package that defines the directory stack buffer ("Directory
; list") and its associated basic primitives (#dirs-get-directory and
; #dirs-update-list) is at hand.
(load "pwd.ml")


; Change emacs's working directory and that of the process in the
; "shell" buffer by interactively accepting and interpreting commands.
;
; This function is intended to be bound to a hooked abbreviation
; for "cd" from within the "shell" buffer.
;
; Dir-shell-cd coordinates the execution of several subcommand functions.
; Their names all start with the common prefix ".dir-shell-cd-".  They are
; described below.  The keymap "@dir-shell-cd-keymap" holds their bindings,
; defaults for which are set in the initialization code at the end of this
; file.
;
; The commands are:
;   abort	Bail out and do nothing.
;   rotate	Advance to the next directory in the "Directory list" buffer.
;   doit	Change directory to the current "Directory list" entry.
;   delete	Delete the current "Directory list" entry.
;   pushback	Push the current entry back as input, so that it can be edited.
;		If dir-edit-discard is true, the entry is also removed from
;		the directory list.
;   help	Print out a help message.
;   default	Push back the input and get a directory name in the Minibuf.
;
; The contents of the "Directory list" buffer are linearized and
; displayed in the subject buffer's mode line.
(defun (#dir-shell-cd
    %dir-abort %dir-ind %dir-list %dir-casualties %dir-newdir %keystrokes
    $oldmode $subcommand

    ; Collect the new directory's name.
    (setq $oldmode mode-line-format)
    ; We have to use an intermediate variable to hold the directory list,
    ; because mode-line-format is limited to 120 characters.  Sigh...
    (setq %dir-list (dir-string-list))
    (setq mode-line-format %dir-list)
    (setq %dir-newdir "")
    (setq %dir-casualties "")
    (setq %dir-abort 0)
    (while (& (= %dir-newdir "") (! %dir-abort))
	(setq %dir-ind (index %dir-list " "))

	; Dispatch to one of the subcommands by obtaining a keystroke sequence
	; through the keymap that binds them.  The variable %keystrokes records
	; how we got to the command in question.
	; -	We use this technique rather than a recursive edit to get
	;	the cursor down into the Minibuf, where the prompt is.
	; -	The use-global-map call shouldn't be necessary below,
	;	but get-tty-keys is buggy.
	(use-local-map "@dir-shell-cd-keymap"
	(use-global-map "@dir-shell-cd-keymap"
	    (error-occurred
		(setq $subcommand ".dir-shell-cd-abort")
		(setq %keystrokes (get-tty-keys ": cd "))
		(setq $subcommand (local-binding-of-key %keystrokes))
	    )
	)
	)
	(funcall $subcommand)

	; Update the mode line.
	(setq mode-line-format %dir-list)
    )

    ; Switch to the newly-obtained directory;
    (if	(! %dir-abort)
	(progn
	    (if	(error-occurred (cd %dir-newdir))
		(temp-use-buffer "Directory list"
		    (setq %dir-abort 1)
		    ; Record it at the end of the "Directory list", so that
		    ; it can be edited.
		    ;	It might be worth adding a configuration variable
		    ;	controlling whether to stick it at the end or
		    ;	(close to) the beginning.  Note that it can't go
		    ;	at the very start because #dirs-update-list maintains
		    ;	the invariant that the first entry is always the
		    ;	current working directory.
		    (temp-use-buffer "Directory list")
		    (end-of-file)
		    (insert-string %dir-newdir "\n")
		    (previous-line)
		)
		(progn
		    ; Coordinate the new directory with the shell.
		    (insert-string " " (working-directory))
		    (#process-newline)
		)
	    )

	    ; Record changes in the "Directory list" buffer.
	    (#dirs-update-list %dir-casualties)
	)
    )

    ; If we aborted, there's still some cleanup to do.
    (if	%dir-abort
	(progn
	    ; Obliterate the abortive cd command.
	    (delete-previous-word)
	    (message "There is no such directory.")
	)
    )

    (setq mode-line-format $oldmode)

    ; Don't insert the character that triggered the abbreviation.
    ; We've taken care of it already.
    0
))


;
; Functions implementing the subcommands defined by #dir-shell-cd.
;	They are all designed to be invoked only from within #dir-shell-cd.
;	They use local variables defined there.
;

; Bail out of #dir-shell-cd.
(defun (.dir-shell-cd-abort
    (setq %dir-abort 1)
))

; Push the current entry back as input.
;   If dir-edit-discard is true, we delete it from the directory list as well.
(defun (.dir-shell-cd-pushback
    (if	(> %dir-ind 1)
	; If there are no entries, do nothing.
	(progn
	    $d

	    (setq $d (substr %dir-list 1 (- %dir-ind 1)))
	    (if	dir-edit-discard
		(progn
		    (setq %dir-casualties
			(concat
			    (substr %dir-list 1 %dir-ind)
			    %dir-casualties
			)
		    )
		    (setq %dir-list
			(substr %dir-list (+ %dir-ind 1) (length %dir-list))
		    )
		)
	    )
	    (push-back-string $d)
	    ; At this point we can return.  The input we've pushed will
	    ; be handled at the top of the command dispatching loop.
	)
    )
))

; Use the current directory list entry.
(defun (.dir-shell-cd-doit
    (setq %dir-newdir (substr %dir-list 1 (- %dir-ind 1)))
    (message "doit")
))

; Rotate the contents of the directory list, moving the (current) first
; entry to the end.
(defun (.dir-shell-cd-rotate
    ; Note that %dir-list always ends with a blank.
    (if	(!= %dir-ind (length %dir-list))
	(setq %dir-list
	    (concat
		(substr %dir-list (+ %dir-ind 1) (length %dir-list))
		(substr %dir-list 1 (- %dir-ind 1))
		" "
	    )
	)
    )
))

; Print out a help message.
(defun (.dir-shell-cd-help
    (use-typeout-window "Help"
	(progn
	    (erase-buffer)
	    (.dir-insert-help-string ".dir-shell-cd-abort"
		"quit with no change"
	    )
	    (.dir-insert-help-string ".dir-shell-cd-doit"
		"cd to first directory in list"
	    )
	    (.dir-insert-help-string ".dir-shell-cd-rotate"
		"rotate list, bringing next entry to first position"
	    )
	    (.dir-insert-help-string ".dir-shell-cd-delete"
		"delete first entry of list"
	    )
	    (.dir-insert-help-string ".dir-shell-cd-pushback"
		"push current entry into Minibuf for editing"
	    )
	    (.dir-insert-help-string ".dir-shell-cd-help"
		"get this message"
	    )
	    (insert-string "else")
	    (to-col 13)
	    (insert-string
		"use as the first character of text for a new list entry"
	    )
	    (beginning-of-file)
	)
    )
))

; Delete the current directory list entry.
(defun (.dir-shell-cd-delete
    (setq %dir-casualties
	(concat (substr %dir-list 1 %dir-ind) %dir-casualties)
    )
    (setq %dir-list (substr %dir-list (+ %dir-ind 1) (length %dir-list)))
))

; Push back the input that invoked this function
; and get the new directory's name from the Minibuf.
(defun (.dir-shell-cd-default
    (push-back-string %keystrokes)
    (if	(error-occurred (setq %dir-newdir (get-tty-file ": cd ")))
	(setq %dir-abort 1)
    )
))

;
; Auxiliary functions for the above:
;

; Generate a line of help message text.
(defun (.dir-insert-help-string
    (use-local-map "@dir-shell-cd-keymap"
	(insert-string (where-is-locally-bound (arg 1)))
    )
    (to-col 13)
    (insert-string (arg 2) "\n")
))


; Change to the directory indicated by the current position
; in the "Directory list" buffer.
(defun (dir-cd
    $err $msg

    (if	(= (current-buffer-name) "Directory list")
	(progn
	    $dc-newd

	    ; Change to the new directory.
	    ;	We use cd rather than change-directory because we
	    ;	want the benefit of the cdpath variable.
	    (setq $dc-newd (#dirs-get-directory))
	    (setq $err (error-occurred (cd $dc-newd)))
	    (setq $msg (last-error-message))

	    ; Move the new directory to the beginning of the list.  Since
	    ; directory's name may not have appeared in canonical form, we zap
	    ; the name as presented from the list.
	    (#dirs-update-list $dc-newd)

	    (if $err (error-message $msg))

	    ; Coordinate current directory with the "shell" buffer.
	    (dir-set-shell-directory)
	    (beginning-of-file)
	)
    )
))

; Remove the directory indicated by the current line from the directory
; list.  However, maintain the invariant that the first entry is always
; the current directory.
; 
(defun (dir-delete-directory
    (if	(= (current-buffer-name) "Directory list")
	(progn
	    ; Obtain the deletion argument for #dirs-update-list from
	    ; the current line.
	    (#dirs-update-list (#dirs-get-directory))

	    ; Coordinate current directory with the "shell" buffer.
	    (dir-set-shell-directory)
	    (beginning-of-file)
	)
    )
))


; Render the current directory list as a string, with spaces
; replacing newlines.  If the list is empty (due to directory
; list corruption) set it to the current working directory.
;	Note that the string returned ends with a blank.
(defun (dir-string-list
    $list

    (temp-use-buffer "Directory list"
	(beginning-of-file)
	(set-mark)
	(setq $list "")
	(while (! (eobp))
	    (end-of-line)
	    (setq $list (concat $list (region-to-string) " "))
	    (forward-character)
	    (set-mark)
	)
    )

    ; Guard against list corruption.
    (if	(= $list "") (setq $list (concat (working-directory) " ")))

    $list
))


; Coordinate emacs's working directory with that
; of the process running in the "shell" buffer.
;	We use functions from process.ml here.
(defun (dir-set-shell-directory
    (if	(buffer-exists "shell")
	(save-excursion
	    (temp-use-buffer "shell")
	    (end-of-file)
	    (insert-string "cd " (working-directory))
	    (#process-newline)
	)
    )
))

; Initialize the package.
;	The variable dir-edit-discard controls the fine details of the
;	pushback subcommand of the #dir-shell-cd function.  If true, when an
;	entry is pushed back as input for further editing it is also
;	removed from the directory list.  If false, the entry is retained
;	in the directory list.
;
(temp-use-buffer "Directory list"

    ; Establish dir-edit-discard's default value.
    (setq-option-default dir-edit-discard 1)

    ; Attempt to install #dir-shell-cd as the shell cd abbrev hook.
    ; This will only succeed if dir.ml is loaded before process.ml,
    ; since process.ml uses the same technique to set up
    ; @shell-cd-abbrev-hook.
    (setq-option-default @shell-cd-abbrev-hook "#dir-shell-cd")
    (declare-buffer-specific @shell-cd-abbrev-hook)

    ; Set up the directory list.
    (erase-buffer)
    (setq needs-checkpointing 0)
    (insert-string (working-directory) "\n")
    (beginning-of-file)
    (setq buffer-is-modified 0)

    ; Set up default bindings for interpreting #dir-shell-cd subcommands.
    ;	These defaults can be changed (that's the whole point of writing
    ;	#dir-shell-cd using keymaps).  However, it's important that all
    ;	anticipated keystrokes be covered by one of the subcommand
    ;	functions.  Note also that any character bound to something other
    ;	than .dir-shell-cd-default can't be used as the first character
    ;	of a directory name.  It's also doubtful that .dir-shell-cd-abort
    ;	can be rebound away from ^g.
    (define-keymap	"@dir-shell-cd-keymap"	".dir-shell-cd-default")
    (use-local-map	"@dir-shell-cd-keymap"
	(local-bind-to-key ".dir-shell-cd-abort"	"\^g")
	(local-bind-to-key ".dir-shell-cd-pushback"	"\^i")
	(local-bind-to-key ".dir-shell-cd-doit"		"\^m")
	(local-bind-to-key ".dir-shell-cd-rotate"	" ")
; WARNING: there's some interaction with typeout windows that completely
; cripples the package after the help window has come up.  Until I figure
; out what's going on, leave it disabled.
;	(local-bind-to-key ".dir-shell-cd-help"		"?")
	(local-bind-to-key ".dir-shell-cd-delete"	"\^?")
    )

    ; Set terminal-independent key bindings.
    (define-keymap	"@dir-local-keymap")
    (use-local-map	"@dir-local-keymap"
	(local-bind-to-key	"dir-cd"		"\^m")
	(local-bind-to-key	"dir-delete-directory"	"\^?")

	; Allow user customization, such as setting dir-edit-discard.
	; We still accept dir-hook for compatibility.  Note also that
	; dir-local-keymap is active during the call.
	(if (error-occurred (#dir-hook))
	    (error-occurred (dir-hook))
	)
    )
    ; Make this map active while in this buffer.
    (use-local-map "@dir-local-keymap")
)

(novalue)

