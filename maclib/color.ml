; color.ml	Change colors of things in the Emacs display
;
;  If your display supports different colors, you can use this package to
; change the colors of various things in the Emacs display.  The objects
; that can be drawn in distinct colors are the
;
;	background upon which text is drawn
;	text itself
;	highlight stripe painted around modelines
;	text in modelines
;
; At present the color of the Emacs text cursor cannot be changed.
;
; The step-color functions cycle the specified color with no argument
; or set the color to any value given as a prefix argument, except
; a -1 prefix argument will cycle backwards.
;
; The function save-color-scheme saves the current set of colors in the
; given file.  To restore the colors to those values, simply load the file
; in which they were saved.  If given a prefix argument, the file will be
; emptied before the color settings are appended.

; HISTORY
;
; 04-Feb-87	Devon added prefix arguments to step-color

(defun (step-color  $cindex $cname
    (if (= prefix-argument -1)
	(setq prefix-argument-provided 0))
    (setq $cname
	  (if prefix-argument-provided
	      (arg 1 ": set-to-" prefix-argument " (color name) ")
	      (arg 1 ": step-color (color name) ")
	  )
    )
    (setq $cindex (execute-mlisp-string (concat "(" $cname ")")))
    (setq $cindex (if prefix-argument-provided
		   prefix-argument
		   (% (+ $cindex prefix-argument)
		      (+ (max-color) 1))))
    (execute-mlisp-string (concat "(" $cname " " $cindex ")"))
    (redraw-display)
    (novalue)
))

(defun (step-foreground-color
    (pass-prefix-argument (step-color "foreground-color"))))

(defun (step-background-color
    (pass-prefix-argument (step-color "background-color"))))

(defun (step-highlight-foreground-color
    (pass-prefix-argument (step-color "highlight-foreground-color"))))

(defun (step-highlight-background-color
    (pass-prefix-argument (step-color "highlight-background-color"))))

; #color-description returns an MLisp program that will restore the frame's
; color scheme to the way it is now.
; 
(defun (#color-description
    (concat
	"   (foreground-color		 " (foreground-color) ")\n"
	"   (background-color		 " (background-color) ")\n"
	"   (highlight-foreground-color  " (highlight-foreground-color) ")\n"
	"   (highlight-background-color  " (highlight-background-color) ")\n"
    )
))

(defun (save-color-scheme-as-resource
    (string-to-resource "ColorScheme" (#color-description))
))
(defun (save-color-scheme
    (temp-use-file (file-name-arg 1 ": save-color-scheme (in mlisp file) ")
	(if prefix-argument-provided (erase-buffer) (end-of-file))
	(insert-string
	    (#color-description)
	    "  (redraw-display)\n"
	)
	(write-current-file)
    )
))

;----------------------------------------------------------------------
; System-dependent color
;----------------------------------------------------------------------

; edit-color-scheme presents the color scheme of the current frame for
; editing.  You can change the color values shown and apply them to the
; current frame by typing ^X-^S in the editor buffer.
; 
(defun (edit-color-scheme
    (#start-editor-window "*colors*"
	(setq @editor-save-action "#update-color-scheme")
	(setq @editor-object-name "color scheme")
	(setq @editor-description (concat
"You are editing a textual description of the color scheme that\n"
"is active in the client frame.  Type %w" @editor-save-action
" to set the color\n"
"scheme of that frame from the description.\n"
	))
	
	(erase-buffer)
	(insert-string (get-color-scheme))
	(beginning-of-file)
    )
))

; #update-color-scheme is installed as the @editor-save-action in
; edit-color-scheme windows.
; 
(defun (#update-color-scheme
    (set-color-scheme (buffer-to-string (current-buffer-name)))
    (sit-for 0)
    (redraw-display)
))
