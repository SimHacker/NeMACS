; kbdmac.ml	    edit keyboard macros
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; edit-keyboard-macro
; #keyboard-macro-editor
; #keystroke-editor
; 
; list-keystroke-history
; edit-keystroke-history
; define-region-as-macro
; name-keyboard-macro
; local-name-keyboard-macro
;
;----------------------------------------------------------------------

; insert-macro-definition <macro-name> inserts into the current buffer an
; mlisp expression that will define the given macro in a future Emacs session.
; 
(defun (insert-macro-definition  $mname
    (setq $mname (arg 1 ": insert-macro-definition "))
    (insert-string "(define-string-macro \"" $mname
	"\" \"" (quote-mlisp-string (macro-to-string $mname)) "\""
	")\n"
    )
))


; edit-keyboard-macro <macro-name> edits a named keyboard macro in a transient
; editor window.  Typing ^X-^S replaces the macro's existing
; definition, if any, with the contents of the buffer.
; 
(defun (edit-keyboard-macro	    $macro
    (setq $macro (get-tty-command ": edit-keyboard-macro "))
    (#start-editor-window "Macro-edit"
	(setq @editor-object-name $macro)
	(erase-buffer)
	(insert-string (macro-to-string $macro))
	(beginning-of-file)
	(#keyboard-macro-editor)
    )
))

; #keyboard-macro-editor sets up the current buffer to edit the body of a
; named keyboard macro.  This assumes that @editor-object-name has already
; been set to the name of the macro (by edit-keyboard-macro).
; Type ^X-^S to replace the macro's existing definition, if any,
; with the contents of the buffer.
;
(defun (#keyboard-macro-editor
    (#enter-subsystem "#keyboard-macro-editor"
	(progn
	    (setq @editor-save-action	"#update-keyboard-macro")
	    (setq @editor-object-description (concat 
		"keyboard macro " @editor-object-name
	    ))
	    (setq @editor-class-name	"keyboard macro editor")
	    (setq @editor-description (concat 
"Editing body of macro " @editor-object-name "\n"
"When you exit the recursive edit, the current definition of the\n"
"macro will be replaced by whatever you leave in the buffer.\n"
"If you abort the recursive edit, it will remain unchanged.\n"
	    ))
	    ; make newline show as ^J and tab as ^I, with fixed displayed
	    ; line length
	    (literal-character-mode 1)
	)
    )
))

; #update-keyboard-macro is installed as the editor-save-action in
; #keyboard-macro-editor buffers.  It replaces the definition of the keyboard
; macro named by @editor-object-name with the contents of the current buffer.
; 
(defun (#update-keyboard-macro
    (save-excursion
	(mark-whole-buffer)
	(define-string-macro @editor-object-name (region-to-string))
	(make-buffer-unmodified)
    )
))

;----------------------------------------------------------------------
; Key history; defining macros from previously typed keys
;----------------------------------------------------------------------

; list-keystroke-history displays the last several dozen keys typed in this
; Emacs session.  It displays the keys in a typeout window if invoked
; interactively, or inserts them in the current buffer if invoked
; non-interactively.  You can edit the list by typing ^C at the typeout
; window.  In this mode, you can select a batch of characters (i.e., set dot
; and mark around them), and define them as a keyboard macro by typing ^X-^S.
; This invokes define-region-as-macro, which asks for the name to give to the
; new macro, and offers to bind it to a key.  Type the key you want to bind
; the macro to.  Thereafter, typing that key will be equivalent to typing the
; characters you selected originally.  If you don't want to bind the macro to
; a key, type ^G when asked what key you want to bind it to.
; 
(defun (list-keystroke-history	$ksh-oldctlchar
    (setq $ksh-oldctlchar ctlchar-with-^)
    (setq ctlchar-with-^ 1)
    (#insert-or-typeout (interactive) "*keys*"
	(setq read-only 0)
	(setq needs-checkpointing 0)
	(erase-buffer)
	(insert-string (last-keys-struck))
	(make-buffer-unmodified)
	(#keystroke-editor)
    )
    (setq ctlchar-with-^ $ksh-oldctlchar)
    (novalue)
))

; edit-keystroke-history presents in an object editor window the last several
; dozen keys typed in this Emacs session.  You can select a batch of
; characters (i.e., set dot and mark around them), and define them as a
; keyboard macro by typing ^X-^S.  This invokes define-region-as-macro, which
; asks for the name to give to the new macro, and offers to bind it to a key.
; Type the key you want to bind the macro to.  Thereafter, typing that key
; will be equivalent to typing the characters you selected originally.  If you
; don't want to bind the macro to a key, type ^G when asked what key you want
; to bind it to.
; 
(defun (edit-keystroke-history
    (#start-editor-window "*keys*"
	(list-keystroke-history)
	(beginning-of-file)
	(make-buffer-unmodified)
    )
))

; #keystroke-editor sets up the current buffer to edit sequences of command
; keystrokes.  This is suitable for editing keyboard macros, or the last
; keystrokes typed.  In this mode, you can select a batch of characters and
; define them as a keyboard macro, which you can bind to a key.  Thereafter,
; typing that key will be equivalent to typing the characters you selected
; originally.  To define the macro, invoke define-region-as-macro, normally
; bound to ^X-^S.
; 
(defun (#keystroke-editor
    (#enter-subsystem "#keystroke-editor"
	(progn
	    ; make newline show as ^J and tab as ^I, with fixed displayed
	    ; line length.  LATER: Set up next-line and previous-line to move in the
	    ; same column in this mode!
	    (literal-character-mode 1)
	    (setq @editor-save-action	    "define-region-as-macro")
	    (setq @editor-save-description  "define region as macro")
	    (setq @editor-exit-action	    "#editor-exit")
	    (setq @editor-exit-description  "exit")
	    (setq @editor-class-name	    "keystroke editor")
	    (setq @editor-object-name	    "keystrokes")
	    (setq @editor-description (concat
"Type %w" @editor-save-action " to define the current\n"
"selection (region) as a named macro, and optionally bind it to a key.\n"
"Thereafter, typing that key will be equivalent to typing those keystrokes.\n"
	    ))
	)
    )
))

; define-region-as-macro <new-macro-name> defines a new macro command whose
; body is the contents of the buffer between dot and mark, and assigns the
; given name to the new macro.  Thereafter, executing that name as an Emacs
; command (e.g.  "ESC-x <macro-name>") will replay the macro as if the keys in
; its body were typed at that point.
; 
(defun (define-region-as-macro	$drm-name $drm-keys
    (setq $drm-name (arg 1 ": define-region-as-macro (named) "))
    (define-string-macro $drm-name (region-to-string))
    (if (error-occurred
	    (setq $drm-keys
		(get-tty-keys (concat ": put " $drm-name " on key "
				  (if expert-user "" "(^G for none) ")))))
	(error-message
	    "Aborted without binding \"" $drm-name "\" to a key.")
	(bind-to-key $drm-name $drm-keys)
    )
    (if (interactive)
	(message "Defined " $drm-name " on " 
	    (keys-to-string $drm-keys)
	     ": " (region-to-string))
    )
))

; name-keyboard-macro	Assigns a name to the currently defined keyboard
; 			macro, globally binds it to a key (affects all
; 			buffers)
;
(defun (name-keyboard-macro  $nkm-name $nkm-keys
    (define-keyboard-macro
	(setq $nkm-name (arg 1 ": name-keyboard-macro (name) ")))
    (if (error-occurred
	    (setq $nkm-keys
		(get-tty-keys (concat ": put " $nkm-name " on key "
				  (if expert-user "" "(^G for none) ")))))
	(error-message
	    "Aborted without binding \"" $nkm-name "\" to a key.")
	(bind-to-key $nkm-name $nkm-keys)
    )
    (novalue)
))

; local-name-keyboard-macro	Assigns a name to the currently
;				defined keyboard macro, locally binds it to
;				a key (affects only current buffer)
;
(defun (local-name-keyboard-macro  $nkm-name $nkm-keys
    (define-keyboard-macro
	(setq $nkm-name (arg 1 ": name-keyboard-macro (name) ")))
    
    (if (error-occurred
	    (setq $nkm-keys
		(get-tty-keys (concat ": put " $nkm-name " on key "
				  (if expert-user "" "(^G for none) ")))))
	(error-message
	    "Aborted without binding \"" $nkm-name "\" to a key.")
	(bind-to-key $nkm-name $nkm-keys)
    )
    (local-bind-to-key $nkm-name $nkm-keys)
    (novalue)
))

