; nroff-mode.ml	    major mode for editing nroff source
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; nroff-mode sets up the current buffer for editing nroff source text.  The
; nroff database is installed for word descriptions, so that typing ^X-^D on an
; nroff directive will show the description of that directive.  Lines that
; begin with '# are considered to be comments.  Inside comments, the editor
; behaves as if it were in text-mode, except that it maintains the '# prefix on
; each line --  goto-current-indent (ESC-RETURN), join-lines (^X-j), and
; fill-paragraph (ESC-j), #newline-and-indent (^J), and the auto-fill action
; all know about the comment prefix.  In nroff text, the paragraph delimiters
; are set up so that fill-paragraph fills  only the text that lies between
; nroff directive lines (beginning with . or ').
; 
; '# is preferred over \" for nroff comments because the latter is not
; transparent to nroff -- it treats it as a blank line.
;
; BUGS
; 
; At present the database contains raw nroff directives and the directives
; defined by the ms macro package.  It does not contain me directives, man
; directives, or mm directives.
;
;----------------------------------------------------------------------

(extend-database-search-list "troff" (concat database-directory "troff"))
(error-occurred (extend-database-search-list "troff" "~/troff"))
(defun (troff-mode
    (#enter-major-mode "troff-mode"
	(progn
	    (text-mode)
	    (setq mode-string		    "troff text")
	    (setq major-code-mode	    "troff-mode")
	    (setq major-comment-mode	    "troff-comment-mode")
	    (setq @fill-comment-action	    "fill-paragraph")

	    (setq description-search-list   "troff")
	    (use-syntax-table		    "troff")
	    (set-comment-delimiters	    "'# ")
	    (set-paragraph-delimiters	    "^[.'][^\n]*\n\\|^\n")
	    (setq &use-prefix-string	    0)

	    (auto-fill-mode 1)
	    (#troff-keybind)
	    (error-occurred (#troff-mode-hook))
	)
    )
))

; text-mode uses its own syntax table so we have to install the troff syntax
; table again here.  In this mode, a paragraph is any span of lines that begin
; with the comment prefix ('#).
; 
(defun (troff-comment-mode
    (#enter-major-mode "troff-comment-mode"
	(progn
	    (text-mode)
	    (use-syntax-table		    "troff")
	    (setq mode-string		    "troff comment")
	    (set-paragraph-delimiters	    "^[.'][^#]*\n\\|^\n")
	    (setq &use-prefix-string	    1)
	    (setq &prefix-column	    1)
	)
    )
))
(defun (#troff-keybind
    (local-rebind "#fill-for-context" "fill-paragraph")
))
(synonym-function "troff-mode" "nroff-mode")
(novalue)
