; indent.ml	context-sensitive indentation and prefix string support
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This section implements functions for filling and justifying text.  The
; most commonly used function is fill-paragraph (ESC-j), which moves the
; line breaks around in the current paragraph and indents it so that it
; fits between the left and right margins.  This facility is used by all
; the major modes, which can customize the indentation to suit themselves
; (by internally specifying indent and begin-fill hooks).
;
;SYNOPSIS
; 
;   fill-paragraph	ESC-j	    aligns the left margin and indents the
; 				    paragraph.  It also places as many
; 				    words as will fit on a line up to the
; 				    right margin.  Leaves one space between
; 				    words, with two spaces after
; 				    punctuation characters [.!?:]
;
;   justify-paragraph	ESC-J	    calls fill-paragraph and then justifies
; 				    all but the last line.
;
;   set-paragraph-style	^X-:	    sets the paragraph style options
; 				    (left-margin, right-margin, and
; 				    paragraph-column) according to the
; 				    current paragraph.  If paragraph-column
; 				    turns out to be the same as left-margin
; 				    (i.e., the first line has the same
; 				    indentation as the rest)
; 				    paragraph-column is set to zero.  Sets
; 				    &use-prefix-string if the second line
; 				    begins with a prefix string, and
; 				    &prefix-column to its indentation.
;
;   auto-fill-mode 		    Turns auto-filling on and off.  If on,
; 				    the line will wrap automatically if you
; 				    type past the right margin.  The new
; 				    line will be indented according to the
; 				    setting of left-margin.  In major modes
; 				    that use a prefix string (e.g.,
; 				    languages with comments), the prefix
; 				    string will be automatically inserted.
;
; The following functions are concerned with the prefix-string that is
; automatically maintained at the beginning of each line.
; 
; join-lines		^X-j	joins the next line onto the end of the
; 				current line, removing the prefix string
; 				(if any) and leaving one space between the
; 				last character of the current line and the
; 				first character of the next line.
;
; goto-current-indent	ESC-^M	moves to the first non-space character
; 				after the prefix string, if any, on the
; 				current line.
;
; indent-line		ESC-i	adjusts the indentation of the current line
;				appropriately for its context according to the
; 				current major mode.  For example, in text-mode,
; 				this slides the line left or right so that its
; 				first character lies on the left margin column.
; 
; #newline-and-indent	^J  	does newline, then does a slide-to-column
; 				to the column given by the buffer's
; 				indent-hook (see set-indent-hook).
;
; strip-prefix-from-region  	removes the prefix string from each line in
; 				the region.  add-prefix-to-region undoes this
;				(but beware of changing indentation).  This is
;				useful for uncommenting a region.
;
; add-prefix-to-region		prepends the prefix string to each line in the
;				region.  strip-prefix-from-region undoes
;				this.  This is useful for embedding
;				text in a language comment.
; 
;VARIABLES
;
; The paragraph style variables right-margin, left-margin, and paragraph
; column determine how paragraphs are to be formatted.  set-paragraph-style
; (^X-:)  sets these options to reflect the way the current paragraph
; looks.  See edit-ruler (ESC-^R) in ruler.ml for another convenient way to
; set them.
;
;   right-margin	defines the column of the right margin; no
; 			character will appear after this column.
; 
;   left-margin		defines the column left margin; all lines start in
; 			this column, except possibly the first line in the
; 			paragraph (see paragraph-column).
; 
;   paragraph-column	fill-paragraph and justify-paragraph align 
;			the first character of the first line of a paragraph
; 			in this column.
; 
;DESCRIPTION
;
; The indentation style of a paragraph is specified by giving the right
; margin, left margin, and paragraph column.  fill-paragraph (ESC-j) aligns
; the left edge of the paragraph in the left-margin column, and tries to
; keep all text to the left of the right-margin column.  If
; paragraph-column is non-zero, the first line of the paragraph will be
; indented so that its first character lies in paragraph-column.  If
; &use-prefix-string is nonzero in the current buffer, the value of the
; string variable prefix-string will be prepended to each line, starting in
; the column given by &prefix-column.  If &prefix-column is zero, the
; prefix will appear in the column given by left-margin, followed by the
; text on the rest of the line.
;
; Auto-filling allows you to type in text without worrying about having to
; type return to end each line.  As you type past the right-margin column,
; the line will be "wrapped" at the word boundary closest to the left of
; the right-margin column.  The wrapping will occur only if there is no
; text after the cursor on the current line.  Auto-filling is turned on by
; default; to disable it, invoke auto-fill-mode with an argument of 0.  To
; turn auto-filling back on, invoke auto-fill-mode with an argument of 1.
;
; The actual indentation used in a buffer depends on the major mode in
; effect in that buffer.  The default major mode for all buffers is
; normal-mode (see normal-mode.ml), which is intended to be generally
; useful for editing many types of text.  It is by definition is the
; "standard" behavior of Emacs; other major modes are described by telling
; how they differ from normal-mode.  Other major modes tailor the way
; certain commands work, the indentation style used, etc., to be especially
; useful for editing certain types of text, such as program source code.  A
; commonly used major mode is text-mode (see text-mode.ml) which is
; specifically designed for editing plain text, such as documents, letters,
; etc.  By convention, each major mode is assigned a name which ends with
; the suffix "-mode", and is implemented in a package by the that name.
; The function that turns that mode on also has the same name.
; See the documentation on each major mode to see how each one indents
; text.
; 
; To see what major modes are available at your site, you can look at all
; the files whose names end in "-mode.ml"; you may have to load the file
; yourself before you can use it.  To see what major modes your Emacs has
; already loaded, invoke apropos (^_-a) and give the argument "-mode".
;
;----------------------------------------------------------------------
; This package handles the basic prefix string support and the indent hook
; used by the internals of the generic comment-handling facility used by
; the major modes.  Most users do not need to do anything with these
; primitives; even those writing major modes need only use the comment
; facility.  However, there are some user-callable functions here because
; they rely on knowledge of the prefix string internals, such as join-lines
; (^X-j) and goto-current-indent (ESC-^M).
;
; The prefix string is a buffer-specific string that can appear at the
; beginning of each line in the buffer.
;
;----------------------------------------------------------------------
; The following are internal functions used by major modes.
;
;   set-prefix-string	    sets the prefix string for the current buffer
;			    to the given string.  This is used by the
; 			    set-comment-delimiters (comments.ml), and is
; 			    seldom invoked directly.
;
; set-indent-hook	    sets the indent hook for the current buffer to the
;			    given function.

