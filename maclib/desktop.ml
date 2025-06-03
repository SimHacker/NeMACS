; desktop.ml	save/restore screen and buffer layouts as named "desktops"
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; save-desktop
; restore-desktop
; push-desktop
; pop-desktop
; 
; LATER
; 
;   choose context from a list
;----------------------------------------------------------------------

;======================================================================
; desktop context object
;----------------------------------------------------------------------

; define an object that identifies a desktop context (window layout, a text
; description of the context, etc.)  This is what might be saved to memory
; files.  As a full-fledged Emacs object, it would have an edit-me action
; (possibly implemented as insert-self and update-self-from-buffer).
; 

; #desk-buffer-name	returns name of the buffer holding the given desktop
; 
(defun (#desk-buffer-name
    (if (nargs)
	(concat "*desktop-" (arg 1 ":_desktop name: ") "*")
	"*desktop*"
    )
))
(defun (save-desktop	$deskb
    (setq $deskb    (pass-interactiveness (#desk-buffer-name)))
    (save-window-layout $deskb)
))
(defun (restore-desktop
    (setq $deskb    (pass-interactiveness (#desk-buffer-name)))
    (save-window-layout $deskb)
))
(defun (toggle-desktop
    (save-window-layout "*window-layout*")
    (restore-window-layout "*other-window-layout*")
    (delete-buffer "*other-window-layout*")
    (rename-buffer "*window-layout*" "*other-window-layout*")
))

;----------------------------------------------------------------------
; desktop context stack
;----------------------------------------------------------------------


(defun (push-context	pushed-context-remark 
	(setq pushed-context-remark 
		(if prefix-argument-provided
			"nondescript desktop"
	    		(get-tty-string "Remark? ")
		)
	)
	(save-window-excursion (recursive-edit))
	(message pushed-context-remark
		"                        (restored context)")
))

