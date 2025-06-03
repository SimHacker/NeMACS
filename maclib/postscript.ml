; postscript.ml	   major mode for editing PostScript code
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This library implements postscript-mode, which handles comments as if in
; text-mode, "flashes" matching parentheses, and allows the contents of the
; buffer to be sent to the display server for interpretation.  postscript-mode
; provides a database containing descriptions of the standard PostScript
; operators, to which you can add descriptions of your own functions.  To
; arrange that postscript-mode be automatically used to edit files whose names
; end in ".ps", add the following lines to your .emacs_pro:
;   (autoload "postscript-mode"		"postscript.ml")
;   (auto-major-mode "postscript-mode"	"*.ps")
; 
; postscript-mode maintains two contexts, code and comment; the editor behaves
; appropriately as dot lies within a comment or not.  The leading comment
; prefix '%' is maintained within comments by fill-paragraph (ESC-j),
; indent-line (ESC-i), and #newline-and-indent (^J), and auto-fill-wrapping
; (typing past right margin when auto-fill-mode is on).  The editor otherwise
; behaves inside of comments as if it were in text-mode.
;
; Typing a close parenthesis character, as well as close square bracket, curly
; brace, or angle bracket, flashes the matching open paren, brace, etc. by
; momentarily moving dot over it for paren-flash-interval deciseconds.  If
; auto-align-close-paren is nonzero, the closing parenthesis will be moved so
; that it lies at the indentation level of the line on which its mate lies.
; 
; The postscript database is installed as the buffer's description search list,
; so you can see a description of any of the standard PostScript operators,
; status dictionary entries, etc. by moving dot over the word whereever it
; appears and invoking describe-word-in-buffer.  (If you have a mouse with
; default mouse key bindings, you can do this by hitting MouseMiddle while the
; mouse cursor is over the word of interest.)  You can install your own
; database in your home directory so that you can add descriptions of your own
; functions, variables, etc. without affecting the system-wide database.  To
; do this, type at the shell:
;	cd $HOME
;	dbcreate postscript
; 
; In the next Emacs session you start, postscript-mode will place that
; database at the head of the postscript search list so that new descriptions
; you create via edit-word-description (^U-^X-^D) will be added to it, and
; will override the descriptions found in the system-wide postscript database.
; See the discussion of databases in the UniPress Emacs Reference Manual and
; the UniPress Emacs User's Guide for more information on how to use the
; database facility.
; 
; FUNCTIONS
;
; postscript-mode	    	Sets up the current buffer for editing
; 				PostScript source code.
; 
; menu-postscript-mode	    	presents a menu of operations commonly invoked
; 				on PostScript programs, such as
; 				execute-buffer/file.  This is most often
; 				invoked indirectly through the Emacs top-level
; 				menu.
;
; edit-postscript-mode-options	invokes edit-options on the option variables
; 				that are relevant to postscript-mode, such as
; 				postscript-magic-brace.  Type the help
; 				character to see what you can do in this mode,
; 				or see the description of edit-options.
;			
; 
; OPTION VARIABLES
; 
; postscript-magic-brace    if nonzero, left brace inserts a leftbrace with
; 			    its matching right brace at the same indentation
; 			    level as the current line.
; 
; align-close-paren-with-open	If 1, align close paren in same column as
; 				matching paren.  Otherwise, align close
; 				paren with indentation (i.e., first
; 				non-blank character) of the line containing
; 				the matching close paren.  This affects
; 				flash-close-paren.
; 
; auto-align-close-paren    If 0, don't automatically align close paren
;			    when it is typed.
; 
; paren-flash-interval	    Time spent "flashing" a matching open paren.
; 			    Typing a closing parenthesis character (i.e.,
; 			    ),],}, or > ) will cause the cursor to momentarily
; 			    move to the matching open parenthesis and then
; 			    return to its actual position.  This "paren
; 			    flashing" is useful for spotting mismatched
; 			    parentheses as you enter the code.  The variable
; 			    paren-flash-interval specifies, in tenths of
; 			    seconds, the time that the cursor should sit on the
; 			    matching parenthesis.  If paren-flash-interval is
; 			    set to zero, paren flashing is disabled -- closing
; 			    parentheses simply insert themselves into the
; 			    buffer just like most other printing characters.
; 

(setq-default postscript-magic-brace 0)

