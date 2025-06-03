; Nroff mode - written by Robert P. Frail - SUNY Stony Brook
;	Runs nroff on file and tracks output and input files by
; 	keeping them pointed to the same parts of text.
;
; Jan-1983 - Bruce Israel - University of Maryland
;	modified to be much faster by
;	   - ignoring nroff directives when tracking
;	   - handling underscored words in nroff output file properly
;	   - running as an asynchronous process
; 
;	also added the following features
;	   - allow user-specified processor and output name
;	   - Allow prefix arguments to cursor motion commands

(declare-global nr-min-search nr-forward nr-minlen nr-maxlen nr-len nr-wd
	n-file f-file prev debug-flag switch)

(setq-default update-window 1)	; flag to indicate whether or not to output
				; messages and by doing so, update screen in
				; the middle of an operation

; set all options if not already user set

(if (! (is-bound nroff-out)) (setq-default nroff-out ".out"))
(if (! (is-bound nroff-process))
    (setq-default nroff-process "nroff -ms | col"))
(if (! (is-bound nr-autosave)) (setq-default nr-autosave 0))
(if (! (is-bound nr-trak)) (setq-default nr-trak 1))
(if (! (is-bound nr-long-search)) (setq-default nr-long-search 0))
(if (! (is-bound nr-default-wds)) (setq-default nr-default-wds 5))


(defun
    (toggle-opt var
	(setq var (quote (arg 1)))
	(set var (- 1 (execute-mlisp-string var)))
	(if (> (nargs) 1) (message (arg 2)
			      (if (execute-mlisp-string var) " ON" " off")
			  ))
    )
)

(defun (toggle-save (toggle-opt "nr-autosave" "Auto-Save")))
(defun (toggle-debug (toggle-opt "debug-flag" "Debug")))
(defun (toggle-nr-long-search (toggle-opt "nr-long-search" "Long Search")))
(defun (toggle-nr-trak (toggle-opt "nr-trak" "Auto-tracking")))

(defun
    (debug-msg
	(if debug-flag
	    (progn
		   (message (arg 1))
		   (sit-for 5)
	    ))))

(defun
    (on-nroff-cmd-line
	(save-excursion
	    (beginning-of-line)
	    (& (looking-at "\\.") (if (! nr-forward) (! (bobp))
				      (progn
					    (next-line)
					    (! (eobp))
				      ))))))

; This function returns the next word in nr-wd.

(defun
    (nr-get-word ch
	(if nr-forward (forward-word))
	(backward-word)
	(while (on-nroff-cmd-line)
	       (if nr-forward (provide-prefix-argument 2 (forward-word)))
	       (backward-word)
	)
	(set-mark)
	(forward-word)
	(exchange-dot-and-mark)
	(setq nr-wd (region-to-string))
	(setq  nr-wd (nr-clean nr-wd))
	(if nr-forward (forward-word))
	(debug-msg nr-wd))
)

(defun
    (nr-clean
	(save-window-excursion
	    (temp-use-buffer "Nroff scratch")
	    (erase-buffer)
	    (insert-string (arg 1))
	    (beginning-of-file)
	    (error-occurred (replace-string "\^H_" ""))
	    (error-occurred (replace-string "_\^H" ""))
	    (error-occurred (replace-string "\^J" ""))
	    (error-occurred (replace-string " " ""))
	    (beginning-of-file)
	    (set-mark)
	    (end-of-file)
	    (region-to-string)
	)))

; Reset cursor in master window to beg-of-window (if traking)
; of beg-of-file (if window switching). Set words-found to 0.

(defun
    (nr-reset
	(next-window)
	(if switch (provide-prefix-argument (+ words-found 1)(backward-word))
	    (beginning-of-window))
	(debug-msg "AGAIN")
	(previous-window)
	(setq words-found 0)
    )
)

(defun
    (then-string-was-found
	(goto-character start-loc)
	(debug-msg "FOUND")
	(if (! switch)
	    (progn
		(line-to-top-of-window) ; Tracking at last
		(next-window)
	    ))))

; make trak more efficient by not searching for common words.
; common words (defined within function below)
; are 'a', 'the', 'and', 'of', and 'to'.

