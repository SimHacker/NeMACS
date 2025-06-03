; sunpanel.ml	Emacs side of Sun user interface engine
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This runs the PreScript user presentation engine in a background engine
; process.  The engine reads PreScript commands that direct it to display
; panels, and signals Emacs events when items are selected on the panels.
; (Presently, the engine does this by sending specialy-formatted strings to
; the Emacs session via its async process channel.) 
; 

(setq-default &panel-description-buffer    "panel.ps")
(setq-default &panel-description-file	(expand-file-name "~/panel.ps"))
(if (! (file-exists &panel-description-file))
    (setq-default &panel-description-file
	(concat prescript-directory "panel.ps"))
)

(declare-global @panel-mode)
(defun (panel-mode
    (#enter-minor-mode "@panel-mode"
	; turn it on
	(progn
	    (display-panel-window)
	)
	; turn it off
	(progn 
	    (delete-panel-window)
	)
    )
))

(defun (display-panel-window
    (execute-prescript-string 
	"(" &panel-description-file ") run 1 showpanel\n")
    (message "Updated panel")
))

(defun (delete-panel-window
    (execute-prescript-string "0 showpanel\n")
    (message "Removing panel...")
))

(defun (edit-panel-description
    (#start-editor-window &panel-description-buffer
	(error-occurred (read-file &panel-description-file))
	(setq @editor-save-action "#update-panel")
	(setq @editor-object-name "description of panel")
	(setq @editor-description (concat
"You are editing the description of a control panel.\n"
"Type %w " @editor-save-action " to update the panel from the description\n"
"in the buffer.\n"
	))
    )
))

(defun (#update-panel
    (write-current-file)
    ; turn off the existing panel and turn on the new one
    (panel-mode 0)
    (panel-mode 1)
    (message "Updated panel")
))


; #prescript-panel is invoked by the prescript output dispatcher
; for panel events, with dot just before the panel name.
; 
(defun (#prescript-panel $item $data
    (provide-prefix-argument 3 (forward-word))  ; now after item name
    (set-mark)
    (backward-word)
    (setq $item (region-to-string))
    (exchange-dot-and-mark)
    (skip-blanks-forward)
    (set-mark)
    (end-of-line)
    (setq $data (region-to-string))
    (if (error-occurred
	    (funcall (concat "panel-" $item))
	)
	(message-for 0 "error in item " $item ": " (last-error-message))
    )
))

;----------------------------------------------------------------------
; panel item actions
;----------------------------------------------------------------------
; Selecting a panel item named Xxx causes the function panel-Xxx to be
; invoked.

(defun (panel-MLisp
    (funcall $data)
    (sit-for 0)
))

(defun (panel-Window
    (menu-window-operations)
))

(defun (panel-Undo
    (undo-last)
    (sit-for 0)
))
(defun (panel-UndoMore
    (undo-more)
    (sit-for 0)
))
(defun (panel-Shrink
    (shrink-window)
    (sit-for 0)
))
(defun (panel-Grow
    (enlarge-window)
    (sit-for 0)
))
(defun (panel-Next
    (next-window)
    (sit-for 0)
))
(defun (panel-Close
    (make-iconic)
))
(defun (panel-Open
    (make-fullsize)
))

(defun (panel-message $msg
    (setq $msg (pass-mlisp-args 1 -1 (concat)))
    (string-to-process "_panel_" 
	(concat "/m message (" $msg ") itemlabel\n")
    )
))

;----------------------------------------------------------------------
; load-time initialization
;----------------------------------------------------------------------

(autoload "execute-prescript-string"	"prescript.ml")
(autoload "draw-file"			"prescript.ml")
(autoload "draw-current-buffer"		"prescript.ml")
(autoload "iprescript"			"prescript.ml")

(autoload "postscript-mode"		"postscript.ml")
(auto-major-mode "postscript-mode"	"*.ps")

(draw-file &panel-description-file)

(novalue)
