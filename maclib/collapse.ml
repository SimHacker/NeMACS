; collapse.ml		collapse buffer invisible lines
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package provides a convenient way to "collapse" a buffer by
; not displaying lines whose indentation is past a certain column.
; If the buffer is laid out in outline form, you can collapse it to
; show its structure.  This is also useful for programs whose code
; indentation reflects their structure.
; 
;SYNOPSIS
; 
; examine-collapsed-buffer	collapse the current buffer and recursively
;				edit it.  The buffer is made read-only to
;				avoid inadvertantly changing lines while
;				they are invisible.  While in this mode,
; 				space is bound to a function that sets the
; 				collapse column to the current column.  All
;				other commands are usable as they normally
; 				are.
; 
; mouse-set-collapse-column	collapses the buffer, if it isn't
; 				already, so that lines whose
; 				indentation is greater than the
; 				moused column are invisible.  If the
; 				variable show-intermediate-drag is
; 				nonzero, the collapse column will
; 				follow the mouse as long as the
; 				button is held down.  This enters a
; 				recursive edit, exactly as
; 				examine-collapsed-buffer does, which
; 				you may exit to uncollapse the
; 				buffer.
;
; set-collapse-column		Renders invisible all lines in the
; 				buffer whose indentation is greater
; 				than the given column.
; 				uncollapse-buffer undoes this.
; 
;VARIABLES
; 
; display-collapse-column 	Setting the variable display-collapse-column
; 				to some value less than the number of
; 				columns on the screen causes lines whose
; 				indentation is greater than
; 				display-collapse-column be invisible.  This
; 				has the effect of "collapsing" the buffer so
; 				that the "inner" lines are not visible.
; 				This is handy for text that is indented in
; 				outline form.  See collapse.ml for examples
; 				of how to use this facility.
; 
; skip-invisible-lines		If the variable skip-invisible-lines
; 				is nonzero, then lines that are
; 				invisible (because their indentation
; 				is greater than
; 				display-collapse-column, for
; 				instance) will be skipped by
; 				next-line, previous-line, and by
; 				scroll-one-line-{up,down}.
; 
;INTERNAL FUNCTIONS
; 
; #collapse-buffer 		Renders invisible all lines in the
; 				buffer whose indentation is greater
; 				than the current column. 
; 				#uncollapse-buffer undoes this.
; 
; #uncollapse-buffer		Undoes the effect of #collapse-buffer
; 
;----------------------------------------------------------------------


; sets display-collapse-column to current column
;
(defun (set-collapse-column
    (setq display-collapse-column (if (> (nargs) 0)
				      (arg 1)
				      (current-column)))
    (message	"lines indented past column  " display-collapse-column
		"  are invisible")
    (update-current-frame)
))

; collapses current buffer.  If given no args, leaves it that way.  If
; given args, executes them and uncollapses the buffer.
;
(defun (#collapse-buffer
    (setq skip-invisible-lines 1)
    (set-collapse-column)
    (if (> (nargs) 0)
	(progn
	    (progn-args 1)
	    (#uncollapse-buffer)
	)
    )
))

(defun (#uncollapse-buffer
    (setq display-collapse-column 999999)
    (message "buffer is now uncollapsed")
))

; examine-collapsed-buffer is the main user-callable entry point
; 
(defun (examine-collapsed-buffer    $ecb-ro  $ecb-sp
	%examining-collapsed-buffer
    (setq $ecb-ro read-only)
    (setq $ecb-sp   (local-binding-of-key " "))
    (local-bind-to-key "set-collapse-column" " ")
    (setq read-only 1)
    (#collapse-buffer
	(do-recursive-edit
	    (progn
		(setq @editor-exit-description	"uncollapse")
		(setq @editor-class-name	"collapsed buffer")
		(setq @editor-object-name	(current-buffer-name))
		(setq @editor-description (concat
"Examining collapsed buffer " (current-buffer-name) "\n"
"Lines whose indentation is greater than " display-collapse-column
" are not displayed.\n"
"%wnext-line and %wprevious-line move to visible lines only,\n"
"but other commands, such as searches, will move into invisible text.\n"
"While in this buffer, %wset-collapse-column will set the\n"
"collapse-column to the current column.\n"
"The buffer is set read-only since you can unknowingly damage the buffer\n"
"while parts of it are invisible.\n"
		))
		; set up this buffer so the mouse can drag the collapse column 
		(if (is-bound mouse-prefix-string)
		    (mouse-set-collapse-column)
		)
		; bug in progn-args causes it to execute the args in our
		; dynamic child frame, not our own frame!  This has probably
		; been fixed, but...
;		(progn-args 1)
	    )
	    (message "succeeded")
	    (message "aborted")
	)
    )
    (setq read-only $ecb-ro)
    (local-bind-to-key $ecb-sp	" ")
))

(defun (mouse-set-collapse-column
    (if show-intermediate-drag
	(set-mouse-drag-hook "#drag-collapse-column")
    )
    ; it would be nice if the following worked to exit the recursive edit
    ; when the mouse button is released, but for some reason it doesn't...
;    (set-mouse-button-up-hook "exit-recursive-edit")
    (set-mouse-button-up-hook "#drag-collapse-column")
    (if (is-bound %examining-collapsed-buffer)
	(#drag-collapse-column)		; if already doing it
	(progn				; else begin doing so
	    (dot-to-mouse)
	    (setq-default &drag-text-x mouse-x)
	    (setq-default &drag-text-y mouse-y)
	    (examine-collapsed-buffer
		(#drag-collapse-column)
	    )
	)
    )
))

; &drag-text-x and &drag-text-y should really be renamed, since many mouse
; operations can use them.
;
(defun (#drag-collapse-column
    (if (!= mouse-x &drag-text-x)
	(set-collapse-column (+ 1 (- mouse-x (* 8 display-line-numbers))))
    )
    (if (!= mouse-y &drag-text-y)
	(dot-to-mouse)
    )
    (setq &drag-text-x mouse-x)
    (setq &drag-text-y mouse-y)
))

(defun (copy-collapsed-buffer	$ccb-buf
    (setq $ccb-buf (arg 1 ": copy-collapsed-buffer (to) "))
    (temp-use-buffer $ccb-buf (erase-buffer))
    (save-excursion
	(beginning-of-file)
	(while (! (eobp))
	    (if (< (current-indent) display-collapse-column)
		(progn
		    (beginning-of-line)
		    (set-mark)
		    (end-of-line)
		    (error-occurred (forward-character))
		    (append-region-to-buffer $ccb-buf)
		    (backward-character)
		)
	    )
	    (next-line)
	)
    )
))
