; mouse.ml    Standard mouse interface for Emacs
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This provides a standard mouse interface for all systems that have mice.  It
; also defines some dragging operations, such as drag-dot, drag-text, and
; drag-modeline, which aren't really mouse-specific -- they could be used by
; any pointing device that supported drag and button-up hooks.
; 
; Mouse buttons are encoded by the window-system driver as if they were special
; keys, so you can hit a mouse button at any point that Emacs expects you to
; type a key.  For instance, you can bind a function to a mouse key by typing
; "ESC-x bind-to-key <function-name>" and hitting the mouse key you want to
; bind.  To see what is bound to a mouse key, type ^_-c and hit the key you
; want to know about.  To see the bindings of all the mouse keys, use
; list-mouse-keys.
; 
; 
; LATER
; Specifying mouse keys as (mouse (#ctrl (#shift (#left)))) would be uglier
; than the current scheme using variables such as #mouse-ctrl-right, but
; easily expresses compound modifiers.
;----------------------------------------------------------------------



;----------------------------------------------------------------------
; primitive functions.  These only work when bound to mouse keys.
;----------------------------------------------------------------------

; mark-to-mouse moves mark to the position of the mouse.  It only works
; when bound to a mouse key.
;
(defun (mark-to-mouse
    (set-mark)
    (dot-to-mouse)
    (exchange-dot-and-mark)
    (message "Mark set at mouse.")
))


; dot-to-mouse	moves dot to the position of the mouse.  It may be
; bound to a mouse key or called by some function that is.
;
(defun (dot-to-mouse $rv
    (move-dot-to-x-y mouse-x mouse-y)
    (if (> (nargs) 0)
	(setq $rv (progn-args 1))
	; else no args given
	(save-command-context)
    )
    $rv
))

; get-mouse-word returns the word around the mouse
;
(defun (get-mouse-word
    (dot-to-mouse
	(get-word-in-buffer)
    )
))

;----------------------------------------------------------------------
; dragging dot
;----------------------------------------------------------------------

(defun (drag-dot
    (dot-to-mouse)
    (setq mouse-drag-cursor 2)
    (if show-intermediate-drag
	(set-mouse-drag-hook "#drag-dot-hook")
	(set-mouse-button-up-hook "#drag-dot-hook")
    )
))

; if we remove the sit-for here, the screen will not be updated after the
; cursor has moved, so it will appear to lag the mouse by one.  we might be
; able to reduce flicker by removing the sit-for here and having a timeout
; hook do a screen refresh, so dot would be correctly updated a bit after
; the last mouse movement.  But it's probably easier to fix DoDsp so it
; doesn't update the screen just to set the mouse window/dot.
; 
(defun (#drag-dot-hook
    (error-occurred (dot-to-mouse))
    (sit-for 0)
))

; set mark where button down, drag dot until button up
;
(defun (mouse-mark-region
    (drag-dot)
    (call-interactively (set-mark))
))


;----------------------------------------------------------------------
; dragging (scrolling) buffer text
;----------------------------------------------------------------------

(defun (drag-text
    (dot-to-mouse)
    (setq-default &drag-text-x (+ (set-left-offset) mouse-x))
    (setq-default &drag-text-y mouse-y)
    (set-mouse-button-up-hook "#drag-text-hook")
    (setq mouse-drag-cursor 3)
    (if show-intermediate-drag
	(set-mouse-drag-hook "#drag-text-hook")
    )
))

(defun (#drag-text-hook
    (error-occurred	$offset
	(setq $offset (- &drag-text-y mouse-y))
;	(setq mouse-warp mouse-x)

;	(provide-prefix-argument (/ (* mouse-warp $offset) 10)	;)
	(provide-prefix-argument (* mouse-warp $offset)
	    (scroll-one-line-up)
	)
	(if mouse-drag-text-horizontally
	    (set-left-offset (- &drag-text-x mouse-x))
	)
    )
    (sit-for 0)
    (setq &drag-text-y mouse-y)
))

;----------------------------------------------------------------------
; dragging modeline with mouse
;----------------------------------------------------------------------
; 

; drag-frozen-modeline toggles the frozen state of the window and drags the
; modeline.  This is useful for resizing a frozen window, or simply for
; freezing or unfreezing it.
; 
(defun (drag-frozen-mode-line
    (freeze-window)
    (drag-mode-line)
))

(defun (drag-mode-line
    (dot-to-mouse)
    (setq mouse-drag-cursor 1)
    (setq-default &drag-mode-line-window (current-window))
    (set-mouse-button-up-hook "#drag-mode-line-hook")
    (if show-intermediate-drag
	(set-mouse-drag-hook "#drag-mode-line-hook")
    )
))

(defun (windows-mode-line    $swin $win $line
    (setq $swin (current-window))
    (goto-window (current-window)
	(while (<= (++ $win) $swin)
	    (goto-window $win)
	    (+= $line (window-height) 1)
	)
    )
    $line
))

(setq grow-window-moves-text 0)

; BUG: this doesn't drag the minibuffer modeline.
; 
(defun (#drag-mode-line-hook
    (error-occurred
	(goto-window &drag-mode-line-window
	    (window-bottom-to-line mouse-y)
	    (pop-mark)
	)
    )
    (sit-for 0)
))
 
;----------------------------------------------------------------------
; drag window
;----------------------------------------------------------------------

(defun (mouse-drag-window
    (dot-to-mouse)
    (set-mouse-button-up-hook "#drag-window-button-up-hook")
    (if show-intermediate-drag
	(set-mouse-drag-hook "#drag-window-hook")
    )
    (setq-default &drag-window (current-window))
    ; we rely on the mouse to move dot to its window automatically.
    (setq track-mouse-window 1)
))

(defun (#drag-window-hook
    (dot-to-mouse)
    (if (& (!= (current-window) &drag-window)
	    (!= (current-window) (number-of-windows))
	    (!= (current-window) 1)
	)
	(progn
	    (message &drag-window "   " (current-window))
	    ; if we just moved down a window, go back to the last one we
	    ; were in so that transpose window will move it down.
	    ; Otherwise, it will move the window we were just in, moving
	    ; down the one we just moved into.
	    (if (> (current-window) &drag-window)
		(progn
		    (previous-window)
		    (transpose-windows)
		    ; dot is now in the lower window
		    (++ &drag-window)
		)
		(progn
		    (transpose-windows)
		    (previous-window)
		    (-- &drag-window)
		)
	    )
;	    (setq &drag-window (current-window))
	    (sit-for 0)
	)
    )
))

(defun (#drag-window-button-up-hook
    (#drag-window-hook)
    ; should really save this... instead, though, perhaps mouse.c should keep
    ; track-mouse-window set to 1 while the mouse button is down.
    (setq track-mouse-window 0)
))

;----------------------------------------------------------------------
; split, delete window
;----------------------------------------------------------------------

(defun (mouse-split-window $count
    (dot-to-mouse)
    (error-occurred
	(setq $count (- (window-height) (- (windows-mode-line) mouse-y)))
	(split-window-nicely $count)
    )
    (drag-mode-line)
))

(defun (mouse-delete-window
    (dot-to-mouse)
    (delete-window-nicely)
))

;----------------------------------------------------------------------
; mouse options
;----------------------------------------------------------------------

(defun (edit-mouse-options
    (edit-options 
	"mouse"
	"show-intermediate-drag"
    )
))

;======================================================================
; Load-time initilizations
;----------------------------------------------------------------------

(autoload "mouse-set-collapse-column"		"collapse.ml")

(set-menu-point-hook "dot-to-mouse")

(setq-default show-intermediate-drag		1)
(setq-default mouse-warp			1)
(setq-default mouse-drag-text-horizontally	1)

;----------------------------------------------------------------------
; Mouse key labels and legends
;----------------------------------------------------------------------

; #to-mouse-context moves dot so that it lies as close as possible to the
; position of the mouse cursor.  This is invoked by all mouse buttons via
; the mouse keymap hook.
; 
(defun (#to-mouse-context
    (save-command-context)
    (move-dot-to-x-y mouse-x mouse-y)
))
(with-local-map "@mouse-keymap"
    (set-local-keymap-hook "#to-mouse-context")
)

(setq mouse-prefix-string "\e[M")
(bind-to-key "@mouse-keymap" mouse-prefix-string)

;(define-global-abbrev (keys-to-string mouse-prefix-string) "--mouse-prefix--")

(defun (list-mouse-keys
    (#list-keys "*mouse-keys*" (interactive))
))

; #define-mouse-keys is just like #define-special-keys, except that it stores
; the key definitions in *mouse-keys* instead of *special-keys*.
; 
(defun (#define-mouse-keys  %special-key-buffer
    (setq %special-key-buffer "*mouse-keys*")
    (temp-use-buffer %special-key-buffer
	(erase-buffer)
    )
    (progn-args 1)
))

(progn
    (#define-mouse-keys
    ; define the key label variables, whose values are the raw strings
    ; 
    ; XXX The variable names are inconsistent with the keytop names!
    ; 
    (define-key "#mouse-left"		    "\e[M\001"  "MouseLeft")
    (define-key "#mouse-middle"		    "\e[M\002"  "MouseMiddle")
    (define-key "#mouse-right"		    "\e[M\003"  "MouseRight")
    (define-key "#mouse-shift-left"	    "\e[M\005"  "ShiftMouseLeft")
    (define-key "#mouse-shift-middle"	    "\e[M\006"  "ShiftMouseMiddle")
    (define-key "#mouse-shift-right"	    "\e[M\007"  "ShiftMouseRight")
    (define-key "#mouse-ctrl-left"	    "\e[M\011"  "CtrlMouseLeft")
    (define-key "#mouse-ctrl-middle"	    "\e[M\012"  "CtrlMouseMiddle")
    (define-key "#mouse-ctrl-right"	    "\e[M\013"  "CtrlMouseRight")
    (define-key "#mouse-ctrl-shift-left"    "\e[M\015"  "CtrlShiftMouseLeft")
    (define-key "#mouse-ctrl-shift-middle"  "\e[M\016"  "CtrlShiftMouseMiddle")
    (define-key "#mouse-ctrl-shift-right"   "\e[M\017"  "CtrlShiftMouseRight")
    (define-key "#mouse-meta-left"	    "\e[M\021"  "MetaMouseLeft")
    (define-key "#mouse-meta-middle"	    "\e[M\022"  "MetaMouseMiddle")
    (define-key "#mouse-meta-right"	    "\e[M\023"  "MetaMouseRight")
    (define-key "#mouse-modeline-left"	    "\e[M\041"  "ModelineMouseLeft")
    (define-key "#mouse-modeline-middle"    "\e[M\042"  "ModelineMouseMiddle")
    (define-key "#mouse-modeline-right"	    "\e[M\043"  "ModelineMouseRight")
    (define-key "#mouse-double-left"	    "\e[M\101"  "DoubleMouseLeft")
    (define-key "#mouse-double-middle"	    "\e[M\102"  "DoubleMouseMiddle")
    (define-key "#mouse-double-right"	    "\e[M\103"  "DoubleMouseRight")
    ; You are urged to avoid defining any more of the following for now...
    (define-key "#mouse-ctrl-modeline-left" "\e[M\051"	"CtrlModelineMouseLeft")
    (define-key "#mouse-shift-modeline-right" "\e[M\047" "ShiftModelineMouseRight")
    (define-key "#mouse-shift-modeline-left" "\e[M\045"	"ShiftModelineMouseLeft")
    )
)


;----------------------------------------------------------------------
; default mouse key bindings
;----------------------------------------------------------------------
; The point facility is used by dired.ml, buffer.ml, font.ml, and others,
; as well as by the Emacs help facility.  See point.ml for more details.
; 
; point-select	    chooses whatever is at mouse position
; point-delete	    deletes whatever is at mouse position


(bind-to-key "drag-dot"			    #mouse-left)
(bind-to-key "mouse-mark-region"	    #mouse-shift-left)
(bind-to-key "drag-text"		    #mouse-meta-left)
(bind-to-key "mouse-split-window"	    #mouse-ctrl-left)
(bind-to-key "drag-mode-line"		    #mouse-ctrl-modeline-left)
(bind-to-key "drag-mode-line"		    #mouse-modeline-left)
(bind-to-key "drag-frozen-mode-line"	    #mouse-shift-modeline-left)
(bind-to-key "drag-text"	    	    #mouse-ctrl-shift-left)

;(bind-to-key "menu-window-operations"	    #mouse-right)
(bind-to-key "point-Menu"		    #mouse-right)
(bind-to-key "menu-window-operations"	    #mouse-modeline-right)
(bind-to-key "menu-buffer-operations"	    #mouse-shift-modeline-right)
(bind-to-key "menu-buffer-operations"	    #mouse-shift-right)
(bind-to-key "menu-file-operations"	    #mouse-ctrl-right)

(bind-to-key "point-select"		    #mouse-middle)
(bind-to-key "point-delete"		    #mouse-shift-middle)
(bind-to-key "delete-window-nicely"	    #mouse-modeline-middle)
(bind-to-key "mouse-set-collapse-column"    #mouse-ctrl-middle)

(for-each-minibuffer-keymap
    (local-bind-to-key "point-select"	    #mouse-middle)
)

