; bubbles.ml    text bubbles for major modes
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This library provides a general facility available to many major modes.  It
; provides bubbles (placeholders) and optional program constructs.
; 
; Bubbles are placeholders for things to be typed in later; when text is
; typed into a buble, the buble disappears.
; 
; Optional parts are program constructs that may either be filled in, or
; deleted.
;
; By default, bubbles are words enclosed in angle brackets.
; An optional part of a program construct is inserted by a major-mode
; template has the text of the optional part of the construct enclosed in
; curly braces.
;
;FUNCTIONS
;
; The following are invoked directly by the user (via keys):
; 
;   delete-optional-marker
; 
;   delete-optional-part
; 
;   goto-next-bubble	    searches for the next bubble, and moves dot to it
;
; The following are invoked by major modes.
; 
;   insert-optional	    insert an optional marker,if desired, and the text
;			    that goes within it.  Invoked by a major mode
;			    template-inserting function.
; 
;   insert-bubble	    inserts a bubble with the given name.  Invoked
;			    by a major mode template-inserting function.
;
;   #setup-bubbles	    makes key bindings to the bubble/optional-part
;			    functions in the current buffer. Invoked by a
;			    major mode entry function (e.g. pascal-mode).
;   
; The following are invoked internally:
; 
; pop-bubble		    deletes the bubble around dot
;
;
;VARIABLES
;
;   bubble-begin-char	    is the string that begins a bubble.  Default "<".
;
;   bubble-end-char	    is the string that ends a bubble.  Default, ">".
; 
;   show-optional-part	    1 to insert optional parts, 0 to omit them
;
;   show-optional-marker    1 to insert optional part markers, 0 to omit them
;
;   show-bubble		    1 to insert bubbles, 0 to omit them
;
;LATER
; 
; This is intended to be temporary, and to later become available through a
; more general hierarchy of lists and marks.  At that time, the ability to
; quote the bubble-begin and end characters within bubbles should be added;
; for the time being, using the bubble-end-char within the region of the
; bubble will confuse pop-bubble. 
;
; HISTORY
;   {3} 1-Sep-88  Mike Gallaher (mg@unipress)
;	Reorganized, simplified interface to major modes, 
;	brought into line with 2.20.
; 
;   {2} 25-Feb-88 Tp Brisco (brisco@unipress)
;       *Heavily* reworked from roo's original ideas. Great ideas,
;       but the implementation was specific to ring-variables and
;       arrays. Removed this dependency and based it on "floating
;       regexps" -- hopefully, this will work with other languages
;       also.
;
;	Rewrote all the bubble code to use a "floating" regular expression
;	to find the "bubbles". Each entry of a bubble (conditionally) adds
;	that string (in regexp form) to a master string for searching for
;	bubble tokens delimited by bubble-{begin,end}-char.
;
;   {1} 13-Dec-87 Rachel Silber (roo@unipress)
;       Created.
;       
(setq-option-default option-begin-char	    "{")
(setq-option-default option-end-char	    "}")
(setq-option-default show-optional-part	    0)	    ; 1 to insert text of
						    ; optional part
(setq-option-default show-optional-marker   1)
(setq-option-default optional-name-regexp   "")	    ; 1 to insert marker for
						    ; optional part

(setq-option-default show-bubble	    1)	    ; 1 to insert bubbles

(setq-option-default bubble-begin-char	    "<")
(setq-option-default bubble-end-char	    ">")

(setq-default bubble-name-regexp	    "")
(setq-default &bubble-regexp (concat
	"\\w\\w*" bubble-end-char
	"\\|"
	bubble-begin-char "\\w\\w*" bubble-end-char
))

(declare-buffer-specific
    option-begin-char
    option-end-char
    show-optional-part
    show-optional-marker
    option-name-regexp

    bubble-begin-char
    bubble-end-char
    bubble-name-regexp
    show-bubble
    &bubble-regexp		; used by pop-bubble-key for quick
				; bubble identification.
)


;----------------------------------------------------------------------
; optional construct markers
;----------------------------------------------------------------------

; insert-optional <string> <body>

; NOTE: This used to invoke ada-menu-constructs whenever invoked with a
; prefix argument.  I removed (ada-menu-constructs) from this! - mg
; 
(defun (toggle-show-optional-part
    (#enter-minor-mode "show-optional-part"
	(message "Optional parts will be shown")
	(message "Optional parts will not be shown")
    )
))

