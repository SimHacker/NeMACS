; help.ml   Help facilities
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This library makes several of the built-in Emacs help features available
; through two-keystroke commands, including descriptions of functions and
; variables, command keys, lists of bindings, apropos, and displaying the
; last keystrokes typed.  It also provides a convenient way to start the
; info documentation reader, or to see Emacs news.
;
; KEYBINDINGS
;
; 	^_ (control-underscore) 	help
;
; DESCRIPTION
; 
; Typing the help character (^_) invokes the help function, which reads the
; next character and dispatches on it.
;
; The available help subcommands are:  
; 
;   a	list all functions or variables Apropos a keyword
;   b	describe current Buffer
;   c	describe function bound to Character(s)
;   d	Describe a function
;   i	run Info program to learn Emacs features
;   k	display Key bindings, i.e. all the command characters
;   l	display Last keystrokes typed
;   n	visit a file of emacs News and startup message
;   r	describe current Recursive edit
;   t	edit Emacs Tutorial file to learn how to use Emacs
;   v	describe meaning of a Variable
;   w	Whereis (i.e., to what keys is) a function bound
;   z	pause emacs
;   !	spawn subshell to run Unix commands
;
; VARIABLES
;   apropos-show-description	If nonzero, apropos shows the one-line
;				description for each item.
; 
;   bindings-show-description	If nonzero, the lists of keybindings
;				produced by list-key-bindings and
;				list-local-key-bindings will include the
; 				one-line description of each function.
; 
; FUNCTIONS
; 
;   tutorial	edit the emacs tutorial file in its own buffer The tutorial
;		file walks the user through uses of EMACS commands on the
;		factory configuration; it's designed for new users or for
;		people who've been away from EMACS for a while.
;		
; SEE ALSO
;   apropos
;   list-key-bindings (was describe-bindings)
;   describe-key
;   describe-function
;   describe-major-mode
;   describe-editor-subsystem
;   describe-variable
;   pause-emacs
;   push-to-shell
;
; FILES
;	emacs.tutorial       emacs/databases/info.???
;	emacs.news
;
; LATER
;   Make sure the commands that describe key bindings run while the
;   current buffer is the one that was current when help was invoked.
;
;   make 'b' be describe-current-buffer and 'k' be list-key-bindings 
;						    (was describe-bindings)
;----------------------------------------------------------------------


(setq-option-default apropos-show-description	0)
(setq-option-default bindings-show-description	0)


; %show-internal-functions  if nonzero, apropos functions show functions
;			    whose names begin with punctuation
; %show-internal-variables  if nonzero, apropos functions show variables
;			    whose names begin with punctuation
; %show-scratch-buffers	    if nonzero, apropos functions show buffers
;			    whose names begin with punctuation
; 
(setq-option-default %show-internal-functions	0)
(setq-option-default %show-internal-variables	0)
(setq-option-default %show-scratch-buffers	0)

(set-function-apropos-hook "#function-apropos-hook")
(set-variable-apropos-hook "#variable-apropos-hook")

