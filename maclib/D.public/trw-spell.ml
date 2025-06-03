; $Header: trw-spell.ml,v 1.2 86/09/25 12:01:08 ljp Exp $
;-----------------------------------------------------------------------------
;NAME
;   spell.ml -- correct spelling errors
; 
;SYNOPSIS
;   old-spell			invoke the spell(1) facility on the current
;				buffer -- the "spell" function that came
; 				with the emacs distribution
;   correct-spelling-mistakes	interactively steps through possible
;				misspelled words, asking if it should be
;				left alone or corrected.
;   spell			like old-spell, but executes the command
; 				asynchronously, and has a different way of
; 				correcting spelling errors (see KEY BINDINGS)
;   spell-region		like spell, but only checks for spelling
; 				errors within the region.
;   look			Looks in the dictionary for words beginning
;				with a specified string. 
;KEY BINDINGS
;	The spell function sets up the following keybindings in the
; 	buffer &spell-buffer (usually called "Error Log"):
; 
; 	"l"	#look			looks in the dictionary
; 	" "	#spell-replace-word	corrects a misspelling
; 	"^c"	exit-emacs		exits spell
;	"b"	#spell-browse		invokes "look-for" on the
;					current misspelling.
;
; The "look" function creates the buffer "Look Buffer", and sets the
; following local key bindings in that buffer:
; 
; 	" "	#look-replace-string	corrects a misspelling
; 	"^c"	exit-emacs		exits look
;DESCRIPTION
;   Calling spell on the current buffer opens an 'Error Log' buffer where
;words that may be misspellings are posted as spell(1) runs. When the run is
;completed, the spell code will take you through a series of queries through
;which all the detected spelling mistakes in the buffer can be corrected.
;
;   Options can be passed to spell by setting the string variable spell-flags;
;in particular a (setq-default spell-flags "-b") will cause it to check for
;British spelling.
; 
; Look looks in the dictionary for words beginning with a specified string,
; and places its output in the buffer "Look Buffer".
; 
; Spell runs spell(1) on the current buffer, places its output in
; the buffer &spell-buffer (usually called "Error Log"), sets up some
; local keybindings in &spell-buffer, and starts up a recursive edit.
; In &spell-buffer, the blank space (" ") is bound to #spell-replace-word,
; which prompts for a word with which to replace the current word.  The
; "current word" is the word that dot is on in &spell-buffer, and a
; query-replace-string is done.  Typing a "^c" in &spell-buffer exits
; spell.  The letter "l" is bound to "#look" in &spell-buffer; "#look"
; prompts the user for a string (default is the first three letters of
; the current word) and looks in the dictionary for words beginning
; with that string.  The output of the dictionary search is put into
; the buffer "Look Buffer", several keys are locally bound in "Look Buffer",
; and a recursive-edit is started.  Typing a blank space (" ") in the
; "Look Buffer" causes the current word in &spell-buffer to be replaced
; by the current word in the "Look Buffer" -- in other words, it starts
; up a query-replace-string in the original buffer (that "spell" was
; run on) with the current word in the &spell-buffer as its first argument
; and with the current word in the &look-buffer as its second.  Typing
; "^c" in the "Look Buffer" exits "#look" and returns you to "spell".
; 
; SIDE EFFECTS
; The spell function attempts to write the current file before
; running spell(1) on it.
; 
; BUGS
; 
; If use-async-processes is on, an extraneous "Exited" will appear in the
; &spell-buffer when spell is executed.
; 
;HISTORY
;  25-Sep-86	Laura J. Pearlman (ljp) at trwrb
;		Changed the name of the temporary file used by spell-region
;		to include the emacs process id rather than the terminal
;		name.  Also made spell-region narrow the region.
; 
;   8-Jul-86	Laura J. Pearlman (ljp) at trwrb
;		Changed #spell-browse to display browse options in the spell
;		buffer's mode line while browsing and to pop to the spell
;		buffer when finished.
; 
;   28-May-86	Laura Pearlman (ljp) at TRW
;		added spell-region and #spell-browse.
; 
;    4-Apr-86	Laura Pearlman (ljp) at TRW
; 		updated for emacs 2.10; also had spell write the current
; 		file before calling spell(1).
; 
;   19-Nov-85	Laura Pearlman (ljp) at TRW
; 		changed names:  new-spell became spell and spell
; 		became old-spell.  Also corrected a bug in
;		#spell-replace-word -- it searched for misspellings
;		starting at dot instead of the beginning of the file.
; 		Corrected a bug in #look-replace-string -- it moved dot
; 		when replacing strings
; 
;   04-Oct-85	Laura Pearlman (ljp) at TRW
; 		changed new-spell to set keybindings in &spell-buffer and
; 		start up a recursive-edit.  Created all the "look" stuff.
; 		These changes are loosely based on Jerry Irmler's "spell".
; 
;   04-July-84  Eric S. Raymond at Rabbit Software
;	Added this documentation and the spell-flags feature.
;-----------------------------------------------------------------------------

