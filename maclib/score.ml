; score.ml	display usage statistics
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This package reports on the system resources (memory, etc.)  that an Emacs
; session is using.
; 
;   score		displays a report of session resource usage statistics
;			If non-interactive, inserts it into the current
;			buffer at dot.
;   
; VARIABLES
; 
; You can set the following variables to arrange that statistics be
; displayed when you exit the session.
;
;   stats-on-exit		if 1, displays statistics upon session exit
;
;   score-on-exit		if 1, include session score and
;				machine-wide high scores in the statistics
;				display (if stats-on-exit is also on)
;
; INTERNALS
; 
; report-function-counts    This is an Emacs profiling tool not intended for
;			    most users.  It generates a list of all the
;			    functions in the session along with the number of
;			    times each function was executed as an exob.  For
;			    MLisp functions, this does not include calls made
;			    to it by other MLisp functions.  than via MLisp
;			    function call).
;			    
;			    If the buffer *function-counts* already has a list
;			    of functions in it, that list will be used; new
;			    counts will appear at the beginning of the line,
;			    pushing over old counts.  If *function-counts* is
;			    absent empty, a new list of all functions will be
;			    placed into it.
;
;			    This only works in Emaces that were compiled with
;			    EXOBSTATS enabled.  This is turned off at the
;			    factory.
; 
; This package defines a session-exit-hook (see exithook.ml) which
; calculates usage statistics for the session, records them in a file, and
; displays them.  Globalpro.ml autoloads this function so that when the
; master exit hook tries to call it, it will get loaded from this file.
; This definition of session-exit-hook is simply a call to the function
; that actually does this work, #score-exit-hook.  If you define your own
; session-exit-hook in your .emacs_pro, it will override this definition.
; If you still want the score display, have your hook call #score-exit-hook.
;
;----------------------------------------------------------------------

(autoload "seconds-to-hhmmss"	"time.ml")

(setq-option-default	score-on-exit	    1)
(setq-option-default	stats-on-exit	    1)

(setq-default	%mem-in-use	200000)
(setq-default 	%mem-free	1000000)
(setq-default 	%mem-mallocs	24000)
(setq-default 	%mem-frees	20000)
(setq-default 	&current-score	0)

