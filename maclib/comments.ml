; comments.ml	    generic comment handling functions
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; The comment facility allows many major modes to treat comments in a uniform
; way.  Major modes that use it inform it what their comments look like, and
; may then call upon functions that perform operations, such as paragraph
; filling, within the bounds of the current comment.  This package also
; provides several user-callable functions for dealing with comments, such as
; next-comment, previous-comment, goto-or-create-comment, and
; set-comment-column.
;
;FUNCTIONS
;
; The following functions are intended to be invoked directly by the user,
; and may be bound to keys, etc.
; 
; kill-comment-line		kills the comment that starts on or contains
;				the current line, if there is one, along with
;				any whitespace between the comment and the end
;				of the code on the line.  If no comment begins
;				on the current line, does nothing and returns
;				zero.  Returns nonzero if a comment was
;				deleted.
; 
; kill-comment			kills the comment around or after dot, if
;				there is one.  If no such comment is found,
;				does nothing and returns zero.  Returns
;				nonzero if a comment was deleted.
; 
; goto-or-create-comment	creates an empty comment on the current
; 				line and leaves dot inside it, or if there
; 				is already a comment on the line, moves to
; 				the beginning of it
; 
; previous-comment-line		moves to previous line and executes
; 				goto-or-create-comment.  If there is an
; 				empty comment on the current line, removes
; 				it first.
;
; next-comment-line		similar to previous-comment-line but moves
; 				to the next line
;
; set-comment-column		sets the comment column to the column given
; 				by its prefix argument, or to the current
; 				column if no prefix argument given.
;
; shift-comment-right	shifts the comment on the current line to the right by
;			prefix-argument spaces and moves into it.  If given a
;			prefix argument of zero, shifts the comment to make it
;			fit entirely on the current line (i.e., before the
;			right margin), if possible.  Note that this only
;			shifts the first line of the comment; if you want to
;			adjust the rest of the comment to match it, you must
; 
; shift-comment-left	shifts the comment on the current line to the left by
;			prefix-argument spaces and moves into it.  If given a
;			prefix argument of zero, shifts the comment to make it
;			fit entirely on the current line (i.e., before the
;			right margin), if possible.  Note that this only
;			shifts the first line of the comment; if you want to
;			adjust the rest of the comment to match it, you must
; 
; set-comment-style	infers the preferred style of comment from the comment
;			nearest dot.  This style will be used for future
;			comments if preserve-comment-style is zero; otherwise
;			these settings will be overridden by the way the
;			comment already looks when a paragraph is filled
;			within it.  The comment style options dictate whether
;			the comment begin and end sequences are to appear on a
;			lines by themselves, and whether a continuation is to
;			be used.  set-comment-style decides that a comment
;			continuation is to be used if one appears on the
;			second line of the current paragraph.
; 
;VARIABLES
;
; use-comment-continuation	If nonzero, inserts comment continuation
; 				string at the start of each line
;
; preserve-comment-style	If nonzero, then paragraph fills done inside
;				of comments will attempt to preserve the style
;				that the paragraph already has.  If it is
;				zero, the style will be taken from the
;				settings last inferred by set-comment-style
;				from some existing comment.
; 
; comment-column		column in which the comment begins
; 
;MAJOR MODE FACILITIES
; 
; The following are used internally by major modes, and are not intended for
; most users.
;
; set-comment-delimiters    sets the comment delimiters in the current buffer
; 			    to the given strings.
;
; mark-comment		    places mark at end, dot at start of comment around
; 			    or after dot.  Return 1 on success, or 0 if no
; 			    comment is found anywhere after dot.
;
; do-inside-comment	    executes its arguments with the bounds narrowed to
;			    the text of the comment.  If
;			    preserve-comment-style is nonzero, this will
;			    temporarily set the comment-style options to
;			    reflect the current comment, execute its arguments
;			    (which presumably will do something to the
;			    comment), and revert the options to their previous
;			    values.  If preserve-comment-style is zero, the
;			    arguments are executed using the existing settings
;			    of the comment style options, previously set by
;			    set-comment-style; the comment style options are
;			    not disturbed.  The arguments may refer to the
;			    marker variables %comment-starting-dot, set to the
;			    point where dot was when it was invoked,
;			    &comment-begin-marker, set to the start of the
;			    comment begin delimiter, and &comment-end-marker,
;			    set to the start of the comment end delimiter.
; 
; %comment-starting-dot	is valid only inside of do-inside-comment, which sets
; 			it to the point where dot was when it invoked.
; 
; &comment-begin-marker	is valid only inside of do-inside-comment, which sets
; 			it to the start of the comment begin delimiter.
; 
; &comment-end-marker	is valid only inside of do-inside-comment, which sets
; 			it to the start of the comment end delimiter.
;
; The comment style options dictate how comments are to appear.  The fill and
; indent functions check them to see whether to use a prefix string, and if
; so, in what column, and whether comment delimiters are to be placed on
; separate lines.  They are set by examine-comment-style to reflect to the way
; the current existing comment comment already looks; however, users are
; supposed to call set-comment-style to do this for them rather than calling
; examine-comment-style directly.  These may also be temporarily set by by
; do-inside-comment, used by major modes, if preserve-comment-style is
; nonzero.  Note that settings made to these options will not affect paragraph
; fills if preserve-comment-style is nonzero, since they will then be
; overridden by the way the comment already looks.
;
;   &prefix-column	    column in which continuation character lies
;			    zero if no prefix character
;   &lone-comment-begin	    comment begin on line by itself
;   &lone-comment-end	    comment end on line by itself
;   &use-prefix string	    insert comment continuation at beginning of lines
;
; The following might be better off being kept with the rest of the
; context-sensing/switching facility...
; 
; #fill-for-context	fills the current paragraph if dot lies within a
;			comment, otherwise invokes the "code" filling action
;			installed by the major mode in the variable
;			@fill-code-action.  This is usually bound to the
;			fill-paragraph key by a major mode, so the user need
;			only type whatever they have bound fill-paragraph to
;			to invoke this.
; 
; @fill-code-action		defaults to fill-paragraph
; @fill-comment-action		defaults to #fill-inside-comment
; 
;INTERNALLY USED FUNCTIONS AND VARIABLES
; 
; #set-comment-markers 	Sets &comment-begin-marker to the start of the comment
; 			begin delimiter, and &comment-end-marker to the start
; 			of the comment end delimiter.  Leaves dot just before
; 			the begin-comment delimiter (i.e., at
; 			&comment-begin-marker) and mark just after the ending
; 			comment delimiter (*not* at &comment-end-marker).
;
; #do-inside-comment	examines the comment around or after dot for its
;			"style".  Calls examine-comment-style to set the
;			comment-style options.  It then executes its arguments
;			with the bounds narrowed to the region between the
;			beginning of the line on which the comment began, and
;			the beginning of the line after that on which the
;			comment ended.  The arguments may refer to the marker
;			variables %comment-starting-dot, set to the point
;			where dot was when it was invoked,
;			&comment-begin-marker, set to the start of the comment
;			begin delimiter, and &comment-end-marker, set to the
;			start of the comment end delimiter.
; 
; #do-inside-comment-preserving-style	is like #do-inside-comment but uses
;					the existing style of the comment
;					instead of using the current settings
;					of the style options.  Actually, it
;					uses temporary settings of those
;					options, so it doesn't disturb their
;					existing settings.
; 
; examine-comment-style	    sets the innermost instances of the comment-style
;			    options according to the current comment.  Sets
;			    &comment-begin-marker to the start of the comment
;			    begin delimiter, and &comment-end-marker to the
;			    start of the comment end delimiter.  Leaves mark
;			    after the comment delimiters, and dot at the
;			    beginning of the line on which the comment
;			    started.
; 
; fit-comment	    shift comment on line right by prefix-argument spaces.  If
;		    no prefix argument, defaults to 4 spaces.  If prefix arg
;		    is zero, moves comment to last tab-stop that will allow it
;		    to fit on the line, if possible; else, leaves comment at
;		    first tabstop past end of code.  This is invoked by
;		    shift-comment.
; 
; shift-comment		    shifts the comment on the current line right by
;			    prefix-argument spaces, or left if prefix argument
;			    is negative.  If prefix argument is zero, moves
;			    the comment to the rightmost tabstop that would
;			    allow it to fit between that column and the
;			    right-margin.
; 
;BUGS
; 
;   Each major mode can have only one type of comment delimiter; this is by
;   far the worst deficiency of the current implementation.