(defun (postscript-mode
    (#enter-major-mode "postscript-mode"
	; turn it on
	(progn
	    (text-mode)

	    (if (!= major-code-mode "postscript-mode")
		(#postscript-keybind)
	    )
	    (setq mode-string			"PostScript code")
	    (setq major-code-mode		"postscript-mode")
	    (setq major-comment-mode		"postscript-comment-mode")
	    (setq @fill-comment-action		"fill-paragraph")
	    (setq tag-regexp			"^/")

	    (setq description-search-list	"postscript")
	    (use-syntax-table			"postscript")
	    (set-indent-hook		    "#postscript-code-indentation")
	    (set-comment-delimiters		"% ")
	    (set-paragraph-delimiters		"^[ \t]*%*\n\\|^\n")

	    (setq track-indent			1)
	    (setq &use-prefix-string		0)
	    (setq align-close-paren-with-open	0)
	    (setq close-paren-deletes-space	0)

	    (auto-fill-mode			1)
	    (error-occurred (#postscript-mode-hook))
	)
	; turn it off
	(progn 

	)
    )
))

; text-mode uses its own syntax table so we have to install the postscript
; syntax table again here.  In this mode, a paragraph consists of a span of
; lines each of whose first nonblank character is the comment prefix (%).
; 
(defun (postscript-comment-mode
    (#enter-major-mode "postscript-comment-mode"
	(progn
	    (text-mode)
	    (use-syntax-table		    "postscript")
	    (setq mode-string		    "PostScript comment")
	    (set-paragraph-delimiters	    "^[ \t]*%*\n\\|^\n")
	    (setq &use-prefix-string	    1)
	    (setq &prefix-column	    1)
	)
    )
))

(defun (#postscript-keybind
    (local-rebind "#fill-for-context" "fill-paragraph")
    ; functions that must be bound to certain keys
    (local-bind-to-key "#postscript-percent"	"%")

    (local-bind-to-key "#postscript-leftbrace"	"{")
    (local-bind-to-key "flash-close-paren"	"}" ")" "]")
    (local-bind-to-key "execute-psh-def"	"\e\^E")
    (local-bind-to-key "execute-psh-buffer"	"\^X\^L")

    (local-bind-to-key "tab"			"\t")
))

(defun (edit-postscript-mode-options
    (edit-options "postscript"
	"auto-align-close-paren"
	"align-close-paren-with-open"
	"paren-flash-interval"
    )
))

(defun (menu-postscript-mode
    (point-menu "PostScript Mode Menu"
	"Psh current buffer"			    (execute-psh-buffer)
	"Psh current def"			    (execute-psh-def)
	"Draw buffer in other view"		    (draw-current-buffer)
	"Edit PostScript options"		    (edit-major-mode-options)
    )
))
; ---------------------------------------------------------------------
; indenting ps code
; ---------------------------------------------------------------------

; This function is used by set-indent-hook for postscript-mode.
; #postscript-code-indentation is quite similar to #c-code-indentation,
; differing only in how it skips over comments.

(defun (#postscript-code-indentation
    (setq &use-prefix-string 0)
    (save-excursion
	; if this line begins with a } then find it's mate and return it's
	; current-indent
	(narrow-bounds-line)
	(beginning-of-file)
	(if (! (error-occurred (re-search-forward "^[ \t\n]*}")))
	    (progn
		  (widen-region)
		  (backward-balanced-paren-line)
		  (current-indent)
	    )
	    ; otherwise, go back to the last non-blank line and look there,
	    ; ignoring comments on that line only.
	    (progn
		  (widen-region)
		  (beginning-of-line)
		  (span-string-reverse " \t\n")
		  (beginning-of-line)
		  (narrow-bounds-line)
		  ; the following search is not airtight, but servicable.
		  (if (error-occurred (search-forward "%"))
		      (end-of-line)
		      (backward-character)
		  )
		  (widen-region)
		  (span-string-reverse " \t")
		  (if (= 123 (preceding-char))
		      (+ (current-indent) (abs fixed-tab-width))
		      (current-indent)
		  )
	    )
	)
    )
))


; 

;----------------------------------------------------------------------
; magic characters
;----------------------------------------------------------------------

(defun (#postscript-leftbrace
    (insert-character '{')
    (if (& postscript-magic-brace (eolp))
	(progn
	    (save-excursion
		(#newline-and-indent)
		(insert-character '}')
	    )
	    (#newline-and-indent)
	    (tab)
	)
    )
))
(defun (#postscript-percent
    (insert-string "%")
    (postscript-comment-mode)
))

; marks the postscript procedure definition around or after dot
; 
(defun (mark-postscript-def
    (re-search-forward "}[ \t]*def[^a-zA-Z]")
    (set-mark)
    (backward-paren)
    (while (progn
	       (span-string-reverse "\n \t")
	       (beginning-of-line)
	       (& (! (bobp)) (dot-in-comment))
	)
    )
))

; quote-postscript-string returns a version of the given string that is
; suitable for enclosure inside parentheses to form a postscript string
; constant.  It quotes open and close parentheses by preceding them with
; backslashes.
; 
(defun (quote-postscript-string	$s
    (setq $s (arg 1 ": quote-postscript-string "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(insert-string $s)
	(beginning-of-file)
	(save-search
	    (error-occurred (re-replace-string "[()\\]" "\\\\&"))
	)
	(set-mark)
	(end-of-file)
	(region-to-string)
    )
))

;----------------------------------------------------------------------

(use-syntax-table "postscript"
;   (modify-syntax-entry "      ")
    ; make just about everything be part of words
    (modify-syntax-entry "w    -+!$%^&=_~:?*|a-z@A-Z0-9#<>")

    ; add all the various types of parens.
    (modify-syntax-entry "(}   {")
    (modify-syntax-entry "(]   [")
    (modify-syntax-entry "()   (")
    (modify-syntax-entry "){   }")
    (modify-syntax-entry ")[   ]")
    (modify-syntax-entry ")(   )")
;    (modify-syntax-entry "(>   <")
;    (modify-syntax-entry ")<   >")

    (modify-syntax-entry "     """)  ; else forward/backward paren fails
    (modify-syntax-entry "     '")   ; else forward/backward paren fails
    (modify-syntax-entry "\\    \\") ; prefix char
)

(error-occurred (extend-database-search-list "postscript" 
		    (concat database-directory "postscript")))
(error-occurred (extend-database-search-list "postscript" "~/postscript"))

(auto-major-mode "postscript-mode"	"*.ps")
(novalue)