; session-exit-hook is invoked by the master exit hook in exithook.ml
; Globalpro.ml autoloads it from score.ml.
;
(defun (session-exit-hook   (#score-exit-hook)))
(defun (#score-exit-hook
    (if stats-on-exit
	(progn
	    (message-for 0 "exiting Emacs session...")
	    (temp-use-buffer "*score*"
		(erase-buffer)
		(insert-string "\n\n\n"
		    "Quit on recursive-edit level " (recursion-depth)
		    "      at     " (current-time) "\n\n"
		)
	    )
	    
	    (if (& (! (error-occurred
			  (generate-stats-report "*score*")))
		    score-on-exit)
		(progn
		    (generate-score-report "*score*")
		    (record-score 1)	; save it permanently
		    (generate-high-score-report "*score*")
		)
	    )
	    (delete-other-windows)
	    (switch-to-buffer "*score*")
	    (setq mode-line-format "")
	    (sit-for 0)
	)
    )
))

(defun (score
    (temp-use-buffer "*score*"
	(setq @subsys-start-program "(score)")
	(erase-buffer)
	(insert-string 
	    "\nScore for " (users-full-name) " at " (current-time) "\n\n"
	)
	(generate-stats-report "*score*")
	(generate-score-report "*score*")
	(record-score 0)	; do not save it permanently
	(generate-high-score-report "*score*")
    )
    (if (interactive)
	(use-typeout-window "*score*"
	    (beginning-of-file)
	)
	(if (!= (current-buffer-name) "*score*")
	    (yank-buffer "*score*")
	)
    )
    (novalue)
))

(defun (generate-score-report
    (temp-use-buffer (arg 1 ": generate-score-report (in buffer) ")
	(end-of-file)
	(insert-string
	    "You scored  "
	    (setq &current-score (current-score))
	    "  out of a possible  "
	    (max-score)
	    "\n\n"
	)
    )
))

(defun (generate-stats-report
    (temp-use-buffer (arg 1 ": generate-stats-report (in buffer) ")
	(error-occurred (parse-memory-stats))
	(end-of-file)
	(insert-string
"   session time\t	" (align-right 10 (elapsed-session-time)) "\n"
"   total mallocs	" (align-right 10 %mem-mallocs)	"\n"
"   total frees		" (align-right 10 %mem-frees)
		"\t(" (/ (* 100 %mem-frees) %mem-mallocs) "%)\n"
"   memory free		" (align-right 10 %mem-free)	"\n"
"   memory in use	" (align-right 10 %mem-in-use)
		"\t(" (/ (* 100 %mem-in-use) (+ %mem-in-use %mem-free)) "%)\n"
"\n"
	)
    )
))

; set %mem-in-use     %mem-free  %mem-mallocs   %mem-frees
; 
(defun (parse-memory-stats
    (temp-use-buffer "Memory Allocation Stats"
	(erase-buffer)
	(memory-allocation-statistics)
	(if (error-occurred 
		(beginning-of-file)
		(re-search-forward "[ \t]\\([0-9][0-9]*\\) frees")
		(region-around-match 1)
		(setq %mem-frees (+ 0 (region-to-string)))
		(re-search-forward "[ \t]\\([0-9][0-9]*\\) mallocs")
		(region-around-match 1)
		(setq %mem-mallocs (+ 0 (region-to-string)))
		(re-search-forward "in use:[ \t]*\\([0-9][0-9]*\\)")
		(region-around-match 1)
		(setq %mem-in-use (+ 0 (region-to-string)))
		(re-search-forward "free:[ \t]*\\([0-9][0-9]*\\)")
		(region-around-match 1)
		(setq %mem-free (+ 0 (region-to-string)))
	    )
	    (progn  %mem-total
		(search-forward "total") (goto-current-indent)
		(setq %mem-total (get-word-in-buffer))
		(search-forward "in ordinary") (goto-current-indent)
		(setq %mem-in-use (get-word-in-buffer))
		(setq %mem-free (- %mem-total %mem-in-use))
	    )
	)
    )
))

; assumes generate-stats-report and generate-score-report have been called
; to calculate %mem-xxx and &current-score, respectively.
; 
(defun (record-score	$go $tscore
    (temp-use-buffer "*high-score*"
	(change-current-filename &score-file-name)
	(error-occurred (read-file ""))
	(setq read-only 0)
	(beginning-of-file)
	(setq $go 1)
	; assuming the score file is sorted in reverse order of score,
	; insert the new score record just before the first one that is not
	; >= it
	(while (& (! (eobp)) $go)
	    (set-mark)
	    (forward-word)
	    (setq $tscore (region-to-string))
	    (beginning-of-line)
	    (if (setq $go (>= $tscore &current-score))
		(next-line)
	    )
	)
	(insert-string
	    &current-score	    "\t"
	    (users-login-name)	    "\t"
	    (current-date)	    " "
	    (substr (current-time) 12 5)    "\t\t"
	    (- (current-numeric-time) session-start-time) " "
	    %mem-mallocs " "
	    %mem-frees " "
	    %mem-free " "
	    %mem-in-use
	)
	(newline)
	(if (arg 1)
	    (progn
		(delete-file (current-file-name))
		(write-current-file) 
	    )
	)
    )
))

; assumes (generate-stats-report) has been called to calculate %mem-xxx
;
(defun (current-score	$elapsed-time $nscore
    (setq $elapsed-time (- (current-numeric-time) session-start-time))
    (setq $nscore (+ (/ (* 100 $elapsed-time) (+ $elapsed-time 3600))
		     (- 100 (/ (* 100 %mem-frees) %mem-mallocs))
		     (/ (* 100 %mem-in-use) (+ %mem-in-use %mem-free))
		  )
    )
    (setq $nscore (/ (* $nscore 10) 3))
))
(defun (max-score
	   1000
))
; assumes record-score has been called
;
(defun (generate-high-score-report  $rptbuf
    (setq $rptbuf (arg 1 ": generate-high-score-report "))
    (temp-use-buffer $rptbuf
	(end-of-file)
	(insert-string
"		*** Top five high scores to date ***\n\n")
	(temp-use-buffer "*high-score*"
	    (beginning-of-file)
	    (set-mark)
	    (provide-prefix-argument 5
		(next-line))
	    (append-region-to-buffer $rptbuf)
	)
    )
))

(defun (elapsed-session-time
    (seconds-to-hhmmss
	       (- (current-numeric-time) session-start-time))
))

; this will live in time.ml, but we leave it here for self-containedness
;
(defun (seconds-to-hhmmss   $s	$ss $mm $hh $days
	   (setq $s (arg 1 ": seconds-to-hhmmss "))
	   (setq $ss (% $s 60))
	   (setq $mm (% (/= $s 60) 60))
	   (setq $hh (% (/= $s 60) 24))
	   (setq $days (/= $s 24))
	   (concat (if $days (concat $days " days ") "")
		   (if $hh (concat $hh ":") (if $days "0:" ""))
		   (if (& $hh (< $mm 10)) "0" "")
		   (if $mm (concat $mm ":") (if $hh   "0:" ""))
		   (if (& $mm (< $ss 10)) "0" "")
		   $ss
	   )

))

(defun (report-function-counts
    (message-for 0 "Generating function list...")
    (temp-use-buffer "*function-counts*"
	(if (! (buffer-size))
	    (set-function-apropos-hook "novalue" (function-apropos ""))
	)
	(beginning-of-file)
	(message-for 0 "Compiling statistics...")
	(use-syntax-table "mlisp")
	(flush-lines "?")	; bug: ProcArg will not read ? in func name!
	(for-each-line-in-buffer
	    (#insert-function-count)
	    (check-for-abort (concat (/ (* (dot) 100) (buffer-size)) "%"))
	)
    )
    (if (interactive)
	(use-typeout-window "*function-counts*"
	    (beginning-of-file)
	)
	(if (!= (current-buffer-name) "*function-counts*")
	    (yank-buffer "*function-counts*")
	)
    )
))
(defun (#insert-function-count
    (beginning-of-line)
    (insert-string (save-excursion  
		       (end-of-line)
		       (skip-blanks-backward)
		       (set-mark) (backward-word)
		       (function-exec-count (region-to-string))
		    )
		   "\t"
    )
))
