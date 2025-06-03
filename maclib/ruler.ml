; ruler.ml	    display and modify tab and margin settings
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package implements a ruler for setting margins and tabs.  In edit-ruler
; mode, a ruler displays the current buffer's tab stops, margins, and
; paragraph column, and allows you to set them by moving the cursor along the
; ruler and typing command keys.  When you exit edit-ruler mode, the variables
; left-margin, right-margin, paragraph-column, and tab-stops are set to
; reflect the settings you made.  edit-ruler is simply a convenient front-end
; for setting those variables.  You can also set them to reflect the way the
; current paragraph looks by invoking set-paragraph-style (^X-:).
; 
;SYNOPSIS
;
;   edit-ruler	    interactively modifies tab and margin settings
;
;DESCRIPTION
;
; The function edit-ruler temporarily overlays the line below the current
; line with a "ruler", which displays the tab and margin settings.  The
; ruler is simply a highlighted line that extends across the screen.  The
; ruler shows the column positions where tabs, margins, and other special
; column markers are set.  While the ruler is visible, you can type
; commands to move the cursor along it and make settings by single
; character commands.
; 
; The column positions in the ruler can contain one of the following
; letters:
;
;   C	comment-column.  If your text has comments in it, such as program
;	code does, the comment facility (goto-or-create-comment,
;	next-comment-line, etc.) tries to align comments at this column
;	where possible.
; 
;   L	left margin.  fill-paragraph and justify-paragraph will place
;   	the leftmost character in each line of text in the column occupied
;   	by this mark.
; 
;   R	right margin.  fill-paragraph will wrap lines (at word boundaries)
;   	such that no line extends past the column occupied by this mark.
;   	justify-paragraph does the same, but also adds whitespace to make
;   	the right edge flush with the right margin, not ragged.
; 
;   T	tab stop.  The function tab-to-tab-stop will stop at the columns
; 	indicated by these marks, as will tab if fixed-tab-width is not
; 	positive.
; 
;   P	paragraph column.  fill-paragraph aligns the first line of each
; 	paragraph at this mark, which lie anywhere before or after the left
; 	margin setting.
;	
;
;VARIABLES
; 
;   left-margin	    	fill-paragraph and justify-paragraph will place the
; 			leftmost character in each line of text in the
; 			column given by left-margin.
; 
;   right-margin    	fill-paragraph will wrap lines (at word boundaries)
; 			such that no line extends past the column given by
; 			right-margin.  justify-paragraph does the same, but
; 			also sprinkles spaces throughout the line to make
; 			the right edge flush with the right-margin column.
; 
;   tab-stops	    	Each character in this string variable corresponds
; 			to one column in the display; the first character
; 			corresponds to column 1, etc.  Columns where a
; 			tab-stop is set contain the character 'T',
; 			otherwise they contain a space (' ').
;
;   paragraph-column	The first character of the paragraph will be placed
; 			in this column.  It may be greater or less than the
; 			left margin.  If paragraph-column is zero, this
; 			mark will not appear in the ruler.  If you set
; 			paragraph-column to the same column as left-margin,
; 			edit-ruler sets paragraph-column to zero,
; 			indicating that the first line is to be indented
; 			the same as the rest of the lines.
; 			
;
;SEE ALSO
;   tabstops.ml	    for tab and other things that use the tab-stops variable
;   text-mode.ml    the major mode used for text, e.g., documents that are
;		    not program code
;
;BUGS
; Calling up a ruler (via edit-ruler) when the cursor is within two lines
; of the bottom of a window causes the screen to move around; when you
; exit, however, it correctly reverts to the way it had been before.
;
; The TAB command does not move past the end of the existing line of text.
;
;HISTORY
;   4-Nov-85	Mike Gallaher (mg) at Unipress Software
;	Created.
;----------------------------------------------------------------------

(load "tabstops.ml")
(load "comments.ml")
(load "paragraphs.ml")