(defun
    (is-common-word wd
	(save-excursion
	    (setq wd (arg 1))
	    (temp-use-buffer "Nroff scratch")
	    (erase-buffer)
	    (insert-string "a\nthe\nand\nof\n\to\n")
	    (beginning-of-file)
	    (! (error-occurred (re-search-forward (concat "^" (quote wd) "$"))))
	)
    )
)


; Xtract a search string from the current window, find it in the other
; window, then, IF Auto-tracking (switch = 0), move the line
; containing it to the top of the other window; Return to the lower window;
; ELSE the cursor is being switched to the other window (switch = 1).

(defun
    (trak start-loc
   tlen 	; no of words that we'll search for on a given pass;
		;    If string not found on a given pass, gets divided by 2
		;    after each pass till < nr-min-search.
   fail		; tells when to give up.
   dot		; if trak failed, use dot to leave other window undisturbed
   words-found	; no. of consecutive words found; exit inner while loop
		; if/when this equals tlen.
	(if update-window
	    (progn
		  (message "tracking....")
		  (sit-for 0)
	    )
	)
	(setq tlen nr-len)
	(setq fail 0)
	(setq words-found 0)
	(if (! switch) (beginning-of-window))
	(previous-window)
	(setq dot (dot))
	(if switch
	    (progn
		(beginning-of-file) ; ELSE start search from current window
		(debug-msg "TOP")
	    )
	    (if nr-forward (beginning-of-window) (end-of-window))
	)
	(while (& (= fail 0) (< words-found tlen)
		  (! (if nr-forward (eobp) (bobp))))
	     (progn
		(next-window)
		(nr-get-word)
		(while (& (= words-found 0) (is-common-word nr-wd)
			  (! (eobp)) (! (bobp)))
		       (nr-get-word))
		(previous-window)
		(if (= words-found 0)
			(if (error-occurred
	       		      (if nr-forward
				  (re-search-forward
				      (concat (quote nr-wd) "\\b"))
				  (re-search-reverse
				      (concat (quote nr-wd) "\\b"))
			      )
			    )
    			    ; THEN this pass failed, try again with tlen/2
			    ; words;  or if nr-long-search = 0, quit.
			    (progn
				(if switch (beginning-of-file)
					   (goto-character dot)
				)
				(if nr-long-search (setq tlen (/ tlen 2))
					; ELSE quit after one pass
					(setq tlen -1)
				)
				(debug-msg (concat "TLEN = " tlen))
				(if (< tlen nr-min-search)

				    ; THEN give up
				    (progn
					(setq fail 1)
					(if switch (goto-character dot)
						   (next-window)
					)
					(debug-msg "NO FIND")
				     ) ; ELSE try again with tlen/2 words
					(nr-reset)

				)
			    )
			    ; ELSE continue
			    (progn
				(if nr-forward (backward-word))
				(setq start-loc (dot))
				(if nr-forward (forward-word))
			   	(setq words-found 1)
			    )
			 ) ; if error


			; ELSE at least the first word of the current window
			;	string has been found; compare consecutive
			;	 words in other window.

			(progn w1
			       (setq w1 nr-wd)
			       (nr-get-word)
			       (if (= w1 nr-wd)
				   (progn
					 (if debug-flag (sit-for 7))
					 (setq words-found (+ words-found 1)))
				   (nr-reset)
			       )
			)
		)
	)) ; while
	(if (= words-found tlen) (then-string-was-found))
    ))

; Define new paging and scrolling functions

(defun
    (to-midline
	(beginning-of-window)
	(provide-prefix-argument (/ (window-height) 2) (next-line))
    ))

; Return 1 if more than 1 window is in view

(defun
    (more-than-one-window nr-buf1 nr-buf2
	(setq nr-buf1 (current-buffer-name))
	(previous-window)
	(setq nr-buf2 (current-buffer-name))
	(next-window)
	(!= nr-buf1 nr-buf2)))

(defun
    (nr-align
	(sit-for 0)
	(save-window-excursion
	    (if (& (more-than-one-window) nr-trak)
		(progn
		      (setq nr-forward (arg 1))
		      (setq switch 0)
		      (trak)
		      (to-midline)
		)))))

