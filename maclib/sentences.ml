; sentences.ml	functions move over and delete sentences
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;
;   forward-sentence		    moves dot just after the end of the
;				    current sentence.
;   backward-sentence		    moves dot to the begining of current
;				    sentence
;   kill-to-end-of-sentence	    kill from dot to end of current
;				    sentence
;   kill-to-beginning-of-sentence   kill from dot to beginning of
;				    current sentence
;
;KEY BINDINGS
;
; This library does not bind its functions to keys.
; The four functions are bound by Globalpro.ml.
;
;     forward-sentence			ESC-e
;     backward-sentence			ESC-a
;     kill-to-end-of-sentence		ESC-k
;     kill-to-beginning-of-sentence	^X-DEL
;
;DESCRIPTION
;
; These functions allow the user to step through a document in sentence
; units.   The  global sentence-delimiters  may be  set to  define the RE
; search string used to find sentence boundaries.  
; 
;SEE ALSO
;
;     Globalpro.ml
;     paragraphs.ml
;     The function descriptions for the four functions.
;
;BUGS
;   forward-sentence and backward-sentence should stop at paragraph
; boundaries, but they don't.
;----------------------------------------------------------------------------

;(setq-option-default sentence-delimiters "[.!?][ \n\t][ \n\t]*")

; meta brackets surround text that is considered part of sentence.
(setq-option-default sentence-delimiters "\\([.!?]\\)[])'\"]*[ \n\t]*")

; we have to use the metabrackets in the sentence delimiters because
; that lets us use "[.!?] followed by whitespace"
;
(defun (forward-sentence	$fsdot
;    (do-inside-paragraph
	(prefix-argument-loop 
	    (if (error-occurred
		    (re-search-forward sentence-delimiters))
	        (end-of-file)
		; found it
		(progn
		    (save-excursion (region-around-match 1)
			 (setq $fsdot (dot)))
		    (goto-character $fsdot)	    ; ugh...
		)
	    )
	)
;    )
))

(defun (backward-sentence $stpos $searchp
    (push-mark)
;    (do-inside-paragraph
	(prefix-argument-loop
	    (setq $stpos (dot))
	    (if (error-occurred (re-search-reverse sentence-delimiters))
		(beginning-of-file)
		(region-around-match 0)
	    )
	    ; if we started at the end of a sentence we may have just wound
	    ; up at the beginning of the one after it.  Move back to the
	    ; end of the last sentence and search for *its* beginning.
	    (if (>= (dot) $stpos)
		(progn
		      (exchange-dot-and-mark)	; back to end of last
		      (if (error-occurred (re-search-reverse ""))
			  (beginning-of-file)
			  (region-around-match 0)
		      )
		)
	    )
	)
;    )
    (pop-mark)
))

(defun (kill-to-end-of-sentence
	(set-mark)
	(forward-sentence)
	(delete-to-killbuffer)
))
(defun (kill-to-beginning-of-sentence
	(set-mark)
	(backward-sentence)
	(delete-to-killbuffer)
))
; sentences.ml --------------------------------------------------------------
