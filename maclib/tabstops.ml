; tabstops.ml	    support settable and fixed tab stop columns
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package maintains a set of "tab stops", which behave in much the
; same way as those on a typewriter.  Each time you hit the TAB key, enough
; whitespace is inserted at the current cursor position to make the cursor
; end up at the next tab stop column.
; 
; To set the default tab stops for all buffers, use set-default or
; setq-default to assign a tab-stop template string to the variable tab-stops.
; These tab settings will be used for all new buffers.  If you want different
; tab settings for a particular buffer, use the edit-ruler function to change
; them interactively.  Alternatively, you could switch to that buffer and use
; setq to assign the tab-stop template to the variable tab-stops.
; 
; Tab stops are maintained in a buffer-specific variable tab-stops, so each
; buffer has its own set of tab stops.  The tab stop settings are stored in a
; string, called a tab-stop template, each of whose characters represent a
; column on the display.  A 'T' in a character position indicates a tab-stop
; in the corresponding column.  For example, the tab-stop template
; 
; "       T       T       T       T       T       T       T"
; 
; defines a tab stop every eight columns.
; 
; If tab-stops is set to a null string, then tab-to-tab-stop will insert
; a tab character in the buffer.
;
; If the buffer-specific variable fixed-tab-width is positive and nonzero,
; then tab stops will be fixed at every fixed-tab-width columns; the value of
; tab-stops will be ignored.  If fixed-tab-width is negative, tab-to-tab-stop
; will still use tab-stops, but tab-to-fixed-stop will move to fixed stops at
; every (abs fixed-tab-width) columns.  If you use edit-ruler to change the
; tab settings for the current buffer, fixed-tab-width will be set to zero so
; those tab settings will be used by the tab functions.
; 
; To  insert  a real tab character into the buffer, use insert-tab, bound
; by default to ESC-I.
;
;
;FUNCTIONS
;
; slide-to-tab-stop	inserts whitespace so that dot lies at the next tab
;			stop on the current line.  This is analogous to
;			slide-to-column.  The next tab stop column is
;			determined by the setting of tab-stops and
;			fixed-tab-width; see also edit-ruler.
;
; move-to-tab-stop	moves dot past existing text to the next tab stop in
;			the current line, stopping at end of existing line.
;			This does not insert whitespace or otherwise change
;			the line; it just moves dot.  This is analogous to
;			move-to-column.  The next tab stop column is
;			determined by the setting of tab-stops and
;			fixed-tab-width; see also edit-ruler.
; 
; extend-to-tab-stop	moves dot past existing text to the next tab stop in
;			the current line.  However, if the line does not
;			already extend to the next tab stop column, it adds
;			enough whitespace at the end of the line so that it
;			reaches the tab stop column.  Thus, if the line is
;			already long enough, this does not insert whitespace
;			or otherwise change the line; it just moves dot.  This
;			is analogous to extend-to-column.  The next tab stop
;			column is determined by the setting of tab-stops and
;			fixed-tab-width; see also edit-ruler.
; 
; tab			synonym for slide-to-tab-stop; tab to next settable
;			tab stop if fixed-tab-width is negative or zero, or to
;			next fixed tab stop if fixed-tab-width is positive
; 
; tab-to-tab-stop	synonym for slide-to-tab-stop
;
; tab-to-fixed-stop	tab to next column as given by absolute value of
;			fixed-tab-width.
;
; insert-tab		inserts a tab character; ignores tab-stops,
;			fixed-tab-width, and tabs-use-only-spaces.
; 
;VARIABLES
;
; fixed-tab-width	If negative (the default), then the tab function
;			always uses the settings in the ruler (see
;			edit-ruler), and tab stops will intially be fixed at
;			every -fixed-tab-width columns.  If positive, then the
;			tab function ignores the tabstop settings in the ruler
;			and instead fixes the tab-stops every fixed-tab-width
;			columns.  If you use edit-ruler to change the tab
;			settings for the current buffer, fixed-tab-width will
;			be set to zero so those tab settings will be used by
;			the tab functions.
;
; tabs-use-only-spaces	When set, slide-to-column and extend-to-column will
;			insert only spaces, never tabs.  If not set, to-col
;			will use whatever combination of spaces and tabs will
;			require the fewest characters.
;
; displayed-tab-size	Buffer-specific variable.  Determines to how many
;			spaces on the display a tab will expand.  Affects only
;			the display, does not affect the contents of the file.
;			The default value of fixed-tab-width is the negative
;			of displayed-tab-size, so that the default tabstop settings
;			have a tab stop every displayed-tab-size columns.
;
;SEE ALSO
;
;  slide-to-column		function to insert whitespace to move to a
;				specified column
;BUGS
;
;  There is no way to edit the default tab stop settings, except by
;  (setq-default tab-stops new-tabstop-template).  edit-default-tab-stops
;  should be created.
;
;  When fixed-tab-width is positive, tab-to-tab-stop ignores its prefix
;  argument.
;LATER
;   Add un-tab (back up to last tab stop)
;   Add delete-backward-hacking-tabs
;
;HISTORY
; {2}	7-Apr-88   Mike Gallaher (mg) at unipress
;	Reworked, integrated with edit-ruler.
; {1}	21-Dec-84  Mike Gallaher (mg) at unipress
; 	Created.
;----------------------------------------------------------------------