;======================================================================
;VARIABLES
;
; These variables are intended to be set by major modes (through the
; comments package) and are almost never set by the user.
;
;   &use-prefix-string	    if nonzero, the prefix string will be inserted at
; 			    the column given by &prefix-column, or by
; 			    left-margin if &prefix-column is zero.  Text
; 			    will still be inserted at left-margin.
;
;   &prefix-column	    if nonzero, prefix-string will be inserted at
; 			    this column, otherwise at left-margin.  If the
; 			    prefix-string extends past the left-margin (as
; 			    it would if it was inserted there) the text
; 			    following it is inserted immediately after the
; 			    prefix-string.
;======================================================================
;INTERNALS
; The following are used internally by indent.ml:
;
;   #insert-prefix-string   Does nothing if &use-prefix-string is zero,
; 			    otherwise inserts the prefix string at the
; 			    prefix-column, or at left-margin if
; 			    prefix-column is zero.
;
;   #newline		    inserts a newline, and if &use-prefix-string is
;			    nonzero, inserts the prefix string.
;
;   #current-indent	    returns the column of the first non-blank
;			    character after a prefix string on the current
; 			    line.
;======================================================================
;LATER
; #newline-and-indent should outdent the new line by -prefix-arg tabstops.
;----------------------------------------------------------------------

;----------------------------------------------------------------------
; indent hook
;----------------------------------------------------------------------


; &old-indent-hook-behavior exists only so that the indent hooks in 
; major modes written for previous versions of Emacs will work without
; modification.  The major mode need only be changed to set
; &old-indent-hook-behavior to a nonzero value.
; 
; If &old-indent-hook-behavior is nonzero, then the major mode's indent hook
; will be invoked with dot at the end of the line BEFORE the line that is to
; be indented, rather than on that line itself.  If &old-indent-hook-behavior
; is zero (the default), then the hook is invoked with dot somewhere on the
; line that is to be indented.
; 
; This compatibility option will be removed in a future release, so you should
; rewrite your major mode indent hook so it will work when invoked on the line
; to be indented, rather than on the line before it, as in previous releases.
;
(declare-buffer-specific
    track-indent
    avoid-trailing-blanks
    @indent-hook
    &old-indent-hook-behavior	    ; compatibility option
)