(defun (apropos  $pat	$apr-buf

	; uncomment the next two lines to have prefix arg apply
	; only to this invocation; comment to have it apply to all
	; subsequent invocations as well.
	; 
	%show-internal-functions
	%show-internal-variables

    (setq $pat (arg 1 ": apropos (keyword) "))
    (setq $apr-buf (current-buffer-name))

    (if prefix-argument-provided
	(progn
	    (setq %show-internal-functions prefix-argument)
	    (setq %show-internal-variables prefix-argument)
	)
    )
    (#insert-or-typeout 1 "*apropos*"
	(setq @editor-object-name $pat)
	(#apropos-list-editor)
	(erase-buffer)
	(set-mark)
	(function-apropos $pat $apr-buf)
	(beginning-of-file)
	(if (buffer-size)
	    (insert-string "Functions containing \"" $pat "\":\n")
	    (insert-string "No functions match \"" $pat "\"\n")
	)
	(end-of-file)
	(set-mark)
	(narrow-bounds-region
	    (variable-apropos $pat $apr-buf)
	    (beginning-of-file)
	    (if (buffer-size)
		(insert-string "\nVariables containing \"" $pat "\":\n")
		(insert-string "\nNo variables match \"" $pat "\"\n")
	    )
	)
	(beginning-of-file)
    )
    (novalue)
))

(defun (#apropos-list-editor
    (#enter-subsystem "#apropos-list-editor"
	(progn
	    (setq @editor-object-description (concat
		"Names containing " @editor-object-name
	    ))
	    (setq @editor-exit-description "exit")
	    (make-emacs-description-buffer)
	)
    )
))

(defun (#function-apropos-hook
    (if (| %show-internal-functions
	   (! (index "_&@#%" (substr (_apropos-match) 1 1))))
        (progn
	    (insert-string (_apropos-match))
	    (slide-to-column 33)
	    (if apropos-show-description
		(insert-string
		    (save-excursion
			(#brief-function-description (_apropos-match)))
		)
	    )
	    (if (!= "" (_apropos-auxiliary))
		(insert-string (if apropos-show-description
				   "\n\t"	"")
		    "which can be invoked by "
		    (_apropos-auxiliary)
		)
	    )
	    (newline)
	)
    )
))
(defun (#variable-apropos-hook
    (if (|  %show-internal-variables
	    (! (index "_@#%$&" (substr (_apropos-match) 1 1))))
        (progn
	    (insert-string (_apropos-match))
	    (slide-to-column 28)
	    (insert-string  " " (_apropos-auxiliary) "\t"
		    (if apropos-show-description
			(save-excursion
			    (#brief-variable-description (_apropos-match))
			)
			"")
	    )
	    (newline)
	)
    )
))

;----------------------------------------------------------------------
; list keybindings
;----------------------------------------------------------------------

; #annotate-bindings assumes that the current buffer contains a list of
; key/function pairs, as produced by the functions list-key-bindings
; and list-local-key-bindings.  Each line contains the keystroke sequence
; and the name of the function that is bound to it, separated by
; whitespace.  If bindings-show-description is nonzero,
; it appends to each line the brief description of the function on that
; line.
; 

(defun (#annotate-bindings
    (setq displayed-tab-size 8)
    (if bindings-show-description
	(for-each-line-in-buffer    $word
	    (end-of-line)
	    (if (! (bolp))	    ; if it''s not blank
		(progn
		    (set-mark)
		    (re-search-reverse "^\\|[ \t]")
		    (delete-white-space)
		    (setq $word (region-to-string))
		    (slide-to-column 9) (insert-character ' ')
		    (exchange-dot-and-mark)
		    (slide-to-column 33)
		    (insert-string " " (save-excursion
			    (#brief-function-description $word)))
		)
	    )
	)
    )
))


;----------------------------------------------------------------------
; key binding editor
;----------------------------------------------------------------------


(defun (list-key-bindings   $lkb-buf
    (setq $lkb-buf (if (= (nargs) 1) (arg 1) (current-buffer-name)))
    (#insert-or-typeout (interactive)	"*key-bindings*"
	(setq @editor-client-buffer $lkb-buf)
	(erase-buffer)
	(setq @subsys-start-program	"(list-key-bindings)")
	(#key-binding-editor)
	(&list-all-bindings $lkb-buf)
	(#annotate-bindings)
    )
))


(defun (list-local-key-bindings   $lkb-buf
    (setq $lkb-buf (if (= (nargs) 1) (arg 1) (current-buffer-name)))
    (#insert-or-typeout (interactive)	"*key-bindings*"
	(setq @editor-client-buffer $lkb-buf)
	(erase-buffer)
	(setq @subsys-start-program	"(list-local-key-bindings)")
	(#key-binding-editor)
	(&list-local-bindings $lkb-buf)
	(#annotate-bindings)
    )
))


; edit-key-bindings presents a list of the global and local key bindings that
; are in effect for the current buffer, so that you may examine and possibly
; change them.  The list is the same as produced by list-key-bindings (or
; describe-bindings).  To change a binding, edit either the keystroke
; sequence in the left column or the function name in the column.  To update
; the bindings, exit the key-binding editor by typing ^C.
; 
(defun (edit-key-bindings
    (#start-editor-window "*key-bindings*"
	(erase-buffer)
	(list-key-bindings @editor-client-buffer)
	(beginning-of-file)
    )
))

; edit-local-key-bindings presents a list of the local key bindings that are
; in effect for the current buffer, so that the user may examine and possibly
; change them.  To change a binding, edit either the keystroke sequence in the
; left column or the function name in the column.  To update the bindings,
; exit the editor by typing ^C.
; 
(defun (edit-local-key-bindings
    (#start-editor-window "*key-bindings*"
	(list-local-key-bindings @editor-client-buffer)
	(beginning-of-file)
    )
))


; #key-binding-editor sets up the current buffer to edit a
; list of key bindings that are active in the buffer given by 
; @editor-client-buffer.
; 
(defun (#key-binding-editor
    (#enter-subsystem "#key-binding-editor"
	(progn
	    (set-point-delete-hook	"kill-current-line")

	    (setq @editor-save-action	"#update-key-bindings")
	    (setq @editor-class-name	"key bindings")
	    (setq @editor-object-name	(concat 
			"key bindings of buffer " @editor-client-buffer
	    ))
	    (setq @editor-exit-description "update key bindings")
	    (remove-all-local-bindings)
	    (setq @editor-description (concat
"You are editing the bindings of the keys shown in the buffer.\n"
"When you exit the edit via %w" @editor-exit-action
" , the keys will be bound as specified\n"
"by what you leave in the buffer.\n"
	    ))
	    (setq wrap-long-lines 0)
	    (make-emacs-description-buffer)
	)
    )
))

; #update-key-bindings is installed as the editor-save action in
; #key-binding-editor.  It assumes that the current buffer has a list of key
; bindings as is produced by list-key-bindings or list-local-key-bindings, and
; makes those bindings in the buffer named by @editor-client-buffer.
; NOTE: This ignores keys specified as a range, such as "SPACE..,", as is
; produced by list-key-bindings for the keys that are bound to self-insert.
; If you want to bind to those keys, you are better off using local-rebind.
;
; LATER: The binding program used here may be saved so you can restore the
; key bindings in future sessions, in other buffers, or in other major modes.
; 
(defun (#update-key-bindings	    $km  $func $rcase
    (setq $rcase replace-case)
    (setq replace-case 0)
    (setq $km		; keymap of the buffer whose bindings we are updating
	(temp-use-buffer @editor-client-buffer (current-local-keymap))
    )
    (message-for 0 "Updating key bindings for buffer "
	@editor-client-buffer ", wait..."
    )
    (copy-current-buffer "*mlisp*")
    (temp-use-buffer "*mlisp*"
	(if (buffer-size)
	    (save-search
		(use-syntax-table "mlisp")  ; so function names are words
		(setq case-fold-search 1)
		(beginning-of-file)
		(if (error-occurred (replace-string "Local Bindings:"
			(concat "\^L(use-local-map \"" $km "\")")
		    ))
		    (insert-string	    ; in case no "Local Bindings:"
			"\^L(use-local-map \"" $km "\")\n"
		    )
		)
		(error-occurred
		    (replace-string "Global Bindings:"
			"\^L(use-local-map (current-global-keymap))"
		))
		(error-occurred (re-replace-string "\t$" "\tnothing"))
		(flush-lines "\\.\\.")
		(for-each-line-in-buffer
		    (beginning-of-line)
		    (delete-blank-lines)
		    (if (& (! (eolp)) (!= (following-char) '\^L'))
			(progn
			    (insert-string "(local-bind-to-key \"")
			    (set-mark)
			    (end-of-line)
			    (backward-word)
			    (delete-white-space)
			    (setq $func (region-to-string))
			    (erase-region)
			    (end-of-line)
			    (delete-white-space)
			    (insert-string
				"\"\t\""
				(quote-mlisp-string (string-to-keys $func))
				"\")"
			    )
			)
		    )
		)
		; we can execute this in any buffer...
		(execute-mlisp-buffer)
	    )
	)
    )
    (make-buffer-unmodified)
    (setq replace-case $rcase)
    (message "Updated key bindings")
))

;   describe-keymap		describes bindings in the given keymap
; 
(defun (describe-keymap	$map
    (setq $map (if (interactive)
			   (get-tty-command ": describe-keymap ")
			    (arg 1)))
    (temp-use-buffer "*scratch*"
	(use-local-map $map
	    (pass-interactiveness (list-local-key-bindings))
	)
    )
))


(defun (describe-key  $hcc-keys $hcc-cmd	$desc
    (setq $hcc-keys
	(if (interactive)
	    (get-tty-keys ": describe-key ")
	    (arg 1)
	)
    )
    (setq $hcc-cmd (binding-of-key $hcc-keys))
    
    (message-for 0 "Getting description of " $hcc-cmd "...")
    (setq $desc (#full-function-description $hcc-cmd))
    (#insert-or-typeout (interactive) "*help*"
	(erase-buffer)
	(insert-string
	    (keys-to-string $hcc-keys)
	    (if (= $hcc-cmd "nothing")
		" is not bound to anything"
		(concat " invokes the " (function-type $hcc-cmd)
			" \"" $hcc-cmd "\":\n" $desc))
	)
    )
    (novalue)
))

;----------------------------------------------------------------------
; START of ajb additions
;----------------------------------------------------------------------

; See list-syntax-tables for a way to make list-keymaps edit the keymaps.
; 
(defun (list-keymaps
    (#insert-or-typeout (interactive)	"*keymaps-list*"
	(setq @subsys-start-program	"(list-keymaps)")
	(&list-keymaps)			; from keymap.c
	(setq @editor-object-name	"keymaps list")
	(setq @editor-exit-description  "exit")
    )
))

(defun (edit-keymaps
    (#start-editor-window "*keymaps-list*"
	(erase-buffer)
	(list-keymaps)
	(beginning-of-file)
    )
))

(defun (list-database-keys	$dbk
    (setq $dbk (arg 1 ": list-database-keys (database fileset) "))
    (#insert-or-typeout (interactive)	"*db-key-list*"
	(setq @subsys-start-program	"(list-database-keys)")
	(setq @editor-object-name	"database keys")
	(setq @editor-exit-description	"exit")
	(temp-use-buffer "*db-key-list*"
	    (erase-buffer)
	    (&list-database-keys $dbk)	; call the wired function
	)
    )
    (novalue)
))

(defun (list-autoloaded-functions
    (#insert-or-typeout (interactive)	"*autoloaded-functions-list*"
        (setq @subsys-start-program	"(list-autoloaded-functions)")
        (&list-autoloaded-functions)	; from exobname.c
        (setq @editor-object-name	"autoloaded functions") 
        (setq @editor-exit-description	"exit")
    )
))

;----------------------------------------------------------------------
; automode actions
;----------------------------------------------------------------------

(defun (list-automode-actions
    (#insert-or-typeout (interactive)	"*auto-modes*"
        (&list-automode-actions)	; from automode.c
        (setq @subsys-start-program	"(list-automode-actions)")
        (#automode-editor)
    )
))

(defun (#automode-editor
    (#enter-subsystem "#automode-editor"
	(progn
	    (use-syntax-table "file-name")
	    (setq @editor-save-action		"#automode-update")
	    (setq @editor-class-name		"automode actions")
	    (setq @editor-object-name		"automode actions")
	)
    )
))

(defun (#automode-update
    (message-for 0 "#automode-update: Not yet implemented.")
))

;----------------------------------------------------------------------
; Loaded libraries
;----------------------------------------------------------------------

(defun (list-loaded-libraries
    (#insert-or-typeout (interactive)	"*loaded-libraries-list*"
	(setq @subsys-start-program	"(list-loaded-libraries)")
	(&list-loaded-libraries)	; from mlcompile.c

	(use-syntax-table "file-name")
	(setq @editor-object-name	"loaded libraries")
	(setq @editor-exit-description  "exit")
	(set-point-select-hook "#lib-examine")
	(#do-point-keybindings 1)
	(setq @editor-description (concat
	    "You are editing the list of loaded libraries.\n"
	    "Type %w#lib-examine to edit the library under the cursor.\n"
	))
    )
))

(defun (edit-loaded-libraries
    (#start-editor-window "*loaded-libraries-list*"
	(erase-buffer)
	(list-loaded-libraries)
    )
))

; #lib-examine visits the library file on whose line dot lies in the
; list-loaded-libraries list.  This is installed as the select action in
; loaded-libraries buffers.
;
; NOTE:  edit-library (actually path-of) should be made to handle all this
; name munging.
; 
(defun (#lib-examine	    $le-lib
    (setq $le-lib
	(save-excursion
	    (beginning-of-line)
	    (set-mark)
	    (forward-word)
	    (error-occurred (search-reverse "."))
	    (region-to-string)
	)
    )
    (message-for 0 "Visiting " $le-lib "...")
    (edit-library $le-lib)
))

;----------------------------------------------------------------------
; Syntax table list editor
;----------------------------------------------------------------------

(defun (list-syntax-tables
    (#insert-or-typeout (interactive)	"*syntax-tables-list*"
	(setq @subsys-start-program	"(list-syntax-tables)")
	(&list-syntax-tables)		; from syntax.c
	(#syntax-table-list-editor)
    )
))

(defun (edit-syntax-tables
    (#start-editor-window "*syntax-tables-list*"
	(erase-buffer)
	(list-syntax-tables)
	(beginning-of-file)
    )
))
(defun (#syntax-table-list-editor
    (use-syntax-table "file-name")
    (setq @editor-object-name	"syntax tables")
    (setq @editor-exit-description  "exit")
    (set-point-delete-hook "#syntab-delete")
    (set-point-select-hook "#syntab-examine")
    (#do-point-keybindings 1)
    (setq @editor-description (concat
	"You are editing the list of syntax tables.\n"
	"Type %w#syntab-delete to delete the table on the current line.\n"
	"Type %w#syntab-examine to see the contents of the table.\n"
    ))
))

; #syntab-delete deletes the syntax table on whose name dot lies.
; This is installed as the delete action in syntax-table-list editors.
; 
(defun (#syntab-delete
    (delete-syntax-table
	(save-excursion 
	    (beginning-of-line) 
	    (get-word-in-buffer)
	)
    )
    (delete-current-line)
))

; #syntab-examine edits the syntax table on whose name dot lies.
; This is installed as the select action in syntax-table-list editors.
; 
(defun (#syntab-examine	    $table
    (setq $table
	(save-excursion 
	    (beginning-of-line) 
	    (get-word-in-buffer)
	)
    )
    (#insert-or-typeout 1 "*syntax-table*"
	(dump-syntax-table $table)
    )
))


;----------------------------------------------------------------------
; END of ajb additions
;----------------------------------------------------------------------


;----------------------------------------------------------------------
; help interface commands
;----------------------------------------------------------------------

; help is the top-level, session-wide help action.  It offers help about
; things relevant to the entire session, and some general information about
; the currently active subsystem.  (The currently active subsystem is the one
; to which input is currently being directed.)  A subsystem may install its
; own help action via set-point-help-hook, so that action may be invoked by
; point-help.  If a subsystem does not install its own action, these functions
; invoke the default point-help action, which is initially help.
; 
; LATER:  Look into having a "dynamic" help hook that would override the
; buffer-specific action when set.  This would be used by dynamic subsystems
; such as the debugger, which don't truly have a single associated buffer and
; hence cannot use set-point-help-hook to install their action.
; 
(defun (help
    (set-key-timeout-hook "nothing"
	(pass-prefix-argument (#help-command))
    )
))

(defun (#help-command
    ; Read and interpret a single subsystem command, using the subsystem
    ; keymap "@help-command-keymap", and leaving dot in window 0 (the
    ; minibuffer) while waiting for input, and do not loop (i.e., only process
    ; one command by default).  A subsystem command may direct
    ; #keymap-dispatch-on-input to read another command anyway by invoking
    ; #subsys-again.
;    (pass-prefix-argument
;	(#keymap-dispatch-on-input	"@help-command-keymap"
;					"Doc (? for help): "	0   0)
;    )
    (@help-command-keymap)

;    (if prefix-argument-provided
;	(return-prefix-argument prefix-argument)
;    )
))

(defun (#help-key-hook
    (message "Doc (? for help): ")
))

; #help-list-choices displays a list of help commands in a typeout window
; This will gradually become a menu.
;
(defun (#help-list-choices $depth $hm-buff
    (setq $hm-buff "*help-help*")
    (use-typeout-window $hm-buff
    (@help-command-keymap)
	(erase-buffer)
	(if (= (setq $depth (recursion-depth)) 0)
	    (insert-string "You are at top level.    ")
	    (insert-string "Recursive edit level " $depth ": "
		"Type 'r' now to describe this recursive edit"
		(if expert-user
		    ""
		    (concat "\nType " (where-is-bound "exit-emacs")
			    " to exit this recursive edit."))
		"\n"
	    )
	)
	(insert-string
"Type a key (q to quit):\n"
"   a	list all functions or variables Apropos a keyword\n"
"   b	describe current Buffer\n"
"   c	describe function bound to Character(s)\n"
"   d	Describe a function\n"
"   i	run Info program to learn Emacs features\n"
"   k	display Key bindings, i.e. all the command characters\n"
"   l	display Last keystrokes typed\n"
"   m	describe current major Mode\n"
"   n	visit a file of News and Notes for Users\n"
"   r	describe current editor subsystem (or recursive edit, if any)\n"
"   t	edit Emacs Tutorial file to learn how to use Emacs\n"
"   v	describe meaning of a Variable\n"
"   w	Whereis (i.e., to what keys is) a function bound\n"
"   z	pause emacs\n"
"   !	spawn subshell to run Unix commands\n"
)
	(setq needs-checkpointing 0)
	(setq buffer-is-modified 0)
	(beginning-of-file)
    )
    (if prefix-argument-provided
	(return-prefix-argument prefix-argument)
    )
))

(defun (menu-help
    (point-menu "Emacs Help Menu"
	"List Functions/Variables Containing String"
					(call-interactively (apropos))
	"Describe Current Buffer"
					(call-interactively (describe-current-buffer))
	"Describe Function Bound to Character(s)"
					(call-interactively (describe-key))
	"Describe A Function"
					(call-interactively (describe-function))
	"Start Emacs Documentation Subsystem (Info)"
					(call-interactively (#help-i-command))
	"Display Key Bindings"
					(call-interactively (list-key-bindings))
	"Display Last Keystrokes typed"
					(call-interactively (list-keystroke-history))
	"Visit a File of Emacs News"
					(call-interactively (#help-n-command))
	"Describe Current Editing Mode"
					(call-interactively
					    (describe-editor-subsystem))
	"Enter Emacs Tutorial"
					(call-interactively (tutorial))
	"Describe an Emacs Variable"
					(call-interactively (describe-variable))
	"Find keys bound to a function"
					(call-interactively (#help-w-command))
	"pause emacs"
					(call-interactively (pause-emacs))
	"spawn subshell to run Unix commands"
					(call-interactively (push-to-shell))
    )
))

(defun (edit-help-options
    (edit-options 
	"description"
	"menu"
    )
))
;----------------------------------------------------------------------
; specialized help subsystem commands
;----------------------------------------------------------------------

(defun (#help-i-command
	; if info not already loaded, warn that it may take a while to load
	(if (error-occurred (function-type "@info-command-keymap"))
	    (message-for 0 "Please wait while info starts up..."))
	(info)
))
    
(defun (#help-n-command  $rnfile	typeout-max-size
    (if (! (file-exists
	  (setq $rnfile (concat
		database-directory (invisible-argv 0) ".news"))
	))
	  (setq $rnfile (concat database-directory "emacs.news"))
    )
    (if (! (file-exists $rnfile))
	(error-message "News file " $rnfile " not available.")
    )
    (#start-editor-window $rnfile
	(setq @editor-class-name	"text editor")
	(setq @editor-object-name	(concat
	    (session-program-name) " news"
	))
	(setq @editor-exit-description "exit")
	(setq @editor-description (concat
"Visiting " (session-program-name) " news\n"
"You are visiting the " (session-program-name) " news file, " $rnfile ".\n"
"You got here by typing the help 'n' subcommand.\n"
"When you exit the recursive edit, you will be returned to whatever\n"
"you were doing when you typed the help-n command.\n"
	))
	(read-only-mode 0)
	(erase-buffer)
	(insert-file $rnfile)
	(read-only-mode 1)
    )
))

(defun (#help-p-command  var
	(setq var 
	    (get-tty-variable "Print variable: "))
	(message var " => " (execute-mlisp-string var))
))
    
(defun (#help-q-command
	(message "")	; clear the minibuffer
))
    
(defun (#help-s-command  $var $value
	(setq $var (get-tty-variable "Set variable: "))
	(setq $value (get-tty-string  $var " is now \""
			 (execute-mlisp-string $var)
			 "\"; New value to use: "))
	(message $var " <- " (set $var $value))
))
    
(defun (info-emacs-tutorial
    (info-go-node "(emacs)tutorial")
))

(defun (tutorial	$tf
    (if (! (file-exists
	  (setq $tf (concat database-directory (invisible-argv 0) ".tutorial"))))
	  (setq $tf (concat database-directory "emacs.tutorial"))
    )
    (if (file-exists $tf)
	 (save-window-excursion 
	    (delete-other-windows)
	    (switch-to-buffer (concat (invisible-argv 0) ".tutorial"))
	    (erase-buffer)
	    (insert-file $tf)
	    (setq needs-checkpointing 0)
	    (recursive-edit)
	 )
	 (typeout-text
"You need the tutorial file " $tf " to run learn.\n"
"It apparently has not been installed.  Consult the Emacs\n"
"maintainer at your site, or the Emacs Installation Guide\n"
"in doc/Installation.\n"
	)
    )
))

(defun (learn (tutorial)))		; autoloadable synonym

(defun (#help-w-command  $hwc-command $hwc-where
	(setq $hwc-command (get-tty-command ": where-is "))
	(setq $hwc-where (where-is-bound $hwc-command))
	(use-typeout-window "Help"
	    (erase-buffer)
	    (if (length $hwc-where)
		(insert-string (concat $hwc-command " may be invoked by "
				   $hwc-where))
		(insert-string (concat $hwc-command 
				   " is not bound to any keys")))
	)
))
(defun (#help-unknown-command
	(message "Unknown help command '"
;	     %subsys-char 
	    (keys-to-string (char-to-string (last-key-struck)))
	    "'")
))


;----------------------------------------------------------------------
; main line code, executed when this package is loaded
;----------------------------------------------------------------------

(define-keymap "@help-command-keymap" "#help-unknown-command")
(use-local-map "@help-command-keymap"
;    (fill-current-keymap "#help-unknown-command")  ;now done by define-keymap
    (set-local-keymap-hook "#help-key-hook")

    (local-bind-to-key "apropos"		    "a"	"A")
    (local-bind-to-key "describe-current-buffer"    "b"	"B")
    (local-bind-to-key "describe-key"	    	    "c"	"C")
    (local-bind-to-key "describe-function"	    "d"	"D")
    (local-bind-to-key "#help-i-command"	    "i"	"I")
    (local-bind-to-key "list-key-bindings"	    "k"	"K")
    (local-bind-to-key "list-keystroke-history"	    "l"	"L")
    (local-bind-to-key "describe-editor-subsystem"  "m" "M")
    (local-bind-to-key "#help-n-command"	    "n"	"N")
    (local-bind-to-key "tutorial"		    "t"	"T")
    (local-bind-to-key "#help-p-command"	    "p"	"P")
    (local-bind-to-key "describe-editor-subsystem"  "r"	"R")
    (local-bind-to-key "#help-q-command"	    "q"	"Q")
    (local-bind-to-key "#help-s-command"	    "s"	"S")
    (local-bind-to-key "describe-variable"	    "v"	"V")
    (local-bind-to-key "#help-w-command"	    "w"	"W")
    (local-bind-to-key "pause-emacs"		    "z"	"Z")
    (local-bind-to-key "push-to-shell"		    "!")
    (local-bind-to-key "#help-list-choices"	    "?")
)

; Here we set the point-select-hook for internal typeout buffers so that
; selecting a word in it will push that word back into the input stream as if
; you had typed it.  This allows the mouse to choose words from internally
; generated help lists.  The string doesn't always make sense; for instance,
; selecting a word after typing in part of it already results in an extra
; prefix of the word being typed into the minibuffer.

(defun (push-back-word-in-buffer
    (push-back-string (get-word-in-buffer))
))

; using the command-read-hook below instead of the key-update-hook causes
; weird minibuf displays.

(defun (#help-typeout-hook
	transient-edit-recursive
	transient-pop-up-frame
	%help-prompt $hth-saved-kuh

    (setq %help-prompt _typeout-prompt)
    (set-point-select-hook "push-back-word-in-buffer")
    (use-syntax-table "file-name")		    ; defined in common.ml

    (setq $hth-saved-kuh @key-update-hook)
    (setq @key-update-hook "#browser-show-prompt")

    (setq transient-edit-recursive 1)
    (save-excursion
	(use-typeout-window (current-buffer-name))
    )
    (setq @key-update-hook $hth-saved-kuh)
    (setq _typeout-prompt %help-prompt)
    (novalue)
))

(defun (#browser-show-prompt
    (set-mini-string  %help-prompt)
))

(setq _typeout-prompt "")
(set-help-typeout-hook "#help-typeout-hook")

(novalue)