(defun (edit-ruler		    $er-zrf $er-zrt $er-zr

    (if (is-bound %ruler)
	(error-message "Already in editing a ruler.")
    )
    (setq $er-zrf (! (buffer-exists "*ruler-facade*")))
    (setq $er-zrt (! (buffer-exists "*ruler-tabs*")))
    (setq $er-zr  (! (buffer-exists "*ruler*")))

    (save-excursion	%tab-stops %default-tabs %tabs-changed
			%left-margin %right-margin %comment-column
			%paragraph-column 
			%ruler %ruler-buffer %ruler-abort %ruler-revert

	(setq %ruler-buffer (current-buffer-name))
	(setq %left-margin	left-margin)
	(setq %right-margin	right-margin)
	(if (> fixed-tab-width 0)
	    (#init-tab-stops)
	)
	(setq %tab-stops	tab-stops)
	(setq %comment-column   comment-column)
        (setq %paragraph-column	paragraph-column)
	(setq %default-tabs	(get-default "tab-stops"))
	; set up ruler display and enter the edit mode
	(#init-ruler)
	(save-window-excursion
	    (display-ruler)
	    (use-local-map "@ruler-edit-keymap"
		(recursive-edit)
	    )
	)
	(#update-ruler)
	(if (! %ruler-abort)
	    (progn
		  (setq left-margin	%left-margin)
		  (setq right-margin	%right-margin)
		  (setq tab-stops	%tab-stops)
		  (setq comment-column	%comment-column)
		  (setq paragraph-column %paragraph-column)

		  ; if the user changed the tabstops, then force the tab
		  ; functions (tabstops.ml) to use the settings in tab-stops
		  ; rather than the one given by fixed-tab-width.
		  ; 
		  (if %tabs-changed
		      (setq fixed-tab-width 0)
		  )
	    )
	    (progn
		(if $er-zrf (error-occurred (delete-buffer "*ruler-facade*")))
		(if $er-zrt (error-occurred (delete-buffer "*ruler-tabs*")))
		(if $er-zr  (error-occurred (delete-buffer "*ruler*")))

 		(error-message "Aborted.  Ruler settings not modified.")
 	    )
	)
    )
    (if $er-zrf (error-occurred (delete-buffer "*ruler-facade*")))
    (if $er-zrt (error-occurred (delete-buffer "*ruler-tabs*")))
    (if $er-zr  (error-occurred (delete-buffer "*ruler*")))
    (novalue)
))

; set up the ruler munging buffer
(defun (#init-ruler
    (temp-use-buffer "*ruler*"
	(setq overwrite-mode 1)
    )
    (temp-use-buffer "*ruler-tabs*"
	(setq overwrite-mode 1)
	(erase-buffer) (insert-string %tab-stops)
    )
))
(defun (#update-ruler  $ruler
    (temp-use-buffer "*ruler*"
	(erase-buffer)
	(insert-string %tab-stops)
	(slide-to-column (window-width))	; ensure ruler will be at
					    ; least as wide as the screen
	(goto-character %left-margin)	(insert-character 'L')
	(goto-character %right-margin)	(insert-character 'R')
	(if (= %paragraph-column %left-margin)
	    (setq %paragraph-column 0))
	(if %paragraph-column
	    (progn
		  (goto-character %paragraph-column)
		  (insert-character 'P'))
	)
	(if %comment-column
	    (progn 
		(goto-character %comment-column)
		(insert-character 'C'))
	)
	(mark-whole-buffer)
	(setq $ruler (region-to-string))
    )
    (temp-use-buffer "*ruler-facade*"
	(setq mode-line-format $ruler)
	(setq tab-stops %tab-stops)
    )
    (novalue)
))

; The following functions handle tab-stop editing while in edit-ruler mode.
; They modify the current setting of %tab-stops, keeping it identical to
; the contents of the buffer *ruler-tabs*.
; 
(defun (#edit-tab-stop	$col $on
	(setq $col (arg 1))
	(setq $on  (arg 2))
	(temp-use-buffer "*ruler-tabs*"
	    (goto-character $col)
	    (insert-character $on)
	    (mark-whole-buffer)
	    (setq %tab-stops (region-to-string))
	    (++ %tabs-changed)
	)
))

; sets tabstops after given column to the given string.
;
(defun (#set-tabs-after-column    $col $tabs
	(setq $col (arg 1))
	(setq $tabs (arg 2))
	(temp-use-buffer "*ruler-tabs*"
	    (goto-character $col)
	    (insert-string $tabs)
	    (set-mark)
	    (if (!= $col 1)
		(progn
		    (goto-character $col)
		    (insert-character 'T')
		)
	    )
	    (end-of-file)
	    (erase-region)
	    (beginning-of-file)
	    (setq %tab-stops (region-to-string))
	)
    )
)

; functions to be bound to keys while in edit-ruler mode
;
(defun (#ruler-help
    (typeout-text
    "You are editing the ruler for the buffer " %ruler-buffer ".\n"
    "The following commands are valid in this mode:\n"
    "	SPACE, ^F	    move forward one position\n"
    "	^H, ^B		    move backward one position\n"
    "	TAB		    moves forward to next tab stop\n"
    "	t		    sets tab stop at current position, or at every\n"
    "			    prefix-argument columns after cursor\n"
    "	u		    unsets (clears) tab stop at current position\n"
    "	l		    sets left-margin at current position\n"
    "	p		    sets paragraph column at current position\n"
    "	r		    sets right-margin at current position\n"
    "	c		    sets comment-column at current position\n"
    "	d		    reverts tabstops to default values\n"
    "	^G		    aborts.  The settings remain unchanged.\n"
    "	q or anything else  exits, updating the settings.\n"
    "The movement commands all take a prefix argument.\n"
    "See set-paragraph-style for a way to set the ruler to reflect the\n"
    "current paragraph, so fill-paragraph will try to make other\n"
    "paragraphs look like the current one does.\n"
    )
))

(defun (#ruler-set-tab
	(if prefix-argument-provided
	    (if (> prefix-argument 0)
		(#set-tabs-after-column (current-column)
		    (#tab-stops-template prefix-argument))
		(#edit-tab-stop (- 0 prefix-argument) 'T')
	    )
	    (#edit-tab-stop (current-column) 'T')
	)
	(#update-ruler)
    )
)
(defun (#ruler-clear-tab
	(#edit-tab-stop (current-column) ' ')
	(#update-ruler)
    )
    (#ruler-set-left-margin
	(setq %left-margin (current-column))
	(#update-ruler)
    )
    (#ruler-set-comment-column
	(setq %comment-column (current-column))
	(#update-ruler)
    )
    (#ruler-set-paragraph-column
	(setq %paragraph-column (current-column))
	(#update-ruler)
    )
    (#ruler-set-right-margin
	(setq %right-margin (current-column))
	(#update-ruler)
    )
    (#ruler-abort
	   (setq %ruler-abort 1)
	   (exit-emacs))
    
    (#ruler-revert  (setq %ruler-revert 1) (#update-ruler))
    (#ruler-default
	(setq %tab-stops %default-tabs)
	(#update-ruler)
    )
    
    (#ruler-forward
	(prefix-argument-loop
	    (if (< (current-column) (window-width))
		(if (eolp)
		    (insert-character ' ')
		    (= (following-char) '\t')
		    (progn
			  (save-excursion   $col
			      (forward-character)
			      (setq $col (current-column))
			      (delete-previous-character)
			      (while (< (current-column) $col)
				     (insert-character ' '))
			  )
			  (forward-character)
		    )
		    (forward-character)
		)
	    )
	)
    )
    (#ruler-backward 
	(prefix-argument-loop
	    (if (! (bolp))
		(progn
		      (if (= (preceding-char) '\t')
			  (progn $col
				 (setq $col (current-column))
				 (delete-previous-character)
				 (while (< (current-column) $col)
					(insert-character ' '))
			  )
		      )
		      (backward-character)
		)
	    )
	)
    )
)

; internally used functions to display the ruler and move it up and down.

; display-ruler creates a new buffer containing a copy of the text in the
; current window.  splits the current window so that the modeline of the
; new (top) window sits on the physical screen line below the one the
; cursor is now on.  Displays the new buffer in the top window, so it looks
; just like the text that had been there before.  Sets the modeline of the
; new buffer to be the ruler.  Leaves dot in the spot in the new "fake"
; buffer (the top window) that corresponds to its previous position in the
; real window.  The effect is to paint the ruler across the screen just
; below the current line.

(defun (display-ruler			 $bl $curline $curcol $rline
    (temp-use-buffer "*ruler-facade*"
	(setq needs-checkpointing 0)
    )

    ; set $rline to relative line number within window (top is 1)
    (setq $curcol (current-column))
    (setq $curline (current-line-number))
    (end-of-window)
    (set-mark)
    (beginning-of-window)
    (setq $rline (- $curline (current-line-number)))
    ; copy the text displayed in the window into the scratch buffer
    (copy-region-to-buffer "*ruler-facade*")
    (split-current-window)
    (previous-window)	    	; top window
    (provide-prefix-argument (- (- (window-height) $rline) 1)
	(shrink-window))
    (end-of-window)			; get last line of top window
    (setq $bl (dot))
    (next-window)
    (goto-character $bl)		; goto that spot in bottom window
    (next-line) (next-line)		; down 2 lines past modeline
    (line-to-top-of-window)
    (previous-window)		; back to top-window
    (switch-to-buffer "*ruler-facade*")
    (beginning-of-file)
    (end-of-window)			; this is line where dot was
    (move-to-column $curcol)	; go to column where dot was
    (#update-ruler)
))

(defun (#ruler-up
    (pass-prefix-argument (move-mode-line-up))
))

(defun (#ruler-down
    (provide-prefix-argument (- prefix-argument) (move-mode-line-up))
))

; initialization code
;
(define-keymap "@ruler-edit-keymap" "exit-emacs")
(use-local-map "@ruler-edit-keymap"
    (local-bind-to-key	"exit-emacs"		"q")
    (local-bind-to-key	"#ruler-default"	"\e")
    (local-rebind	"argument-prefix" "argument-prefix"	    "\^U")
    (local-rebind	"meta-digit"		"digit")
    (local-rebind	"meta-minus"		"minus")
    (local-rebind	"beginning-of-line"	"beginning-of-line" "\^A")
    (local-rebind	"end-of-line"		"end-of-line"	    "\^E")
    (local-bind-to-key  "move-to-tab-stop"	"\t")
    (local-bind-to-key  "redraw-display"	"redraw-display")
    (local-rebind	"#ruler-forward"	"forward-character" "\^F")
    (local-bind-to-key	"#ruler-forward"	" " "\^F")
    (local-rebind	"#ruler-backward"	"backward-character" "\^B")
    (local-bind-to-key	"#ruler-backward"	"\^H" "h")
    (local-rebind	"#ruler-abort"		"illegal-operation" "\^G")
    (local-rebind	"#ruler-up"		"previous-line"	    "\^P")
    (local-rebind	"#ruler-down"		"next-line"	    "\^N")

    (local-bind-to-key	"#ruler-default"		"d")
    (local-rebind	"#ruler-set-tab"		"set-mark")
    (local-bind-to-key	"#ruler-set-tab"		"s" "t")
    (local-bind-to-key	"#ruler-clear-tab"		"u")
    (local-bind-to-key  "#ruler-set-comment-column"	"c")
    (local-bind-to-key  "#ruler-set-paragraph-column"	"p")
    (local-bind-to-key	"#ruler-set-right-margin"	"r" "R")
    (local-bind-to-key	"#ruler-set-left-margin"	"l" "L")
    (local-rebind	"#ruler-help"			"help" "\^_")
    (local-bind-to-key  "#ruler-help"			"?")
)
(novalue)