(setq-default @indent-hook		"#default-indent-hook")
(setq-default &old-indent-hook-behavior 0)

; #invoke-indent-hook invokes the function named by @indent-hook.  It
; returns the value returned by that function.
;
; This function  exists only so that the &old-indent-hook-behavior option
; may emulate the behavior of indent hooks in previous versions of Emacs.
; If &old-indent-hook-behavior is nonzero, then the hook is invoked with dot
; at the end of the previous line, and then dot is restored to its former
; position.  Otherwise (the default), dot is not moved before the hook is
; invoked.
; 
(defun (#invoke-indent-hook
    (if &old-indent-hook-behavior
	(save-excursion
;	    (error-occurred (backward-character))   ; to end of previous line
	    (previous-line) (end-of-line)
	    (funcall @indent-hook)
	)
	(funcall @indent-hook)
    )
))


; set-indent-hook is invoked by major mode entry functions.  It installs the
; given function as the current buffer's indent hook.  The indent hook is a
; function, defined by a major-mode, which computes the column to which the
; current line should be indented.  This column is the one in which the first
; non-blank, non-prefix character should appear.  By convention, a major
; mode's indent hook is named <major-mode>-indent-hook, where <major-mode> is
; the name of the major mode.
; 
; A major mode defines an indent hook by calling, in its entry function,
; set-indent-hook with the name of the major mode's indentation-computing
; function as an argument.

; If the buffer's major mode does not define an indent-hook, that is, if it
; does not call set-indent-hook, then #default-indent-hook will be used.  The
; indent-hook is invoked by #newline-and-indent, indent-line, and
; tab-according-to-mode.
; 
; When the indent hook is called, dot will be somewhere on the line whose
; indentation is to be computed.  The indent hook should compute the column to
; which the current line should be indented, by examining the text that lies
; before it, and should return that column as its integer return value.  The
; hook should not move dot permanently; any motions it does make should be
; enclosed by a save-excursion.
; 
; The indent hook can affect the appearance of the line that is created by
; #newline-and-indent by calling set-prefix-string, and by setting
; &prefix-column, &use-prefix-string, left-margin.
;
; In previous versions of Emacs, the indent hook was invoked with dot at the
; end of the line BEFORE the line whose indentation is to be computed.
; A major mode whose indent hook behaves that way can emulate the old
; behavior by setting the buffer-specific variable &old-indent-hook-behavior
; to 1.  Such major modes should be re-written so their indent-hooks will
; work when invoked on the line to be indented, rather than on the line
; before it, as in previous releases.
; New major modes should use the new indent-hook behavior, and should
; not set &old-indent-hook-behavior.
;
(defun (set-indent-hook
    (setq @indent-hook (arg 1 ": set-indent-hook "))
    (set-auto-fill-hook "#auto-fill-hook")
))

(defun (#default-indent-hook
    (if track-indent
	(save-excursion
	    (previous-line)
	    (setq left-margin (current-indent))
	)
    )
    left-margin
))

;======================================================================
; Prefix string stuff
;----------------------------------------------------------------------
; variables
;   &paragraph-delimiters
;   prefix-string	    string inserted at beginning of lines
;			    (for now, this is "wired", i.e., built-in)
;   prefix-string-re	    matches the prefix string at the beginning
;			    of a line, e.g. "^;".  May also match all
;			    whitespace after prefix string.
;
(declare-buffer-specific prefix-string-re &use-prefix-string &prefix-column)

(setq-option-default prefix-string-re "")   ; re that matches prefix string