(if (! (is-bound spell-flags))
   (setq-default spell-flags "")
)

(if (! (is-bound &spell-buffer))
   (setq-default &spell-buffer "spell output")
)

(if (! (is-bound spell-production))
   (setq-default spell-production (concat "spell " spell-flags))
)

(autoload "execute-shell-command" "execute.ml")

(defun
  (correct-spelling-mistakes word action continue
    (setq continue 1)
    (while (= continue 1)
      (save-excursion
        (temp-use-buffer &spell-buffer)
	(beginning-of-file)
	(set-mark)
	(end-of-line)
	(setq word (region-to-string))
	(if (error-occurred (forward-character))
	   (error-message "That was the last of the misspellings.")
        )
	(delete-to-killbuffer)
      )
      (beginning-of-file)
      (error-occurred (search-forward word))
      (message word " ? (r=replace) (^g or e =exit) (n=no action) ")
      (setq action (get-tty-character))
      (beginning-of-line)
      (if (| (= action '^G') (= action 'e'))
         (progn 
           (delete-buffer &spell-buffer)
           (setq continue 0)
         )
          (= action 'r')
         (progn newd
           (setq newd (get-tty-string (concat word " => ")))
	   (beginning-of-file)
	   (message "performing the query-replace")
	   (sit-for 20)
           (error-occurred (query-replace-string word newd))
         )
      )
    )
    (novalue)
  )
)

(defun
  (old-spell
    (save-window-excursion 
      (mark-whole-buffer)
      (copy-region-to-kill-buffer)
      (temp-use-buffer &spell-buffer)
      (yank-from-killbuffer)
      (mark-whole-buffer)
      (message "Filtering for possible errors. Please wait.") (sit-for 20)
      (filter-region spell-production)
    )
    (correct-spelling-mistakes)
    (novalue)
  )
)