(auto-load 	"indent.ml"	    "#invoke-indent-hook")

;----------------------------------------------------------------------
; moving to tab stops
;----------------------------------------------------------------------

; slide-to-tab-stop inserts whitespace so that dot lies at the next tab stop
; on the current line.  This is analogous to slide-to-column.  The next tab
; stop column is determined by the setting of tab-stops and fixed-tab-width;
; see also edit-ruler.
;
(defun (slide-to-tab-stop            $tts-pos
    (prefix-argument-loop
       (if (setq $tts-pos (&next-tab-stop))
	   (slide-to-column $tts-pos)
	   (end-of-line)
       )
    )
    (novalue)
))

; move-to-tab-stop moves dot past existing text to the next tab stop in the
; current line, stopping at end of existing line.  This does not insert
; whitespace or otherwise change the line; it just moves dot.  This is
; analogous to move-to-column.  The next tab stop column is determined by the
; setting of tab-stops and fixed-tab-width; see also edit-ruler.
; 
(defun (move-to-tab-stop 
    (prefix-argument-loop
	(move-to-column (&next-tab-stop))
    )
))

; extend-to-tab-stop moves dot past existing text to the next tab stop in the
; current line.  However, if the line does not already extend to the next tab
; stop column, it adds enough whitespace at the end of the line so that it
; reaches the tab stop column.  Thus, if the line is already long enough, this
; does not insert whitespace or otherwise change the line; it just moves dot.
; This is analogous to extend-to-column.  The next tab stop column is
; determined by the setting of tab-stops and fixed-tab-width; see also
; edit-ruler.
; 
(defun (extend-to-tab-stop
    (prefix-argument-loop
	(extend-to-column (&next-tab-stop))
    )
))


; tab-to-fixed-stop tabs to next fixed-width stop, as given by absolute value
; of fixed-tab-width Returns column number of column it ends up in.
;
(defun (tab-to-fixed-stop $tabcount
    (if (= fixed-tab-width 0)
	(setq fixed-tab-width -8))
    (setq $tabcount (/ (- (current-column) 1) fixed-tab-width))
    (slide-to-column (+ (* (++ $tabcount) (abs fixed-tab-width)) 1))
))

(defun (tab             (pass-prefix-argument (slide-to-tab-stop))))
(defun (tab-to-tab-stop (pass-prefix-argument (slide-to-tab-stop))))

(defun (insert-tab
    (pass-prefix-argument (insert-character '\t'))
))

