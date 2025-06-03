; makefile.ml	    major mode for editing Makefiles
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This file defines a major-mode suitable for editing Makefiles.
; 
; makefile-mode		sets up the current buffer for editing Makefiles.
;			Emacs does this automatically for any file ending in
;			"akefile".  makefile-mode distinguishes between
;			comment context and code context.  Text in comments is
;			treated as in text-mode, except that the comment
;			prefix is maintained at the beginning of the line.  In
;			the body of the makefile, the TAB key inserts literal
;			tab characters, regardless of the settings of
;			tabstops, because the make program is very picky about
;			having tabs instead of spaces.

;======================================================================
; major mode functions
;----------------------------------------------------------------------

(defun (makefile-mode
    (#enter-major-mode "makefile-mode"
	(progn 
	    (provide-prefix-argument 1 (text-mode))
	    (setq mode-string "Makefile")
	    (setq major-code-mode "makefile-mode")
	    (setq major-comment-mode "makefile-comment-mode")

	    (use-syntax-table "makefile")
	    
	    (set-comment-delimiters "# ")
	    (set-paragraph-delimiters)
	    (setq &use-prefix-string 0)
	    (setq tabs-use-only-spaces 0)
	    (setq fixed-tab-width 8)
	    (setq @fill-comment-action "fill-paragraph")
	    (#makefile-keybind)
	)
    )
))

(defun (makefile-comment-mode
    (#enter-major-mode "makefile-comment-mode"
	(progn 
	    (setq mode-string "Makefile Comment")
	    (setq &use-prefix-string 1)
;	    (set-indent-hook "#comment-indent-hook")
;	    (set-begin-fill-hook "#comment-begin-fill-hook")
	)
    )
))

(defun (#makefile-keybind
    (local-bind-to-key "#makefile-hash"	    "#")
    (local-bind-to-key "flash-close-paren"  "}" ")")
    (local-bind-to-key "self-insert"        "\^i")
    (local-rebind "#fill-for-context"	"fill-paragraph")
))

(use-syntax-table "makefile"
    (modify-syntax-entry "(}   {")
    (modify-syntax-entry "(]   [")
    (modify-syntax-entry "()   (")
    (modify-syntax-entry "){   }")
    (modify-syntax-entry ")[   ]")
    (modify-syntax-entry ")(   )")

    (modify-syntax-entry "     """)  ; else forward/backward paren fails
    (modify-syntax-entry "     '")   ; else forward/backward paren fails
)

;----------------------------------------------------------------------
; magic characters
;----------------------------------------------------------------------

(defun (#makefile-hash
    (pass-prefix-argument (insert-character '#'))
    (examine-context)
))

;======================================================================
; miscellaneous functions
;----------------------------------------------------------------------

; The following functions are not quite finished yet; they are still hacks.

; fix-file-list prettifies the list of files in the region by sorting and
; indenting it.
; 
; (defun (fix-file-list
; 	(narrow-region)
; 	(end-of-file)
; 	(set-mark)
; 	(beginning-of-file)
; 	(re-replace-string "[ \t\n][ \t\n]*" "\n")
; 	(re-replace-string " *\\\\ *\n" "")
; 	(filter-region "sort")
; 	(beginning-of-file)
; 	(replace-string "\n" " ")
; 	(insert-string "\t")
; 	(while (! (eobp))
; 		(fix-line))
; 	(delete-white-space)
; 	(widen-region)
; ))
; (defun (fix-line
; 	(while (& (! (eobp)) (< (current-column) right-margin))
; 	    (search-forward " "))
; 	(if (> (current-column) right-margin)
; 	    (progn
; 		(search-reverse " ")
; 		(delete-white-space)
; 		(insert-string " \\\n\t")))
; ))
(novalue)