(defun
   (nr-nxt-page
	(prefix-argument-loop (next-page))
	(nr-align 1)
   ))

(defun
   (nr-prev-page
   	(prefix-argument-loop (previous-page))
	(nr-align 0)
   ))

(defun
    (nr-nxt-line
	(prefix-argument-loop (next-line))
	(nr-align 1)
    ))

(defun
    (nr-prev-line
	(prefix-argument-loop (previous-line))
	(nr-align 0)
    ))

(defun
   (nr-scroll-up
        (prefix-argument-loop (scroll-one-line-up))
	(nr-align 1)
   ))

(defun
   (nr-scroll-down
	(prefix-argument-loop (scroll-one-line-down))
	(nr-align 0)
   ))

(defun
    (nr-switch-window
	(next-window)
	(if (& nr-trak (= mode-string "nroff"))
	    (progn
		  (previous-window)
		  (setq switch 1)
		  (setq nr-forward 1)
		  (trak)
	    ))))

(defun
    (nr-beg-of-file
	(previous-window)
	(beginning-of-file)
	(next-window)
	(beginning-of-file)
    ))

(defun
    (nr-eof
	(previous-window)
	(end-of-file)
	(next-window)
	(end-of-file)
    ))

(defun
    (set-files
      (setq n-file (current-file-name))
      (setq f-file (concat (substr n-file 1 (- (length n-file) 3)) nroff-out))
    ))

(defun
    (get-files
       	(if (= ".nr" (substr (current-file-name) -3 3))
	    (set-files)
	    (progn ; ELSE try other window
		(previous-window)
		(if (= ".nr" (substr (current-file-name) -3 3))
		    (set-files)
		    (progn ; ELSE prompt for source file
			(setq n-file
			    (arg 1 "Can't find source file; please enter : "))
			(setq f-file
			    (if (= ".nr" (substr n-file -3 3))
				(concat (substr n-file 1 (- (length n-file) 3))
					nroff-out)
				(= "." (substr n-file -1 1))
				(concat (substr n-file 1 (- (length n-file) 1))
					nroff-out)
				(concat n-file nroff-out)
			    ))))))))

(defun
    (to-nroff f-buffer ndone tfil file-written
	(save-window-excursion
	    (if (= (process-status "Nroff msgs") 1)
		(progn
		      (message "Already running an Nroff process, kill it? ")
		      (setq ndone (get-tty-character))
		      (if (| (= ndone 'Y') (= ndone 'y'))
			  (progn
				(error-occurred (kill-process "Nroff msgs"))
				(sleep-for 1)
			  )
			  (error-message "Aborted.")
		      )
		)
	    )
	    (get-files (arg 1 (concat "No "".nr"" extension in view"
				      "; enter nroff source file : ")))
	    (visit-file n-file)
	    (setq file-written (! buffer-is-modified))
	    (if (| (! (file-exists n-file)) nr-autosave)
		(progn
		      (write-current-file)
		      (setq file-written 1)
		)
	    )
	    (end-of-file)
	    (set-mark)
	    (beginning-of-file)
	    (copy-region-to-buffer "Nroff out")
	    (switch-to-buffer "Nroff out")
	    (nroff-mode)
	    (setq tfil (concat "/tmp/Em-nr-" (users-login-name)))
	    (if (! file-written) (write-named-file tfil))
	    (change-current-filename f-file)
	    (erase-buffer)
	    (switch-to-buffer "Nroff msgs")
	    (erase-buffer)
	    (start-filtered-process
		(concat "cat " (if file-written n-file tfil)
			"|" nroff-process " >" f-file
			(if file-written ""
			    (concat "; /bin/rm -f " tfil))
			"; echo 'Nroff finished -|_|-'")
		"Nroff msgs" "nroff-filter")
	)
	(message "nroff running, will inform when ready.")
	(sit-for 10)
    )
)

