; typeout.ml	transient editor/browser windows
; 
;		Copyright (c) 1988, 1989 UniPress Software, Inc.
;
; This library implements editor and browser windows that present text to the
; user for perusal or modification.  Emacs itself uses these windows to
; present textual descriptions of things like key bindings, lists of buffers
; and files, lists of abbreviations, and descriptions of functions.  The user
; may directly edit the descriptions, in place, to change the object, or to do
; things to the items in the list.
;
; Most users need not be concerned with this library.  It is of interest to
; those who want to create a new class of object that the user can edit.
; 
; A transient text window temporarily overlays the top lines of the screen,
; disturbing the other text on the screen as little as possible, and then goes
; away without a trace.  It tries to make the window only as big as the text
; in it; if the text won't fit in that space, it makes the window be
; typeout-max-size lines high.
;
; The transient window is created using the function use-transient-window
; which opens a transient window on the given buffer.  The window may be
; deleted by delete-transient-window.  User code generally does not directly
; invoke use-transient-window, but instead uses the functions
; #insert-or-typeout and #start-editor-window.
;
; FUNCTIONS
; 
; #start-editor-window <buffer-name> <body>
;
;   Pops up an editor window viewing the given buffer and evaluates its body
;   arguments to set up the editor subsystem in that buffer.  These arguments
;   may set up any of the editor subsystem variables, and may insert some text
;   into the buffer to be edited.
; 
;   The following editor subsystem variables are set to defaults that may be
;   used or overridden by the body arguments:
; 
;	@editor-client-buffer	    the name of the current buffer when
;				    #start-editor-window was invoked
;	@editor-save-action	    default value
;	@editor-abort-action	    default value
;
; 
; #insert-or-typeout <interactive> <buffer-name> [<body>]
;
;   #insert-or-typeout is invoked by MLisp functions that insert their list
;   into the current buffer when invoked non-interactively, and display the
;   list in a typeout window when invoked interactively.  For examples, see
;   list-all-buffers.
; 
; 
; use-typeout-window  <buffer>  <args> ...
;
;	Avoid using use-typeout-window; use #insert-or-typeout
;	instead.
;	
; 	Evaluates its second-through-last arguments with the given buffer
; 	as the current buffer, and displays the output they generate in
; 	that buffer in a transient window.  Then it enters an interactive
; 	"more" mode, where the user can type space to see then next
; 	screenful, q to quit, etc.  If the buffer to be displayed is
; 	already visible on the screen, the mode-line-format is temporarily
; 	set so that the special mode line appears only in the top window,
; 	but the modeline of the bottow window remains the same.
; 
; use-transient-window <buffer> <mode-line-format> [<body>]
;
;   Pops up a transient window looking at the given buffer, with the given
;   mode-line-format.  The window will be sized to fit the text in the buffer,
;   up to a maximum of typeout-max-size.  If given no body arguments, leaves
;   that window as the current window.  If given body args, progns them and
;   then restores the previous mode-line-format and window layout.
;
; 
; delete-transient-window
; 
;   deletes the transient window most recently created on the current buffer
;   by use-transient-window.  This is invoked automatically when you dismiss a
;   typeout window or an editor window.  If the transient window exists in
;   its own frame (see transient-pop-up-frame and typeout-pop-up-frame)
;   then this will delete that frame.
; 
; do-recursive-edit [<pre-edit>] [<successful-edit>]  [<aborted-edit>]
; 
;   Use this instead of the lower-level primitive "recursive-edit" whereever
;   possible.  Nevertheless, recursive edits should be used sparingly, as
;   described in the reference manual entry for recursive-edit.
; 
; 
;VARIABLES
;
; transient-pop-up-frame    If transient-pop-up-frame is nonzero, transient
;			    editor windows will be given their own frame.
;			    If zero, they will be given a
;			    new window at the top of the current frame.
; 
; 
; typeout-pop-up-frame	    If typeout-pop-up-frame is nonzero, transient
;			    browser (typeout) windows will be given
;			    their own frame.  If zero, they will be given a
;			    new window at the top of the current frame.
; 
; 
; transient-edit-recursive  If transient-edit-recursive is zero, transient
;			    edits will not be "recursive".  This is the
;			    preferred setting.  You can have many transient
;			    editor windows active at the same time, and may
;			    switch among them freely and exit them in any
;			    order.  Exiting the editor simply takes down that
;			    window.  You can abort the subsystem by taking
;			    down the window by hand as well.
;			    
;			    If transient-edit-recursive is nonzero, then
;			    transient editors will be presented in nested
;			    recursive edits, so that you must explicitly exit
;			    the most recent (via ^C) in order to return to the
;			    next most recent.  Deleting the editor window does
;			    not exit the recursive edit.  Also,
;			    #start-editor-window (hence #insert-or-typeout
;			    and use-typeout-window) will not return until
;			    the user has exited the editor or browser.
;			    
;			    Recursive transient editors are discouraged
;			    because it is very easy to become confused.  They
;			    are retained for compatibility with previous
;			    versions of Emacs, and for use by the internal
;			    #help-typeout-hook that displays the help
;			    messages generated by the Emacs kernel.
; 
; typeout-max-size	    Specifies maximum transient window height.  If
;			    typeout-max-size is positive, typeout windows will
;			    only be made as big as necessary to display the
;			    text in the buffer, up to a maximum of
;			    typeout-max-size lines.  If there are more lines
;			    in the buffer, they won't be visible.  If
;			    typeout-max-size is negative, transient windows
;			    will always be (abs typeout-max-size) lines high
;			    even if there is not enough text in the buffer to
;			    fill the space.  You can temporarily force the
;			    window size in MLisp code by binding a local
;			    instance of typeout-max-size.  For example, to
;			    edit the buffer "corge" in a window exactly ten
;			    lines high:
;
;				    (progn typeout-max-size
;					(setq typeout-max-size -10)
;					(#start-editor-window "corge")
;				    )
;   
; typeout-more-prompt	    specifies the string that appears in the modeline
;			    of typeout windows when there is more text below
;			    that has not been seen yet.
; 
; typeout-end-prompt	    specifies the string that appears in the modeline
;			    of typeout windows when the end of the text is
;			    already visible in the window.
; 
; typeout-prompt	    specifies the string that appears in the modelines
;			    of typeout windows after the string given by
;			    typeout-more-prompt or typeout-end-prompt.
;	
; OBJECT EDITOR INTERNALS
;
; An object editor subsystem may define the following variables within the
; body of the #insert-or-typeout or #start-editor-window.  These settings
; describe the object being edited, how to update the object from the
; textual description in the buffer, etc.  Some settings are shown in the
; modeline and in help messages; others name functions that are invoked by
; the editor subsystem mechanism.
; 
; @editor-description	is a string set by subsystems to describe why they
;			exist and how to use them.  This string is displayed
;			to the user by describe-editor-subsystem.  Typically
;			it tells what you are editing, how you got there
;			(i.e., what function started the editor), and
;			what will happen when you exit.  [This might better
;			be called @editor-class-description...]
;
; @editor-exit-action	names the function that will be bound to the exit key
;			when the editor is active.  That function may call
;			#editor-exit to carry out the exit, or it may
;			elect not to if it wants to remain in the editor,
;			which it might do if it detects an error.  This is
;			initially set to default-editor-exit, which offers to
;			save the buffer via the @editor-save-action if the
;			buffer is modified.  An editor class may define its
;			own exit action and install it as @editor-exit-action.
;
; 
; @editor-abort-action	names the function that will be bound to the abort key
;			when the editor is active.  That function may call
;			#editor-abort to carry out the exit, or it may
;			elect not to if it wants to remain in the editor,
;			which it might do if it detects an error.  This is
;			initially set to default-editor-abort, which prints a
;			message explaining that the object being editor has
;			not been changed, and then invokes
;			#editor-abort.  An editor class may define its
;			own abort action and install it as
;			@editor-abort-action.
;
;
; @editor-save-action	names the function that will be bound to the save key
;			when the editor is active.  This function updates the
;			object being edited from the description in the
;			buffer.
; 
; @editor-exit-description  is set by subsystems to describe what will happen
;			    when they exit.  A very brief (usually two or
;			    three words) description of what will happen when
;			    you exit this editor This is used to fill in the
;			    blank in such messages as "Type ^C to ...", which
;			    may be displayed in the modeline while the editor
;			    is active.  If you don't bind this variable, it
;			    defaults to "exit".
;
; @editor-save-description  is set by subsystems to describe what will happen
;			    when the buffer is saved.  This depends on what is
;			    in the buffer and where it came from.
;
; @editor-class-name	    names the type of object that the buffer is
;			    editing, such as "search lists", "keymap", or
;			    "option values".
;
; 
; @editor-object-name	names the object that the buffer is editing.  It is
;			that object which will be updated when the buffer is
;			executed.  For instance, if the buffer is editing a
;			keymap, @editor-object-name will be set to the name of
;			the keymap.  In buffers that are editing more than one
;			object (i.e., list editors), @editor-object-name will
;			be set to the name of the list, such as "database
;			search lists".  This is similar to the buffer's
;			file-name, but it is distinct so that the buffer may
;			also have an associated file.
;			
; @editor-object-description	gives an English description of the object
;				being edited.  This is shown in the modeline
;				of editor windows.  This allows an editor
;				subsystem to describe the object in more
;				detail than just its name.  If the subsystem
;				leaves this set to the default of the null
;				string, the value of @editor-object-name
;				will be used.
;
; @subsys-start-program	is set to an MLisp program that will restore the
;			current buffer's subsystem.  For text editor buffers,
;			this is something that simply visits the associated
;			file.  For listeners, it starts the proper program.
;			This would probably be better done by keeping track of
;			the subsystem (active-subsystem) and sending it a
;			"resume" message.
;
; @editor-delete-buffer-on-exit	If nonzero, then transient editor buffers will
;				be deleted when the edit is exited.
;				exit-transient-edit will delete the buffer.
; 
; @editor-is-text-editor    If nonzero, the subsystem is a text editor in
;			    which major modes are meaningful.  If zero, the
;			    buffer is editing some other type of object.
;			    This is nonzero by default, and is set to zero
;			    in buffers that are presented by
;			    #start-editor-window.
; 
; Not yet implemented:
; 
; @editor-fetch-action	names the function that inserts into the current
;			buffer the object to be edited, named by
;			@editor-object-name and perhaps some other
;			class-specific variables.
; 
; @editor-browse-action	names the function that prepares the object in the
;			current buffer for browse viewing.
;
; 
; The following are maintained automatically by the subsystem management
; facilities (#insert-or-typeout, #start-editor-window, #enter-subsytem):
; 
; @editor-client-buffer	names the buffer that owns the object being edited in
;			the current buffer.
;
; @editor-client-frame	is the frame that is associated with this editor
;			buffer.  This is the frame that was current when the
;			editor subsystem was activated.  Generally a buffer
;			will try to pop up in this frame whenever it is not
;			already visible in some frame.
; 
; @editor-client-window-layout	holds the window layout returned by
;				get-window-layout when the editor window was
;				created.  If the editor window occupies the
;				same frame as @editor-client-frame, this
;				window layout is restored via
;				set-window-layout when the editor window is
;				deleted.
; 
; @editor-saved-keymap	names the keymap that was current in this editor
;			buffer when the editor subsystem was made active.
; 
; @editor-saved-mode-line   holds the value of mode-line-format that was
;			    current in this editor buffer when the editor
;			    subsystem was made active.
; 
; 
; default-editor-abort and default-editor-exit are bound to keys in transient
; editor windows (see #editor-activate).  They are installed as the default
; @editor-abort-action and @editor-save-action in transient editor windows.
; An editor subsystem may install its own functions.  The exit and
; abort actions must invoke #editor-exit or #editor-abort.
; 
; 
; default-editor-abort
; 
;   is bound to the abort key in editor buffers.  It prints a message
;   explaining that the object being edited has not been changed, and then
;   invokes abort-recursive-edit to end the edit.
; 
;   default-editor-abort is installed as the default @editor-abort-action in
;   all editor buffers.  An editor class may define its own abort handler
;   function and install it as @editor-abort-action in its buffer.  Such a
;   function must call #editor-abort if it wants to go ahead and abort,
;   or it may choose not to if it wants to remain in the edit.  (Abort
;   handlers seldom remain in the edit, however, because their purpose is to
;   get out of it with a minimum of fuss.)
; 
; default-editor-exit
; 
;   is bound to the exit key in editor buffers.  If the buffer has been
;   modified, it offers to update the object being edited (by invoking the
;   @editor-save-action).
; 
;   default-editor-exit is installed as the default @editor-exit-action in all
;   editor buffers.  An editor class may define its own exit handler function
;   and install it as @editor-exit-action in its buffer.  Such a function must
;   call #editor-exit if it wants to go ahead and exit, or it may
;   choose not to, as when it detects an error and wants to remain in the edit
;   to allow the user to correct it.
; 
; OBSOLETE FUNCTIONS
; 
; The following functions are obsolete.  They are not used in any of the Emacs
; code.  It is retained only for compatibility with customer-written V2.15 
; software.
; 
; edit-in-transient-window  <buffer>   <pre-edit>	<post-edit>
;
;   Starts a recursive edit on the given buffer in a transient window.  It
;   evaluates its second argument (the "pre-edit" arg) before the recursive
;   edit (and before transient window is displayed), and evaluates its
;   third argument (the "post-edit" arg) after the recursive edit exits.
;   Both the pre-edit and post-edit arguments are evaluated with the given
;   buffer as the current buffer.  Since this is done with temp-use-buffer,
;   the buffer will not be made visible.  If the buffer to be edited is
;   already visible on the screen, the mode-line-format is temporarily set
;   so that the special mode line appears only in the top window, but the
;   modeline of the bottow window remains the same.
; 
;   The "pre-edit" argument can set up a description of the editor subsystem
;   for use by the help facility (see describe-editor-subsystem) by binding
;   the variables @editor-description, @editor-class-name,
;   @editor-object-name, @editor-exit-description, and
;   @editor-save-description.
; 
; 
; SEE ALSO
;   help.ml	    sets up help-typeout-hook that uses typeout window
;		    for internally generated help text
;
; BUGS
;   -	Output with wrapped long lines in a transient window
;	confuses dot-is-visible, so the window is sized incorrectly.
;	This may have been fixed by the new dot-is-visible...
;   -	Opening a transient window on a buffer that is already visible in
;	some other window will probably not do something that pleases you.
;   -	If an asynchronous process causes some window below the typeout
;	window to change to a different buffer while in typeout "more"
; 	mode, the window will change back to what it had been looking at
; 	before when you exit "more" mode.
;----------------------------------------------------------------------

(setq-option-default typeout-end-prompt		"..End..")
(setq-option-default typeout-more-prompt	"--More--")
(setq-option-default typeout-prompt		"")

(setq-option-default typeout-max-size		(/ (get-frame-client-height) 2))

(setq-option-default fancy-typeout-windows	expert-user)
(setq-option-default transient-edit-recursive	0)
(setq-option-default transient-pop-up-frame	1)
(setq-option-default typeout-pop-up-frame	0)

;----------------------------------------------------------------------
; potentially generally useful functions
;----------------------------------------------------------------------

; non-blank-lines-in-buffer returns the number of non-blank display lines that
; the current buffer will take up on the display.  BUG:  This currently
; doesn't really know about the actual number of display lines, only the
; number of textual lines in the buffer (i.e., newlines), which may be
; different if there are wrapped long lines.  This should really be a
; primitive of the buffer-rendition part of the display code.  A possible
; optimization here might be to accept an argument that is the maximum number
; that the caller is interested in; it might only care that there are more
; than a given number of lines or not, rather than how many there actually
; are, so we could avoid scanning lines that don't matter anyway.
;
(defun (non-blank-lines-in-buffer		$bl	$sz
    (if (>= wrap-long-lines 0)
	; newline ends lines, so just count them
	(save-excursion
	     (setq $bl (current-line-number))
	     (end-of-file)
	     (beginning-of-line)
	     (setq $sz (- (current-line-number) (-- $bl)))
	     (if (looking-at "[ \t]*$")
		 (- $sz 1)
		 $sz
	     )
	)
	; else newline is just another character, and there is a fixed
	; number (negative of wrap-long-lines) of characters on each line
	; the +5 is a crock to compensate for characters that are wider
	; than one column (control characters, etc.)
	(+ 5 (/ (buffer-size) (- wrap-long-lines)))
    )
))

(defun	(first-line-of	$n $str
    (setq $str  (arg 1))
    (setq $n (index $str "\n"))
    (if (! $n)
	$str
	(substr $str 1 (-- $n))
    )
))


;----------------------------------------------------------------------
; Unified editor/browser
;----------------------------------------------------------------------


(declare-buffer-specific @editor-is-browsing)
				; nonzero if this editor/browser is
				; currently in browsing mode.  This defaults
				; to zero, and is set by #insert-or-typeout.
				; It is checked by #editor-activate and
				; #editor-deactivate.

(declare-buffer-specific @editor-was-browsing)
				; nonzero if this editor/browser was created
				; as a browser.  If so, then exiting editor
				; mode will return to browsing mode.  If
				; not, then exiting editor mode will delete
				; the transient window.  This should not be
				; set by anything other than
				; #start-editor-window.

(defun (#start-editor-window  $sew-buffer $sew-mode  $sew-client
    (setq $sew-client (current-buffer-name))
    (setq $sew-buffer   (arg 1 ": #start-editor-window (buffer) "))

    (temp-use-buffer $sew-buffer
	; set defaults that the args may override
	(setq @editor-client-buffer $sew-client)
	(setq @editor-client-frame  (current-frame))
	(setq @editor-client-window-layout (get-window-layout))
	(setq @editor-is-browsing   0)
	(setq @editor-is-text-editor 0)
	(set-point-help-hook "describe-editor-subsystem")
	(revert-to-default "@editor-exit-action")
	(revert-to-default "@editor-save-action")
	(revert-to-default "@editor-abort-action")

	(if (> wrap-long-lines 0)
	    (setq wrap-long-lines 0)
	)
	(setq needs-checkpointing 0)

	; place object to be edited into the buffer,
	; set up editor subsystem
	; 
	(temp-use-buffer (current-buffer-name)	; in case arg switches buffer
	    (progn-args 2)
	)
	(make-buffer-unmodified)
	(setq @editor-was-browsing @editor-is-browsing)

	(if transient-edit-recursive
	    (use-transient-window $sew-buffer ""
		(save-command-context)
		(do-recursive-edit)	; invokes #editor-activate
	    )
	    (progn	; else not recursive
		(#editor-activate)
		(use-transient-window $sew-buffer mode-line-format)
		(save-command-context)
	    )
	)
    )
    (novalue)
))

(defun (#insert-or-typeout
    (if (&  (> (nargs) 2)
	    (!= (current-buffer-name) (arg 2))
	)
	(temp-use-buffer (arg 2)
	    (erase-buffer)
	)
    )
    (if (arg 1)
	(#start-editor-window (arg 2)
	    (save-excursion (progn-args 3))
	    (setq @editor-is-browsing 1)
	    (beginning-of-file)
	)
	(progn	$sew-client
	    (setq $sew-client (current-buffer-name))
	    (temp-use-buffer (arg 2)
		; set defaults that the args may override
		(setq @editor-client-buffer $sew-client)
		(setq @editor-client-frame  (current-frame))
		(setq @editor-client-window-layout (get-window-layout))
		(setq @editor-is-browsing   0)
		(setq @editor-is-text-editor 0)
		(set-point-help-hook "describe-editor-subsystem")
		(revert-to-default "@editor-exit-action")
		(revert-to-default "@editor-save-action")
		(revert-to-default "@editor-abort-action")
		(save-excursion (progn-args 3))
	    )
	    (if (!= (current-buffer-name) (arg 2))
		(yank-buffer (arg 2))
	    )
	)
    )
    (novalue)
))


;----------------------------------------------------------------------
; transient editor commands
;----------------------------------------------------------------------

(defun (default-editor-abort
    (if (confirm (if transient-edit-recursive
		    "Abort this recursive edit (y/n)? "
		    "Abort this transient edit (y/n)? "
		 )		     
	)
	(progn
	    (message-for 0 "Aborted, *not* updating " @editor-object-name)
	    (#editor-abort)
	)
    )
))


(defun (default-editor-exit
    (if (!= @editor-save-action "nothing")
	(if (buffer-is-modified)
	    (if (confirm (concat 
		   "Update " (#editor-object-description) "? "
		))
		(if (error-occurred
			(funcall @editor-save-action)
			(make-buffer-unmodified)
		    )
		    (error-message "Not exiting: " (last-error-message))
		)
		(message "Not updating " @editor-object-name)
	    )
	    (message @editor-object-name " not modified, so no update needed")
	)
    )
    (if @editor-was-browsing
	(#editor-browser)
	(#editor-exit)
    )
))

; #editor-abort may be called by an @editor-abort-action function if it
; decides to go ahead and abort the edit that is now in progress.
; 
(defun (#editor-abort
    (abort-transient-edit)
))

; #editor-exit is called from an @editor-exit-action.
; 
(defun (#editor-exit
    (#editor-deactivate)
    (exit-transient-edit)
))

(defun (#browser-exit
    (#editor-deactivate)
    (setq @editor-is-browsing 0)    ; set *after* #editor-deactivate!
    (setq @editor-was-browsing 0)
    (exit-transient-edit)
))


; #editor-browser switches from editing mode to browsing mode within a
; transient editor window.  This may be called from an @editor-exit-action.
; 
(defun (#editor-browser
    (#editor-deactivate)
    (setq @editor-is-browsing 1)
    (#editor-activate)
))

; #browser-editor switches from browsing mode to editing mode within a
; transient browser (typeout) window.
; 
(defun (#browser-editor
    (#editor-deactivate)
    (setq @editor-is-browsing 0)
    (#editor-activate)
))

;----------------------------------------------------------------------
; transient browser (typeout) commands
;----------------------------------------------------------------------

; These functions are bound to keys in transient browser (typeout) windows.
; Some keystrokes ("typeout commands") affect or control the typeout window.
; All other keystrokes terminate the typeout window and are re-read as input
; to Emacs.  Keys that are re-read as input to Emacs are interpreted according
; to what Emacs was doing when the typeout window was invoked.
; Any of them may terminate the typeout window by invoking #browser-exit.

; #browser-non-command is bound to all keys that are not typeout browser
; commands while a typeout window is active.  It terminates the typeout
; window and pushes back the key that invoked it so that Emacs will re-read
; it as a command to whatever subsystem was active when the typeout window
; was created.
; 
(defun (#browser-non-command
    (push-back-character (last-key-struck))
    (#browser-exit)
))

; #browser-fix makes the typeout window become permanent, leaving it in place.
; Thereafter, the window no longer accepts typeout browser commands; it is
; governed by the buffer's default subsystem (usually the text editor).
; 
(defun (#browser-fix
    (setq @editor-client-window-layout (get-window-layout))
    (#browser-exit)
))

; #browser-page scrolls the current typeout window forward one page.
; If already on the last page, terminates the typeout window.
;
(defun (#browser-page
    (if (save-excursion
	    (end-of-file)
	    (span-string-reverse " \t\n")
	    (dot-is-visible))
	(#browser-exit)
	(next-page)
    )
))
    
(defun (#browser-search
    (if (error-occurred (re-search-forward (get-tty-string "/")))
	(progn (message "Pattern not found") (sit-for 20))
    )
))
    
(declare-buffer-specific @browser-help-level)
(defun (#browser-help	$bh-level
    (setq $bh-level (+ 1 @browser-help-level))
    (use-typeout-window (concat "*browser-help-" $bh-level "*")
	(setq @browser-help-level $bh-level)
	(erase-buffer)
	(funcall 
	    (concat "#insert-browser-help-" $bh-level)
	)
	(beginning-of-file)
	(use-local-map "@browser-keymap"
	    (#info-fill-bindings)
	)
    )
))

(defun (#insert-browser-help-1
    (insert-string
"You are in a typeout window.  Type '?' "
"now to see a detailed explanation of\n"
"typeout windows, or type 'q' now to return to the typeout window.\n"
"You can then type one of the following command characters:\n"
"    SPACE		to see next screenful of typeout text\n"
; next line shows ^V, not SPACE, which is what we want to advertise.
;"    %w#browser-page		to see next screenful of typeout text\n"
"    %w#browser-exit		to quit and return to what you were doing\n"
"    %w#browser-editor		to edit the contents of the typeout window\n"
"    %wprevious-page		to back up one screenful\n"
"    %w#browser-help		for this message\n"
	(if fancy-typeout-windows
	    (concat
"    %wcopy-current-buffer\t	to save current typeout text in a buffer\n"
"    %w#browser-search		to search forward for a pattern\n"
"    %wdelete-other-windows\t	to grow the typeout window temporarily to"
				" fill the screen\n"
	    )
	    ""
	)
    )
))

(defun (#insert-browser-help-2
    (insert-string
"Type SPACE to see the next screenful of this help text.\n\n"
"A typeout window is a transient window that is used to display \"help\"\n"
"text, such as the lists of commands or filenames generated by internal\n"
"functions in response to a '?' typed at a minibuffer prompt.  You are\n"
"in one now.  Text in the typeout window overlays the first few lines\n"
"of the screen with the transient text, without disturbing the rest of\n"
"the screen.  After you have seen all the typeout text, the typeout\n"
"window goes away, restoring the screen as it had been before.  If all\n"
"of the typeout text won't fit in the window, it displays whatever will\n"
"fit and displays \"" typeout-more-prompt
"(nn%)\" in the modeline of the typeout\n"
"window.  You can then type SPACE (the space bar) to see the\n"
"next screenful of text, or %w#browser-exit "
"to quit the typeout window and return\n"
"to what you were doing.  When you get to the end of the text, the\n"
"modeline displays \"" typeout-end-prompt
"\"; you can type SPACE or %w#browser-exit to make the\n"
"typeout window disappear and return to what you were doing.\n"
"If you want to change something that you see in a typeout\n"
"window, type %w#browser-editor to edit its contents.\n"
    )
))

; edit-typeout-window-options offers a list of options that affect the
; appearance and behavior of typeout windows.  The first typeout window to
; appear after the settings have been updated will reflect the new settings.
; 
(defun (edit-typeout-window-options
    (edit-options "typeout" "transient")
))    
    

;----------------------------------------------------------------------
; transient edits
;----------------------------------------------------------------------

; abort-transient-edit aborts whatever transient edit was active in the
; current buffer.  This is eventually invoked whenever the user types the
; abort key at a transient edit.  If transient-edit-recursive is true, this
; aborts the active recursive edit.  If transient-edit-recursive is false,
; it restores the window layout saved by the most recent #start-editor-window.
; 
(defun (abort-transient-edit
    (if transient-edit-recursive
	(abort-recursive-edit)
	(delete-transient-window)
    )
))

; exit-transient-edit exits whatever transient edit was active in the
; current buffer.  This is eventually invoked whenever the user types the
; exit key at a transient edit.  If transient-edit-recursive is true, this
; exits the active recursive edit.  If transient-edit-recursive is false,
; it restores the window layout saved by the most recent #start-editor-window.
; 
(defun (exit-transient-edit	$ete-buf
    (setq $ete-buf (current-buffer-name))
    (if transient-edit-recursive
	(exit-recursive-edit)
	(delete-transient-window)
    )
    (if @editor-delete-buffer-on-exit
	(delete-buffer $ete-buf)
    )
))

;----------------------------------------------------------------------
; recursive edit subclass of transient edit
;----------------------------------------------------------------------

; do-recursive-edit [<pre-edit>] [<successful-edit>]  [<aborted-edit>]
; 
(defun (do-recursive-edit  $dre-buffer
    recursive-edit-aborted  transient-edit-recursive

    (if (>= (nargs) 1)
	(arg 1)			    ; eval pre-edit argument
    )

    ; set this so that exit-transient-edit and abort-transient-edit
    ; will exit the recursive edit
    ; 
    (setq transient-edit-recursive 1)

    (setq $dre-buffer (current-buffer-name))
    (#editor-activate)		    ; sets mode-line-format
    (save-excursion
	(switch-to-frame (current-frame)
	    (recursive-edit)
	)
    )
    (#editor-deactivate)
    (pop-to-buffer $dre-buffer)

    ; eval arg 2 if success
    ; eval arg 3 if aborted
    (if recursive-edit-aborted
	(if (>= (nargs) 3)
	    (arg 3)
	)
	(if (>= (nargs) 2)
	    (arg 2)
	)
    )
))

; abort-recursive-edit is invoked by editor abort actions such as
; default-editor-abort.  It aborts the current recursive-edit by setting
; recursive-edit-aborted nonzero.  The code that invoked the recursive edit
; can then check that variable to notice that it was aborted or that it exited
; normally.
; If invoked outside of a recursive-edit, restores the window layout saved
; by the most recent #start-editor-window.
;
(defun (abort-recursive-edit
    (if (recursion-depth)
	(progn
	    (setq recursive-edit-aborted 1)
	    (exit-emacs)
	)
	(error-message "No recursive edit to abort")
    )
))

; exit-recursive-edit is invoked by editor exit actions such as
; default-editor-exit.  It exits from a recursive edit, guaranteeing a
; successful (i.e., not aborted) return.  It does nothing if not in a
; recursive edit (i.e.  if at top level).
; 
(defun (exit-recursive-edit
    (setq recursive-edit-aborted 0)
    (if (recursion-depth)
        (exit-emacs)
    )
))

;----------------------------------------------------------------------
; transient edit descriptions
;----------------------------------------------------------------------

(defun (describe-editor-subsystem	    $dsr-description	$dsr-buffer
    (if @editor-is-text-editor
	(pass-interactiveness (describe-major-mode))
	(progn
	    (setq $dsr-description (concat
		(if (recursion-depth)
		    (concat
			"You are at recursive edit level " 
			(recursion-depth)
			".\n"
		    )
		    ""
		)
		(#editor-description)
	    ))
	    (setq $dsr-buffer (current-buffer-name))
	    (use-typeout-window "*help*"
		(erase-buffer)
		(insert-string $dsr-description)
		(beginning-of-file)
		(#info-fill-bindings $dsr-buffer)
	    )
	)
    )
))

; #editor-object-description returns a verbose description of the object
; that the editor subsystem active in the current buffer is editing.  This
; is what appears in the modeline of editor windows.  If the subsystem has
; set @editor-object-description, it returns that, otherwise it returns
; @editor-object-name.
; 
(defun (#editor-object-description
    (if (length @editor-object-description)
	@editor-object-description
	@editor-object-name
    )
))

(defun (#editor-description
    (concat
	"Editing " (#editor-object-description)
	"; Object " @editor-object-name
	", client buffer " @editor-client-buffer
	", client frame " @editor-client-frame "\n"
	@editor-description
    )
))

;----------------------------------------------------------------------
; transient windows
;----------------------------------------------------------------------

(defun (use-transient-window  $utw-modeline $utw-buffer
    $utw-saved-mode $using-same-buffer 

    (setq $utw-buffer   (arg 1 ": use-transient-window (buffer) "))
    (setq $utw-modeline (arg 2 ":_mode-line-format "))
    (setq $using-same-buffer (buffer-is-visible $utw-buffer))
    (temp-use-buffer $utw-buffer)
    (if (&  pop-up-frames
	    (if @editor-is-browsing
		typeout-pop-up-frame
		transient-pop-up-frame
	    )
	)
	(progn
	    (pop-to-buffer $utw-buffer)
	    ; if this is the only buffer in the frame, set up the frame
	    ; specially
	    (if (&  (> (number-of-frames) 1)
		    (<= (number-of-windows) 2)
		)
		(progn
		    (set-buffer-frame-label (#editor-object-description))
		    (save-excursion
			(mark-whole-buffer)
			(fit-frame-to-region)
		    )
		)
	    )
	)
	(if $using-same-buffer
	    (pop-to-buffer $utw-buffer)
	    (progn    $utw-lines
		(setq $utw-lines
		    (if (< typeout-max-size 0)
			(abs typeout-max-size)
			(min (non-blank-lines-in-buffer)
			    (if typeout-max-size
				typeout-max-size
				(/ (get-frame-client-height) 2)
			    )
			)
		    )
		)
		(setq $utw-lines (min $utw-lines (get-frame-client-height)))

		(overlay-top-window $utw-lines)
		(switch-to-buffer $utw-buffer)
	    )
	)
    )
    (setq $utw-saved-mode mode-line-format)
    ; we only set the special mode line (with %<t) when we have to, to
    ; minimize the chances of code aborting, and leaving the special mode
    ; line set
    (setq mode-line-format 
	(if $using-same-buffer
	    (concat "%<t" $utw-modeline "%>%<T" mode-line-format "%>")
	    $utw-modeline
	)
    )
    (if (>= (nargs) 3)
	(progn	$utw-rv 
	    (save-excursion (setq $utw-rv (progn-args 3)))
	    (setq mode-line-format $utw-saved-mode)
	    (delete-transient-window)
;	    (switch-to-frame @editor-client-frame)
;	    (set-window-layout @editor-client-window-layout)
	    $utw-rv
	)
	(novalue)
    )
))

(defun (delete-transient-window	    $frame $windows  $buffer
    (setq $windows @editor-client-window-layout)
    (setq $frame @editor-client-frame)
    (setq $buffer @editor-client-buffer)
    (setq @editor-client-window-layout "")

    (if (&  (> (number-of-frames) 1)
	    (= (current-buffer-name) (get-frame-buffer))
	)
	    (progn
		(delete-current-frame)
		(switch-to-frame $frame)
	    )
	; this is a transient window in the client frame.
	(buffer-exists $buffer)
	    ; make frame look the way it did when transient window was created
	    (progn
		(switch-to-frame $frame)
		(if (= $frame (current-frame)) ; make sure it really got there
		    (set-window-layout $windows)
		)
	    )
	; else it's a window in client frame, but client buffer is no longer
	; visible (possibly it's deleted)
	(progn
	    (delete-window-nicely)
	)
    )
))


;----------------------------------------------------------------------
; presentation format
;----------------------------------------------------------------------

; #editor-mode-line-format returns the modeline format dictated by the editor
; subsystem active in the current buffer.
; 
(defun (#editor-mode-line-format
    (concat
	"%S%[" (#editor-object-description) "%* ("
	    (where-is-bound @editor-exit-action) " "
					    @editor-exit-description ", "
	    (if (!= @editor-save-action "nothing")
		(concat
		    (where-is-bound @editor-save-action) " "
		    @editor-save-description ", "
		)
		""
	    )
	    (where-is-bound @editor-abort-action)
					    " abort"
	")%]"
    )
))

(defun (#browser-mode-line-format
    (concat
	"%<L" typeout-more-prompt "(%p)%>%<l" typeout-end-prompt "%> "
	typeout-prompt
	(if expert-user
	    ""
	    "(type ? for help) "
	)
    )
))

;----------------------------------------------------------------------
; key bindings
;----------------------------------------------------------------------

(defun (#editor-activate
    (setq @editor-saved-mode-line mode-line-format)
    (if @editor-is-browsing
	(progn
	    (if (!= (current-local-keymap) "@browser-keymap")
		(setq @editor-saved-keymap
		    (use-local-map "@browser-keymap")
		)
	    )
	    (setq mode-line-format (#browser-mode-line-format))
	)
	(progn
	    ; we make this binding in case the user has not bound
	    ; toggle-application-subsystem to anything globally.
	    ; 
;	    (local-bind-to-key @editor-exit-action 	#toggle-edit-key)
;	    (local-rebind @editor-exit-action	"delete-window-nicely" "\^Xd")
;	    (local-rebind @editor-exit-action "toggle-application-subsystem")

	    (local-rebind @editor-exit-action	"exit-emacs" #toggle-edit-key)
	    (local-rebind @editor-exit-action	"exit-recursive-edit")

	    (local-rebind @editor-abort-action	"abort-recursive-edit"	"\^]")
	    (local-rebind @editor-save-action	"write-current-file" "\^X\^S")
	    (setq mode-line-format (#editor-mode-line-format))
	)
    )
))

(defun (#editor-deactivate
    (if @editor-is-browsing
	(if (= (current-local-keymap) "@browser-keymap")
	    (use-local-map @editor-saved-keymap)
	)
    )
    (setq mode-line-format @editor-saved-mode-line)
))

; @browser-keymap is installed when a browser window is active
;
(with-local-map "@browser-keymap"
    ; most keys terminate the typeout window and are re-read as input to
    ; Emacs.
    (fill-current-keymap "#browser-non-command")

    (remove-local-binding "\^X")
    (remove-local-binding "\e")

    (local-rebind "#browser-page"   "next-page")
    (local-rebind "previous-page"   "previous-page")
    (local-rebind "redraw-display"  "redraw-display"		    "\^L")
    (local-rebind "#browser-editor" "toggle-application-subsystem")
    (local-rebind "#browser-editor" "exit-emacs")

    ; the following are commands to control the typeout window
    (local-bind-to-key	"#browser-page"		" ")
    (local-bind-to-key	"previous-page"		"\^H")
    (local-bind-to-key	"#browser-exit"		"q" "\^?")
    (local-bind-to-key	"#browser-editor"	"\^R" #toggle-edit-key)
    (local-bind-to-key	"#browser-help"		"?" "\^_")

    (if fancy-typeout-windows
	(progn
;	    (local-bind-to-key	"scroll-one-line-up"	       "\r")
	    (local-bind-to-key	"copy-current-buffer"	       "s")
	    (local-bind-to-key	"#browser-search"	       "/")
	    (local-bind-to-key	"#browser-fix"		       "f")
	    (local-bind-to-key	"delete-other-windows"	       "z")
	)
    )
)

;----------------------------------------------------------------------
; obsolete use-typeout-window
;----------------------------------------------------------------------

; use-typeout-window  <buffer>  [<args>]
;
; Evaluates its second-through-last arguments with the given buffer as the
; current buffer, and displays the output they generate in that buffer in a
; transient window.  Then it enters an interactive "more" mode, where the user
; can type space to see the next screenful, ^C to edit the contents of the
; typeout window, q to quit, etc.
;
(defun (use-typeout-window
    (#start-editor-window (arg 1 ": use-typeout-window (buffer) ")
	(setq @editor-is-browsing 1)
	(progn-args 2)
    )
))

;----------------------------------------------------------------------
; obsolete edit-in-transient-window
;----------------------------------------------------------------------

(defun (edit-in-transient-window   $etw-buffer
    (setq $etw-buffer   (arg 1 ": edit-in-transient-window (buffer) "))
    (temp-use-buffer $etw-buffer
	(setq @editor-client-buffer $etw-buffer)
	(if (>= (nargs) 2)
	    (arg 2)
	)	    ; eval second arg to generate output in buffer
	(if transient-edit-recursive
	    (progn     recursive-edit-aborted	$etw-modeline
		(use-transient-window (concat $etw-buffer) $etw-modeline
		    (progn

			; This should be equivalent to the code below, but it
			; only works sometimes!
			;(pass-mlisp-args 2 4 (do-recursive-edit))

			(#editor-activate)
			(recursive-edit)
			(pop-to-buffer $etw-buffer)
		    )
		)
		; eval arg 3 if success and arg 4 if aborted, or arg 3
		; always if no arg 4.
		(if (& recursive-edit-aborted (>= (nargs) 4))
		    (arg 4)
		    (if (>= (nargs) 3)
			(arg 3))
		)
	    )
	    (progn	; not recursive, put up window and leave it
		(if (>= (nargs) 3)
		    (progn
			(function-from-arg 3 "#edit-exit")
			(setq @editor-exit-action "#do-edit-exit")
		    )
		)
		(if (>= (nargs) 4)
		    (progn
			(function-from-arg 4 "#edit-abort")
			(setq @editor-abort-action "#do-edit-abort")
		    )
		    (setq @editor-abort-action "#edit-point-exit")
		)
	    )
	)
    )
))

(defun (#do-edit-exit
    (#edit-exit)
    (abort-recursive-edit)
))

(defun (#do-edit-abort
    (#edit-abort)
    (exit-recursive-edit)
))

;======================================================================
; window-management commands.  These really belong in window.c.
;----------------------------------------------------------------------

; overlay-top-window grows the top window to the given size, by splitting
; and shrinking it if it is already too big, or enlarging it, deleting ones
; below it if necessary, until it attains the given size or until there is
; only one window.
;
(defun (overlay-top-window  $size	$delta	    $watchdog
    (setq $size (arg 1 ": overlay-top-window (size) "))
    (setq $watchdog 30)
    (if (<= $size 0) (setq $size 5))
    (unfreeze-all-windows)
    (top-window)
    (if (> (window-height) $size)
	; top window is already bigger than the desired size
	; split window, preserving bottom line of bottom window
	; 
	(split-window-nicely $size)

	; else the top window is smaller than the size we want
	; 
	(while (&  (< (window-height) $size)
		   (> (number-of-windows) 2)
		   (> (-- $watchdog) 0)
		)
	    (check-for-abort)
	    ; top window is less than the desired size
	    (progn  $delta
		(setq $delta (max (- $size (window-height)) 2))
;		(setq $delta (- $size (window-height)))
 		(next-window) (beginning-of-window)
		(set-mark)
		(if (error-occurred (provide-prefix-argument (- $delta 1)
					(shrink-window)))
		    (progn
			(delete-window)
			(beginning-of-window)
		    )
		    (progn
			(provide-prefix-argument (- $delta 1)
			    (next-line)
			)
		    )
		)
		(line-to-top-of-window)
		(top-window)
	    )
	)
    )
    (top-window)
))

(defun (unfreeze-all-windows	$win
    (setq $win (number-of-windows))
    (++ $win)
    (goto-window 1)
    (while (-- $win)
	(freeze-window 0)
	(guard-window 0)
	(next-window)
    )
))

;======================================================================
; "application" functions
;----------------------------------------------------------------------

(defun (zoom-current-window	typeout-max-size
    (setq typeout-max-size (- (get-frame-client-height)))
    (use-typeout-window (current-buffer-name)
    )
))

; typeout-text concatenates its arguments and displays them in a typeout
; window in a scratch buffer, which is then deleted.  Note that it uses
; a single scratch buffer, so it is NOT re-entrant.
; 
(defun (typeout-text	$to-buf
    (temp-use-buffer "*help*"
	(erase-buffer)
	(pass-mlisp-args 1 -1 (insert-string))
	(beginning-of-file)
	(use-typeout-window (current-buffer-name))
    )		  
))

