; point.ml	position-sensitive command dispatching (for mice, etc.)
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This package provides a way to do things to objects (buffers, words in a
; buffer, filenames in a list, etc.)  by pointing at them and hitting a key
; (or mouse button).  It allows each buffer to install its own action to
; handle such "point events"; it can be thought of as a position-dependent
; command dispatcher.  When the point actions are bound to keys, typing those
; keys invoke the actions with dot whereever the Emacs text cursor happens to
; be at the time.
; 
; This facility also supports things like mice, which have a cursor position
; of their own independent of Emacs text cursor.  Such devices arrange that
; the point action be executed at their cursor location, and that dot be
; restored afterward.
; 
;SYNOPSIS
; 
; list-point-actions	displays the point actions that are installed in the
; 			current buffer.
; 
; An action is invoked with dot at the pointed-at location.  With no special
; pointing device (ie., if you don't have mouse), this is just the current
; value of dot -- the terminal cursor itself is used as a pointing device.  For
; instance, suppose you have a vt100 terminal with no mouse, and you are using
; something like dired which uses the point facility.  To select some object in
; the buffer, move the cursor to it using whatever keys you normally would use
; (^N, ^P, arrow keys, etc.)  and type RETURN.  This invokes the subsystem's
; point-select action with dot at that location.
; 
; If you bind a point trigger to a mouse button, the point action will be
; invoked with dot positioned at the location that the mouse is pointing to,
; which may be different from the place where dot was before, and may even be
; in another window.  (The input focus will be restored to where it was when
; you pushed the mouse button after the binding is executed.)
; 
; For instance, suppose you are editing an MLisp source file, and are
; typing in the definition of a new function.  You want to see if
; local-rebind does what you think it does, and you happen to see it
; already on the screen somewhere else (perhaps in another window or
; file).  You can get a description of it by pointing at it with the
; mouse and hitting the middle mouse button, which is by default
; bound to point-select, since elec-mlisp-mode uses the default
; point-select action of describe-selection.  The position of
; dot (i.e., where you left the cursor while you were mousing) does
; not change as far as you can tell.  (Actually, it is temporarily
; moved to the location of the mouse while the point-select hook is
; executing, but it is restored thereafter so you don't see this
; happening.)
; 
; 
; To summarize:
; 
;	A point action is invoked with dot at the pointed-to location.
;	Binding it to a key makes that key activate it whereever dot happens
;	to be.
; 	
; 	A point action may evaluate something in the command input context
;	that was current when it was invoked via in-command-context.
; 
; 	Each pointing device has a keymap hook on the prefix shared by its
;	buttons (keys).  This hook switches the input context (dot, window,
;	and frame) to match the device's current cursor.
; 
; 
; The following functions are used internally by clients of the point
; facility, such as dired.
; 
; #do-point-keybindings	is called by subsystems that want to use the
; 			point facility as their primary mode of
; 			interaction with the user, such as dired.  It
; 			binds the point-xxx functions to certain
; 			keys.  Users can customize these subsystems
; 			by defining their own #do-point-keybindings.
;
; 
; menu.ml implements a general menu facility which uses the point facility
; 
;LATER
;   In shell windows, use the mouse to point at commands.
;   Use mouse to point at info menu items and footnotes.
; 
;BUGS
; 
; There is no way to set the default point actions (to be executed in buffers
; that have not installed buffer-specific ones) without setting the variables
; directly, which is bad form.
; 
;----------------------------------------------------------------------

(declare-buffer-specific
    @point-select-hook
    @point-help-hook
    @point-menu-hook

    @point-delete-hook
)

(setq-default @point-select-hook	"describe-selection")
(setq-default @point-help-hook		"help")
(setq-default @point-menu-hook		&menu-top-level)
(setq-default @point-delete-hook	"delete-selection")


;----------------------------------------------------------------------
; Text Selection methods
;----------------------------------------------------------------------

; These functions manipulate the current selection, which is distinct from the
; current region.  (Someday they may be identical; i.e., the current selection
; would be defined as being whatever the current region is.)  The only
; functions that must change in order to use a different definition of the
; current selection (as from a window-system's selection mechanism) are
; beginning-of-selection and end-of-selection.  Presently, these functions
; consider the current selection to be the word before or surrounding dot.

; end-of-selection moves dot to the end of the current selection.
; Together with beginning-of-selection, this function defines what the
; current selection is.
; 
(defun (end-of-selection
    (end-of-word)
))

; beginning-of-selection moves dot to the beginning of the current selection.
; Together with end-of-selection, this function defines what the
; current selection is.
; 
(defun (beginning-of-selection
    (beginning-of-word)
))

; The rest of these functions needn't change when a new method of defining
; selections becomes available.
; 

; mark-selection leaves dot at the beginning of the current selection, and 
; mark at the end.
; 
(defun (mark-selection
    (end-of-selection)
    (set-mark)
    (beginning-of-selection)
))

; delete-selection deletes all characters within the current selection.
; 
(defun (delete-selection
    (mark-selection)
    (erase-region)
))

; get-selection returns as a string the phrase marked as the current
; selection.
; 
(defun (get-selection
    (save-excursion
	(mark-selection)
	(region-to-string)
    )
))

; describe-selection shows the full description of the phrase marked as the
; current selection.
; 
(defun (describe-selection
    (pass-prefix-argument (describe-word (get-selection)))
))

; annotate-selection inserts into the current buffer, just after the current
; selection, the description of the phrase marked as the current selection.
; 
(defun (annotate-selection
    (set-mark)
    (end-of-selection)
    (insert-string (#full-word-description (get-selection)))
))

;----------------------------------------------------------------------
; point event functions
;----------------------------------------------------------------------

; These execute the point actions at the current location of dot.

(defun (point-select	(pass-prefix-argument
			    (funcall @point-select-hook))))
(defun (point-help	(pass-prefix-argument
			    (funcall @point-help-hook))))
(defun (point-delete	(pass-prefix-argument
			    (funcall @point-delete-hook))))
(defun (point-Menu	(pass-prefix-argument
			    (funcall @point-menu-hook))))

;----------------------------------------------------------------------
; setting point hooks
;----------------------------------------------------------------------

(defun (set-point-select-hook	$old-ps
    (setq $old-ps @point-select-hook)
    (setq @point-select-hook (arg 1 ": set-point-select-hook "))
    (local-rebind @point-select-hook "point-select")
    (if (> (nargs) 1)
	(progn
	    (progn-args 2)
	    (local-rebind $old-ps @point-select-hook)
	    (setq @point-select-hook $old-ps)
	)
    )
))


(defun (set-point-delete-hook	$old-pd
    (setq $old-pd @point-delete-hook)
    (setq @point-delete-hook (arg 1 ": set-point-delete-hook "))
    (local-rebind @point-delete-hook "point-delete")
    (if (> (nargs) 1)
	(progn
	    (progn-args 2)
	    (local-rebind $old-pd @point-delete-hook)
	    (setq @point-delete-hook $old-pd)
	)
    )
))



(defun (set-point-help-hook	$old-ph
    (setq $old-ph @point-help-hook)
    (setq @point-help-hook (arg 1 ": set-point-help-hook "))
    (local-rebind @point-help-hook "point-help")
    (if (> (nargs) 1)
	(progn
	    (progn-args 2)
	    (local-rebind $old-ph @point-help-hook)
	    (setq @point-help-hook $old-ph)
	)
    )
))

(defun (set-point-menu-hook	$old-ph
    (setq $old-ph @point-menu-hook)
    (setq @point-menu-hook (arg 1 ": set-point-menu-hook "))
    (local-rebind @point-menu-hook "point-Menu")
    (if (> (nargs) 1)
	(progn
	    (progn-args 2)
	    (local-rebind $old-ph @point-menu-hook)
	    (setq @point-menu-hook $old-ph)
	)
    )
))



;----------------------------------------------------------------------
; listing installed point actions
;----------------------------------------------------------------------

; LATER:  this should use the object-editor to allow you to change the
; installed actions just by editing the list and updating it.
; 
(defun (list-point-actions
    (#insert-or-typeout (interactive) "*point-actions*"
	(insert-string 
	    (temp-use-buffer (if (>= (nargs) 1)
				 (arg 1)
				 @editor-client-buffer)
		(concat
		    "point-select:\t"	@point-select-hook	"\n"
		    "point-delete:\t"	@point-delete-hook	"\n"
		    "point-help:\t"	@point-help-hook	"\n"
		    "point-menu:\t"	@point-menu-hook	"\n"
		)
	    )
	)

	(setq @editor-save-action	"#update-point-actions")
	(setq @editor-class-name	"point actions")
	(setq @editor-object-name	"point actions")

	(setq @editor-description (concat
	    "Editing point actions for buffer " @editor-client-buffer
	))
    )
))

(defun (edit-point-actions
    (#start-editor-window "*point-actions*"
	(erase-buffer)
	(list-point-actions @editor-client-buffer)
	(beginning-of-file)
    )
))

; #update-point-actions sets the point actions in the client buffer as
; described in the current buffer, in the format produced by
; list-point-actions.  The client buffer is the one named by
; @editor-client-buffer.
; 
(defun (#update-point-actions
    (copy-current-buffer "*scratch*")
    (temp-use-buffer @editor-client-buffer
	(execute-mlisp-string
	    (temp-use-buffer "*scratch*"
		(beginning-of-file)
		(error-occurred
		    (re-replace-string "^" "(set-")
		    (re-replace-string ":[ \t]*" "-hook \"")
		    (re-replace-string "$" "\")")
		)
		(mark-whole-buffer)
		(region-to-string)
	    )
	)
    )
    (message "Updated point actions in buffer " @editor-client-buffer)
    (make-buffer-unmodified)
))

(defun (menu-point-operations
    (point-menu "Operations on current location"
	"Select"    (point-select)
	"Delete"    (point-delete)
	"Help"	    (point-help)
	"Menu"	    (point-Menu)
    )
))

; keybindings useful in a "pointable" buffer, e.g.  dired or buffer-edit.  This
; implements a rudimentary panel, whose items are determined by how the active
; subsystem interprets the text in the buffer.

(defun (#do-point-keybindings
    (if (= editor-subsystem "vi-editor")
	; vi-family point panel bindings
	(progn
	    ; simple motion and selection point panel
	    (local-bind-to-key @point-select-hook	"\r")
	    (local-bind-to-key @point-select-hook	"d" "D")
	    (local-rebind "kill-current-line" "kill-current-line")

	    ; more specialized point panel
	    (if (| (= 0 (nargs)) (arg 1))
		(progn 
		    (local-bind-to-key @point-help-hook	"?")
		    (local-bind-to-key "next-line"	" " "n" "N")
		    (local-bind-to-key "previous-line"	"\^H" "p" "P")
		    (local-bind-to-key @point-select-hook "e" "E" "v" "V")
		)
	    )
	)
	; default to Emacs-family point panel bindings
	(progn
	    ;(local-rebind "illegal-operation" "self-insert")
	    ; simple motion and selection point panel
	    (local-bind-to-key @point-select-hook	"\r")
	    (local-bind-to-key @point-delete-hook	"d" "D")
	    (local-bind-to-key @editor-exit-action	"q" "Q")
	    (local-bind-to-key "kill-current-line"	"r" "R")

	    ; more specialized point panel
	    (if (| (= 0 (nargs)) (arg 1))
		(progn 
		    (local-bind-to-key @point-help-hook	    "?")
		    (local-bind-to-key @point-select-hook   "e" "E" "v" "V")
		    (local-bind-to-key "next-line"	    " " "n" "N")
		    (local-bind-to-key "previous-line"	    "\^H" "p" "P")
		)
	    )
	)
    )

))
