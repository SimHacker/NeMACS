; pasindent.ml	syntax-aware pascal program formatting
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This file is a companion to pascal.ml.
;
; This is considered as a "production".
; I.e. each production is tripped by a keyword and just indents
;   to the previous current-indent otherwise.
;
; Upon detection of a keyword from the regular expression
;   &ri-keyword-regexp (which must be defined by the invoker)
; it invokes "#indent-<keyword>-block"
;
; 


(defun (myslide-to-column
    (delete-white-space)     ; This here because wired one don't
    (slide-to-column (arg 1))
))

; #pascal-indent-code -- assumes to indent the entire buffer.
;	     -- assumes it is at the beginning.
;	     
(defun (#pascal-indent-code $newproduction $indent $sident
    (setq $indent (current-indent))
    (while (! (is-last-line))
        (forward-word)
        (if (sense-dot-in-pascal-comment)
            (progn
                (re-search-forward &pascal-end-comment-re)
                (forward-character)
            )
            (progn 
                (beginning-of-line)
                (skip-blanks-forward)   ; now at a probable keyword
                (if (looking-at &pascal-keyword-regexp)
                    (progn
                        (setq $sident $indent)
                        (execute-mlisp-string
                            (concat
                                "(#indent-" (get-word-in-buffer) "-block)"))
                        (setq $indent $sident)
                    )
                )
                (next-line)
                (beginning-of-line)
                (myslide-to-column $indent)
            )
        )
    )
))


; ========================================================================
;			    Pascal Specific Code
; ------------------------------------------------------------------------

(defun (next-keyword-in-buffer
    (save-excursion 
        (next-line)
        (skip-blanks-forward)
        (get-word-in-buffer)
    )
))

; find-matching-end -- assumes you are at the beginning of the
; word "begin" and places you at the end of the word "end"
; `case' and `record' act like begins, too.
; 
(defun (find-matching-end $bcount $ecount $bmark $savmark
    (forward-word)
    (setq $bcount 1)
    (setq $ecount 0)
    (set-mark)
    (while (< $ecount $bcount)
        (if (error-occurred
                (re-search-forward
                    "\\bbegin\\b\\|\\bend\\b\\|\\bcase\\b\\|\\brecord\\b"))
            (error-message "no matching \"end\" @ " (current-line-number)))
        (backward-word)
        (if (= "end" (get-word-in-buffer))
            (++ $ecount)
            (| (= "begin" (get-word-in-buffer))
               (= "record" (get-word-in-buffer))
               (= "case" (get-word-in-buffer)))
            (++ $bcount)
        )
        (forward-word)
    )
))