; set prefix-string to the given string.  Set prefix-string-re to the
; second argument string, or to (quote prefix-string) if none given.
; If no arguments given, sets prefix-string-re to (quote prefix-string)
; without changing prefix-string.
;
(defun (set-prefix-string   $dfl-re
    (if (& (! (error-occurred
		(setq $dfl-re
		       (arg 1 (concat ": set-prefix-string ("
				      prefix-string "): ")))))
	    (length $dfl-re))
	    ; perhaps here we should set prefix-string to "" if RETURN
	    ; typed at its prompt
	(setq prefix-string $dfl-re))
    (if (length (setq $dfl-re prefix-string))
	(progn
;	    (setq &use-prefix-string 1)
	    (setq $dfl-re

		  ;  set the default re to prefix-string with spaces and
		  ; tabs expanded to [ \t]* (literally) and matching
		  ; leading whitespace on line.  For example, "; " becomes
		  ; "^[ \t]*;[ \t]*"

		  (save-excursion
		      (temp-use-buffer "*scratch*"
			  (erase-buffer)
			  (insert-string "^ " (quote $dfl-re))
			  (beginning-of-file)
			  (set-mark)
			  (error-occurred
			      (re-replace-string "[ \t][ \t]*" "[ \t]*"))
			  (end-of-file)
			  (region-to-string)
		      )
		  )
	    )
	    (if (| (error-occurred
			(setq prefix-string-re
			       (arg 2 (concat ":_with matching re ("
					      $dfl-re "): "))))
		    (! (length prefix-string-re)))
		(setq prefix-string-re $dfl-re))
	)
	(setq prefix-string-re "")
    )
))


;----------------------------------------------------------------------
; generic #newline, #newline-and-indent.  Major mode may customize these
; by defining its own indent-hook.
;----------------------------------------------------------------------