;----------------------------------------------------------------------
; Comment handling interface to justify/prefix-string scheme
;----------------------------------------------------------------------

(if (! (is-bound &use-prefix-string))
    (load "indent.ml")
)

(declare-buffer-specific
    comment-begin	; used to introduce new comments
    comment-begin-re	; regular expression that matches a comment-begin
    comment-end		; used to end new comments
    comment-end-re	; regular expression that matches a comment-end
    use-comment-continuation	; if true, insert continuation comments at
				; start of new lines when appropriate
    &inside-block-comment	; true if inside a block comment
)

;----------------------------------------------------------------------
; Comment style options.
;----------------------------------------------------------------------
; 

; These variables dictate how comments should look.
; 
(declare-buffer-specific
    &lone-comment-begin
    &lone-comment-end
    &comment-begin-marker
    &comment-end-marker
)

; set comment-style options according to current comment without moving
; dot.
; 
(defun (set-comment-style
    (save-excursion 
	(examine-comment-style)
    )
    (if (interactive)
	(message "comment-column = " comment-column)
    )
))

(defun (#do-inside-comment
	    %comment-starting-dot
    (save-excursion
	(save-restriction
	    (setq %comment-starting-dot (dot))
	    (if (! comment-column)
		(examine-comment-style)
		(#set-comment-markers)
	    )
	    ; we include the entire line before the comment start delimiter
	    ; so that the column numbers will be correct.
	    (beginning-of-line)
	    (narrow-region)
	    (goto-character %comment-starting-dot)
	    (progn-args 1)
	)
    )
))

(defun (#do-inside-comment-preserving-style
	    %comment-starting-dot
	    &prefix-column
	    &lone-comment-begin
	    &lone-comment-end
	    comment-column
    (pass-mlisp-args 1 -1 (#do-inside-comment))
))

(defun (do-inside-comment
    (if preserve-comment-style
	(#do-inside-comment-preserving-style 
	    (progn-args 1)
	)
	(#do-inside-comment
	    (progn-args 1)
	)
    )
))

; test-comment-style is for debugging do-inside-comment
; (defun (test-comment-style
;     (do-inside-comment
; 	(recursive-edit)
;     )
; ))

; examine-comment-style sets the innermost instances of the comment-style
; options according to the current comment.  Sets &comment-begin-marker to
; the start of the comment begin delimiter, and &comment-end-marker to the
; start of the comment end delimiter.  Leaves mark after the comment
; delimiters, and dot at the beginning of the line on which the comment
; started.
;
(defun (examine-comment-style
    (#set-comment-markers)
    ; dot is just before comment-begin delimiter
    (setq &lone-comment-begin
	  (looking-at (concat comment-begin-re "$")))
    (save-excursion
	(goto-character &comment-end-marker)
	(beginning-of-line)
	(setq &lone-comment-end
	      (looking-at (concat comment-end-re "$")))
    )
    ; mark is after comment end delimiter, dot is before comment start
    ; delimiter
    (end-of-line)		    ; end of line on which comment started
    (if (< (dot) (mark))    	    ; if comment spans more than one line
	(progn (forward-character)
	       (setq &use-prefix-string (looking-at prefix-string-re))
	       (previous-line)
	) 
    )
    (beginning-of-line)
))

; Sets &comment-begin-marker to the start of the comment begin delimiter,
; and &comment-end-marker to the start of the comment end delimiter.
; Leaves dot just before the begin-comment delimiter (i.e., at
; &comment-begin-marker) and mark just after the ending comment delimiter
; (*not* at &comment-end-marker).
;
(defun (#set-comment-markers
    (if (error-occurred (re-search-forward comment-end-re))
	(error-message "can't find end of comment"))
    (set-mark)
    (re-search-reverse "")
    (skip-blanks-forward)
    (setq &comment-end-marker (dot))
    (if (error-occurred (re-search-reverse comment-begin-re))
	(error-message "can't find beginning of comment"))
    (skip-blanks-forward)
    (setq &comment-begin-marker (dot))
    (setq comment-column (current-column))
    (setq &prefix-column (+ 1 comment-column))
    (setq left-margin (+ 3 comment-column))
))

;----------------------------------------------------------------------
; comment delimiter setting
;----------------------------------------------------------------------

; set-comment-delimiters <comment-begin> <comment-end> <comment-continuation>
; 
; Teaches various part of emacs about the strings to be used for comment
; delimiters.  if the comment-end argument is omitted, it defaults to
; end-of-line.  if the continuation argument is omitted, it defaults to the
; comment-begin-string.
; 
(defun (set-comment-delimiters	$begin $end $prefix-string
    (setq $begin (arg 1 ": set-comment-delimiters (begin) "))
    (if (| (error-occurred
	        (setq $end	(arg 2 ":_comment-end-delimiter: ")))
	   (& (length $begin) (! (length $end))))   ; if given begin but
						    ; no end, assume
						    ; comment is ended by
	(setq $end "\n")			    ; newline
    )
    (if (| (error-occurred
		(setq $prefix-string (arg 3 ":_comment-continuation: ")))
	   (! (length $prefix-string)))
	(setq $prefix-string $begin)	; default to same as begin
    )

    (if (interactive)
	(setq &use-prefix-string (length $begin))	; use it if non-null
    )
    (setq comment-begin $begin)
    (setq comment-begin-re (#string-to-re $begin))
    (setq comment-end $end)
    (setq comment-end-re (#string-to-re $end))

    (if (& (length $begin) (length $end))
	(progn
	    (if (< (length $begin) 2) (setq $begin (concat $begin " ")))
	    (if (< (length $end) 2) (setq $end (concat $end " ")))
	    (modify-syntax-entry (concat "  { " (substr $begin 2 1)
						(substr $begin 1 1)))
	    (modify-syntax-entry (concat "   }" (substr $end 2 1)
						(substr $end 1 1)))
	)
    )
    (set-prefix-string $prefix-string)
    (if (interactive)
	(set-paragraph-delimiters &paragraph-delimiters-seed))
    (novalue)
))

; Return an re that matches the argument string, "collapsing" whitespace.
; That is, where the argument has whitespace, the target string can have
; zero or more whitespace characters at the corresponding point and still
; match.  Newlines in the argument will be converted to $, but they must be
; the last character in the string if that is to work properly.
; The re will match all leading whitespace.
; For example, "; " becomes "^[ \t]*;[ \t]*"
;	       "\n" becomes "[ \t]*$"
;
(defun (#string-to-re
	(save-excursion
	    (temp-use-buffer "*scratch*"
		(erase-buffer)
		(insert-character ' ')	; for implicit leading whitespace
		(insert-string (quote (arg 1))) ; arg can't depend on buffer!
		(beginning-of-file)
		(set-mark)
 		(error-occurred (re-replace-string "[ \t][ \t]*" "[ \t]*"))
;		(error-occurred (re-replace-string "[ \t]+" "[ \t]*"))
		(error-occurred (re-replace-string "\n" "$"))
		(end-of-file)
		(region-to-string)
	    )
	)		      
))

;----------------------------------------------------------------------
; user-accessible commands
;----------------------------------------------------------------------

(defun (set-comment-column
    (setq comment-column
	  (if prefix-argument-provided
	      prefix-argument
	      (current-column)
	  )
    )
    (if (interactive)
	(message "comment-column = " comment-column))
 
))

; kill-comment kills the comment around or after dot, if there is one.
; 
(defun (kill-comment
    (if (mark-comment)	; returns nonzero if a comment was found
	(delete-to-killbuffer)
    )
))

; kill-comment-line kills the comment that starts on or contains the current
; line, if there is one.  If no comment begins on the current line, does
; nothing and returns zero.  Returns nonzero if a comment was deleted.
; 
(defun (kill-comment-line   $kcl-go-for-it
    (save-restriction
	(mark-line)
	(narrow-region)
	(setq $kcl-go-for-it
	    (|	(! (error-occurred (re-search-forward comment-begin-re)))
		(sense-dot-in-comment)
	    )
	)
    )
    (if (& $kcl-go-for-it (mark-comment))
	(progn
	    (delete-to-killbuffer)
	    (delete-white-space)
	    1
	)
	0
    )
))

; mark-comment sets dot at the beginning, mark at the end of the comment
; around or after dot.  Return 1 if succeeded, 0 if no comment found anywhere
; after dot.  If a comment begin is found with no comment end, marks the end
; of the buffer, leaves dot just before the comment begin, and returns 1
; (success).
;
(defun  (mark-comment
    (if (error-occurred (re-search-forward comment-end-re))
	(end-of-file))
    (set-mark)
    (if (error-occurred (re-search-reverse comment-begin-re))
	(progn
	    (beginning-of-file)
	    0
	)
	1
    )
))

; this version marks comment after dot.
;(defun  (mark-comment
;    (if (! (error-occurred (re-search-forward comment-begin-re)))
;	(progn
;	    (re-search-reverse "")
;	    (set-mark)
;	    (if (error-occurred (re-search-forward comment-end-re))
;		(end-of-file))
;	    1
;	)
;	0
;    )
;))

; go to the start of the text of the existing comment on the current line
; (after the comment begin string), or create a new one in the comment
; column
; 
(defun (goto-or-create-comment
    (save-restriction (mark-line) (narrow-region)
	(if (error-occurred
		(re-search-forward comment-begin-re))
	    (progn
		(extend-to-column comment-column)
		(if (! (looking-at "[ \t]*$"))
		    (progn (end-of-line) (tab))
		)
		(insert-string comment-begin)
		(delete-white-space)
		(insert-character ' ')
		(push-mark)
		(if (&  (!= comment-end "\n")
			(! (looking-at comment-end-re))
		    )
		    (insert-string " " comment-end)
		)
		(exchange-dot-and-mark)
		(pop-mark)
	    ) 
	)
    )
))

(defun  (next-comment-line
    (goto-or-create-comment)
    ; if comment is empty, remove it
    (if (looking-at (concat "[ \t]*" comment-end-re))
	(kill-comment-line))
    (while (progn
	(pass-prefix-argument (next-line))
	(& (! (eobp)) 
	    (progn (beginning-of-line) (! (bobp)))
	    (sense-dot-in-comment)
	)
    ))
    (goto-or-create-comment)
))

(defun (previous-comment-line
    (provide-prefix-argument (- prefix-argument)
	(next-comment-line)
    )
))

; comment-region encloses the region inside a language comment as dictated by
; the current buffer's major mode.  This will make that part of the file
; invisible to the applications that process it.
; 
(defun (comment-region
    (save-excursion 
	(narrow-bounds-region
	    (mark-whole-buffer)
	    (if (!= comment-begin prefix-string)
		(insert-string comment-begin)
	    )
	    (add-prefix-to-region)
	    (end-of-file)
	    (if (!= comment-end "\n")
		(insert-string comment-end)
	    )
	)
    )
))

; uncomment-region uncomments the region enclosed by dot and mark
; according to the current buffer's major mode.  Note that the prefix
; prepended to all lines but the first and last must exactly match the
; prefix-string in order to be removed.  This is best used to undo the effect
; of comment-region, rather than to uncomment text that may have been
; contaminated by human contact.
; 
(defun (uncomment-region
    (narrow-bounds-region
	(if (looking-at comment-begin)
	    (progn 
		(region-around-match 0)
		(erase-region)
	    )
	)
	(end-of-file)
	(if (!= comment-end "\n")
	    (error-occurred 
		(re-search-reverse comment-end)
		(region-around-match 0)
		(erase-region)
	    )
	)
	(mark-whole-buffer)
	(strip-prefix-from-region)
    )
))


; dot-in-quote returns nonzero if dot is inside a quoted string
; This only works for a few cases yet, so it is "undocumented"
;
(defun (dot-in-quote	$anchor	    $count
	(save-excursion (re-search-reverse "[^\\]\n\\|\\`")
			(setq $anchor (dot)))
	(save-excursion
	    (while (& (! (error-occurred (re-search-reverse "\"")))
		      (<= $anchor (dot)))
		   (check-for-abort)
		   (++ $count)
	    )
	    (% $count 2)
	)
))

; perhaps this prefix arg should specify tabstops instead of spaces?
; 
(defun (fit-comment
    (save-restriction (mark-line) (narrow-region)
	(if (mark-comment)
	    ; make comment fit on line
	    (progn	$m  	delete-spaces-inside-tabs
		; We have to turn off delete-spaces-inside-tabs (by
		; leaving its binding zero) because otherwise tab moves
		; our marker around, sigh.
;		(exchange-dot-and-mark)	    	; back to beginning
		(delete-white-space)		; make exactly one tab
		(tab)
		(exchange-dot-and-mark)		; back to end
		(while (<= (current-column) (window-width))
		    (exchange-dot-and-mark)		; back to beginning
		    (setq $m (dot))	; dot before inserting tab(s)
		    (tab)	    	    	    ; assume this always moves
		    (exchange-dot-and-mark)		; back to end
		)
		(exchange-dot-and-mark)	    	; back to beginning
		(if $m
		    (progn
			(push-mark)
			(goto-character $m)
			(erase-region)
			(pop-mark)
		    )
		)
	    )
	)
    )
))
(defun (shift-comment
    (save-restriction (mark-line) (narrow-region)
	(if (mark-comment)
		(progn  $col
;		    (exchange-dot-and-mark)
		    (setq $col (current-column))
		    (delete-white-space)
		    (slide-to-column
			(+ (arg 1 ": shift-comment (spaces) ") $col))
		)
	)
    )
))
(defun (shift-comment-right
    (if (! prefix-argument-provided) (setq prefix-argument 4))
    (if prefix-argument
    	(shift-comment prefix-argument)
    	(fit-comment)
    )
))

(defun (shift-comment-left
    (if (! prefix-argument-provided) (setq prefix-argument 4))
    (provide-prefix-argument (- 0 prefix-argument)
	(shift-comment-right))
))

;----------------------------------------------------------------------
; generic comment filling
;----------------------------------------------------------------------
; #fill-for-context	    is rebound as the major mode's fill-paragraph
;			    operation
; #fill-inside-comment	    is used internally
; we bind %multi-filling here to prevent #newline-and-indent from sensing the
; context each time around; it might otherwise decide that everything was in a
; comment after encountering the first comment.

(defun (#fill-for-context   %multi-filling
    ; if we happen to be at the start of a comment, sneakily jump into it
    (if (looking-at comment-begin-re)
	(region-around-match 0)
    )
    (if (dot-in-comment)
	(funcall @fill-comment-action)
	(funcall @fill-code-action)
    )
))


; #fill-inside-comment fills the current paragraph according to the position of
; the comment in which it lies.  It lines the entire comment up with the
; starting delimiter, with style dictated by the comment style options.
;
(defun (#fill-inside-comment
    (do-inside-comment
	; the begin fill hook will take care of begin comment
	; string
	(fill-paragraph)
	(if &comment-end-marker
	    (progn
		(end-of-file)
;		    (goto-character &comment-end-marker)
		(if &lone-comment-end
		    (slide-to-column comment-column)
		    (progn (delete-previous-character)
			(delete-white-space)
		    )
		)
		(insert-string " " comment-end)
	    )
	)
    )
))

;----------------------------------------------------------------------
; generic comment indent and fill hooks
;----------------------------------------------------------------------

; The begin-fill-hook is invoked by fill-paragraph after it has narrowed the
; region but before it has stripped the prefix string from the paragraph.  The
; indent hook is invoked by #newline-and-indent and indent-line, and is
; expected to return the column at which the new line should begin.
; 
(defun (#comment-indent-hook
    (if (! (is-bound %multi-filling))		    ; if auto-filling
	(progn
	    (setq &use-prefix-string
		(| use-comment-continuation
		    ; use continuation if this line also has it
		    (save-excursion
			(previous-line)
			(beginning-of-line)
			(looking-at prefix-string-re)
		    )
		)
	    )
	    (setq &prefix-column
		(save-excursion
		    (previous-line)
		    (mark-line)
		    (if (error-occurred
			    (re-search-forward prefix-string-re))
			(+ comment-column 1)
			(current-indent)	; assume prefix string is
						; first thing on the line
		    )
		)
	    )
	)
    )
    left-margin
))

; #comment-begin-fill-hook is called by fill-paragraph after it has narrowed
; the region to the paragraph but before it has stripped newlines and
; prefix strings.  #elec-c-fill calls fill-paragraph if dot is in a comment.
; We assume that &comment-begin-marker and &comment-end-marker have been
; set (usually done by examine-comment-style in do-inside-comment).
; We set these to zero if we decide that the comment begin or end,
; respectively, does not lie in our now-narrowed region.
;
(defun (#comment-begin-fill-hook
    (goto-character %fill-starting-dot)
    (end-of-file)
    (if (> &comment-end-marker (dot))	; if paragraph doesnt
	(setq &comment-end-marker 0))	; include comment end
    (beginning-of-file)
    (if (< &comment-begin-marker (dot))	; if paragraph doesnt
	(setq &comment-begin-marker 0))	; include comment begin
    (if &comment-begin-marker
	(progn
	    (goto-character &comment-begin-marker)
	    (re-search-forward comment-begin-re)
	    (if &lone-comment-begin
		(progn (newline)
		    (#insert-prefix-string)	; this inserts prefix at
						; prefix column
		)
	    )
	)
	(progn
	    (beginning-of-file)		; back to beginning of paragraph
	    (#insert-prefix-string)	; this inserts prefix at prefix column
	)
    )

    ; we remove the comment end string, expecting #fill-inside-comment to put
    ; it back.  This avoids problems arising from its resemblance to a prefix
    ; string - otherwise if it is at the beginning of a line, the prefix gets
    ; removed by the "remove prefix strings at beginning of lines" part of
    ; fill-paragraph.
    ; 
    (if &comment-end-marker
	(save-excursion
	      (goto-character &comment-end-marker)
	      (if (looking-at comment-end-re)
		  (progn (region-around-match 0) (erase-region)))
	)
    )
    (delete-white-space)
    left-margin
))

