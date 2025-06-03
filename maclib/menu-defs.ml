
; 
; This file was generated on Thu Sep  7 03:39:48 1989 by the menu compiler.
; Any changes you make will be lost when the menu compiler
; is next used to compile a menu tree.
; 

    (defun (menu|emacs
	(menu "menu|emacs"
	    "Help..."	(menu|emacs-help)
	    "Window..."	(menu|emacs-window)

	    "Buffer..."	(menu|emacs-buffer)
	    "File..."	(menu|emacs-file)

	    "Command..."	(menu|emacs-command)
	    "Options..."	(menu|emacs-option)
	)
    ))
(error-occurred (load "menu-keys.ml"))



    (defun (menu|emacs-help
	(menu "menu|emacs-help"
	    "Current..."	(menu|emacs-help-current)
	    "Key"	(%menu-key 301)	; describe-key
	    "History"	(%menu-key 302)	; list-keystroke-history
	    "Function"	(%menu-key 303)	; describe-function
	    "Variable"	(%menu-key 304)	; describe-variable
	    "Info"	(%menu-key 305)	; info
	    "Tutorial"	(%menu-key 306)	; tutorial
	    "News"	(%menu-key 307)	; #help-n-command
	    "Apropos"	(%menu-key 308)	; apropos
	    "Where Is"	(%menu-key 309)	; where-is-bound
	)
    ))





    (defun (menu|emacs-help-current
	(menu "menu|emacs-help-current"
	    "Recursive Edit"	(%menu-key 311)	; describe-recursive-edit
	    "Bindings"	(%menu-key 312)	; list-key-bindings
	    "Major Mode"	(%menu-key 313)	; describe-major-mode
	    "Buffer"	(%menu-key 314)	; describe-current-buffer
	)
    ))





    (defun (menu|emacs-window
	(menu "menu|emacs-window"
	    "Save Layout"	(%menu-key 316)	; save-window-layout-key
	    "Toggle Modeline"	(%menu-key 317)	; toggle-mode-line
	    "Zoom"	(%menu-key 318)	; zoom-current-window
	    "Split"	(%menu-key 319)	; split-window-nicely
	    "Transpose"	(%menu-key 320)	; transpose-windows
	    "Restore Layout"	(%menu-key 321)	; restore-window-layout-key
	    "Delete"	(%menu-key 322)	; delete-window-nicely
	    "Freeze"	(%menu-key 323)	; freeze-window
	    "Guard"	(%menu-key 324)	; guard-window
	    "Delete Others"	(%menu-key 325)	; delete-other-windows
	)
    ))





    (defun (menu|emacs-buffer
	(menu "menu|emacs-buffer"
	    "Major Mode..."	(menu|emacs-major-mode)
	    "Describe"	(%menu-key 328)	; describe-current-buffer
	    "Switch"	(%menu-key 329)	; switch-to-buffer-menu
	    "Rename"	(%menu-key 330)	; rename-current-buffer
	    "List"	(%menu-key 331)	; edit-buffer-list
	    "Delete"	(%menu-key 332)	; confirm-delete-buffer
	    "View All"	(%menu-key 333)	; windows-on-all-buffers
	    "Print"	(%menu-key 334)	; print-current-buffer
	)
    ))





    (defun (menu|emacs-major-mode
	(menu "menu|emacs-major-mode"
	    "C"	(%menu-key 336)	; c-mode
	    "MLisp"	(%menu-key 337)	; elec-mlisp-mode
	    "Troff"	(%menu-key 338)	; troff-mode
	    "Forth"	(%menu-key 339)	; forth-mode
	    "PostScript"	(%menu-key 340)	; postscript-mode
	    "Ada"	(%menu-key 341)	; adamacs-mode
	    "Text"	(%menu-key 342)	; text-mode
	    "Lisp"	(%menu-key 343)	; lisp-mode
	)
    ))





    (defun (menu|emacs-file
	(menu "menu|emacs-file"
	    "Find"	(%menu-key 345)	; find-file
	    "Describe"	(%menu-key 346)	; describe-current-file
	    "Insert"	(%menu-key 347)	; insert-file
	    "Rename"	(%menu-key 348)	; rename-current-file
	    "Save"	(%menu-key 349)	; delete-current-file
	    "Delete"	(%menu-key 350)	; write-current-file
	    "Revert"	(%menu-key 351)	; revert-file
	    "Print"	(%menu-key 352)	; print-current-buffer
	)
    ))





    (defun (menu|emacs-style
	(menu "menu|emacs-style"


	)
    ))





























    (defun (menu|emacs-command
	(menu "menu|emacs-command"

	    "Refresh"	(%menu-key 358)	; redraw-display
	    "Exit..."	(menu|emacs-exit)
	    "Edit..."	(menu|emacs-edit)
	    "Macro..."	(menu|emacs-macro)
	    "System..."	(menu|emacs-system)
	)
    ))








    (defun (menu|emacs-exit
	(menu "menu|emacs-exit"



	    "Not really!"	(%menu-key 367)	; nothing
	    "I'm sure!"	(%menu-key 368)	; exit-emacs




	)
    ))





    (defun (menu|emacs-edit
	(menu "menu|emacs-edit"
	    "Yank"	(%menu-key 374)	; yank-from-killbuffer
	    "Stuff"	(%menu-key 375)	; stuff-primary-selection
	    "Kill"	(%menu-key 376)	; delete-to-killbuffer
	    "Copy"	(%menu-key 377)	; copy-region-to-killbuffer
	)
    ))





    (defun (menu|emacs-macro
	(menu "menu|emacs-macro"
	    "Name & Bind"	(%menu-key 379)	; name-keyboard-macro
	    "Playback"	(%menu-key 380)	; execute-keyboard-macro
	    "Stop"	(%menu-key 381)	; stop-remembering
	    "Start"	(%menu-key 382)	; start-remembering
	    "Edit"	(%menu-key 383)	; edit-keyboard-macro
	)
    ))





    (defun (menu|emacs-system
	(menu "menu|emacs-system"
	    "Shell"	(%menu-key 385)	; shell
	    "PS Shell"	(%menu-key 386)	; psh
	    "Info"	(%menu-key 387)	; info
	)
    ))





    (defun (menu|emacs-option
	(menu "menu|emacs-option"
	    "Any"	(%menu-key 389)	; edit-options
	    "Help Options"	(%menu-key 390)	; edit-help-options
	    "Mouse"	(%menu-key 391)	; edit-mouse-options
	    "Minor Mode"	(%menu-key 392)	; edit-minor-modes
	    "Preferences"	(%menu-key 393)	; edit-session-options
	    "Environment"	(%menu-key 394)	; edit-environment-variable
	    "Ruler"	(%menu-key 395)	; edit-ruler
	    "Description"	(%menu-key 396)	; edit-word-description
	)
    ))



