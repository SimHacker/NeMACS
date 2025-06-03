;-----------------------------------------------------------------------------
;NAME
;   picture.ml -- picture-editing mode
;
;SYNOPSIS
;   picture	-- set local keymap for picture editing
;   insert-pic	-- insert a picture at dot
;   max-column	-- return the width of the longest line in the buffer
;   max-row	-- return the number of lines in the buffer
;
;KEY BINDINGS
;   pic-right		forward-character
;   pic-up		previous-line
;   pic-down		next-line
;
;DESCRIPTION
;   Loading this mode rebinds the arrow keys in such a way that they always
;move in straight lines, generating whatever strings of spaces are necessary
;to pad out their destination lines.
;   It also defines an insert-pic function that inserts a named buffer into
;the current buffer in such a way that a buffer consisting of lines all of
;equal length is inserted as a rectangle with its top left corner at dot.
;Be aware that this function trashes the kill buffer.
;   The max-row and max-column functions are useful when the picture buffer
;has to be mapped into a rectangular array.
;
;HISTORY
;   Sep-84  Eric S. Raymond at Rabbit Software
; 	Created
;-----------------------------------------------------------------------------

(declare-global &left &right &top &bottom &width &depth)

(defun
    (pic-right
	(if (eolp)
	    (insert-character ' ')
	    (forward-character)
	)
    )
)

(defun
    (pic-up col
	   (setq col (current-column))
	   (if (> (line-number) 1)
	       (previous-line)
	       (progn
		     (beginning-of-line)
	       	     (newline-and-backup)
	       )
	   )
	   (if (< (current-column) col)
	       (to-col col)
	   )
    )
)

(defun
    (pic-down
	   col lastline
	   (setq col (current-column))
	   (save-excursion (end-of-line) (setq lastline (eobp)))
	   (if lastline
	       (progn
		     (end-of-line)
		     (newline)
	       )
	       (next-line)
	   )
	   (if (< (current-column) col)
	       (to-col col)
	   )
    )
)

(defun
    (compute-corners
	scratch
	(save-excursion
	    (setq &right (current-column))
	    (setq &bottom (line-number))
	    (goto-character (mark))
	    (setq &left (current-column))
	    (setq &top (line-number))
	)
	(if (< &right &left)
	    (progn
		  (setq scratch &left)
		  (setq &left &right)
		  (setq &right scratch)
	    )
	)
	(if (< &bottom &top)
	    (progn
		  (setq scratch &top)
		  (setq &top &bottom)
		  (setq &bottom scratch)
	    )
	)
	(setq &width (- &right &left))
	(setq &depth (- &bottom &top))
	(message
		"Top: " &top "  Left: " &left
		"  Bottom: " &bottom "  Right: " &right
	)
    )
)

(defun
    (insert-pic
	linecount picbuf
	(setq picbuf (arg 1 "Buffer to insert: "))
	(save-excursion
	    (temp-use-buffer picbuf)
	    (end-of-file)
	    (setq linecount (line-number))
	    (beginning-of-file)
	)
	(while (> linecount 0)
	       (save-excursion
		   (temp-use-buffer picbuf)
		   (kill-to-end-of-line)
		   (yank-from-killbuffer)
		   (beginning-of-line)
		   (next-line)
	       )
	       (save-excursion (yank-from-killbuffer))
	       (next-line)
	       (setq linecount (- linecount 1))
	)
    )
)

(defun
    (max-column
	result
	(save-excursion
	    (beginning-of-file)
	    (while (! (eobp))
		   (end-of-line)
		   (setq result (max result (current-column)))
		   (next-line)
	    )
	)
	result
    )
)

(defun
    (max-row
	    result
	    (save-excursion
		(end-of-file)
		(setq result (+ (line-number) 1))
	    )
	    result
    )
)

(defun 
    (picture
	    (setq displayed-tab-size 99999)		; force use of spaces
	    (setq track-eol-on-^N-^P 0)
	    (setq wrap-long-lines 0)
	    (define-keymap "pic-map")
	    (use-local-map "pic-map")
	    (local-rebind "pic-right" "forward-character")
	    (local-rebind "pic-up" "previous-line")
	    (local-rebind "pic-down" "next-line")
    )
)

; picture.ml ends here ------------------------------------------------------
