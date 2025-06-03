; text-mode.ml
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;
;   text-mode 			invokes this mode
;
;   fill-with-exdent		fills the current paragraph, but leaves the
; 				part of the paragraph before dot exdented.
; 				The first character of the paragraph will
; 				be left at paragraph-column.  The rest of
; 				the paragraph will be lined up at the next
; 				tab stop that lies after the end of the
; 				exdented text.
;
;DESCRIPTION
;
; This package provides a very simple assist for text entry.
;
; If you define a function called #text-mode-hook in your .emacs_pro,
; that function will be executed whenever text-mode is executed.  Usually
; text-mode is auto-executed when a file is visited, based on the file's
; extension, but you can invoke it explicitly.
;
;SEE ALSO
;   ruler.ml			display and change the tab stops and margin
; 				settings
;----------------------------------------------------------------------------


;----------------------------------------------------------------------
; Fill and indent hooks.  The begin-fill-hook can be made to treat the
; first line specially by setting one of the following variables.
; (This is meant as an example of how to use a begin-fill-hook to do such
; things, and is not very useful because it is not general enough).
; 
; 	&text-exdented-word 	moves the first word to paragraph-column,
; 				moves the rest of the text to the next
; 				tabstop after that word.  Leaves the
; 				left-margin set to that column, so that the
; 				text on subsequent lines is lined up at
; 				that column (this paragraph was justified
; 				that way.)
;
; 	&text-magic-char	acts similarly to &text-exdented-word
;				but uses all text up to a single
; 				punctuation character surrounded by
; 				spaces as the "word" to be exdented.
;
;----------------------------------------------------------------------

(setq-option-default text-mode-icon "textedit")

(declare-buffer-specific
    &text-magic-char
    &text-exdented-word
    &text-exdent-before-dot
    &text-leave-be
)

(defun (#text-begin-fill-hook
    (save-restriction 
	(mark-line) (narrow-region)

	; if &use-prefix-string is true, remove any existing prefix string
	; and insert a new one

	(if (! &use-prefix-string) (setq &prefix-column 0))
	(if (& &use-prefix-string (looking-at prefix-string-re))
	    (progn
		  (skip-blanks-forward)
		  (setq &prefix-column (if &use-prefix-string
					   (current-column)))
		  (region-around-match 0)	; nuke prefix string
		  (erase-region)
	    )
	    (delete-white-space)
	)
	(#insert-prefix-string)
	; Now the prefix string has been removed, and a new one inserted.
	; Dot is just after the prefix string.
	(if &text-leave-be
	    (progn
		(slide-to-column paragraph-column)
		(move-to-column left-margin)
	    )
	    &text-exdent-before-dot
	    (progn
		  (slide-to-column paragraph-column)
		  (if (is-bound %fill-starting-dot)
			  (goto-character %fill-starting-dot))
		  (tab-to-tab-stop)
		  (setq left-margin (current-column))
	    )
	    (& &text-magic-char
	       (! (error-occurred
		       (re-search-forward " [-=+|!#$%^&*~`'/,.] ")))
	    )
	    (progn
		  (set-mark)
		  (re-search-reverse "")
		  (delete-white-space)
		  (insert-character ' ')
		  (exchange-dot-and-mark)
		  (delete-white-space)
		  (tab-to-tab-stop)
		  (setq left-margin (current-column))
	    )
	    &text-exdented-word
	    (progn
		  (slide-to-column paragraph-column)
		  (re-search-forward "[ \t]")
;		  (forward-word)
		  (slide-to-column left-margin)
;		  (tab-to-tab-stop)
;		  (setq left-margin (current-column))
	    )
	    ; default behavior
;		(setq left-margin (+ (#current-indent) paragraph-column))
	    (if paragraph-column paragraph-column left-margin)
	)
    )
))
(defun (#text-indent-hook
    (if (& track-indent (! (is-bound %multi-filling)))
	(save-excursion	    	;$last-dot
	    (beginning-of-line)
	    (span-string-reverse " \t\n")
;	    (end-of-line)
;	    (setq $last-dot (dot))  ; $last-dot used in case ESC-i called at
				    ; top of buffer.
;	    (previous-line)
;	    (while (& (this-line-is-blank) (!= $last-dot (dot)))
;		(previous-line)
;		(end-of-line)	    ; ensures proper value for $last-dot    
;	    )
	    (if &use-prefix-string
		(#set-prefix-column-from-current-line)
	    )
	    (setq left-margin (#current-indent))
	)
	left-margin
    )
))
;----------------------------------------------------------------------
; user callable functions
;----------------------------------------------------------------------

(defun (fill-with-exdent	&text-exdent-before-dot &text-exdented-word
    (if prefix-argument-provided
	(setq &text-exdented-word 1)
	(setq &text-exdent-before-dot 1)
    )
    (fill-paragraph)
))

;----------------------------------------------------------------------
; text-mode major mode functions
;----------------------------------------------------------------------

(defun (text-mode
    (#enter-major-mode "text-mode"
	(progn
	    (use-abbrev-table "text-mode")
	    (use-syntax-table "text-mode")
	    (#text-mode-keybind)

	    (setq @fill-code-action	"fill-paragraph")
	    (setq mode-string "Text")
	    (set-buffer-icon-image text-mode-icon)

	    ; set-prefix-string is done only if the prefix-string-re is null,
	    ; to allow other major modes to mix-in text-mode, typically for
	    ; editing comments.  Note that such a mode must set
	    ; &use-prefix-string if it wants to use the prefix string.
	    ; 
	    (if (! (length prefix-string-re))
		(set-prefix-string "")
	    )
	    (set-paragraph-delimiters)
	    (setq left-margin			1)
	    (setq &auto-right-paren		0)

	    (setq &use-prefix-string		0)
	    (setq &prefix-column		0)
	    (setq comment-column		0)
	    (set-begin-fill-hook		"#text-begin-fill-hook")
	    (set-indent-hook			"#text-indent-hook")
	    (auto-fill-mode 1)

	    (error-occurred (#text-mode-hook))
	)
    )
))

(defun (#text-mode-keybind
    (local-rebind "#newline-and-indent"	    "newline-and-indent")
))

(defun (edit-text-mode-options
    ; prefix arg means show internal variables
    (provide-prefix-argument 1
	(edit-options
	    "&text"
	    "track-indent"
	)
    )
))

;----------------------------------------------------------------------
; text format menu
;----------------------------------------------------------------------
(defun (menu-text-mode
    (point-menu "Text Mode Menu"
	"Fill Current Paragraph"		(fill-paragraph)
	"Justify Current Paragraph"		(justify-paragraph)
	"Edit Tabstops and Margins"		(edit-ruler)
	"Set Style From Current Paragraph"	(set-paragraph-style)
	"Fill with Exdent"			(fill-with-exdent)
	"Fill with Exdented First Word"	(provide-prefix-argument 1
					     (fill-with-exdent))
    )
))


;======================================================================
; load time initialization
;----------------------------------------------------------------------

(use-syntax-table "text-mode"
	(modify-syntax-entry "      ")
	(modify-syntax-entry "(}   {")
	(modify-syntax-entry "(]   [")
	(modify-syntax-entry "()   (")
	(modify-syntax-entry "){   }")
	(modify-syntax-entry ")[   ]")
	(modify-syntax-entry ")(   )")
)

(error-occurred "#text-mode-load-hook")
(novalue)