(defun
    (nroff-filter ndone
	(save-excursion
	    (temp-use-buffer MPX-process)
	    (end-of-file)
	    (insert-string (process-output))
	    (beginning-of-file)
	    (setq ndone (! (error-occurred
			       (search-forward "Nroff finished -|_|-")
			   )))
	    (if ndone (progn
			   (region-around-match 0)
			   (erase-region)
		      ))
	)
	(if ndone
	    (message "Nroff done, type ESC-^N to set up windows when ready."))
    )
)

(defun
    (prepare-nroff-window ch count
	(if (= (process-status "Nroff msgs") 1)
	    (progn
		(message "Nroff still running, do you still want to visit it?")
		(setq ch (get-tty-character))
		(if (! (| (= ch 'y') (= ch 'Y'))) (error-message "Aborted."))
	    )
	)
	(pop-to-buffer "Nroff msgs")
	(beginning-of-file)
	(error-occurred (re-replace-string "Exited\n\\|Exit [0-9]*\n" ""))
	(setq count (buffer-size))
	(visit-file n-file)
	(beginning-of-file)
	(delete-other-windows)
	(pop-to-buffer "Nroff out")
	(read-file (current-file-name))
	(beginning-of-file)
	(yank-buffer "Nroff msgs")
	(goto-character count)
	(if (& (< count 2) (> (buffer-size) 10))
	    (progn
		  (if (looking-at "[ \t\n]*") (region-around-match 0))
		  (setq update-window 0)
		  (save-excursion (nr-switch-window) (next-window))
		  (setq update-window 1)
		  (line-to-top-of-window)
		  (provide-prefix-argument (/ (window-height) 2)
		      (scroll-one-line-down)
		  )))
	(message "Done!")
	(sit-for 0)
    ))

(defun
    (setlen num
	(setq num (arg 1 (concat "Enter no. of words ("
				    nr-minlen " - " nr-maxlen
				    ") to be used for tracking : "))
	)
	(if (< num nr-minlen)
	    (error-message "At least " nr-minlen ", Please !")
	    (> num nr-maxlen)
	    (error-message "Not greater than " nr-maxlen ", please")
	    (setq nr-len num)
	)
	(novalue)
    )
)

(defun
    (set-options 		; display/prompt for options
	(error-occurred
		(setq nr-process
			(arg 1 (concat "Current process : """ nr-process
		 	""" , enter new ones or ""^G"" to keep old ones : "))
		))))

(defun
    (nroff-mode
	(setq right-margin 77)
	(use-abbrev-table "text-mode")
	(setq left-margin 1)
	(remove-all-local-bindings)
	(setq paragraph-delimiters "^\n\\|^[@.'].*\n")
	(setq prefix-string "")
	(text-mode)
	(setq mode-string "nroff")
	(local-bind-to-key "toggle-nr-trak" "\e1")
	(local-bind-to-key "toggle-nr-long-search" "\el")
	(local-bind-to-key "set-options" "\eo")
	(local-bind-to-key "nr-switch-window" "\^Xn")
	(local-bind-to-key "nr-switch-window" "\^Xp")
	(local-bind-to-key "nr-nxt-page" "\^V")
	(local-bind-to-key "nr-prev-page" "\ev")
	(local-bind-to-key "nr-nxt-line" "\^N")
	(local-bind-to-key "nr-prev-line" "\^P")
	(local-bind-to-key "nr-scroll-down" "\ez")
	(local-bind-to-key "nr-scroll-up" "\^Z")
	(local-bind-to-key "toggle-save" "\es")
	(local-bind-to-key "to-nroff" "\en")
	(local-bind-to-key "nr-beg-of-file" "\e<")
	(local-bind-to-key "nr-eof" "\e>")
	(local-bind-to-key "toggle-debug" "\e=")
	(local-bind-to-key "setlen" "\ew")
	(use-syntax-table "Nroff table")
	(novalue)
    ))

(save-excursion
    (temp-use-buffer "Nroff msgs")
    (bind-to-key "prepare-nroff-window" "\e\^N")
    (setq nr-min-search 2)		; min no. words for tracking
    (setq debug-flag 0)
    (setq nr-len nr-default-wds)
    (setq nr-minlen 1)
    (setq nr-maxlen 12)
    (use-syntax-table "Nroff table")
    (modify-syntax-entry "w    -_\^H")
    (novalue)
)