; find-matching-begin -- assumes you are at the end of the word
; "end" and places you at the beginning of the word "begin"
; `case' and `record' act like begins, too.
(defun (find-matching-begin $bcount $ecount $bmark $savmark
    (backward-word)
    (setq $bcount 0)
    (setq $ecount 1)
    (set-mark)
    (while (< $bcount $ecount)
        (if (error-occurred
                (re-search-reverse
                    "\\bbegin\\b\\|\\bend\\b\\|\\bcase\\b\\|\\brecord\\b"))
            (error-message "no matching \"begin\""))
        (if (= "end" (get-word-in-buffer))
            (++ $ecount)
            (| 
               (= "begin" (get-word-in-buffer))
               (= "record" (get-word-in-buffer))
               (= "case" (get-word-in-buffer)))
            (++ $bcount)
        )
    )
))
;
; begin
;    |
; end
(defun (#indent-begin-block $begin $end $ncol $ocol
    $sb $se $sn $so
    (save-restriction 
        (save-excursion 
            (setq $begin (dot))
            (setq $ocol (if (= (nargs) 1) (arg 1) (current-indent)))
            (setq $ncol (+ $ocol pascal-indent-delta))
            (find-matching-end)
            (setq $end (dot))
            (goto-marker $begin)
            (forward-word)(forward-character)
            (set-mark)
            (goto-marker $end)
            (backward-word)
            (narrow-region)
            (beginning-of-file)
            (while (! (is-last-line))
                (beginning-of-line)
                (forward-word)
                (backward-word)
                (if (looking-at &pascal-keyword-regexp)
                    (progn
                        (beginning-of-line)
                        (myslide-to-column $ncol)
                        (setq $sb $begin)
                        (setq $se $end)
                        (setq $sn $ncol)
                        (setq $so $ocol)
                        (#pascal-indent-code)
                        (setq $begin $sb)
                        (setq $end $se)
                        (setq $ncol $sn)
                        (setq $ocol $so)
                        (previous-line)
                    )
                )
                (myslide-to-column $ncol)
                (next-line)
            )
            (widen-region)
        )
        (goto-marker $end)
        (beginning-of-line)
        (delete-white-space)
        (myslide-to-column $ocol)
    )
))

(defun (#indent-if-block $if $then $block $else $end $ocol $ncol
    (save-excursion
        (setq $if (dot))
        (setq $ocol (current-indent))
        (setq $ncol (+ $ocol pascal-indent-delta))
        (re-search-forward "\\bthen\\b")
        (setq $then (dot))
        (forward-word)
        (backward-word)
        (if (= "begin" (get-word-in-buffer))
            (progn 
                (#indent-begin-block)
            )
            (progn
                (myslide-to-column $ncol)
                (search-forward ";")
            )
        )
        (forward-word)
        (if (looking-at ";")
            (forward-character))
        (setq $end (dot))
        (forward-word)
        (backward-word)
        (if (= "else" (get-word-in-buffer))
            (progn
                (setq $else (dot))
                (beginning-of-line)
                (if (looking-at "[ \t]*else\\b")
                    (myslide-to-column $ocol))
                (while (! (looking-at "[ \t\n]"))
                    (backward-character))
                (if (looking-at ";")
                    (message-for 20 "Possible syntax error @ line " 
                        (current-line-number))
                )
                (goto-marker $else)
                (forward-word)
                (forward-word)
                (backward-word)
                (if (= "begin" (get-word-in-buffer))
                    (progn
                        (#indent-begin-block)
                    )
                    (progn
                        (beginning-of-line)
                        (myslide-to-column $ncol)
                        (search-forward ";")
                    )
                )
                (forward-word)
                (if (! (eobp)) (backward-word))
                (setq $end (dot))
            )
        )
    )
    (goto-marker $end)
))



(defun (#indent-var-block   $var $end $ocol $ncol
    (save-excursion
        (setq $ocol (current-column))
        (setq $var (dot))
        (forward-word)
        (myslide-to-column (+ (current-column) pascal-indent-delta))
        (setq $ncol (+ $ocol pascal-indent-delta))
        (next-line)
        (setq $end (dot)) 
        (beginning-of-line)
        (forward-word)
        (backward-word)
        (while (! (looking-at &pascal-keyword-regexp))
            (beginning-of-line)
            (myslide-to-column $ncol)
            (next-line)
            (beginning-of-line)
            (forward-word)
            (backward-word)
            (setq $end (dot))
        )
    )
    (goto-marker $end)
    (previous-line)	; parent routine expects to do next-line
))


; really only looks for record
; 
(defun (#indent-type-block $record
    (save-excursion 
        (set-mark)
        (end-of-line)
        (forward-character)
        (narrow-region)
        (beginning-of-file)
        (if (! (error-occurred (re-search-forward "\\brecord\\b")))
            (setq $record 1)
            (setq $record 0)
        )
        (widen-region)
    )
    (if $record
        (progn 
            (re-search-forward "\\brecord\\b")
            (backward-word)
            (#indent-record-block)
        )
    )
))

(defun (#indent-record-block $ocol $ncol $end
    (setq $ocol (current-indent))
    (forward-word) ; past "record"
    (if (looking-at "[ \t]*")
        (setq $ncol (+ $ocol pascal-indent-delta))
        (progn
            (forward-word)
            (backward-word)
            (setq $ncol (current-column))
        )
    )
    (next-line)
    (while (! (looking-at "\\bend\\b"))
        (beginning-of-line)
        (myslide-to-column $ncol)
        (next-line)
        (beginning-of-line)
    )
))


;
; while test do statement
(defun (#indent-while-block $end $ocol $ncol $while
    (save-restriction
        (setq $ocol (current-indent))
        (setq $while (dot))
        (beginning-of-line)
        (set-mark)
        (end-of-line)
        (error-occurred (forward-character))
        (narrow-region)
        (error-occurred (previous-line))
        (beginning-of-line)
        (if (! (error-occurred (re-search-forward "\\bdo\\b")))
            (progn 
                (if (looking-at "[ \t]*$")
                    (setq $ncol (+ $ocol pascal-indent-delta))
                    (setq $ncol (current-column))
                )
                (widen-region)
            )
            (progn
                (widen-region)
                (next-line)
                (beginning-of-line)
                (set-mark)
                (end-of-line)
                (narrow-region)
                (beginning-of-line)
                (re-search-forward "\\bdo\\b")
                (widen-region)
        ))
        ; Now after the `do'
	(forward-word)
	(backward-word)
	(if (looking-at "\\bbegin\\b")
	    (#indent-begin-block))
	(setq $end (dot))
    )
    (goto-marker $end)
))


;
; repeat <statement_list> until <cond>
; 
(defun (#indent-repeat-block $ocol $ncol $end $repeat
    (setq $ocol (current-indent))
    (setq $repeat (dot))
    (forward-word)
    (if (looking-at "[ \t]*$")
	(setq $ncol (+ $ocol pascal-indent-delta))
	(progn
	    (forward-word)
	    (backward-word)
	    (setq $ncol (current-column))
	)
    )
    (next-line)
    (beginning-of-line)
    (forward-word)
    (backward-word)
    (while (! (looking-at "\\buntil\\b"))
	(if (looking-at &pascal-keyword-regexp)
	    (progn
		(myslide-to-column $ncol)
		(set-mark)
		(re-search-forward "\\buntil\\b")
		(setq $end (dot))
		(narrow-region)
		(exchange-dot-and-mark)
		(#pascal-indent-code)
		(widen-region)
		(previous-line)
	    )
	)
	(beginning-of-line)
	(myslide-to-column $ncol)
	(next-line)
	(beginning-of-line)
	(forward-word)
	(backward-word)
    )
   (beginning-of-line)
   (slide-to-column $ocol)
))

	  
(defun (on-line $c	; ooh - how ``high tech''
    (save-excursion 
	(narrow-bounds-line)
	(beginning-of-line)
	(if (error-occurred (search-forward (arg 1)))
	    0
	    1
	)
    )
))

(defun (#indent-case-block $ocol $ncol $ecol $end $case
    (save-restriction 
        (setq $ocol (current-indent))
        (setq $case (dot))
        (find-matching-end)
        (setq $end (dot))
        (goto-marker $case)
        (end-of-line)
        (backward-word)
        (if (looking-at "\\bof\\b")
            (setq $ncol (+ $ocol pascal-indent-delta))
            (progn
                (next-line)
                (re-search-forward "\\bof\\b")
                (backward-word)
                (setq $ncol (current-column))
                (forward-word)
            )
        )
        ; Now at end of ``of'' of case statement.
        (setq $ecol (+ $ncol pascal-indent-delta))
        (next-line)
        (while (< (dot) $end)
            (narrow-bounds-line)
            (beginning-of-file)
            (if (error-occurred (search-forward ":"))
                (progn
                    (widen-region)
                    (beginning-of-line)
                    (myslide-to-column $ncol)
                    (next-line)
                )
                (progn
                    (widen-region)
                    (beginning-of-line)
                    (myslide-to-column $ncol)
                    (forward-word)
                    (forward-word)
                    (backward-word)
                    (if (looking-at "\\bbegin\\b")
                        (#indent-begin-block (current-column))
                    )
                    (next-line)
                    (beginning-of-line)
                    (if (looking-at "[ \t]*otherwise\\b\\|[ \t]*default\\b")
                        (progn 
                            (widen-region)
                            (beginning-of-line)
                            (myslide-to-column $ncol)
                            (forward-word)
                            (forward-word)
                            (backward-word)
                            (if (looking-at "\\bbegin\\b")
                                (#indent-begin-block))
                            (next-line)
                        )
                        (while (& (! (on-line ":"))
                                   (< (dot) $end))
                            (widen-region)
                            (beginning-of-line)
                            (myslide-to-column $ecol)
                            (forward-word)
                            (backward-word)
                            (if (looking-at "[ \t]*begin\\b")
                                (#indent-begin-end)
                                (if (looking-at &pascal-keyword-regexp)
                                    (#pascal-indent-code))
                            )
                            ; from begin indentation.
                            (next-line)
                        )
                    )
                )
            )
        )
        (widen-region)
        (beginning-of-line)
        (myslide-to-column $ocol)
    )
))


(defun (#indent-for-block $ocol $ncol $end $for
    (save-restriction
	(setq $ocol (current-indent))
	(setq $for (dot))
	(end-of-line)
	(backward-word)
	(if (looking-at "\\bbegin\\b")
	    (#indent-begin-block)
	    (progn
		(setq $ncol (+ $ocol pascal-indent-delta))
		(next-line)
		(beginning-of-line)
		(myslide-to-column $ncol)
		(if (looking-at "\\bbegin\\b")
		    (#indent-begin-block)
		    (progn 
			(next-line)
			(beginning-of-line)
		    )
		)
	    )
	)
    )
))
    
(defun (#indent-type-block $ocol $ncol $end $record
    (setq $ocol (current-indent))
    (setq $ncol (+ $ocol pascal-indent-delta))
    (if (looking-at "\\btype\\b")
        (progn 
            (forward-word)
            (forward-word)
            (backward-word)
            (setq $ncol (current-column))
        )
        (next-line)
    )
    (while (! (looking-at &pascal-keyword-regexp))
        (if (looking-at "^$")
            (next-line)
            (progn
                (beginning-of-line)
                (myslide-to-column $ncol)
                (end-of-line)
                (backward-word)
                (if (looking-at "\\brecord\\b")
                    (progn 
                        (#indent-begin-block)
                        (previous-line)
                    )
                )
                (next-line)
                (beginning-of-line)
            )
        )
    )
    (previous-line)
    (beginning-of-line)
))
    