(defun 
    (spell region-flag
	   (setq region-flag 0)
	   (#do-spell)
    )
    (spell-region region-flag
	(setq region-flag 1)
	(#do-spell)
    )
    (#do-spell buffer-being-checked &spell-production do-spell-file-name
	(setq &spell-production spell-production)
	(setq buffer-being-checked (current-buffer-name))
	(if (= region-flag 1)
	    (progn 
		   (narrow-region)
		   (setq do-spell-file-name (concat "/tmp/E-S-"
						    (emacs-process-id))
		   )
		   (copy-region-to-killbuffer)
		   (visit-file do-spell-file-name)
		   (erase-buffer)
		   (yank-from-killbuffer)
		   (newline)
		   (write-current-file)
		   (error-occurred (execute-shell-command 
				       (concat "chmod 600 "
					       do-spell-file-name)))
		   (use-old-buffer buffer-being-checked)
	    )
	    (progn
		  (setq do-spell-file-name (current-file-name))
		  (error-occurred (write-current-file))
	    )
	)
	(setq &spell-production (concat &spell-production " " do-spell-file-name))
	(temp-use-buffer &spell-buffer)
	(declare-buffer-specific &old-buffer)
	(setq &old-buffer buffer-being-checked)
	(declare-buffer-specific &spell-mode-line)
	(if (= use-async-processes 0)
	    (setq &spell-mode-line "Spell:  ` ' to replace, `l' to look up, `b' to browse, `^c' to quit")
	    (setq &spell-mode-line "` ' to replace, `l' to look up, `b' to browse, `^c' to quit, `^x^k' to kill")
	)
	(declare-buffer-specific &browse-mode-line)
	(setq &browse-mode-line "' ' to continue, 'r' to recursive-edit, '^L' to redraw, '^G' to quit browsing")
	(local-bind-to-key "#spell-replace-word" " ")
	(local-bind-to-key "#look" "l")
	(local-bind-to-key "#spell-browse" "b")
	(local-bind-to-key "exit-emacs" "\^c")
	(execute-shell-command &spell-production &spell-buffer "")
	(setq mode-line-format &spell-mode-line)
	(save-window-excursion (recursive-edit))
	(if (= region-flag 1) (unlink-file do-spell-file-name))
	(delete-window)
	(if (= region-flag 1) (widen-region))
	(setq mode-line-format default-mode-line-format)
	(novalue)
    )
)

(defun
    (#spell-replace-word old new
     (if (! (is-bound &old-buffer))
	 (error-message "I don't know what buffer this misspelling belongs to!"))
     (setq new (arg 1 "New Spelling [<CR> to abort]: "))
     (if (!= new "")
	 (progn
	       (beginning-of-line)
	       (set-mark)
	       (end-of-line)
	       (setq old (region-to-string))
	       (insert-string (concat " ==> " new))
	       (pop-to-buffer &old-buffer)
	       (save-excursion 
		   (beginning-of-file)
		   (query-replace-string old new)
	       )
	       (pop-to-buffer &spell-buffer)
	       (search-reverse " ==> ")
	       (kill-to-end-of-line)
	 )
     )
    )
)

(defun 
    (#look oldword word string length old-buffer
	  (setq old-buffer &old-buffer)
	  (beginning-of-line)
	  (set-mark)
	  (end-of-line)
	  (setq oldword (region-to-string))
	  (if (> (length oldword) 3)
	      (setq word (substr oldword 1 3))
	      (setq word oldword)
	  )
	  (setq string (arg 1 (concat "Enter string [" word "]: ")))
	  (if (= string "") (setq string word))
	  (split-current-window)
	  (switch-to-buffer "Look Buffer")
	  (declare-buffer-specific &oldword)
	  (declare-buffer-specific &old-buffer)
	  (setq &oldword oldword)
	  (setq &old-buffer old-buffer)
	  (local-bind-to-key "exit-emacs" "\^c")
	  (local-bind-to-key "#look-replace-string" " ")
	  (execute-shell-command (concat "look " string) "Look Buffer" "")
	  (if (= use-async-processes 0)
	      (setq mode-line-format (concat "Look: ` ' to replace `" &oldword "', `^c' to quit"))
	      (setq mode-line-format (concat "Look: ` ' to replace `" &oldword "', `^c' to quit, `^x^k' to kill"))
	  )
	  (save-window-excursion (recursive-edit))
	  (delete-window)
	  (setq mode-line-format default-mode-line-format)
    )
)


(defun
    (#look-replace-string oldword newword
     (end-of-line)
     (set-mark)
     (beginning-of-line)
     (setq oldword &oldword)
     (setq newword (region-to-string))
     (insert-string (concat &oldword " ==> "))
     (pop-to-buffer &old-buffer)
     (save-excursion 
	 (beginning-of-file)
	 (query-replace-string oldword newword)
     )
    )
)

(defun 
    (look string
	  (setq string (arg 1 "Look for words beginning with: "))
	  (execute-shell-command (concat "look " string) "Look Buffer" "")
    )
)

(defun (#spell-browse string
	   (beginning-of-line)
	   (set-mark)
	   (end-of-line)
	   (setq string (region-to-string))
	   (setq mode-line-format &browse-mode-line)
	   (pop-to-buffer &old-buffer)
	   (save-window-excursion 
	       (beginning-of-file)
	       (look-for string)
	   )
	   (pop-to-buffer &spell-buffer)
	   (setq mode-line-format &spell-mode-line)
))

(autoload "look-for" "look-for")
(novalue)
; spell.ml -------------------------------------------------------------------