; tab-according-to-mode moves to the first nonblank column on the current line
; (the "current indentation") if invoked at the start of an existing line that
; has leading spaces.  Otherwise, it indents the current line line according
; to the indentation of the previous line.
;
(defun (tab-according-to-mode	$tab-indent
    (setq $tab-indent (#invoke-indent-hook))
    (if (looking-at "^[ \t][ \t]*.*$")
	(goto-current-indent)
	(if (< (current-column) $tab-indent)
	    (slide-to-column $tab-indent)
	    (provide-prefix-argument prefix-argument (tab))
	)
    )
))

;----------------------------------------------------------------------
; Aligning strings in columns
;----------------------------------------------------------------------

; The following functions may be invoked in the body of insert-string to
; place text at certain columns or to align fields.
; 
; slide-to-column   moves to the given column
; tab		    moves to the next tab stop
; align-right
; align-center
; align-left

; align-right <width> <string> inserts the given string preceded by
; whitespace so that the result takes up <width> spaces.
; 
;   (insert-string "Seconds: " (align-right 10 $seconds))
; 
(defun (align-right	$col	$string
    (setq $col (-   (arg 1 ": align-right (width) ")
		    (length (setq $string (arg 2 ":_string ")))))
    (slide-to-column (+ $col (current-column)))
    (insert-string $string)
    (novalue) 		    ; so insert-string will insert nothing
))

; align-center <width> <string> inserts the <string>, preceded and followed
; by whitespace so that the result takes up <width> columns.
; 
;   (insert-string "Seconds: " (align-center 10 $seconds))
; 
(defun (align-center  $rcol   $string
    (setq $rcol (+ (current-column) (arg 1 ": align-center (width) ")))
    (slide-to-column (+ 1 (/ (-  (arg 1) 
			    (length (setq $string (arg 2 ":_string ")))
			)
			2
    )))
    (insert-string $string)
    (slide-to-column $rcol)
    (novalue) 				; so insert string will insert nothing
))

; align-left <width> <string> inserts the <string> followed by whitespace so
; that the result takes up <width> spaces.
; 
;   (insert-string "Seconds: " (align-left 10 $seconds))
; 
(defun (align-left  $col
    (setq $col (+ (current-column) (arg 1 ": align-left ")))
    (insert-string (arg 2 ":_string "))
    (slide-to-column $col)
    (novalue) 				; so insert string will insert nothing
))

;----------------------------------------------------------------------
; internally used functions
;----------------------------------------------------------------------

; computes tab-stops template with tabs every (abs fixed-tab-width) columns
; and assigns it to tab-stops in the current buffer.  It would be good to have
; buffer-creation-hook call this.
;
(defun (#init-tab-stops  
    (if (= fixed-tab-width 0)
	(setq fixed-tab-width -8))
    (setq tab-stops (#tab-stops-template (abs fixed-tab-width)))
))

; returns as a string a tab stops template, suitable as a value for
; tab-stops, of at least window-width characters that consists of spaces
; with 'T' every n columns, where n is given as argument.
;
(defun (#tab-stops-template	
	$tsi-width $count $tsi-onetab $tsi-zapbuffer $tsi-rv
    (setq $tsi-width (arg 1))
    (setq $tsi-zapbuffer (! (buffer-exists "*tabs*")))
    (temp-use-buffer "*tabs*"
	(erase-buffer)
	(insert-character ' ')	; dummy tab in column 1
	; first insert one tabstop the hard way
	(set-mark)
	(provide-prefix-argument (- $tsi-width 1) (insert-character ' '))
	(insert-character 'T')
	(setq $tsi-onetab (region-to-string))
	; now insert that over and over
	(setq $count (+ (/ (window-width) $tsi-width) 1))
	(while (-- $count)
	    (insert-string $tsi-onetab))
	(mark-whole-buffer)
        (region-to-string)
	(setq $tsi-rv (region-to-string))
    )
    (if $tsi-zapbuffer (delete-buffer "*tabs*"))
    $tsi-rv
))

; &next-tab-stop is used internally by slide-to-tab-stop et al.
; It returns the column position of the next tab stop given by tab-stops,
; or zero if there are no more tab stops on this line.
;
(defun (&next-tab-stop
    (if (| (> fixed-tab-width 0) (= tab-stops ""))
        (progn          $tabcount
            (setq $tabcount (/ (- (current-column) 1) fixed-tab-width))
            (+ (* (++ $tabcount) (abs fixed-tab-width)) 1)
        )
        (index tab-stops "T" (current-column))
    )
))

(synonym-function "edit-ruler" "edit-tab-stops")

;----------------------------------------------------------------------
; obsolete code
;----------------------------------------------------------------------

(defun (#edit-tab-stops	       $ts $ts-buf $ets-begin $ts-zapbuffer
    (setq $ts-buf (current-buffer-name))
    (setq $ts tab-stops)
    (setq $ts-zapbuffer (! (buffer-exists "*tabs*")))
    (edit-in-transient-window "*tabs*" 
	(progn
	    (setq @editor-description (concat
"Editing tabstops for buffer " $ts-buf "\n"
"This recursive edit was entered by executing the function edit-tab-stops.\n"
"When you exit, the tab settings you leave will take effect in that buffer.\n"
"See the function edit-ruler for another way of doing this.\n"
	    ))
	    (local-bind-to-key "forward-character" "\^I")
	    (local-rebind "backward-character" "delete-previous-character" 
			    "\177")
	    (setq overwrite-mode 1)
	    (setq wrap-long-lines 0)
	    (erase-buffer)
	    (insert-string
    "1234567890123456789012345678901234567890123456789012345678901234567890"
		"\n")
	    (setq $ets-begin (dot))
	    (insert-string $ts "\n")
	    (end-of-file)
	    (insert-string "\n")
	    (beginning-of-file)
	    (next-line)
	)
	(progn 
	    (goto-character $ets-begin)
	    (set-mark)
	    (end-of-line)
	    (setq $ts (region-to-string))
	)
    )
    (setq tab-stops $ts)
    (switch-to-buffer $ts-buf)	    ; shouldn't have to do this!
    (if $ts-zapbuffer (delete-buffer "*tabs*"))
    (novalue)
))

;----------------------------------------------------------------------
; load-time initialization
;----------------------------------------------------------------------

(setq-option-default	fixed-tab-width		(- displayed-tab-size))
(if (| (! (is-bound tab-stops)) (= tab-stops ""))
    (setq-default	tab-stops		(#init-tab-stops))
)

(declare-buffer-specific
    fixed-tab-width
    tab-stops
)

(novalue)
