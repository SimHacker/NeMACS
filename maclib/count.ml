; count.ml	count lines, words, and characters in region
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; If invoked interactively, these functions print the counts
; with descriptive labels "words", "lines", or "chars".  Otherwise,
; they simply return the number.
;
; count-region		counts lines, words, and chars in region
;			Returns string of three counts separated by
;			whitespace if invoked non-interactively.
;
; count-lines-region		counts lines in region
;
; count-lines-buffer		counts lines in buffer
; 
; count-chars-buffer		counts characters in buffer (synonym for
;				buffer-size)
; 				
; count-chars-region		counts all chars in region (including \n)
; 
; count-chars-word		counts chars in current word.  If given
; 				prefix argument, counts chars in next
; 				prefix-arg words including the non-word
; 				characters separating them.  If prefix arg
; 				is negative, counts characters in the last
; 				n words, as would be chosen by mark-word.
; 
; count-chars-between-quotes 	counts characters between pairs of quote
; 				characters.  It returns the number of
; 				characters that lie between the nearest
; 				enclosing pair of matching quote
; 				characters.  If invoked interactively,
; 				displays the number and the type of quotes.
; 				This is useful for specifying counted
; 				string constants in programs.

(defun (count-region
    (copy-region-to-buffer "*scratch*")
    (temp-use-buffer "*scratch*"
	(mark-whole-buffer)
	(fast-filter-region "wc")
	(beginning-of-file)
	(delete-white-space)
	(re-replace-string "\n*\\'" "")
	(if (interactive)
	    (progn 
		(re-replace-string 
"\\([0-9][0-9]*\\)[ \t]*\\([0-9][0-9]*\\)[ \t]*\\([0-9][0-9]*\\)[ \t]*"
		    "\\1 lines  \\2 words  \\3 chars")
	    )
	)
	(mark-whole-buffer)
	(if (interactive)
	    (message (region-to-string))
	    (region-to-string)
	)
    )
))
(defun (count-lines-region  $b $d
    (save-excursion
	(setq $b (current-line-number))
	(exchange-dot-and-mark)
	(setq $d (- (current-line-number) $b))
	(if (interactive)
	    (message (abs $d) " lines in region")
	    (abs $d)
	)
    )
))
(defun (count-chars-region
    (if (interactive)
	(message (region-size) " chars")
	(region-size)
    )
))

(defun (count-lines-buffer
    (save-excursion
	(mark-whole-buffer)
	(count-lines-region)
    )
))

; this should be a synonym, but synonyms don't work when autoloaded!
; 
(defun (count-chars-buffer (buffer-size)))

; bug: does not recognize `' quote pairing
;
(defun (count-chars-between-quotes  $quote $lo $count
    (if (error-occurred (re-search-reverse "[\"'`]"))
	(error-message "Where are the quotes?"))
    (push-mark)
    (forward-character)
    (setq $quote (region-to-string))
    (setq $lo (dot))
    (if (error-occurred (search-forward $quote))
	(error-message "Where are the quotes?"))
    (backward-character)
    (setq $count (- (dot) $lo))
    (if (interactive)
	(message "  Counted  " $count "  chars between " $quote $quote " quotes" )
	$count)
))

(defun (count-chars-word
    (save-excursion 
	(pass-prefix-argument (mark-word))
	(message (count-chars-region) " chars in '" (region-to-string) "'" )
    )
))
