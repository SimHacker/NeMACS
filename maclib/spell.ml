; spell.ml	correct spelling errors
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; Calling spell on the current buffer opens a "spell-output" buffer where
; words that may be misspellings are posted as spell(1) runs.  When the run
; is completed, invoke correct-spelling-mistakes to go through a series of
; queries through which all the detected spelling mistakes in the buffer
; can be corrected.
; 
;SYNOPSIS
;
; spell				invoke the spell(1) facility on the
;				current buffer
;
; correct-spelling-mistakes 	invoked after spell has run, interactively
; 				steps through possible misspelled words,
; 				asking if each should be left alone or
; 				corrected.
; 
;DESCRIPTION
; 
; To find spelling errors in the current buffer, invoke the command spell.
; This will start up a process in the buffer "spell-output" to run the unix
; spell(1) program on the buffer.  You must wait for the process to finish
; before going on to correct the errors, but you can go on and do other
; things while it is executing; you can even delete the window so you don't
; have to watch it execute if you don't want to.
;
; When the process finishes, you will be notified by a message in the
; minibuffer or in the modeline of the "spell-output" buffer if it is still
; visible in a window.  Thereafter you can invoke the command
; correct-spelling-mistakes which will ask you about each error found by
; the spell program, and offer to correct each one.
;
; Options  can  be  passed  to  spell  by setting  the string variable
; spell-flags; in particular, placing (setq-default spell-flags "-b") in
; your .emacs_pro will cause spell to check for British spelling.  
; 
;HISTORY
;   04-July-84  Eric S. Raymond at Rabbit Software
;	Added this documentation and the spell-flags feature.
;-----------------------------------------------------------------------------

(setq-option-default	spell-flags		"")
(setq-option-default	spell-command		(concat "spell " spell-flags))
(setq-option-default	&spell-buffer		"spell-output")

(defun  (correct-spelling-mistakes $word $action $continue $next
    (if (= (current-buffer-name) &spell-buffer)
	(pop-to-buffer @editor-client-buffer)
    )
    (setq $continue 1)
    (while $continue
	(temp-use-buffer &spell-buffer
	    (beginning-of-file)
	    (set-mark)
	    (end-of-line)
	    (setq $word (region-to-string))
	    (if (error-occurred (forward-character))
		(error-message "That was the last of the misspellings.")
	    )
	    (delete-to-killbuffer)
	)

	(beginning-of-file)
	(error-occurred (search-forward $word))

	(setq $next 0)
	(while (! $next)
	    (#dispatch-on-input 
		(concat $word " ? (r=replace) (n=no action) (q=exit) ")
		(current-window)

		"\^Geq"
		    (progn 
			(delete-buffer &spell-buffer)
			(setq $continue 0)
			(setq $next 1)
		    )
		"r"
		    (progn $newd
			(setq $newd (get-tty-string (concat
			    "Replace " $word " with: ")))
			(beginning-of-file)
			(message "Entering query-replace mode, type ? for help")
			(error-occurred
			     (query-replace-string $word $newd)
			)
			(setq $next 1)
		    )
		"n"
		    (setq $next 1)
		(concat "?" #help-key)
		    (progn
			(#spell-help)
			(setq $next 0)	; do not go on to next word
		    )
	    )
	)
    )
    (novalue)
))

(defun (#spell-help	transient-edit-recursive
    (setq transient-edit-recursive 1)
    (typeout-text
"You are correcting spelling errors found by the spell command.\n"
"Type one of the following commands:\n"
"   r       replace all occurrences of this misspelled word\n"
"           (prompts for correct spelling)\n"
"   n       do not replace any occurrences of this word\n"
"	    (i.e., it is not really misspelled)\n"
"   q       exit without correcting any more words\n"
    )
))

(defun (sync-spell
    (message-for 20 "Filtering for possible spelling errors. Please wait.")
    (save-window-excursion 
	(mark-whole-buffer)
	(copy-region-to-killbuffer)
	(temp-use-buffer &spell-buffer)
	(yank-from-killbuffer)
	(mark-whole-buffer)
	(filter-region spell-command)
    )
    (correct-spelling-mistakes)
    (novalue)
))

(defun (spell	    $spell-client-buffer
    (setq $spell-client-buffer (current-buffer-name))
    (execute-shell-command
	(concat spell-command " " (buffer-to-temp-file $spell-client-buffer))
	&spell-buffer
	""
    )
    (temp-use-buffer &spell-buffer
	(setq @editor-client-buffer $spell-client-buffer)
	(local-rebind "correct-spelling-mistakes" "next-command-error" 
								    "\^X\^N")
	(message "Started spell, type " 
	    (where-is-bound "correct-spelling-mistakes")
	    " in this buffer when it is done to visit errors"
	)
    )

    (novalue)
))
; spell.ml -------------------------------------------------------------------
