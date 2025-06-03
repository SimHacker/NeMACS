; font.ml	high-level font manipulation
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; On window systems that support multiple fonts, list-open-fonts may be used
; to display a list of the available fonts.  You can choose any of the fonts
; in the list by mouse-selecting its name; it will be used as the session font
; thereafter.
; 
; list-open-fonts	    displays a list of the names of available fonts.
;			    You can select a font from the list simply by
;			    mouse-selecting its name (usually MouseMiddle)
;			    where it appears in the list, or you can enter a
;			    recursive edit on the typeout window (via 'r') and
;			    hit RETURN.  You can also invoke
;			    set-frame-font-name at any time and give it the
;			    name of the desired font.
; 
; display-font		displays all the characters in the current font
;
; point-frame-font	is not to be called directly by the user.  It is
;			installed as the point-select action in the buffer
;			created by list-open-fonts, which contains a list of
;			font names, allowing you to choose the session font by
;			mouse-selecting its name in the list.  It changes the
;			session font to the font named by the word nearest
;			dot, which will be the moused word if invoked by a
;			mouse key.
;

; list-font-files shows the fonts in the system's font directory.  This makes
; sense only on some systems; use list-open-fonts instead.
; The terminal-specific package must set font-dir to the name of the
; directory in which font files reside.
; 
(defun (list-font-files
    (#insert-or-typeout (interactive) "*fonts*"
	(set-point-select-hook "point-frame-font")
	(widen-region)
	(erase-buffer)
	(set-mark)
	(filter-region (concat "ls -C " font-dir))
	(beginning-of-file)
	(use-syntax-table "font-name")
    )
))

(defun (list-open-fonts  $$i
    (#insert-or-typeout (interactive) "*fonts*"

	(setq $$i (number-of-fonts))
	(while (>= (-- $$i) 0)
	    (insert-string (font-name $$i) "\n")
	)

	(use-syntax-table "font-name")
	(set-point-select-hook "point-frame-font")

	(setq @editor-object-name	"font list")
	(setq @editor-exit-description	"exit")
	(setq @editor-description (concat 
"You are editing a list of names of available fonts.  You\n"
"can select a font from the list simply by\n"
"mouse-selecting its name (usually MouseMiddle) where it\n"
"appears in the list. You can also invoke set-frame-font-name at\n"
"any time and give it the name of the desired font.\n"
	))
    )
))

(use-syntax-table "font-name"
    (modify-syntax-entry "w    !-~")
    (modify-syntax-entry "     \t ")
)


; set-frame-font-name makes the font whose name is given be the current font
; in the current frame.  It acts as a front end to open-font and
; switch-to-font.
; 
(defun (set-frame-font-name  $ffont  $oldname
    (setq $ffont
	(if (| (interactive) (>= (nargs) 1))
	    (arg 1 ": set-frame-font-name (family.size) ")
	    ""
	)
    )
    (setq $oldname (font-name (current-font)))
    (if (!= $ffont "")
	(switch-to-font  (open-font $ffont))
    )
    $oldname
))

; set-default-frame-font-name changes the font associated with font index 0 to
; the given font.  Newly created frames will initially have that font as their
; frame font.
; 
(defun (set-default-frame-font-name	$ffont
    (setq $ffont (arg 1 ": set-default-frame-font-name "))
    (close-font 0)
    (open-font $ffont)
))

; get-frame-font-name returns the name of the current frame's current font.
; 
(defun (get-frame-font-name (font-name (current-font))))

(defun (point-delete-font
    (close-font (open-font (get-selection)))
))

(defun (point-frame-font
    (message "Font is now " (set-frame-font-name (get-selection)))
))

;----------------------------------------------------------------------
; font character browser
;----------------------------------------------------------------------

(defun (display-font	$di $j $font    $width
    (setq $font (arg 1 ": display-font (font) "))   ; get-tty-font
    (use-pop-up-frame "&font-browser-frame" "*font-display*"
	(set-point-select-hook "#send-font-character")

	; set defaults that may be overridden by our body arg
	; 
	(set-frame-font-name	$font)
	(set-frame-client-size	33 6)
	(set-frame-label	(concat "Font browser for frame " 
				    @pop-up-client-frame "    " $font))
	(set-icon-image		"clip")
	(set-icon-label		$font)

	(progn-args 2)

	(erase-buffer)
	(setq wrap-long-lines 0)
	(setq displayed-tab-size -1)
	(setq $width (- (get-frame-width) 1))
	(setq $width (min $width 32))
	(setq $di -1)
	(setq $j 0)
	(while (< (++ $di) 256)
	    (if (char-is-graphic $di)
		(progn
		    (insert-character $di)
		    (if (! (% (++ $j) $width))
			(insert-character '\n')
		    )
		)
	    )
	)
	(beginning-of-file)
    )
))

(defun (#send-font-character	$c
    (set-mouse-drag-hook "point-select")
    (dot-to-mouse)
    (setq $c (following-char))
    (switch-to-frame @pop-up-client-frame
	(insert-character $c)
	(sit-for 0)
    )
    (sit-for 0)
))

;----------------------------------------------------------------------
; specialized browser for icon font -- selecting sets client frame's icon
; 
(defun (display-icons
    (display-font "Icon"
	(set-point-select-hook "#icon-from-selection")

	(set-frame-label
	    (concat "Select icon for frame " @pop-up-client-frame))
	(set-frame-client-size 15 15)
    )
))

(defun (#icon-from-selection $icon
    (set-mouse-drag-hook "point-select")
    (dot-to-mouse)
    (setq $icon (following-char))
    (switch-to-frame @pop-up-client-frame
	(set-buffer-icon-image $icon)
	(sit-for 0)
    )
    (sit-for 0)
))