; in-optional-part -- returns true if dot lies between the optional-part
; markers.  This is not very robust, and could be easily fooled.
; 
(defun (in-optional-part $pos $bpos $epos
    (setq $pos (dot))
    (save-excursion 
	(&  (length optional-name-regexp)
	    (! (error-occurred (search-reverse option-begin-char)))
            (! (error-occurred (search-forward option-end-char)))
        )
    )
))
    
; add-string-to-optional-regexp -- add a string to be searched with
; *along* with the other strings previously added.
; Should match on any occurrence of the strings.
; 
(defun (add-string-to-optional-regexp $add
    (setq $add (arg 1))
    (if (! (index optional-name-regexp (concat "\\b" $add "\\b")))
        (setq optional-name-regexp
            (if (= optional-name-regexp "")
                (setq optional-name-regexp 
                    (concat "\\b" $add "\\b"))
                (concat
                    optional-name-regexp
                    "\\|\\b" $add "\\b")
            )
        )
    )
))

; insert-optional inserts an optional part into the buffer.  The first arg is
; the string that will be inserted as the body of the optional part.
; insert-optional will insert the option-begin-char, the string, then execute
; the rest of the arguments, and then inserts the option-end-char.  The body
; arguments are usually things that insert strings into the buffer.
; 
(defun (insert-optional $io-str
    (setq $io-str (arg 1))
    (if (!= "" $io-str) (add-string-to-optional-regexp $io-str))
    (if (& show-optional-part show-optional-marker)
        (progn 
            (insert-string option-begin-char)
            (insert-string $io-str)
            (progn-args 2)
            (insert-string option-end-char)
        )
	(& show-optional-part (! show-optional-marker))
	   (progn
               (insert-string $io-str)
               (progn-args 2)
           )
    )
))

; goto-next-optional-part moves to what we believe is the next optional part.
; This routine is not really very robust, could get confused.
; 
(defun (goto-next-optional-part
    (if (| (! (length optional-name-regexp))
	    (error-occurred
		(re-search-forward
		    (concat option-begin-char
			    "\n*"
			    optional-name-regexp
			    "\n*.*"
			    option-end-char
		    )
		)
	    )
	)
        (error-message "no optional part found")
        (search-reverse option-begin-char)
    )
))

; delete-optional-part -- delete the text in-between and including the
; optional-part markers. This, again, is merely an approximation.
; 
(defun (delete-optional-part $mydot $goto-dot
    (setq $mydot (dot))
    (setq $goto-dot $mydot)
    (save-excursion
        (if (in-optional-part)
            (progn
                (search-reverse option-begin-char)
		(region-around-match 0)		; dot after, mark before
                (search-forward option-end-char)
                (if (< (dot) $mydot)
                    (error-message "Not in optional part")
		)
		(span-string-forward " \t")
                (erase-region)
		(delete-white-space)
		(setq $goto-dot (dot))
            )
            (error-message "Not in optional part") 
        )
    )
    (goto-marker $goto-dot)
))

; delete-all-optional-parts deletes all the optional text from the current
; buffer.
; 
(defun (delete-all-optional-parts
    (save-excursion
	(beginning-of-file)
        (while (! (error-occurred (goto-next-optional-part)))
            (forward-character)
            (delete-optional-part)
        )
    )
))

;----------------------------------------------------------------------
; deleting optional markers
;----------------------------------------------------------------------

; delete-optional-marker deletes the markers surrounding the optional part in
; which dot now lies.  This effectively makes the region "permanent".
; 
; NOTE:  This will delete the first occurrence of the option-end-char that is
; found after the option-begin-char.  It is safest to invoke this just after
; the optional part has been inserted, when you haven't typed anything into
; the optional part.
; 
(defun (delete-optional-marker
    (if (|  (! (in-optional-part))
	    (error-occurred 
		(save-excursion
		    (re-search-reverse (concat
			    "\\(" option-begin-char "\\)" optional-name-regexp
		    ))
		    (region-around-match 1)
		    (erase-region)
		    (search-forward option-end-char)
		    (region-around-match 0)
		    (erase-region)
		)
	    )
	)
        (error-message "Not in optional part")
    )
))