; #newline-and-indent invokes the major mode's @indent-hook (see below for
; default definition) to compute the indentation for the next line.  Then
; inserts newline, the prefix string in the proper place, and moves to the
; column given by the indentation returned by the @indent-hook.
;
; @indent-hook can set left-margin, &prefix-column, &use-prefix-string
;
(defun (#newline-and-indent $col    delete-spaces-inside-tabs
    (save-search 
	(if (! (is-bound %multi-filling))
	    (examine-context)
	)
	(if (& avoid-trailing-blanks 
		(looking-at "[\t ]*$"))
	    (delete-white-space)
	)
	(newline)
	(setq $col (#invoke-indent-hook))
	(#insert-prefix-string)
	; the local binding of delete-spaces-inside-tabs to zero keeps
	; slide-to-column from zapping trailing spaces in the prefix string
	(slide-to-column $col)
    )
))

; #newline does a newline and inserts the prefix string at the start of the
; new line if appropriate.
; 
(defun (#newline
    (newline)
    (#insert-prefix-string)
))

; #insert-prefix-string inserts the prefix string at the prefix-column, or at
; left-margin if prefix-column is zero
;
(defun (#insert-prefix-string
   (if &use-prefix-string
       (progn (slide-to-column
		  (if &prefix-column &prefix-column left-margin))
	      (insert-string prefix-string)
       )
   )
))

(defun (indent-line	    $col    delete-spaces-inside-tabs
    (beginning-of-line)
    (if (! (is-bound %multi-filling))
	(examine-context)
    )
    (delete-white-space)
    (setq $col (#invoke-indent-hook))
    (#insert-prefix-string)
    ; the local binding of delete-spaces-inside-tabs to zero keeps
    ; slide-to-column from zapping trailing spaces in the prefix string
    (slide-to-column $col)
))

(defun (#set-prefix-column-from-current-line
    (save-excursion (save-restriction   (mark-line) (narrow-region)
	(exchange-dot-and-mark)
	(if (< right-margin
	       (setq &prefix-column
		     (if (error-occurred (re-search-reverse prefix-string-re))
			 comment-column
			 (progn (skip-blanks-forward) (current-column))
		     )
		)
	    )
	    (setq &prefix-column (- right-margin 20))
	    &prefix-column
	)
    ))
))

;----------------------------------------------------------------------
; miscellaneous generic functions that take prefix strings into account
;----------------------------------------------------------------------

; move to first non-blank column after prefix character
;
(defun (goto-current-indent
    (examine-context)
    (beginning-of-line)
    ; used to be   (& &use-prefix-string (looking-at prefix-string-re))
    (if (! (eobp))				; changed here - convex!strike
	(if (&	(length prefix-string-re)
		(looking-at prefix-string-re)
	    )
	    (re-search-forward ""))
    )
    (skip-blanks-forward)
))

(defun (#current-indent 
    (save-excursion
	(goto-current-indent)
	(current-column)
    )
))

; join the current line with the next, replacing the newline and the prefix
; string with a single space.
;
(defun (join-lines
    (examine-context)
    (prefix-argument-loop
	(end-of-line)
	(forward-character)		    ; goto start of next line
	(if (& &use-prefix-string	    ; if prefix string, nuke it
	       (looking-at prefix-string-re)
	       (! (looking-at comment-end-re)))
	    (progn (region-around-match 0) (erase-region)))
	(delete-previous-character)	    ; nuke the newline
	(delete-white-space)
	(insert-character ' ')
    )
))

(defun (strip-prefix-from-region
    (save-excursion
	(narrow-bounds-region
	    (beginning-of-file)
	    (error-occurred
		(re-replace-string (concat "^\\([ \t]*\\)" prefix-string) "\\1")
	    )
	)
    )
))

(defun (add-prefix-to-region
    (save-excursion
	(narrow-bounds-region
	    (beginning-of-file)
	    (error-occurred 
		(re-replace-string "^" prefix-string))
	)
    )
))

;======================================================================
; justify.ml	    text filling and justification
;----------------------------------------------------------------------

;----------------------------------------------------------------------
; The following sections describe the internal operation of this package,
; although the description is not yet complete.  You need not be concerned
; with it unless you want to understand how the generic filling operations
; work, and how they interact with major modes.
;----------------------------------------------------------------------
; INTERNAL FUNCTIONS
;
; The following are functions used internally, and by major modes; they are
; seldom invoked directly by users.
;
;   justify-line	inserts spaces throughout the line so the last
; 			character of the line is at the right margin, as
; 			given by right-margin.
; 
;   fill-to-end-of-buffer	fills the text from dot to the end of the
;				buffer.
;
;   set-begin-fill-hook	    	sets the current buffer's &begin-fill-hook.
; 				See indent.ml for set-indent-hook, which
; 				sets the buffer's indent hook and
; 				auto-fill-hook.
;   
;   #default-begin-fill-hook	The default begin-fill-hook.  By
; 				definition, this is the begin-fill-hook
; 				used by normal-mode.
;
;   #auto-fill-hook		The master auto-fill hook, used by all
; 				buffers that are in auto-fill mode.  This
; 				invokes #newline-and-indent, which in turn
; 				invokes the buffer's @indent-hook, which
; 				contains the knowledge of how the major
; 				mode is supposed to indent the line.  When
; 				the @indent-hook is called, %auto-filling
; 				will be bound to indicate that it is being
; 				called from the auto-fill-hook (rather than
; 				from #newline-and-indent).
;   
;INTERNAL VARIABLES
;
;   word-delimiter	A regular expression used to find word boundaries.
; 			This defaults to an RE that matches any non-null
; 			sequence of spaces and tabs.
; 
;SEE ALSO
; 
; text-mode.ml	    for the special filling options for plain text
;
; paragraphs.ml	    for functions that identify paragraphs, set the
; 		    paragraph delimiters
;
; indent.ml	    for prefix string and indent hook internals
;
; ruler.ml	    for a way to conveniently set the paragraph style
;		    options.
;
;----------------------------------------------------------------------


(setq-option-default word-delimiter "[ \t][ \t]*")

;----------------------------------------------------------------------
; paragraph style options
;----------------------------------------------------------------------
; paragraph-column
; left-margin
; right-margin
;
(defun (set-paragraph-style
    (save-excursion
    	(examine-paragraph-style)
    )
    (show-paragraph-style-options)
))

(defun (show-paragraph-style-options
    (message "left-margin = " left-margin
	     "   paragraph-column = " paragraph-column
	     "   &prefix-column = " &prefix-column
    )
))

; if &paragraph-examine-second-line is nonzero, examine-paragraph-style
; uses the second line of the paragraph to glean the left margin and prefix
; string settings.  If it is zero, it uses the last line in the paragraph.
;
(setq-default &paragraph-examine-second-line 1)

(defun (examine-paragraph-style
    (mark-paragraph)
    (setq paragraph-column (#current-indent))
    (save-excursion
	(next-line)
	(beginning-of-line)
	(if (setq &use-prefix-string (looking-at prefix-string-re))
	    (progn
		(skip-blanks-forward)
		(setq &prefix-column (current-column))
		(region-around-match 0)
	    )
	)
	(if &paragraph-examine-second-line
	     (setq left-margin (#current-indent)))
    )
    (previous-line)	; we were really on the line after the last one...
    (if (! &paragraph-examine-second-line)
	(setq left-margin (#current-indent)))
    (if (= left-margin paragraph-column)
	(setq paragraph-column 0)
    )
))

; fill-paragraph binds %fill-starting-dot to the position of dot at the
; time it was invoked
; 
(defun (fill-paragraph $old-overwrite	%fill-starting-dot
    (setq $old-overwrite overwrite-mode)	;  {4}
    (setq overwrite-mode 0)			;  {4}
    (setq %fill-starting-dot (dot))
    (save-excursion
	(save-restriction
	    (mark-paragraph)
	    (narrow-region)
	    (fill-to-end-of-buffer)
	)
    )
    (setq overwrite-mode $old-overwrite)
))

(defun (fill-region $old-overwrite	%fill-starting-dot
    (setq $old-overwrite overwrite-mode)	;  {4}
    (setq overwrite-mode 0)			;  {4}
    (save-excursion
	(if (< (mark) (dot))
	    (exchange-dot-and-mark)
	)
	(setq %fill-starting-dot (dot))
	(save-restriction
	    (narrow-region)
	    (fill-to-end-of-buffer)
	)
    )
    (setq overwrite-mode $old-overwrite)
))

; Fills the lines between dot and the end of the buffer (usually used within
; a narrowed buffer).
; 
; For the first line, invokes &begin-fill-hook with dot at the beginning of
; the buffer, which is narrowed to the text to be filled.  Anything that it
; leaves between the start of the buffer and dot will remain untouched.
; The integer it returns will be used as the indentation for the rest of
; the first line (following dot).
; 
; Since this calls #newline-and-indent, the @indent-hook will be invoked to
; break each line (including the first).  The variable %multi-filling will
; be bound so that the @indent-hook could use it to tell, for instance,
; that it should not do certain per-line calculations (such as figuring out
; whether it is in a comment).  Presumably the &begin-fill-hook took care
; of such things, so the @indent-hook need not do it for every line.
; 
(defun (fill-to-end-of-buffer	$rm+1	$line-begin $first-indent
				%multi-filling delete-spaces-inside-tabs
    (setq $first-indent (funcall &begin-fill-hook))
    (newline) (backward-character)	; newline guarantees
    ; beginning-of-line
    (error-occurred (re-replace-string prefix-string-re " "))
    (error-occurred (re-replace-string "\n" " "))
    (error-occurred (re-replace-string "[ \t][ \t]*" " "))
    (error-occurred 
	(re-replace-string "[.!?:][)}>""]*[.!?:]* " "& "))
    (delete-next-character)	; remove newline
    ; local binding of delete-spaces-inside-tabs to zero keeps
    ; slide-to-column from removing trailing spaces from prefix string
    (slide-to-column $first-indent)
    (setq $rm+1 (+ right-margin 1))
    (while (! (eobp))
	   (setq $line-begin (dot))
	   (goto-character (+ (dot) (- $rm+1 (current-column))))
	   (if (! (eobp))
	       (progn 
		      (if (! (looking-at "[ \t]"))
			  (re-search-reverse "[ \t]\\|^")
		      )
		      (if (>= $line-begin (dot))    ; word longer than line
			  (progn (goto-character $line-begin)
				 (re-search-forward "[ \t]"))
		      )
		      (delete-white-space)
		      (#newline-and-indent)
	       )
	   )
    )
    (delete-white-space)
    (beginning-of-line)
    (if (looking-at ".")	    ; if the last line is non-blank
	(progn
	      (end-of-line)	    ; go to the end
	      (newline))	    ; otherwise insert another blank line
    )
))

;----------------------------------------------------------------------
; master auto-fill hook
;----------------------------------------------------------------------


; #auto-fill-hook is installed as the default auto-fill-hook.
; It is invoked when the user types a word character past the right
; margin. Binds %auto-filling so that indent-hooks can check it.
;
; LATER:  see about invoking auto-fill-hook when typing a *nonword* character
; *anywhere* on a line that is too long.  This will automatically fix
; paragraphs quickly without too much overhead.
; 
(defun (#auto-fill-hook $old-overwrite	%auto-filling
    (setq $old-overwrite overwrite-mode)		  ;  {4}  
    (setq overwrite-mode 0)                               ;  {4}  

    (save-excursion
	(beginning-of-line)
	(move-to-column right-margin)
	; this does not work if the prefix string has a space in it and
	; the word is longer than the line.
	;
	(break-string-reverse " \t\n")
	(if (looking-at ".")
	    (progn			; word not longer than line
		(delete-white-space)
		(#newline-and-indent)
;		(if justify-paragraphs
;		    (save-excursion  
;			(previous-line)
;			(justify-line)
;		    )
;		)
	    )
	)
    )
    (setq overwrite-mode $old-overwrite)
    1	    ; to make self-insert insert the triggering character
))

;----------------------------------------------------------------------
; begin-fill hook setting
;----------------------------------------------------------------------
; the begin-fill-hook is invoked by fill-to-end-of-buffer with dot at the
; beginning of the buffer, which is narrowed to the text to be filled.
; 
; Anything that it leaves between the start of the buffer and dot will
; remain untouched.  The integer it returns will be used as the indentation
; for the rest of the first line (following dot).
;
(declare-buffer-specific	&begin-fill-hook)
(setq-default &begin-fill-hook	"#default-begin-fill-hook")

(defun
    (set-begin-fill-hook
	(setq &begin-fill-hook (arg 1 ": set-begin-fill-hook "))
    )
)

;----------------------------------------------------------------------
; Default begin-fill hook.  This will be used if a major mode does not
; define its own (via set-begin-fill-hook).  It is, by definition, the hook
; used by normal-mode.
;----------------------------------------------------------------------

(defun (#default-begin-fill-hook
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
    (if paragraph-column paragraph-column left-margin)
))

;----------------------------------------------------------------------
; justification functions
;----------------------------------------------------------------------
(defun (justify-paragraph $old-overwrite &from-justify
    (setq $old-overwrite overwrite-mode)       ;  {4}
    (setq overwrite-mode 0)                    ;  {4}
    (save-excursion
	(save-restriction
	    (mark-paragraph)
	    (narrow-region)
	    (fill-to-end-of-buffer)
	    (beginning-of-file)
	    (while (! (eobp))
		   (previous-line)
		   (justify-line)
		   (next-line)
		   (next-line)
		   (end-of-line)
	    )
	)
    )
    (setq overwrite-mode $old-overwrite)
))

; justify-line assumes that the line has already been filled (i.e., it does
; not extend past right-margin).
; 
; Will fail (failing search) if there are no spaces or tabs on the line.
; This function could be made cleaner, but it works for now...
;
(defun (justify-line $words $spaces $sub $linenum $old-overwrite
    (setq $old-overwrite overwrite-mode)		; {4}  
    (setq overwrite-mode 0)				; {4}  
    (setq $linenum (current-line-number))
    (end-of-line)
    (delete-white-space)
;    (if 1 ;(> (current-column) (- right-margin 10))	; {1}
	(progn						; {1} 
	    (beginning-of-line)				 
	    (setq $words 0)
	    (re-search-forward word-delimiter)
	    ; count the number of words
	    (while (& (! (eolp)) (! (eobp))
		      (= $linenum (current-line-number)))
		   (if (error-occurred (re-search-forward  "[ \t]"))
		       (end-of-line)
		   )
		   (++ $words)
	    )
	    (if (!= $linenum (current-line-number))
		(previous-line)
	    )
	    (if (& $words (! (eobp)))
		(progn
		      (-- $words)
		      (end-of-line)
		      (setq $spaces (+ 1 (- right-margin (current-column))))
		      (beginning-of-line)
		      (re-search-forward word-delimiter)
		      (while (& (> $spaces 0) (> $words 0))
			     (re-search-forward "[ \t]")
			     (if (setq $sub (/ $spaces $words))
				 (provide-prefix-argument $sub
				     (insert-character ' '))
			     )
			     (if (/ $words 2)
				 (if (/ (% $spaces $words) (/ $words 2))
				     (progn 
					    (++ $sub)
					    (insert-character ' ')
				     )
				 )
			     )
			     (-= $spaces $sub)
			     (-- $words)
		      )
		)
	    )
	)                                                 ; {1} 
;    )                                                     ; {1}
    (setq overwrite-mode $old-overwrite)
))


    