; delete-all-optional-markers deletes the optional-part markers from around
; the optional parts.
; 
(defun (delete-all-optional-markers
    (save-excursion
        (beginning-of-file)
        (while (! (error-occurred (search-forward option-begin-char)))
            (forward-character)
            (delete-optional-marker)
        )
    )
))
        

;=======================================================================
; bubbles
;=======================================================================

; add-string-to-bubble-regexp -- add a string to be searched with
; *along* with the other strings previously added.
; Should match on any occurrence of the strings.
; 
(defun (add-string-to-bubble-regexp $add
    (setq $add (concat "\\b" (arg 1) "\\b"))
    (if (! (index bubble-name-regexp $add))
        (setq bubble-name-regexp
            (if (length bubble-name-regexp)
                (concat bubble-name-regexp "\\|" $add)
		$add
            )
        )
    )
))

; insert-bubble inserts a bubble into the current buffer at dot, with the
; given string as its body.
;
(defun (insert-bubble $string
    (if show-bubble
	(progn
	    (add-string-to-bubble-regexp (arg 1))
	    (if (= (nargs) 1)
		(insert-string (concat 
		    bubble-begin-char (arg 1) bubble-end-char
		))
	    )
	)
    )
))

; goto-next-bubble
; 
(defun (goto-next-bubble
    (if (error-occurred (re-search-forward (concat
	    bubble-begin-char bubble-name-regexp bubble-end-char)
	))
        (error-message "no bubble found")
        (search-reverse bubble-begin-char)
    )
))
               
; pop-bubble lances the bubble on the current line.
; Currently limits to one bubble per line.
; 
(defun (pop-bubble $pos $bdot $adot
    (setq $pos (dot))
    (if (! (dot-in-comment))
	(save-excursion
	    (narrow-bounds-line
		(goto-marker $pos)
		(if (! (looking-at bubble-begin-char))
		    (search-reverse bubble-begin-char)
		)
		(region-around-match 0)	; work around
		(erase-region)		; bug in looking-at (?)
		(if (looking-at (concat
			bubble-name-regexp
			bubble-end-char
		    ))
		    (progn
			(region-around-match 0)
			(if (looking-at bubble-end-char); these 3 lines
			    (forward-character)		; work around
			)				; bug in looking-at
			(erase-region)
		    )
		)
	    )
	)
    )
))

;----------------------------------------------------------------------
; popping bubbles automatically
;----------------------------------------------------------------------

; A major mode may arrange to have bubbles popped automatically when the
; user types into them.  To do this, it need only invoke #setup-bubbles in
; its entry function.
; 
; #setup-bubbles is called by major mode entry functions, such as pascal-mode.
; It sets up key bindings in the current buffer to provide the standard
; bubble/option commands.  It also ensures that changes to the settings of
; bubble-begin-char and bubble-end-char are accounted for.  We could have
; pop-bubble-key build this each time, but that would cause a lot of
; malloc's in concat.
; 
(defun (#setup-bubbles
    (setq &bubble-regexp (concat
	bubble-begin-char "\\w\\w*" bubble-end-char
	"\\|"
			  "\\w\\w*" bubble-end-char
    ))
    ; Set to watch for bubbles
    (local-rebind "pop-bubble-key" "self-insert")
    (local-rebind "pop-bubble-key" "digit")

    ; These bindings are atrocious and need to be fixed.
    ; 
    (local-bind-to-key "delete-optional-part"        "\e\^d")	; ESC-^D
    (local-bind-to-key "delete-optional-marker"      "\em")	; ESC-m
;   (local-bind-to-key "delete-all-optional-markers" "\e\^m")   ; ESC-^M
    (local-bind-to-key "goto-next-bubble"            "\e\^i")	; ESC-^I

))

; pop-bubble-key is bound to keys that are normally bound to self-insert or
; digit (e.g., the printable characters).  It pops the bubble around or
; after dot and then invokes the global binding of the key that invoked it.
; 
(defun (pop-bubble-key
    (save-search
	(if (looking-at &bubble-regexp)
	    (error-occurred (pop-bubble))
	)
	; execute binding of the key, which is usually self-insert
	(pass-prefix-argument
	    (funcall
		(global-binding-of-key (char-to-string (last-key-struck)))
	    )

	)
    )
))

