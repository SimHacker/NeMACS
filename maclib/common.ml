; common.ml	heterogeneous collection of pre-loaded functions
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;   Functions that are useful everywhere.  This package is loaded by
;   Globalpro.ml.  Other MLisp packages assume these functions are always
;   available.
;
;SYNOPSIS
; 
; abs			absolute value of integer
;
; beginning-of-word	Moves dot to the beginning of the word around or
; 			before dot.  Does not move if dot is already at the
; 			beginning of a word.
;
; buffer-to-string	accepts buffer argument, returns entire contents of
; 			that buffer as a string
;
; check-for-abort	checks for keyboard input without blocking if there
; 			is none.  If there is pending input, it reads a
; 			keystroke sequence (using the global keymap).  If
; 			you type one that is bound to illegal-operation,
; 			check-for-abort signals an "abort" error.
;
; confirm		prompts for yes/no answer in minibuffer.
; 			minibuffer, returns non-zero for "yes" answer, zero
; 			for "no" answer.  If fast-confirm is non-zero, acts
; 			on first character typed, otherwise waits for
; 			carriage return.  Repeats until either "y" or "n"
; 			is typed.
;
; current-date		returns a string of DD-MMM-YY
;
; copy-region-to-	equivalent to killing and restoring
; killbuffer		the region without modifying the
;			buffer.
;
; copy-current-buffer	copies the contents of the current buffer into
;			the buffer whose name is given.  The previous
;			contents of the destination buffer are deleted.
; 
; end-of-word		Moves dot to the end of the word around or after
; 			dot.  Does not move if dot is already at the end of
; 			a word.
;
; fill-current-keymap	binds all slots in the current keymap to the given
;			function.  Useful only when initializing a local or
;			subsystem keymap.
;
; for-each-minibuffer-keymap	executes its arguments once for each keymap
; 				that may be used in the minibuffer, with
; 				that map as the local keymap and with the
; 				minibuffer ("  Minibuf") as the current
; 				buffer.  Currently, there are two
; 				minibuffer maps, Minibuf-local-NS-map and
; 				Minibuf-local-map.
;
; is-last-line          returns nonzero if dot lies in the last line of the
;                       buffer (not necessarily at the end of the line).
; 
; is-first-line         returns nonzero if dot lies in the first line of the
;                       buffer (not necessarily at the beginning of the line).
; 
; line-to-bottom-of-window	scrolls the current window so that 
;				the line on which dot lies becomes
;				the last line visible, if possible
;
; make-buffer-unmodified    sets buffer-is-modified to 0.
;
; mark-line		sets dot and mark at beginning and end of line,
; 			respectively
;
; mark-whole-buffer	sets dot and mark at beginning and end of buffer,
; 			respectively
;
; mark-word		sets mark prefix-argument words from dot.  This
; 			will be the end of a word after dot if
; 			prefix-argument is positive, and the beginning of a
; 			word before dot if prefix-argument is negative.
;
; message-for		displays a message for a given number of
; 			deciseconds.  The message will be made visible
; 			immediately.  If the time, given by the first
; 			argument, is zero, the message will remain until
; 			the next command key is typed.  If the time is
; 			nonzero, the message will be displayed only for
; 			that many deciseconds, or until the next key is
; 			typed, and will be removed thereafter.  Note that
; 			the message is actually visible to the user by the
; 			time message-for returns.  This is unlike the
; 			"message" function, whose messages are not actually
; 			made visible until the screen is updated, usually
; 			just before a command key is sought, or by sit-for.
;
; pop-out-of-emacs	write-modified-files, followed by pause-emacs
;
; region-size		Returns the number of characters between dot and
;			mark.
;
; string-contains-re	<string> <re> returns nonzero if the given string
; 			contains a substring that matches the given regular
; 			expression.  This is similar to index, except that
; 			that the second argument is an re rather than a
; 			string, and it does not (as of now) accept a third
; 			"skip" argument.
;
; this-line-is-blank	returns nonzero if the current line around dot
;			contains only whitespace.
; 
; use-scratch-buffer	executes its arguments in a brand-new scratch
; 			buffer, guaranteed to be unique and initially
; 			empty, and deletes the buffer afterward.  Returns
; 			the value of the last argument executed.
; 
; #visit-file-hook	is the default visit-file-hook, which invokes dired
;			on the file if it is a directory.
;
;----------------------------------------------------------------------
; Unix-specific functions - these will eventually be moved to unix.ml
; 
; file-leaf-name	returns the leafname of the given file (the last
; 			component)
; 
; file-directory-name	returns the directory name of the given file (the
;			prefix up to and including the last /).  Note that
;			directory names are always guaranteed to end with / --
;			in particular, variables that are intended to hold
;			directory names are always assumed to end with /, so
;			(concat emacs-library-directory "foo") will always
;			yield a valid file name.
; 
;----------------------------------------------------------------------


(defun (abs  $absarg
    (if (< 0 (setq $absarg (arg 1))) $absarg (- 0 $absarg))
))

; make-buffer-unmodified is now interactive.  June 1, 1989 broderic
(defun (make-buffer-unmodified
    (temp-use-buffer (if (> (nargs) 1) 
			 (arg 1 ": make-buffer-unmodified (buffer) ")
			 (current-buffer-name)
		     )
	(setq buffer-is-modified 0)
    )
))

; next-word moves dot to beginning of next word in the buffer.
; 
(defun (next-word
    (end-of-word)
    (forward-word)    
    (if (! (eobp))
	(beginning-of-word)
    )
))

; previous-word moves dot to beginning of the previous word in the buffer.
; 
(defun (previous-word
    (beginning-of-word)
    (backward-word)    
    (beginning-of-word)
))

(defun (beginning-of-word
    (if (! (looking-at "\\b\\w"))
	(backward-word)
    ) 
))

(defun (end-of-word
    (if (! (looking-at "\\b\\W"))
	(forward-word)
    ) 
))

(defun (mark-word
    (if (> prefix-argument 0)
	(progn
;	    (beginning-of-word)
	    (set-mark)
	    (provide-prefix-argument prefix-argument
		(forward-word))
	    (exchange-dot-and-mark)
	)
	; negative prefix arg
	(progn
;	    (end-of-word)
	    (set-mark)
	    (provide-prefix-argument (- 0 prefix-argument)
		(backward-word))
	    (exchange-dot-and-mark)
	)
    )
))

; LATER: make mark-line, mark-whole-buffer, mark-xxx progn their args inside
; a save-excursion
; 
(defun (mark-line
    (end-of-line)
    (set-mark)
    (beginning-of-line)
    (if (> (nargs) 0)
	(save-excursion (progn-args 1))
    )
))

(defun (is-first-line
    (save-excursion
	(beginning-of-line)
	(bobp) 
    )
))

(defun (is-last-line
    (save-excursion
        (end-of-line)
        (eobp)
    )
))

(defun	    (this-line-is-blank             ; true if only white space
    (save-excursion			    ; on current line
	(beginning-of-line)
	(skip-blanks-forward)
	(eolp)
    )
))

; with-region-full-lines moves dot and mark so that they enclose entire lines,
; narrows the region to enclose the lines, progns the arguments, and
; restores the restriction and the previous dot and mark.
; 
(defun (with-region-full-lines
    (save-excursion
	; make sure that the region begins at the beginning of a line
	; and ends at the end of a line
	(if (< (mark) (dot))
	    (progn
		  (end-of-line)
		  (exchange-dot-and-mark)
		  (beginning-of-line)
	    )
	    (progn
		  (beginning-of-line)
		  (exchange-dot-and-mark)
		  (end-of-line)
	    )
	)

	; LATER:  make this use save-restriction; as it is, this will destroy
	; any buffer restrictions set by the user.  There are some
	; unresolved problems with save-restriction at the moment...
	; 
        (narrow-region)
        (progn-args 1)
        (widen-region)
    )
))

; goto-percent	moves dot past indicated percentage of the buffer.
; 		(goto-percent n) goes to the character closest to the
; 		beginning of the buffer that is reported as n% in the
; 		status line.  The percentage can be specified as either the
; 		prefix argument or as the MLisp argument.  If invoked
; 		interactively with no prefix argument, goto-percent will
; 		prompt for it.
; 
(defun (goto-percent $percent
    (if prefix-argument-provided
	(setq $percent prefix-argument)
	(setq $percent (arg 1 ": goto-percent "))
    )
    (if (= $percent 0)
	(beginning-of-file)
	(goto-character (+ (/ (* (buffer-size) $percent) 100) 2))   
    )
    (novalue)
))

(defun (dot-percent
    (if (buffer-size) (/ (* 100 (dot)) (buffer-size)) 0)
))

(defun (buffer-to-string
    (temp-use-buffer    (if (nargs) 
			    (arg 1 ": buffer-to-string (buffer) ")
			    (current-buffer-name)
			)
	(save-excursion
	    (mark-whole-buffer)
	    (region-to-string)
	)
    )
))

; confirm invokes default-confirm, which asks for confirmation in the
; minibuffer, unless #confirm-hook has been defined (e.g., see menu.ml),
; which it will then call instead.  If returns -1, then default-confirm
; will be called after all.  Otherwise, confirm will return whatever value
; #confirm-hook returned.  #confirm-hook is expected to handle its own
; errors itself -- in particular, it should return 0 if it is aborted.
;
(setq-option-default fast-confirm 0)

(defun (confirm $c $is-y $cf-prompt
    (setq $cf-prompt (arg 1 ": confirm (prompt) "))
    (setq $is-y -1)
    (error-occurred (setq $is-y (#confirm-hook $cf-prompt)))
    (if (= -1 $is-y)
	(setq $is-y (default-confirm $cf-prompt))
    )
    $is-y
))

; make the internal confirmer function use confirm, above
; 
(defun (#internal-confirm-hook
    (confirm (&confirm-prompt))
))

; not all Emacs kernels have set-confirm-hook
(error-occurred (set-confirm-hook "#internal-confirm-hook"))

; default-confirm displays a prompt in the minibuffer and asks for input
; from it.  It requires a terminating carriage return if fast-confirm is
; zero, otherwise it acts on first character typed.
;
(defun (default-confirm	    $dcf-prompt $invalid	$c $is-y
    (setq $dcf-prompt (arg 1 ": default-confirm (prompt) "))
    (while (progn
	       (if $invalid
		   (setq $dcf-prompt (concat $dcf-prompt " (y/n only) ")))
	       (if (error-occurred
		       (setq $c (string-to-char
				    (substr (if fast-confirm
						(get-tty-keys $dcf-prompt)
						(get-tty-string $dcf-prompt))
					1 1)))
		   )
		   (setq $c 'n')
	       )
	       (setq $invalid (! (| (setq $is-y (c= $c 'y')) (c= $c 'n'))))
	   )
    )
    $is-y
))

(setq-default &abort-check-counter 0)

(defun (check-for-abort
    (if (|  (! (bit& (++ &abort-check-counter) 63))
	    (pending-input)
	)
	(save-excursion
	    (if (&  (pending-input)
		    (= (binding-of-key
			    (get-tty-keys ": check-for-abort (^G to abort) "))
			"illegal-operation"
		    )
		)
		(error-message "Aborted. " (if (> (nargs) 0) (arg 1) ""))
	    )
	    (message (if (> (nargs) 0) (arg 1) "Still working..."))
	    (sit-for 0)
	)
    )
))

(defun (get-tty-key $c
    (setq $c "")
    (while (progn
	(setq $c (concat $c (char-to-string (get-tty-character))))
	(pending-input)
    ))
    $c
))

; buffer-name-arg <argnum> <prompt> <default>
; 
; returns as a string the buffer-name given as an argument to its caller.
; When non-interactive, this behaves exactly as the arg function does.
; When invoked interactively, however, it prompts for the buffer name,
; allowing the user to type '?' to see the list of choices, SPACE to
; complete the name, etc.
; 
; Use get-tty-buffer to prompt the user for a buffer name even when the caller
; is invoked non-interactively.
; 
(defun (buffer-name-arg	    $argnum $prompt $default
    (setq $argnum (arg 1))
    (setq $prompt (arg 2))
    (setq $default 
	(if (> (nargs) 2) (arg 3) "")
    )
    (in-callers-environment
	(if (interactive)
	    (get-tty-buffer $prompt $default)
	    (arg $argnum $prompt)
	)
    )
))

; file-name-arg <argnum> <prompt> <default>
; 
; returns as a string the file-name given as an argument to its caller.
; When non-interactive, this behaves exactly as the arg function does.
; When invoked interactively, however, it prompts for the file name,
; allowing the user to type '?' to see the list of choices, SPACE to
; complete the name, etc.
; 
; Use get-tty-file to prompt the user for a file name even when the caller is
; invoked non-interactively.
; 
(defun (file-name-arg	    $argnum $prompt $default
    (setq $argnum (arg 1))
    (setq $prompt (arg 2))
    (setq $default 
	(if (> (nargs) 2) (arg 3) "")
    )
    (in-callers-environment
	(if (interactive)
	    (get-tty-file $prompt $default)
	    (arg $argnum $prompt)
	)
    )
))

;----------------------------------------------------------------------
; kill buffer operations
;----------------------------------------------------------------------

(defun (copy-region-to-killbuffer
    (copy-region-to-buffer "Kill buffer")
    (message "Copied region to Kill buffer")
))

(defun (append-region-to-killbuffer
    (append-region-to-buffer "Kill buffer")
    (message "Appended region to Kill buffer")
))

(defun (replace-region-from-killbuffer
    (narrow-bounds-region
	(beginning-of-file)
	(yank-from-killbuffer)
	(set-mark)
	(end-of-file)
	(erase-region)
	(beginning-of-file)
    )
))
(defun (exchange-region-with-killbuffer
    (narrow-bounds-region
	(beginning-of-file)
	(yank-from-killbuffer)
	(set-mark)
	(end-of-file)
	(delete-to-killbuffer)
	(beginning-of-file)
    )
))

(defun (copy-current-buffer	$ccb-buf
    (setq $ccb-buf (arg 1 ":_copy this buffer to (new buffer): "))
    (save-excursion 
	(mark-whole-buffer)
	(copy-region-to-buffer $ccb-buf)
    )
))
    
(defun (is-function-bound
    (! (error-occurred (function-type (arg 1 ": is-function-bound "))))
))

(defun (line-to-bottom-of-window
    (line-to-top-of-window)
    (provide-prefix-argument (- (window-height) 1) (scroll-one-line-down))
;    (save-excursion
;	(provide-prefix-argument (- (window-height) 1) (previous-line))
;	(line-to-top-of-window)
;    )
))

(defun (pop-out-of-emacs
    (write-modified-files)
    (return-to-shell)
))

(defun (message-for
    (pass-mlisp-args 2 -1 (message))
    (update-mini-window)
    (if (wait-for (arg 1))
	(progn
	(message "")
	    (update-mini-window)
    )
    )
    (novalue)
))

; pop-up-message <string> [<string> ...] displays the given string where the
; user will probably notice it no matter what they are doing.  A
; terminal-specific file, such as NeWS.ml, may define its own version of
; pop-up-message if it has a better way.
; 
(defun (pop-up-message
    (pass-mlisp-args 1 -1 (message))
    (sit-for 0)
    (novalue)
))

; toggle-cursor turns the text cursor on and off.  This default version does
; nothing, but a terminal-specific file, such as NeWS.ml, may define its own
; version.
; 
(defun (toggle-cursor
))

; select-word is a hack to keep non-NeWS sessions happy until selections
; work everywhere.
; 
(defun (select-word
    (mark-word)
))

(defun (mark-whole-buffer
    (end-of-file)
    (set-mark)
    (beginning-of-file)
    (novalue)
))

(defun (current-date	$time-string
    (setq $time-string (current-time))
    (concat (substr $time-string 9 2)  "-"
            (substr $time-string 5 3)  "-"
            (substr $time-string -2 2)
    )
))

(defun (prepend-string-to-buffer	$$s $$b
    (setq $$b (arg 1 ": prepend-string-to-buffer (buffer) "))
    (setq $$s (arg 2 ":_string "))
    (temp-use-buffer $$b
	(beginning-of-file)
	(insert-string $$s)
    )
))

(defun (append-string-to-buffer	$$s $$b
    (setq $$b (arg 1 ": append-string-to-buffer (buffer) "))
    (setq $$s (arg 2 ":_string "))
    (temp-use-buffer $$b
	(end-of-file)
	(insert-string $$s)
    )
))

(defun (string-to-buffer	$$s $$b
    (setq $$b (arg 1 ": string-to-buffer (buffer) "))
    (setq $$s (arg 2 ":_string "))
    (temp-use-buffer $$b
	(erase-buffer)
	(insert-string $$s)
    )
))

; case-string-lower <string> returns a lower-cased copy of the given string.
; 
(defun (case-string-lower   $csl-s
    (setq $csl-s (arg 1 ": case-string-lower "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(insert-string $csl-s)
	(case-region-lower)
	(region-to-string)
    )
))

; case-string-upper <string> returns a upper-cased copy of the given string.
; 
(defun (case-string-upper   $csl-s
    (setq $csl-s (arg 1 ": case-string-upper "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(insert-string $csl-s)
	(case-region-upper)
	(region-to-string)
    )
))

; case-string-invert <string> returns a case-inverted copy of the given
; string.
; 
(defun (case-string-invert   $csl-s
    (setq $csl-s (arg 1 ": case-string-invert "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(insert-string $csl-s)
	(case-region-invert)
	(region-to-string)
    )
))

; case-string-capitalize <string> returns a capitalized copy of the given
; string.
; 
(defun (case-string-capitalize   $csl-s
    (setq $csl-s (arg 1 ": case-string-capitalize "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(insert-string $csl-s)
	(case-region-capitalize)
	(region-to-string)
    )
))


; s= <string-1> <string-2> returns true if the two given strings match each,
; other regardless of case.  This is not affected by the setting of
; case-fold-search.
; 
(defun (s=	$s1  $s2
    (setq $s1 (arg 1 ": s= "))
    (setq $s2 (arg 2 ":_s2: "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(insert-string $s1)
	(beginning-of-file)
	(setq case-fold-search 1)
	(looking-at (concat (quote $s2) "$"))
    )
))


; save-excursion-nicely saves the current buffer and window, executes its
; arguments, and returns to that buffer/window.
; 
(defun (save-excursion-nicely	$sen-dot $rv
    (setq $sen-dot (dot))
;    (switch-to-frame (current-frame)
	(goto-window (current-window)
	    (setq $rv (progn-args 1))
	)
;    )
    (pop-to-buffer $sen-dot)
    (goto-character $sen-dot)
    $rv
))


; quote-mlisp-string returns a version of the given string that is suitable
; for enclosure inside double quotes to form an MLisp string constant.  All
; backslashes and double quotes within original string are quoted by
; backslashes.  The returned string does *not* have double quotes at either
; end.
; 
(defun (quote-mlisp-string  $qms-string
    (setq $qms-string (arg 1 ": quote-mlisp-string "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(insert-string $qms-string)
	(beginning-of-file)
	(error-occurred (replace-string "\\" "\\\\"))
	(error-occurred (replace-string "\"" "\\\""))
;	(error-occurred (replace-string "\n" "\\n\\\n"))
	(error-occurred (replace-string "\n" "\\n"))
	(error-occurred (replace-string "\t" "\\t"))
	(beginning-of-file)
	(set-mark)
	(end-of-file)
	(region-to-string)
    )
))

;======================================================================
;; file operations
;----------------------------------------------------------------------

(defun (#visit-file-hook
    (funcall @visit-file-hook)
))
(set-visit-file-hook "#visit-file-hook")
(setq-default @visit-file-hook "#default-visit-file-hook")

; #default-visit-file-hook invokes dired if the file is a directory, rather
; than visiting the directory itself, which is probably not very interesting.
; If the hook "succeeds" by returning 0, visit-file will not read in the real
; contents of the file.  If the buffer is empty when the hook is called, then
; it is the first time the file was read (or it was empty to begin with).
;
(defun (#default-visit-file-hook
    (if (|  (string-contains-re (current-file-name) "[*? \t[]")
	    (file-is-directory (current-file-name))
	)
	(progn
	    (dired (current-file-name) (current-buffer-name))
	    0
	)
	-1
    )
))

;----------------------------------------------------------------------
; resource management
;----------------------------------------------------------------------

; The resource facility provides a way to store named blocks of text, called
; resources, in a buffer so that they will be saved and restored with the
; buffer, but will be invisible to the applications that process the file.
; This is done by encapsulating the resources in a language comment as
; dictated by the buffer's major mode.
; 
; The resource facility is similar to the database facility.  Note that the
; fetch-database-entry replaces the contents of the current buffer with the
; entry, but fetch-resource inserts the resource without deleting anything.
; Similarly, put-database-entry stores the entire buffer in the database
; entry, but put-resource stores only the current region.
;----------------------------------------------------------------------

;----------------------------------------------------------------------
; low-level embedded resource functions
;----------------------------------------------------------------------

; @resource-page-marker is set at the beginning of the resource page the first
; time a resource is sought or created.  Like all markers, this marker is
; automatically set to 1 when the buffer is emptied or a new file or node is
; read into it.
; 
(declare-buffer-specific @resource-page-marker)

; #to-embedded-resource-page goes to the resource page associated with the
; current buffer, assuming that the buffer has been widened to enclose it.  If
; the resource page is not found, it will be created if the "create" argument
; is nonzero; if the argument is zero, an error will be raised.
; 
; The resource storage page is that portion of the buffer just before the last
; ^L character to the end of the file.  The resource page is encapsulated in a
; language comment.
; 
(defun (#to-embedded-resource-page
    (if (> @resource-page-marker (buffer-size))
	    (error-message "No resource page in " (current-buffer-name))
	(> @resource-page-marker 1)
	    (goto-character @resource-page-marker)
	(progn
	    (end-of-file)
	    (if (error-occurred (save-search (search-reverse "\^LEmacs")))
		(if (arg 1)
		    (progn
			(insert-string
			    "\n" comment-begin "\^LEmacs\n" comment-end
			)
			(previous-line)
			(previous-line)
		    )
		    (error-message "No resource page in "
			(current-buffer-name)
		    )
		)
	    )
	    (beginning-of-line)
	    (setq @resource-page-marker (dot))
	)
    )
))

(defun (#mark-embedded-resource	$mer-resname    $mer-create
    (setq $mer-resname (arg 1 ": #mark-embedded-resource "))
    (setq $mer-create (arg 2 ":_create (1/0): "))
    (if (error-occurred
	    (#to-embedded-resource-page 0)
	    (re-search-forward (concat (quote $mer-resname) "Begin$"))
	    (next-line)
	    (beginning-of-line)
	    (set-mark)
	    (save-search
		(re-search-forward (concat (quote $mer-resname) "End$"))
	    )
	    (previous-line)
	    (end-of-line)
	    (exchange-dot-and-mark)
	)
	(if $mer-create
	    (progn
		; Here we assume that the resource buffer has the same major
		; mode as the data buffer.  (Of course this is true if they
		; are identical.)
		; 
		(#to-embedded-resource-page 1)
		(next-line)
		(beginning-of-line)
		(insert-string "\n" prefix-string $mer-resname "Begin\n"
			       "\n" prefix-string $mer-resname "End\n"
		)
		(previous-line)
		(previous-line)
		(beginning-of-line)
		(set-mark)
	    )
	    (error-message "Can't find resource " $mer-resname " in "
		(current-buffer-name)
	    )
	)
    )
))

; #with-raw-resource progns its body args in a buffer containing the body of
; the resource named by the first argument.  The resource may not have had the
; comment prefix stripped from it.  If the second argument is nonzero, the
; resource will be created if it does not exist already, and the arguments may
; change it.  Changes made to embedded resources are saved when the file
; itself is saved.  If the second argument is zero and the resource does not
; exist, the progn arguments are not executed, and with-raw-resource returns
; null string.
;
(defun (#with-raw-resource	$wr-resname $wr-create
    (setq $wr-resname (arg 1))
    (setq $wr-create (arg 2))
    (save-restriction
	(widen-region)
	(save-excursion
	    (if (error-occurred
		    (#mark-embedded-resource $wr-resname $wr-create))
		""
		(narrow-bounds-region
		    (progn-args 3)
		)
	    )
	)
    )
))

;----------------------------------------------------------------------
; Generic resource management
;----------------------------------------------------------------------

; This mechanism is subject to change, though the following will probably
; still work as they do now:
;   resource-to-string
;   string-to-resource
;   fetch-resource
;   put-resource


; resource-to-string <resource> returns as a string the body of the given
; resource for the current buffer.
; 
(defun (resource-to-string	$code-mode	$comment-mode
    (setq $code-mode major-code-mode)
    (setq $comment-mode major-comment-mode)
    (#with-raw-resource (arg 1 ": resource-to-string ") 0 ; do not create it
	(copy-region-to-buffer "*resource*")
	(temp-use-buffer "*resource*"
	    (funcall $code-mode)	; switch to correct major mode
	    (funcall $comment-mode)	; switch to correct major mode
	    (mark-whole-buffer)
	    (if &use-prefix-string
		(strip-prefix-from-region)
	    )
	    (region-to-string)
	)
    )
))

; string-to-resource <resource> <string> places the given string into the
; given resource in the current buffer.
; 
(defun (string-to-resource  $str-string $str-resource $str-buf
    (setq $str-resource (arg 1 ": string-to-resource (resource) "))
    (setq $str-string (arg 2 ":_string "))
    (setq $str-buf (current-buffer-name))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(insert-string $str-string)
	(put-resource $str-resource $str-buf)
    )
))

; resource-to-buffer <buffer> <resource> replaces the contents of the
; given resource with the resource for the current buffer.  Afterward, the
; buffer will contain only the resource; its previous contents are lost.
; 
(defun (resource-to-buffer	$smode	$rbuf
    (setq $smode major-code-mode)
    (setq $rbuf (arg 1 ": resource-to-buffer (buffer) "))
    (#with-raw-resource (arg 2 ":_resource: ") 0 ; do not create it
	(copy-region-to-buffer $rbuf)
	(temp-use-buffer $rbuf $dmode
	    (setq $dmode major-code-mode)
	    (funcall $smode)	; switch to correct major mode
	    (mark-whole-buffer)
	    (if &use-prefix-string
		(strip-prefix-from-region)
	    )
	    (funcall $dmode)
	)
    )
))

; buffer-to-resource <resource> <buffer> stores the contents of the given
; buffer into the given resource in the current buffer.  Afterward, the
; resource contains only the buffer body; its previous contents are lost.
; 
(defun (buffer-to-resource  $str-buffer $str-resource $str-buf
    (setq $str-resource (arg 1 ": buffer-to-resource (resource) "))
    (setq $str-buffer (arg 2 ":_buffer "))
    (setq $str-buf (current-buffer-name))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(yank-buffer $str-buffer)
	(put-resource $str-resource $str-buf)
    )
))

; fetch-resource <resource> <buffer> inserts the body of the given resource of
; the given buffer into the current buffer at dot.  If the buffer argument is
; null, uses the current buffer.  Returns a null string if the resource does
; not exist.
; 
(defun (fetch-resource	$fr-buf $fr-rname
    (setq $fr-rname (arg 1 ": fetch-resource (resource) "))
    (setq $fr-buf (arg 2 ":_of buffer "))
    (if (= "" $fr-buf) (setq $fr-buf (current-buffer-name)))
    (insert-string
	(temp-use-buffer $fr-buf
	    (resource-to-string $fr-rname)
	)
    )
))

; put-resource <resource> <buffer> copies the contents of the current region
; to the given resource of the given buffer.
; 
(defun (put-resource	$fr-buf $fr-rname
    (if (!= (current-buffer-name) "*resource*")
	(copy-region-to-buffer "*resource*")
    )
    (setq $fr-rname (arg 1 ": put-resource (resource) "))
    (setq $fr-buf (arg 2 ":_of buffer "))
    (if (= "" $fr-buf) (setq $fr-buf (current-buffer-name)))
    (temp-use-buffer $fr-buf
	(#with-raw-resource $fr-rname 1	    ; create it
	    (erase-region)
	    (set-mark)
	    (yank-buffer "*resource*")
	    (funcall major-code-mode)
	    (if &use-prefix-string
		(add-prefix-to-region)
	    )
	)
    )
))

; execute-resource <resource-name> evaluates the contents of the given
; resource in the current buffer as an MLisp expression.  It returns the value
; returned by that expression.
; 
(defun (execute-resource
    (execute-mlisp-string (resource-to-string (arg 1 ": execute-resource ")))
))

(temp-use-buffer "*resource*"
    (setq needs-checkpointing 0)
)

;----------------------------------------------------------------------
; Generic resource editor
;----------------------------------------------------------------------

; edit-resource <resource> offers the body of the given resource of
; the current buffer for editing.
; 
; When invoked non-interactively, edit-resource narrows the bounds to enclose
; the body of the resource and progns its arguments.  Whatever the args leave
; in the buffer will replace the contents of the resource.  The args had
; better not widen the virtual buffer bounds, or other parts of the buffer
; will become the contents of the resource!
; 
(defun (edit-resource   $er-rname	$er-buf
    (setq $er-rname (arg 1 ": edit-resource (resource name) "))
    ;    (setq $er-buf (arg 2 ":_of buffer: "))
    ;    (if (= $er-buf "")
	     (setq $er-buf (current-buffer-name))
    ;    )
    
    (if (<= (nargs) 1)
	(#start-editor-window "*resedit*"
	    (setq @editor-save-action	"#update-resource")
	    (setq @editor-class-name	"resource")
	    (setq @editor-object-name	$er-rname)
	    (setq @editor-object-description (concat
		"Resource " $er-rname " of " @editor-client-buffer
	    ))
	    (setq @editor-description (concat
	      "You are editing the body of the resource "
	      "%$@editor-object-name of the buffer "
	      "%$@editor-client-buffer .\n"
	      "You got here by invoking the function edit-resource.\n"
	      "When you exit the edit via %w" @editor-exit-action
	      " , the resource body will be replaced by the string\n"
	      "that you leave in the buffer.\n"
	    ))
	    (setq needs-checkpointing 0)
	    (erase-buffer)
	    (fetch-resource @editor-object-name @editor-client-buffer)
	    (beginning-of-file)
	    (make-buffer-unmodified)
	)
	; else not interactive
	(#with-raw-resource $er-rname	1	;do create it
	    (mark-whole-buffer)
	    (strip-prefix-from-region)
	    (if (error-occurred (save-excursion (progn-args 2)))
		(progn
		    (mark-whole-buffer)
		    (add-prefix-to-region)
		    (error-message (last-error-message))
		)
		(put-resource $er-rname $er-buf)
	    )
	)
    )
    (novalue)
))

; #update-resource is installed as the @editor-save-action in edit-resource.
; It sets the resource named by @editor-object-name, in the buffer named by
; @editor-client-buffer, to the string contained in the buffer *resedit*.
; 
(defun (#update-resource
    (mark-whole-buffer)
    (put-resource @editor-object-name @editor-client-buffer)
    (message "Updating resource " @editor-object-name 
	    " of buffer " @editor-client-buffer)
    (make-buffer-unmodified)
))

; end-of-data moves dot to the end of the data page in the current buffer.
; This leaves dot just before the resource page marker, if there is one.
; If the buffer has no resource page, this moves to the end of the buffer.
; 
(defun (end-of-data
    (if (error-occurred (#to-embedded-resource-page))
	(end-of-file)
    )
))

(synonym-function "beginning-of-file" "beginning-of-data")

; mark-data sets dot at the beginning, mark at the end of the data portion of
; the buffer.  This region comprises the "data page" of the buffer; it is
; followed by the "resource page".
; 
(defun (mark-data
    (end-of-data)
    (set-mark)
    (beginning-of-file)
))

; narrow-bounds-data narrows the bounds to enclose the data segment of the
; current buffer.  Use this when editing a buffer that has resources
; stored in it if you don't want to see the resources.  This is a very good
; idea, as it prevents the resources from being affected by global
; replacements and other operations that affect text that you can't see.
; 
(defun (narrow-bounds-data
    (if (! (error-occurred (#to-embedded-resource-page)))
	(progn
	    (set-mark)
	    (beginning-of-file)
	    (narrow-bounds-region)
	)
    )
))


;----------------------------------------------------------------------
; embedded MLisp resource
;----------------------------------------------------------------------

; MLisp code may be embedded in a buffer as a resource 
; (see *note Text resources::).  The MLisp typically defines functions and
; variables that are needed by other resources.
; 
(defun (execute-embedded-mlisp	$mode
    (execute-mlisp-string (resource-to-string "MLisp"))
))
(defun (edit-embedded-mlisp
    (edit-resource "MLisp")
    (elec-mlisp-mode)
))

;======================================================================
;; string functions
;----------------------------------------------------------------------

; string-contains-re <string> <re> returns nonzero if the given string
; contains a substring that matches the given regular expression.
; 
(defun (string-contains-re  $scr-s  $scr-re
    (setq $scr-s  (arg 1 ": string-contains-re (string) "))
    (setq $scr-re  (arg 2 ":_regular expression: "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(insert-string $scr-s)
	(beginning-of-file)
	(! (error-occurred (save-search (re-search-forward $scr-re))))
    )
))

; line-contains-re <regexp> returns nonzero if the current line contains
; a string that matches the given regular expression.
; 
(defun (line-contains-re
    (narrow-bounds-line
	(beginning-of-file)
	(! (error-occurred (save-search (re-search-forward (arg 1)))))
    )
))

(defun (skip-blanks-forward
    (span-string-forward " \t")
))
(defun (skip-blanks-backward
    (span-string-reverse " \t")
))

; delete-blank-lines deletes all lines around dot that are empty or contain
; only whitespace, leaving a single newline in place of all the surrounding
; whitespace.  Dot is left after this newline.  If dot is not next to
; whitespace, delete-blank-lines does nothing.  This has the effect of joining
; the two nearest groups of nonblank lines into one contiguous block.
;
(defun (delete-blank-lines
    (push-mark)
    (span-string-forward " \t\n\^L")
    (beginning-of-line)
    (set-mark)
    (span-string-reverse " \t\n\^L")
    (if (region-size)
	(progn
	    (erase-region)
	    (newline)
	)
    )
    (pop-mark)
))



; use-scratch-buffer executes its arguments in a brand-new scratch buffer,
; guaranteed to be unique and initially empty, and deletes the buffer
; afterward.
; 
(defun (use-scratch-buffer  $usb-rv
    (temp-use-buffer (#scratch-buffer-name "scratch")
	(erase-buffer)
	(setq $usb-rv (progn-args 1))
	(delete-buffer (current-buffer-name))
	$usb-rv
    )
))

; buffer-to-temp-file copies the given buffer to a temp file with an
; arbitrarily chosen name and returns the name of that file.  If the virtual
; buffer bounds have been narrowed, only the region between the virtual bounds
; is copied to the file.  If the file had already existed, it is overwritten.
; This is useful for constructing shell commands that do things to buffer
; contents.
; 
(defun (buffer-to-temp-file    $tmpfile
    (temp-use-buffer (arg 1 ": buffer-to-temp-file ")
	(save-excursion
	    (mark-whole-buffer)
	    (copy-region-to-file
		(setq $tmpfile (#scratch-file-name (current-buffer-name))))
	    $tmpfile
	)
    )
))

; current-buffer-to-temp-file copies the current buffer to a temp file with an
; arbitrarily chosen name and returns the name of that file.  If the virtual
; buffer bounds have been narrowed, only the region between the virtual bounds
; is copied to the file.  If the file had already existed, it is overwritten.
; This is useful for constructing shell commands that do things to buffer
; contents.
; 
(defun (current-buffer-to-temp-file
    (buffer-to-temp-file (current-buffer-name))
))

; Delete the current line, preserving the mark's location.
(defun (kill-current-line
    $kcl-track

    ; Force track-eol-on-^N-^P to 0 so that next-line stays in column 1.
    ; Note that doing an extra beginning-of-line after the next-line isn't
    ; good enough; it fails if we're on the last line of the buffer and that
    ; line doesn't end with a newline.
    (setq $kcl-track track-eol-on-^N-^P)
    (setq track-eol-on-^N-^P 0)
    (push-mark)
    (beginning-of-line)
    (set-mark)
    (next-line)
    (delete-to-killbuffer)
    (pop-mark)
    (setq track-eol-on-^N-^P $kcl-track)
))

(defun (delete-current-line
    $kcl-track

    ; Force track-eol-on-^N-^P to 0 so that next-line stays in column 1.
    ; Note that doing an extra beginning-of-line after the next-line isn't
    ; good enough; it fails if we're on the last line of the buffer and that
    ; line doesn't end with a newline.
    (setq $kcl-track track-eol-on-^N-^P)
    (setq track-eol-on-^N-^P 0)
    (push-mark)
    (beginning-of-line)
    (set-mark)
    (next-line)
    (erase-region)
    (pop-mark)
    (setq track-eol-on-^N-^P $kcl-track)
))

(defun (region-size
    (save-restriction 
	(narrow-region)
	(buffer-size)
    )
))
(defun (revert-to-default   $var
    (setq $var (if (interactive) (get-tty-variable ": revert-to-default ")
				 (arg 1)))
    (set $var (get-default $var))
))

;----------------------------------------------------------------------
; keymap-related
;----------------------------------------------------------------------
(defun (current-local-keymap (use-local-map)))
(defun (current-global-keymap (use-global-map)))
(defun (remove-local-map (use-local-map "nothing")))

(defun (fill-current-keymap	$i  $fck-func
    (setq $fck-func (arg 1))
    (setq $i 129)
    (while (>= (-- $i) 0)
	(local-bind-to-key $fck-func $i)
    )
))

; with-local-map <keymapname> temporarily makes the keymap given by the first
; argument be the local keymap and progns its remaining arguments.  The keymap
; will be created if it doesn't exist.  Note that with-local-map evaluates its
; first argument more than once, so it is best that it be a string constant or
; a variable.
; 
(defun (with-local-map
    (if (! (is-function-bound (arg 1)))
	(define-keymap (arg 1))
    )
    (use-local-map (arg 1)
	(progn-args 2)
    )
))

; with-global-map <keymapname> temporarily makes the keymap given by the first
; argument be the global keymap and progns its remaining arguments.  The keymap
; will be created if it doesn't exist.  Note that with-global-map evaluates its
; first argument more than once, so it is best that it be a string constant or
; a variable.
; 
(defun (with-global-map
    (if (! (is-function-bound (arg 1)))
	(define-keymap (arg 1))
    )
    (use-global-map (arg 1)
	(progn-args 2)
    )
))

;----------------------------------------------------------------------
; narrow-bounds-region narrows the virtual buffer bounds to the region
; between dot and mark.  If given arguments, it executes them progn-style
; with the buffer narrowed, and widens the buffer afterward.
;
(defun (narrow-bounds-region
    (if (> (nargs) 0)
	(save-restriction 
	    (narrow-region)
	    (progn-args 1)
	)
	(narrow-region)
    )
))

; narrow-bounds-line narrows the virtual buffer bounds to the current
; line.  If given arguments, it executes them progn-style
; with the buffer narrowed, and widens the buffer afterward.
;
(defun (narrow-bounds-line
    (save-excursion
	(beginning-of-line)
	(set-mark)
	(end-of-line)
	(if (> (nargs) 0)
	    (save-restriction 
		(narrow-region)
		(progn-args 1)
	    )
	    (narrow-region)
	)
    )
))


; make given marker visible in the current window.  Evaluates arg twice.
; 
(defun (goto-marker
    (switch-to-buffer (arg 1))
    (goto-character (arg 1))
))

;----------------------------------------------------------------------
; multiple frame management
;----------------------------------------------------------------------

; #window-popup-hook is invoked by the Emacs internals when a new window is
; created by things like visit-file, pop-to-buffer, and next-command-error.
; It is given a nonzero prefix argument if it is supposed to choose a new
; window, possibly in a different frame, or a zero prefix argument if it is
; supposed to use the current window in the current frame.  It can of course
; ignore this suggestion entirely.  If the hook succeeds by returning zero,
; the window that it leaves as the current window will be used to display the
; buffer.  If the hook fails, or if there is no hook installed, a window will
; be chosen in the current frame (this is the way Emacs has always behaved).
; Note that if pop-up-windows is zero, this hook simply returns 1, which
; causes a window to be chosen from the current frame.
;
; The prefix argument given to the hook is interpreted as follows:
; 
; bit 1	    FALSE   this window is already looking at the buffer
;	    TRUE    no window in any frame is looking at the buffer
;
; 
; bit 0	    FALSE   We should try not to use a new frame.
;	    TRUE    We should try to use a new frame if possible.
;
; 0	already visible; don't create new frame (use window in this frame)
; 1	already visible; create new frame anyway
; 2	not visible; don't create new frame (use window in this frame)
; 3	not visible; create new frame

(defun (#window-popup-hook	$pfxarg
    (setq $pfxarg prefix-argument)
    (if (& pop-up-frames (= prefix-argument 3))
	    (progn
		(error-occurred (create-pop-up-frame))
		(set-buffer-frame)	; set size, label, icon image, etc.
		0			; use this window
	    )
	(| (! pop-up-frames) (bit& prefix-argument 2))
				; buffer not already visible
		1		; use a new window in this frame
	; else
				; buffer is already visible
	    (progn
		(open-frame)
		(show-frame)
		0		; use this window
	    )
    )
))

(declare-buffer-specific @key-update-hook)
(setq-default @key-update-hook "nothing")

; #key-update-hook is invoked each time the display is updated just before
; reading a command.  Thus, if several command keys are typed quickly in
; succession, the key-update hook will not be called for each one, because the
; display update is deferred until the last command has been processed.  The
; hook is given a nonzero prefix argument if this is the first key read after
; the terminal has become current, so the hook can signal an input focus
; change, for example.  If the hook succeeds by returning an extension
; language value of zero, the screen will not be updated, on the assumption
; that the hook has already updated it.
; 
(defun (#key-update-hook
    (if prefix-argument	 ; if this is first key since this frame became current
	(if (> (number-of-frames) 1)
	    (progn
		(open-frame)
		(show-frame)
		(if mouse-track-frame
		    (mouse-to-frame)
		)
		(if focus-track-frame
		    (frame-grab-input-focus)
		)
		(if auto-frame-to-top
		    (frame-to-top)
		)
	    )
	)
    )
    (funcall @key-update-hook)
    1
))

(set-window-popup-hook "#window-popup-hook")
(set-key-update-hook "#key-update-hook")

;======================================================================
; Special key handling
;----------------------------------------------------------------------
;
; Terminal customization files (e.g., vt100.ml) may call define-key to assign
; names to special keys on the keyboard and perhaps give them default
; bindings.  Even if the keys are not bound, the intermediate keymaps are
; created so that bind-to-key will work with the special keys.  
; See sun.ml for a full example.
; 
; list-special-keys displays a list of all special keys.
; 
;----------------------------------------------------------------------

; %special-key-buffer names a buffer in which #define-special-keys and
; define-key will build the list of special key names.  mouse.ml sets a local
; binding of this to "*mouse-keys*" so its special mouse keys will be placed
; in that buffer.
; 
(setq-default %special-key-buffer "*special-keys*")


; define-key    label-variable raw-string  keytop-legend binding standard-key
;
; define-key defines keytop labels for special keys (e.g.  function keys) so
; that where-is-bound will display that label rather than the raw keystroke
; sequence, so a key will be shown as "R13" rather than "ESC-[-2-2-0-z".
; It also binds the key to "nothing" if it isn't already bound, so that the
; sequence will be recognized as a single key by things like bind-to-key and
; get-tty-keys.  When invoked interactively, define-key prompts for the label
; variable, asks the user to press the key, and asks for the keytop label and
; a function to bind.
;
; When invoked in a terminal customization file, define-key should be executed
; in the body of a #define-special-keys (cf).  label-variable is the name of
; one of the special-key "label" variables that is used to identify a special
; key, e.g.  #keypad-0.  The label variable is an MLisp variable that will be
; automatically declared global (i.e., it need not exist already), and its
; value will be the raw keystroke string sent by the key, as given by the
; second argument.  The label variable may later be given as an argument to
; bind-to-key.  If the raw keystroke sequence (arg 2) is null, define-key does
; nothing.
; 
; The optional third argument gives the string that will be displayed for the
; key by where-is-bound et al; it is usually the legend that appears on the
; top of the key itself.
; 
; The optional fourth argument names a function that will be bound to
; the key sequence if it has no global binding already.
; 
; The optional fifth argument may give the name of a label variable for one of
; the standard special keys, which will be made equivalent to the special key.
;
(defun (define-key  $label  $raw    $last-expand
    (setq $label (arg 1 ": define-key (key label) "))
    (setq $raw (if (interactive)
		   (get-tty-keys ":_raw key: ")
		   (arg 2)))

    ; set the key label and remember it in the special key list
    (set-default $label $raw)
    (temp-use-buffer %special-key-buffer
	(end-of-file)
	(insert-string $label "\n")
    )

    ; define the keytop legend abbrev
    (setq $last-expand expand-keypad-abbrevs)
    (setq expand-keypad-abbrevs 0)
    ; define the keytop label as an abbrev for the raw key sequence
    (use-abbrev-table "keytop"
	(define-local-abbrev
	    (keys-to-string $raw)
	    (arg  3 ":_keytop label: ")
	)
	; LATER:  This is a stopgap to allow string-to-keys to work.  It
	; sets up a backward mapping from key labels to raw strings.
	(define-local-abbrev
	    (arg  3 ":_keytop label: ")
	    (keys-to-string $raw)
	)
    )

    (setq expand-keypad-abbrevs $last-expand)

    ; make the default binding, if given.  If it is already bound, leave that
    ; binding alone.
    ; 
    (if 1 ; (= (global-binding-of-key $raw) "nothing")
	(if (| (! (| (interactive) (> (nargs) 3)))
		(error-occurred 
		    (bind-to-key
			(if (interactive)
			    (get-tty-command ":_binding (^G for none) ")
			    (arg 4)
			)
			$raw
		    )
		)
	    )
	    ; create intermediate keymaps so get-key will work
	    (bind-to-key "nothing" $raw)
	)
    )
    ; map this key to the standard key, if any
    (if (> (nargs) 4)
	(set (arg 5 ":_standard-key ") $raw)
    )
))

; #define-special-keys is used by terminal customization packages, such as
; sun.ml.  It defines some standard keys with default bindings, clears the
; special key list, and progns its arguments, which are usually
; calls to define-key.  See sun.ml for an example.
;
(defun (#define-special-keys
    (temp-use-buffer %special-key-buffer
	(erase-buffer)
    )
    (progn-args 1)
    (#keypad-standard-bindings)
))

; string-to-keys <key-name> returns the raw keystroke sequence that is sent
; by the key whose keytop name is given by key-name.
; This relationship is defined by the terminal setup library (e.g., vt100.ml)
; via #define-special-keys.
; NOTE: This implementation is a stopgap; it is too slow for real life, and
; should be wired for speed.
; 
(defun (string-to-keys	$s
    (setq $s (arg 1 ": string-to-keys "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	; Try inserting the expansion of the string.  If it has no abbrev,
	; this will be the null string; then insert the string itself.
	(use-abbrev-table "keytop"
	    (insert-string (abbrev-expansion $s))
	)
	(if (! (buffer-size))
	    (insert-string $s)
	)
	(save-search
	    (beginning-of-file)
	    (error-occurred (replace-string "ESC" "^["))
	    (error-occurred (replace-string "RETURN" "^M"))
	    (error-occurred (replace-string "SPACE" " "))
	    (error-occurred (replace-string "NEWLINE" "^J"))
	    (while (! (error-occurred (re-search-forward "\\^[^-]")))
		(region-around-match 0)
		(exchange-dot-and-mark)
		(delete-next-character) ; remove ^
		(insert-character (^ 0x40 (following-char)))
		(erase-region)
	    )
	    (beginning-of-file)
	    (set-mark)
	    (error-occurred (re-replace-string "\\(.\\)-" "\\1"))
	    (end-of-file)
	    (region-to-string)
	)
    )
))

(synonym-function "setq-default" "map-standard-key")
 
(declare-global
    ; keypad keys
    #keypad-0 #keypad-1 #keypad-2 #keypad-3 #keypad-4 #keypad-5 #keypad-6
    #keypad-7 #keypad-8 #keypad-9 #keypad-minus #keypad-comma #keypad-period
    #keypad-enter

    ; odd keys
    #key-up #key-down #key-right #key-left #key-find #key-insert #key-remove
    #key-select #key-prev #key-next #key-home #key-delete #key-help

    ; function keys
    #key-f0 #key-f1 #key-f2 #key-f3 #key-f4 #key-f5 #key-f6 #key-f7 #key-f8
    #key-f9 #key-f10 #key-f11 #key-f12 #key-f13 #key-f14 #key-f15 #key-f16
    #key-f17 #key-f18 #key-f19 #key-f20
)

; #std-key is used internally by #keypad-standard-bindings.  It binds the
; function named by its third argument to the key sequence given by its first
; argument if that sequence is not yet bound already.
; 
; NOTE:  this doesn't define the default keytop legend yet.
;
(defun (#std-key
    (if (& (> (nargs) 2) (!= (arg 1) "") (!= (arg 1) "0")
	   (= (global-binding-of-key (arg 1)) "nothing")
	)
	(bind-to-key (arg 3) (arg 1)))
))

; #keypad-standard-bindings is used internally by #define-special-keys,
; which calls it after it has progned its own arguments to define the
; keys for the particular terminal.  It defines keytop labels (NYI) and
; default bindings for the standard special keys if the terminal-specific
; package did not already define its own for them.
; 
(defun (#keypad-standard-bindings
    (#std-key #key-up		"up-arrow"	    "previous-line")
    (#std-key #key-down		"down-arrow"	    "next-line")
    (#std-key #key-right	"right-arrow"	    "forward-character")
    (#std-key #key-left		"left-arrow"	    "backward-character")
    (#std-key #key-home		"Home"		    "beginning-of-window")

    (#std-key #keypad-0		"keypad 0"	    "beginning-of-line")
    (#std-key #keypad-1		"keypad 1"	    "backward-word")
    (#std-key #keypad-2		"keypad 2"	    "next-line")
    (#std-key #keypad-3		"keypad 3"	    "forward-word")
    (#std-key #keypad-4		"keypad 4"	    "backward-character")
    (#std-key #keypad-5		"keypad 5"	    "argument-prefix")
    (#std-key #keypad-6		"keypad 6"	    "forward-character")
    (#std-key #keypad-7		"keypad 7"	    "previous-page")
    (#std-key #keypad-8		"keypad 8"	    "previous-line")
    (#std-key #keypad-9		"keypad 9"	    "next-page")
    (#std-key #keypad-comma	"keypad comma"	    "next-page")
    (#std-key #keypad-period	"keypad period"	    "end-of-line")
    (#std-key #keypad-minus	"keypad minus")
    (#std-key #keypad-enter	"keypad enter")

    (#std-key #key-f0		"function key 0")
    (#std-key #key-f1		"function key 1")
    (#std-key #key-f2		"function key 2")
    (#std-key #key-f3		"function key 3")
    (#std-key #key-f4		"function key 4")
))


; The help key gets help on whatever subsystem is active.  If the subsystem
; has not installed its own special help action, the top-level (session) help
; action will be invoked.  The meta-help key always invokes the top-level help
; action, even if the active subsystem has installed one of its own.


(defun (set-help-key
    (setq-default #help-key
	(if (interactive) 
	    (get-tty-keys ": set-help-key ")
	    (arg 1)
	)
    )
    (setq-default #meta-help-key	(concat 
					    (char-to-string meta-prefix-char)
					    #help-key))
    (bind-to-key "point-help"		#help-key)
    (bind-to-key "help"			#meta-help-key)
))

(set-help-key	"\^_")			; default help key

; arrange that internal functions that want to display a buffer should do so
; in a typeout window.
; 
(set-help-typeout-hook "#help-typeout-hook")


;----------------------------------------------------------------------
; Display lists of special keys
;----------------------------------------------------------------------
; *special-keys* is built by define-key; it contains the defined special
; keys' raw keystroke sequences, one per line.
; bugs: Assumes that no special key sequence includes a RETURN.
;	
(defun (list-special-keys
    (#list-keys "*special-keys*" (interactive))
))

(defun (edit-special-keys
    (#start-editor-window "*help*"
	(erase-buffer)
	(list-special-keys)
	(beginning-of-file)
    )
))

; #list-keys <buffer-name> <interactive> is invoked by list-special-keys,
; list-mouse-keys, or anything else that wants to display a list of special
; keys.  If <interactive> is true, displays the list in a typeout window;
; otherwise, inserts the list into the current buffer at dot.
; 
; LATER: Make a special key list editor, edit-special-keys (subset of
; edit-key-bindings). <buffer-name> names a buffer in which the names of
; special keys were collected by #define-special-keys when the key
; definitions were loaded.
; 
(defun (#list-keys $src-buf $lk-curbuf  $binding
    (setq $lk-curbuf (current-buffer-name)) ; so we can get local bindings
    (setq $src-buf (arg 1))
    (#insert-or-typeout (arg 2) "*help*"
	(#key-binding-editor)
	(widen-region)
	(erase-buffer)
	(yank-buffer $src-buf)
	(for-each-line-in-buffer
	    (progn
		(end-of-line)
		(erase-region)
		(setq %word (execute-mlisp-string %word))
		(insert-string (keys-to-string %word))
		(slide-to-column 33)
		(setq $binding
		    (temp-use-buffer $lk-curbuf (binding-of-key %word)))
		(if (!= $binding "nothing")
		    (insert-string $binding)
		)
	    )
	)
    )
))


; possible candidates for additional supported special keys.  Format is
; terminfo short name, termcap name, terminfo long name, description.
;
;kf0     k0  key-f0		  Sent by function key f0
;kf1     k1  key-f1		  Sent by function key f1
;kf2     k2  key-f2		  Sent by function key f2
;kf3     k3  key-f3		  Sent by function key f3
;kf4     k4  key-f4		  Sent by function key f4
;kf5     k5  key-f5		  Sent by function key f5
;kf6     k6  key-f6		  Sent by function key f6
;kf7     k7  key-f7		  Sent by function key f7
;kf8     k8  key-f8		  Sent by function key f8
;kf9     k9  key-f9		  Sent by function key f9
;kf10    k   key-f10		  Sent by function key f10
;
;lf0     l0  lab-f0		  Labels on function key f0 if not f0
;lf1     l1  lab-f1		  Labels on function key f1 if not f1
;lf2     l2  lab-f2		  Labels on function key f2 if not f2
;lf3     l3  lab-f3		  Labels on function key f3 if not f3
;lf4     l4  lab-f4		  Labels on function key f4 if not f4
;lf5     l5  lab-f5		  Labels on function key f5 if not f5
;lf6     l6  lab-f6		  Labels on function key f6 if not f6
;lf7     l7  lab-f7		  Labels on function key f7 if not f7
;lf8     l8  lab-f8		  Labels on function key f8 if not f8
;lf9     l9  lab-f9		  Labels on function key f9 if not f9
;lf10    la  lab-f10		  Labels on function key f10 if not f10
;
;ka1     K1  key-a1		  Upper left of keypad
;ka3     K3  key-a3		  Upper right of keypad
;kb2     K2  key-b2		  Center of keypad
;kc1     K4  key-c1		  Lower left of keypad
;kc3     K5  key-c3		  Lower right of keypad
;
;kll     kH  key-ll		  Sent by home-down key
;khome   kh  key-home		  Sent by home key
;kcub1   kl  key-left		  Sent by terminal left arrow key
;kcud1   kd  key-down		  Sent by terminal down arrow key
;kcuf1   kr  key-right		  Sent by terminal right arrow key
;kcuu1   ku  key-up		  Sent by terminal up arrow key
;
;knp     kN  key-npage		  Sent by next-page key
;kpp     kP  key-ppage		  Sent by previous-page key
;kind    kF  key-sf		  Sent by scroll-forward/down key
;kri     kR  key-sr		  Sent by scroll-backward/up key
;
;ktbc    ka  key-catab		  Sent by clear-all-tabs key
;kctab   kt  key-ctab		  Sent by clear-tab key
;khts    kT  key-stab		  Sent by set-tab key
;
;kbs     kb  key-backspace	  Sent by backspace key
;kdch1   kD  key-dc		  Sent by delete character key
;kdl1    kL  key-dl		  Sent by delete line key
;kclr    kC  key-clear		  Sent by clear screen or erase key
;kel     kE  key-eol		  Sent by clear-to-end-of-line key
;ked     kS  key-eos		  Sent by clear-to-end-of-screen key
;
;kich1   kI  key-ic		  Sent by ins char/enter ins mode key
;kil1    kA  key-il		  Sent by insert line
;krmir   kM  key-eic		  Sent by rmir or smir in insert mode
;
;rmkx    ke  keypad-local	  Out of "keypad transmit" mode
;smkx    ks  keypad-xmit	  Put terminal in "keypad transmit" mode
;
;pfkey   pk  pkey-key		  Prog funct key #1 to type string #2
;pfloc   pl  pkey-local		  Prog funct key #1 to execute string #2
;pfx     px  pkey-xmit		  Prog funct key #1 to xmit string #2
;

(defun (set-screen-columns
    (set-frame-client-size (arg 1 ": set-screen-columns ") 0)
))
(defun (set-screen-lines
    (set-frame-client-size 0 (arg 1 ": set-screen-lines "))
))

;======================================================================
; Dynamic subsystem command input
;----------------------------------------------------------------------

; A transient (or dynamic) subsystem is one that is active only for a short
; time.  For example, typeout windows are dynamic subsystems, as is the help
; subsystem (see help.ml).  They typically read one (or a few) commands, and go
; away.  A transient subsystem may have an associated window, but it need not.
; A transient subsystem is made active by invoking #keymap-dispatch-on-input or
; #dispatch-on-input, which read and interprets one or more subsystem commands
; immediately.  Contrast this to static subsystems, such as info and dired,
; which have an associated buffer which is given the subsystem keymap as the
; local map:  subsystem commands must be typed within that buffer.
; 

; #dispatch-on-input <prompt> <window>
; 
; Reads an input character and executes the function associated with the
; character typed.  The first two arguments give the prompt to display in
; the minibuffer and the window in which the cursor should rest while
; waiting for input.  The remaining arguments are character/action pairs.
; In each such pair of arguments, a string containing the set of characters
; to match is given first (odd numbered arguments), followed by the
; associated action as the next (even-numbered argument).  This executes
; the action associated with each string argument that contains the input
; character, in the order that they appear in its argument list.  Actions
; whose string is null are executed when they are encountered.  The key
; typed will be bound to the string variable %subsys-char when the action
; is executed.
; 
; BUG: This doesn't handle mouse input properly yet.
;	Some provision should be made to pass prefix arg to the action.
; 	This might be done now by having, say, ^U dispatch to something that
; 	does return-prefix-argument.
; 
(defun (#dispatch-on-input $dic-prompt $dic-window %subsys-char
    $i $cs

    (setq $dic-prompt (arg 1))
    (setq $dic-window (arg 2))
    (setq %subsys-char (#subsys-get-response $dic-prompt $dic-window))
    (setq $cs %subsys-char)
    (setq $i 3)
    (while (< $i (nargs))
	(if (| (string-contains-re (arg $i) $cs) (= (arg $i) ""))
	    (arg (+ $i 1))  ; execute the action
	)
	(+= $i 2)	    ; to first of next pair
    )
))

; #keymap-dispatch-on-input reads a subsystem command and executes it.
; The given keymap is used to find the action associated with the key
; typed.  The args are:
; 
; keymap name
; prompt    if non-null (LATER: if null, inherit prompt from outer subsystem)
; window    in which to leave cursor while waiting for input
; multiple  nonzero if commands should be processed repeatedly until one of
;	    them invokes #subsys-end.  If multiple is zero, then only one
; 	    command will be processed unless it invokes #subsys-again, in
; 	    which case another will be processed, and so on.
; 
; BUG: Some provision should be made to pass prefix args to the command.
;	Dynamic subsystems may not use the meta character as command characters
; 	for themselves, since #keymap-dispatch-on-input always pushes it back.
; 	This is so that the mouse will work, which is a crock because it
; 	assumes that the mouse-prefix-string begins with the
; 	meta-prefix-char.
; 
(defun (#keymap-dispatch-on-input	$subsys-outer-prompt
    (if (is-bound $subsys-prompt)
	(setq $subsys-outer-prompt $subsys-prompt)
    )
    (progn 
	%subsys-char 	%subsys-continue
	$subsys-prompt $subsys-window $subsys-keymap $subsys-func
	$subsys-default-continue

	(setq $subsys-keymap		(arg 1))
	(setq $subsys-prompt		(arg 2))
	(setq $subsys-window		(arg 3))
	(setq $subsys-default-continue	(arg 4))

	; If the subsystem has no special interpretation of the meta
	; character (ESC), then arrange that meta commands be re-read as
	; input to Emacs.
	(use-local-map	$subsys-keymap		$cs
	    (setq $cs (char-to-string meta-prefix-char))
;	    (if (= "nothing" (local-binding-of-key $cs))
		(local-bind-to-key	"#push-back-meta-command"	
					(char-to-string meta-prefix-char))
;	    )
	)

	; uncomment these lines to have subsystems inherit the outer prompt
	; if theirs is blank.  This probably won't work right yet...
;	(if (= $subsys-prompt "")
;	    (setq $subsys-prompt $subsys-outer-prompt)
;	)

	(setq %subsys-continue 1)
	(while %subsys-continue
	    (setq %subsys-continue $subsys-default-continue)
	    (use-local-map	$subsys-keymap
		(setq %subsys-char
		    (#subsys-get-response $subsys-prompt $subsys-window))
		(setq $subsys-func (local-binding-of-key %subsys-char))
	    )
	    (if (= $subsys-func "nothing")
		(#subsys-default)
		(pass-prefix-argument
		    (execute-mlisp-string
			(concat "(call-interactively (" $subsys-func "))" )
		    )
		)
	    )
	)
    )
))


; #subsys-get-response returns as a string the next keystrokes typed, using
; the current local keymap.
; first arg is prompt, second is window to leave dot in while waiting.
; Window 0 is the minibuffer.
;
(defun (#subsys-get-response	$c
    (if (arg 2)
	(save-excursion
	    (message (arg 1)) (sit-for 0)
	    (goto-window (arg 2))
	    (setq $c	(char-to-string (get-tty-character)))
	)
	; if window is zero, leave dot in the minibuffer while waiting.
	(setq $c	(get-tty-keys (arg 1)))
    )
    $c
))

;----------------------------------------------------------------------
; Commands bound to keys in subsystem keymaps.  These will be called
; interactively, as if they had been bound to a key when the key was typed.

; #subsys-end terminates the currently active dynamic subsystem.  It may be
; bound to keys that are to terminate the subsystem and are not to be
; re-read as input to Emacs.
; 
(defun (#subsys-end
    (if (is-bound %subsys-continue)
	(setq %subsys-continue 0)
    )
))

; #subsys-again may be invoked from an action function dispatched by
; #keymap-dispatch-on-input.  It causes #keymap-dispatch-on-input to read
; another character and process it, even if it was directed to process only one
; command.  It is intended to be used by subsystem commands that didn't
; "finish" the job, such as commands that display help text.
; 
(defun (#subsys-again
    (if (is-bound %subsys-continue)
	(setq %subsys-continue 1)
    )
))

    
; #subsys-default is bound to all "ordinary" keys that are not
; subsystem commands or special commands that are passed back to Emacs
; (such as META- commands).  It terminates the typeout window and causes
; the last key struck to be re-read as input to Emacs.  This assumes that
; the key was not a multi-character sequence.  It would be better to have a
; last-keys-struck that returns the last command sequence entered.
; 
(defun (#subsys-default
    (push-back-string %subsys-char)
    (#subsys-end)
))

; #push-back-meta-command is intended to be bound to ESC (or whatever the
; meta-prefix-character is).  This allows the mouse to be used while a
; transient subsystem is reading a command, assuming that the
; mouse-prefix-string begins with the character given by meta-prefix-char.
; This is a crock; the transient subsystem input mechanism could stand to
; be reworked.
; 
(defun (#push-back-meta-command	    $mfunc
    (push-back-character meta-prefix-char)
    (setq $mfunc (global-binding-of-key (get-tty-keys "")))
    (execute-mlisp-string (concat "(call-interactively (" $mfunc "))" ))
))

;======================================================================
; Common subsystem and mode support
;----------------------------------------------------------------------

; The following are set by the editor subsystems to describe themselves.
; See typeout.ml for details.
; 
(setq-default @editor-description
    "You can't change this object by editing its description here."
)
(setq-default @editor-exit-action	"default-editor-exit")
(setq-default @editor-abort-action	"default-editor-abort")
(setq-default @editor-save-action	"nothing")
(setq-default @editor-fetch-action	"nothing")
(setq-default @editor-browse-action	"nothing")
(setq-default @editor-exit-description	"update & exit")
(setq-default @editor-save-description	"update & stay")
(setq-default @editor-class-name	"non-editable object")
(setq-default @editor-object-name	"non-editable object")
(setq-default @editor-object-description "")
(setq-default @subsys-start-program	"(nothing)")

(setq-default @editor-client-buffer	"main")
(setq-default @editor-client-window-layout "")
(setq-default @editor-saved-keymap	"nothing")
(setq-default @editor-delete-buffer-on-exit 0)
(setq-default @editor-is-text-editor	1)

(declare-buffer-specific
    @editor-description
    @editor-exit-description
    @editor-save-description
    @editor-exit-action
    @editor-abort-action
    @editor-save-action
    @editor-fetch-action
    @editor-browse-action
    @editor-class-name
    @editor-object-name
    @editor-object-description
    @subsys-start-program

    @editor-client-buffer
    @editor-client-frame
    @editor-client-window-layout
    @editor-saved-keymap
    @editor-saved-mode-line
    @editor-delete-buffer-on-exit
    @editor-is-text-editor
)

; restart-subsystem re-execute the start-program of the current buffer's
; subsystem, which was previously set when the subsystem was started.  This
; typically rebuilds a listing in the buffer, or ensures that the process has
; been started.
; 
(defun (restart-subsystem
    (execute-mlisp-string @subsys-start-program)
))

(declare-global
    default-major-mode
)
(declare-buffer-specific
;    remembered-major-mode
    major-mode

    application-subsystem
    editor-subsystem
    active-subsystem
    @buffer-deletion-hook
)

(setq-default @buffer-deletion-hook	"nothing")

(defun (#buffer-creation-hook
    (funcall editor-subsystem)
))
(defun (#buffer-deletion-hook
    (#delete-recent-buffer-name (current-buffer-name))
    (funcall @buffer-deletion-hook)
))

(set-buffer-creation-hook "#buffer-creation-hook")
(set-buffer-deletion-hook "#buffer-deletion-hook")
;(auto-subsystem "emacs-editor" "*")


;----------------------------------------------------------------------
; subsystems
;----------------------------------------------------------------------

(setq-default editor-subsystem		"emacs-editor")
(setq-default application-subsystem	"nothing")
(setq-default active-subsystem		"nothing")


; Each buffer has an active subsystem.  A subsystem may be made active in a
; buffer by executing its subsystem entry function within that buffer.
; Thereafter, the buffer behaves according to the rules defined by that
; subsystem; typically, keys typed in that buffer are interpreted as
; special subsystem commands.  Associated with each buffer are two special
; subsystems, the "editor subsystem" and the "application subsystem".  The
; editor subsystem is the default for all buffers -- a new buffer will have
; the editor subsystem as its active subsystem unless a different one is
; made active.  When some other subsystem is made active in a buffer (by
; executing its entry function), that subsystem becomes the buffer's
; application subsystem.
; 
; The toggle-application-subsystem function switches between the buffer's
; application subsystem and its editor subsystem.  This has the effect of
; suspending and resuming the application subsystem so that you may edit
; the buffer's text normally, etc.  If a buffer has an application subsystem
; that has been suspended, its name will appear in the mode-string with the
; suffix "(off)".  If you see this, you know that the buffer will respond
; to normal editor commands, but that it may be placed back into the
; application subsystem via toggle-application-subsystem.
; 
; All subsystem entry functions invoke #enter-subsystem to clean up after
; the previously active subsystem and to install the new one.  The
; subsystem invokes it with three arguments:  the subsytem name (which is
; the same as the name of its entry function), the action that "turns on"
; the subsystem, and the action that "turns off" the subsystem.  The
; subsystem must pass its own prefix argument to #enter-subsystem, which
; turns the subsystem on if it is given a nonzero prefix
; argument, turns it off if given a zero prefix argument, or toggles it if
; given no prefix argument.  Thus, a typical subsystem entry function looks
; like this:
; 
;    (defun (skeleton-subsystem
;	(#enter-subsystem	"skeleton-subsystem"
;	    (progn
;		; turn it on
;	    )
;	    (progn
;		; turn it off
;	    )
;	)
;    ))
; 
; When an application subsystem is turned off, the buffer reverts to the
; editor subsystem.
; 
; When an application subsystem (i.e., any subsystem that is not the editor
; subsystem) is made active, its name appears is the buffer's mode-string
; (shown in the modeline).  When the application subsystem is turned off, its
; name appears in the mode-string with the suffix "(off)" to indicate that
; there is a potentially active application subsystem that has been
; temporarily supsended.  Thus, if you see "dired-mode(off)" you know that you
; can enter dired mode via toggle-application-subsystem.
; 
(defun (#enter-subsystem	$target-subsys	$target-state $interactive
    (setq $target-subsys (arg 1))
    (in-callers-environment
	(setq $target-state
	    (if (setq $interactive (interactive))
		(if prefix-argument-provided
		    prefix-argument
		    (!= active-subsystem $target-subsys)
		)
		(| (< (nargs) 1)
		   (arg 1)
		)
	    )
	)
    )
    (if $target-state
	; turn it on
	(progn 
	    ; install the given one as the new active subsystem
	    ; If it is not the editor subsystem, make it be the
	    ; buffer''s application subsystem as well.
	    (if (&  (!= editor-subsystem $target-subsys)
		    (!= active-subsystem $target-subsys)
		)
		; not installing editor subsystem
		(progn
		    (if (is-bound %editor-subsystem)
			(setq editor-subsystem $target-subsys)
			(progn
			    (setq mode-string $target-subsys)
			    (setq application-subsystem $target-subsys)
			)
		    )
		    ; turn off the already-active subsystem
		    ; This will cause #enter-subsystem to be called
		    ; recursively, but it will take the other
		    ; (else) clause of this if statement.
		    (funcall active-subsystem 0)
		)
	    )
	    (if (!= active-subsystem $target-subsys)
		(progn
		    (setq @editor-saved-keymap (current-local-keymap))
		    (setq @editor-saved-mode-line mode-line-format)
		    (setq active-subsystem $target-subsys)
		)
	    )
	    ; if the new subsystem has its own initialization, do it
	    (if (> (nargs) 1)
		(arg 2)
	    )
	)
	; turn it off if it's active, unless it's the default
	(if (&	(= active-subsystem $target-subsys)
		(!= editor-subsystem $target-subsys)
	    )
	    (progn
		(use-local-map @editor-saved-keymap)
		(setq mode-line-format @editor-saved-mode-line)
		(if (> (nargs) 2)
		    (arg 3)
		)
		; this will call #enter-subsystem recursively but
		; it will take the other (then) clause of the if
		(funcall editor-subsystem 1)
		(if (! (is-bound %editor-subsystem))
		    (setq mode-string (concat $target-subsys "(off)"))
		)
	    )
	)
    )
))

; menu-subsystem offers the active subsystem's menu
; of operations
; 
(defun (menu-subsystem	    $mm
    (setq $mm (concat "menu-" active-subsystem))
    (if (is-function-bound $mm)
	(funcall $mm)
	(funcall &menu-top-level)
    )
))

; edit-subsystem-options offers the active subsystem's control panel
; 
(defun (edit-subsystem-options	    $mm
    (setq $mm (concat "edit-" active-subsystem "-options"))
    (if (is-function-bound $mm)
	(funcall $mm)
	(funcall "edit-session-options")
    )
))

; edit-session-options offers controls affecting the session.
; 
(defun (edit-session-options
    (edit-options
	"files-should-end-with-newline"
	"confirm-exit"
	"status-message-mask"
	"default-major-mode"
	"checkpoint"
	"backup"
	"expert-user"
    )
))

; switch current buffer between its application subsystem and its editor
; subsystem
; 
(defun (toggle-application-subsystem
    (funcall application-subsystem
	(!= application-subsystem active-subsystem)
    )
))

;----------------------------------------------------------------------
; editor subsystem
;----------------------------------------------------------------------

; An editor subsystem is treated slightly differently than an application
; subsystem.  Editor subsystem entry functions must bind %editor-subsystem so
; that #enter-subsystem will know that it is an editor subsystem and deserves
; special treatment.  The entry function may set &editor-typein-mode and
; &editor-command-mode to the names of functions that place it in typein
; (insert) and command mode.
; 
(declare-buffer-specific 
    &editor-typein-mode
    &editor-command-mode
    &editor-typein-keymap 
    &editor-command-keymap
)
(setq-default &editor-typein-mode	"nothing")
(setq-default &editor-command-mode	"nothing")
(setq-default &editor-typein-keymap	"nothing")
(setq-default &editor-command-keymap	"nothing")

;----------------------------------------------------------------------
; editor subsystem keybindings
;----------------------------------------------------------------------

; This section allows major modes to make keybindings for the editor
; subsystem without having to worry which editor subsystem is active.
; For example, text-mode could make bindings that will work in either
; vi-editor or emacs-editor.
; 
; Each buffer that is using a given editor subsystem initially uses that
; editor's "global" editor keymaps.  If a major mode wants to make special
; bindings in either keymap for the buffer, the buffer is given new copies
; of the keymaps into which the bindings are made.
; 
; with-editor-typein-keymap and with-editor-command-keymap execute their
; arguments in the appropriate keymap.  If the buffer doesn't already have
; a local typein or command keymap, creates one for it.
;

; If there is an editor-typein keymap, create a local map and copy the
; editor-typein bindings to it.  If there is no editor-typein keymap, just
; progn the args (which will create a local map if they do
; local-bind-to-key).
; 
(defun (with-editor-typein-keymap	    $gem $eem	$smk
    (if (= &editor-typein-keymap "nothing")
	(progn-args 1)
	(progn
	    ; force local map to be created and copy editor typein bindings
	    ; to it
	    (use-local-map
		 (define-keymap
		      (concat "@" (current-buffer-name) "-typein-keymap")))
	    (copy-keymap &editor-typein-keymap (current-local-keymap))
	    (setq  &editor-typein-keymap (current-local-keymap))
	    (progn-args 1)
	)
    )
))

(defun (with-editor-command-keymap
    (if (= &editor-command-keymap "nothing")
	(progn-args 1)
	(progn
	    ; force local map to be created and copy editor command
	    ; bindings into it
	    (use-local-map
		 (define-keymap
		      (concat "@" (current-buffer-name) "-command-keymap")))
	    (copy-keymap &editor-command-keymap (current-local-keymap))
	    (setq &editor-command-keymap (current-local-keymap))
	    (progn-args 1)
	)
    )
))


; Any major mode that wants to bind functions to keys in the meta keymap
; must do so inside of a with-meta-keymap.
; with-meta-keymap creates a local copy of the META keymap for the
; current buffer, and executes its args with it as the local map.
; The global meta keymap will be temporarily set up as the global
; keymap so that local-rebinds will work.
; 
; NOTE: This is not really the right way to address the problem of
; subsystems' prefix keys conflicting with each other.
; Major modes aren't supposed to make their own bindings, anyway.
; 
(defun (with-meta-keymap    $lmm    $gmm
    (setq $lmm (define-keymap (concat "@" (current-buffer-name)
				  "-meta-keymap")))
    (setq $gmm (global-binding-of-key meta-prefix-char))
    (local-bind-to-key $lmm (char-to-string meta-prefix-char))

    (if (= (function-type $gmm) "keymap")
	(use-global-map $gmm    ; so rebinds work
	    (use-local-map $lmm
		(progn-args 1)
	    )
	)
	(use-global-map "ESC-prefix"
	    (use-local-map $lmm
		(progn-args 1)
	    )
	)
    )
))

;----------------------------------------------------------------------
; Emacs, the default editor subsystem
;----------------------------------------------------------------------

; emacs arranges that all subsequently created buffers get emacs as their
; editor subsystem, and places the current buffer in emacs editor mode.
; This is useful if you have set up vi as the default editor subsystem
; but later change your mind.
;
(defun (emacs
    (setq-default editor-subsystem "emacs-editor")
    (emacs-editor)
))

; emacs-editor places the current buffer in emacs editor mode.  It is
; installed as the default editor subsystem.  This editor is "modeless" --
; it makes no distinction between command and typein mode.  It can be
; thought of as having command and typein modes if we consider them to be
; simultaneously active, and that they are distinguished by binding the
; "typein" commands (self-insert, digit, etc.)  and "command" commands
; (beginning-of-line, etc.)  to disjoint sets of keys.  Thus, it uses the
; same keymap for both "typein" and "command".
; 
; Note that emacs-editor binds %editor-subsystem so that #enter-subsystem
; will realize that it is an editor subsystem, and thus will handle it
; specially.
; 
(defun (emacs-editor	%editor-subsystem
    (#enter-subsystem	"emacs-editor"
	(progn
	    ; emacs uses the same keymap for insert and command modes
	    ; since it really does not distinguish between them.
	    (setq &editor-typein-keymap "nothing")
	    (setq &editor-command-keymap "nothing")
	    (funcall default-major-mode)
	    ; avoid having the default auto-fill action
	    (set-auto-fill-hook "novalue")
	)
    )
))


; make-buffer-typein sets up the current buffer so that the user can insert
; text into it just by typing it.
; 
(defun (make-buffer-typein
    (funcall &editor-typein-mode)
))


;----------------------------------------------------------------------
; major modes
;----------------------------------------------------------------------

(setq-default major-mode	    "nothing")
(setq-default default-major-mode    "normal-mode")
;(setq-default remembered-major-mode "normal-mode")

(defun (#enter-major-mode   $target-mode $target-state $interactive
    (setq $target-mode (arg 1))
    (in-callers-environment
	(setq $target-state
	    (if (setq $interactive (interactive))
		(if prefix-argument-provided
		    prefix-argument
		    (!= major-mode $target-mode)
		)
		(| (< (nargs) 1)
		   (arg 1)
		)
	    )
	)
    )
    (if $target-state	    ; defaults to 1 if none given
	; turn it on if it isn't already active
	(if (!= major-mode $target-mode)
	    (progn 
		; install the given one as the new active major mode. If it
		; is not the default major mode, and we're not being mixed
		; into another major mode (that is, we're not being called
		; from within some other major modes's entry function),
		; make it be the buffer's remembered major mode as well,
		; and turn off the already-active major mode.
		; 
		(if (&  (!= default-major-mode $target-mode)
			(! (is-bound %mixing-major-mode))
		    )
		    (progn
			(length (setq mode-string $target-mode))
;			(length (setq remembered-major-mode $target-mode))

			; turn off the already-active major mode.  This
			; will cause #enter-major-mode to be called
			; recursively, but it will take the other (else)
			; clause of this if statement.

			(provide-prefix-argument 0
			    (funcall major-mode)
			)
		    )
		)
		; if the new major mode has its own initialization, do it
		(if (> (nargs) 1)
		    ; we bind %mixing-major-mode in case the argument
		    ; invokes some other major mode, causing us to be
		    ; called recursively, so that we won't turn off the
		    ; existing mode then.
		    (progn %mixing-major-mode
			(arg 2)
		    )
		)
		(length (setq major-mode $target-mode))

		; The hook should be executed here so the major mode
		; functions won't have to worry about it, but this
		; takes too long to do very often
; 		(if (error-occurred (funcall
; 					(concat "#" $target-mode "-hook")))
; 		(novalue))
	    )
	)
	; turn it off if it's active, unless it's the default
	(if (&  (= major-mode $target-mode)
		(!= default-major-mode $target-mode)
	    )
	    (if (> (nargs) 2)
		(arg 3)
	    )
	)
    )
    (if $interactive
	(progn
	    (message "Turning " (if $target-state "on " "off ")
		     $target-mode ".")
	    (novalue)
	)
	$target-state
    )
))

; switch-context switches toggles the application subsystem if invoked in a
; buffer that has an application subsytem.  Otherwise, it switches to the
; appropriate context (code, comment, etc.) as defined by the current major
; mode.
(defun (switch-context
    (if (!= application-subsystem "nothing")
	(toggle-application-subsystem)
	(examine-context)
    )
))

(defun (menu-major-mode	    $mm
    (setq $mm (concat "menu-" major-code-mode))
    (if (is-function-bound $mm)
	(funcall $mm)
	(funcall "menu-normal-mode")
    )
))
(synonym-function &menu-top-level "menu-normal-mode")

(defun (edit-major-mode-options	    $mm
    (setq $mm (concat "edit-" major-code-mode "-options"))
    (if (is-function-bound $mm)
	(funcall $mm)
	(message major-code-mode " has no special options")
    )
))

; The menu-point-hook is set up for a pointing devices, such as a mouse
; (see mouse.ml).  By defining this function here we avoid loading menu.ml
; when mouse.ml installs its dot-to-mouse function as the menu-point-hook
; at startup time.
; 
(defun (set-menu-point-hook
    (setq &menu-point-hook (arg 1 ": set-menu-point-hook "))))

;======================================================================
; context specific major modes
;----------------------------------------------------------------------

; The editor may be made to behave differently depending on in what context
; dot lies.  This may be done in one of two ways:
; 
; - mode-specific functions check the context themselves, and modify their
;   actions accordingly.  This works well if the nature of the mode is such
;   that only a few operations depend on the context.  It also the advantage of
;   doing the context-sensing only when necessary, which is helpful when the
;   context sensing is expensive.
; 
; - Emacs automatically checks the context whenever a command key is read.
;   This ensures that it is always in the correct mode, which may even be
;   displayed in the modeline.  It can impair performance unacceptably if the
;   context-sensing operation is expensive.
; 
; Most major modes use a mixture of these techniques.  The basic context
; facility provides two basic operations that support both of these schemes:
; context-sensing and context-adjustment.  Context sensing only identifies the
; current context; it does not change the buffer's major mode.  Context
; adjustment not only identifies the context but also switches the buffer to
; the appropriate major mode.
; 
;   sense-context	returns the name of the current context
;   adjust-context	switches the buffer to the proper mode for the context
; 
; Thus, a major mode can arrange that a each of a set of operations should
; adjust the context when they are executed, by having them call dot-in-code or
; sense-comment-context.  A user may also arrange, by setting auto-context to
; 1, that the context be adjusted automatically before each command is read.
; In some major modes, the context-sensing operation may be so expensive as to
; make auto-context introduce a substantial delay between commands.
; 
; Each context has an associated major mode which sets up the current buffer in
; that context.  A context is specified by giving the name of the major-mode
; entry function that defines it.  Each context mode is a full-fledged
; major-mode.  Although they may be invoked directly by the user if desired, it
; is much easier to invoke examine-context (ESC-^T by default), which invokes
; the proper major mode for the current context.
; 
; Because many simple major modes need only one or two contexts, a common
; sensor function is provided that decides between one of two major modes.  A
; major mode need only define two major modes, one for code context and one for
; comment context, and set the variables major-comment-mode and major-code-mode
; to the names of the functions.  The context selection will be handled
; automatically by the default sensor function, sense-comment-context, which
; returns the name of whichever of those functions is appropriate.  If a major
; mode wants to use more than two contexts, it must define its own context
; sensor function and place its name in @context-sensor.  This sensor function
; should return the name of whichever context-specific major mode is
; appropriate for the context.  By failing to set @context-sensor, a major mode
; arranges by default that it get the common sense-comment-context function.
; 


;----------------------------------------------------------------------
; context sensing
;----------------------------------------------------------------------

(declare-buffer-specific
    major-comment-mode
    major-code-mode
    @last-context
    @context-sensor
)
(setq-default major-comment-mode "text-mode")
(setq-default major-code-mode	 (get-default "major-mode"))
(setq-default @last-context "")

; @context-sensor is set to the name of the function that is supposed to
; return the name of the current context''s specific major mode.
; sense-comment-context is such a function:  it returns the name of the
; major mode''s comment-specific mode if dot lies within a comment, and the
; name of the major mode''s code-specific mode if not.  Many simple major
; modes that need only one or two contexts can use this to switch between
; them.  Modes that have more contexts must define their own sensor
; function and place its name in @context-sensor.  Whatever function that
; sensor returns will be invoked, so that they may make context-specific
; major mode customizations to the buffer.

(setq-default @context-sensor "sense-comment-context")
; 
(defun (sense-comment-context
    (if (sense-dot-in-comment)
	major-comment-mode
	major-code-mode
    )
))

;----------------------------------------------------------------------
; context sensing and adjustment
;----------------------------------------------------------------------

; These functions adjust the current context, and indicate in which
; context dot now lies.


; dot-in-code invokes the proper major mode for the current context, and
; returns 1 if dot is now in the code context, i.e., not in a comment.
; 
(defun (dot-in-code ;$context
;    (funcall
;	(setq $context (funcall @context-sensor)))
;    (= $context major-code-mode)
    (= major-code-mode (examine-context))
))

; dot-in-comment invokes the proper major mode for the current context, and
; returns 1 if dot now lies inside a comment.
; 
(defun (dot-in-comment ;$context
;    (funcall 
;	(setq $context	(funcall @context-sensor)))
;    (= $context major-comment-mode)
    (= major-comment-mode (examine-context))
))

;----------------------------------------------------------------------
; context adjustment
;----------------------------------------------------------------------

; examine-context invokes the context-specific major mode selected by the
; buffer's @context-sensor function.  It may be called either directly by the
; user via a command key (ESC-^T by default), by some mode-specific operation
; (such as fill-paragraph), or automatically before each command key is read
; by the command-read-hook.
; 
; If a major mode wants to use more than two contexts, it must define its
; own context sensor function and place its name in @context-sensor.  This
; sensor function should return the name of whichever context-specific
; major mode is appropriate for the context.
; 
(defun (examine-context   $crh-ldic
    (if (& (!= (current-buffer-name) (mini-buffer))
	   (!= @last-context
	       (setq $crh-ldic (funcall @context-sensor))))
	(progn
	    (setq @last-context $crh-ldic)
	    (provide-prefix-argument 1
		(funcall $crh-ldic)
	    )
	)
    )
    ; if the user has turned off auto-context sensing, arrange that we won''t
    ; automatically be called again NOTE:  This clobbers the command-read-hook
    ; and key-timeout-hook if anything else was using them in this buffer.
    ; A future release will allow for multiple actions.
    ;
;    (#install-context-sense-hooks)
    $crh-ldic
))
(defun (#examine-context-and-display
    (length (examine-context))	; length prevents core leak by freeing string
    (sit-for 0)
    1			; we return nonzero so partial keystrokes will echo
))

;----------------------------------------------------------------------
; auto-context
;----------------------------------------------------------------------

; This uses the command-read and key-timeout hooks to set automatically the
; proper major mode according to whether dot is in a comment, etc.
; 
; auto-context		if nonzero, Emacs automatically checks before
; 			reading a command from the keyboard to see whether
; 			dot is in a comment, and places the buffer in the
; 			proper major mode.  It does this by >invoking either
; 			the buffer's major mode setup function (given by
; 			the variable "major-mode") or the buffer's comment
; 			mode (given by "major-comment-mode").  A major mode
; 			is expected to set up these hooks (by setting the
; 			variables) when the buffer is placed in that major
; 			mode.

(setq-option-default auto-context 0)

; (defun (#install-context-sense-hooks
;     (setq @command-read-hook  (if (= auto-context 1)
; 				"examine-context"
; 				"nothing")
;     )
;     (setq @key-timeout-hook   (if (= auto-context 2)
; 				"#examine-context-and-display"
; 				"nothing")
;     )
; ))

(defun (#error-hook
;    (if stack-trace-on-error
	(error-occurred (in-callers-environment (full-stack-trace)))
;    )
    (pass-prefix-argument (funcall @error-hook))
))

(defun (#command-read-hook
;    (restore-command-context)	; see below
    (if (= auto-context 1)
	(examine-context)
    )
    (pass-prefix-argument (funcall @command-read-hook))
))

(defun (#key-timeout-hook
    (if (!= (current-buffer-name) (mini-buffer))
	(#push-recent-buffer (current-buffer-name) 1)
    )
    (if update-frames-on-timeout (update-other-frames))
    (if (&  set-frame-label-on-timeout
	    (<= (number-of-windows) 2)
	    (! (buffer-is-scratch (current-buffer-name)))
	    @editor-is-text-editor
	    (!= (current-buffer-name) (mini-buffer))
	)
	(set-buffer-frame)
    )
    (if (= auto-context 2)
	(#examine-context-and-display)
    )
    (pass-prefix-argument (funcall @key-timeout-hook))
))

(set-error-hook "#error-hook")
(set-command-read-hook "#command-read-hook")
(set-key-timeout-hook "#key-timeout-hook")

(setq-default @error-hook "#default-error-hook")

(defun (#default-error-hook
    1	    ; return nonzero so internal error action will be taken
))



; ORDER IS IMPORTANT HERE:  we declare global bindings for the hook names, set
; them to the values we want new buffers to get as defaults, and then declare
; them buffer-specific so the global bindings become the default.
; 
; (declare-global
;     @command-read-hook
;     @key-timeout-hook
; )
;(#install-context-sense-hooks)
(setq-default @command-read-hook "nothing")
(setq-default @key-timeout-hook "nothing")

(declare-buffer-specific
    @command-read-hook
    @key-timeout-hook
    @error-hook
    auto-context
)



;======================================================================
; normal-mode	default major mode for Emacs
;----------------------------------------------------------------------
; This is the default major mode which defines the standard behavior
; against which all other major modes are compared.  normal-mode has no
; local keymap, so all the default global bindings done in bindings.c and
; Globalpro.ml will be in effect.

(defun (normal-mode
    ; turn it on
    (#enter-major-mode "normal-mode"
	(progn
	    (setq mode-string	    "Normal")
	    (auto-fill-mode	    0)
	    (use-abbrev-table	    "normal-mode")
	    (use-global-map	    "@normal-mode-keymap")
	    (use-local-map "")		; remove local map

	    (setq left-margin		    1)
	    (setq-default &use-prefix-string    0)
; These are commented out here because they require packages to be loaded,
; which we want to avoid at startup.
;	    (set-prefix-string		    "")
;	    (set-paragraph-delimiters)
	)
    )
))

; The following are used by paragraphs.ml, where they are declared
; buffer-specific.  We set them here so that normal-mode buffers will get
; meaningful default values for them.
; 
(setq-option-default &paragraph-delimiters "^\n")
;(setq-option-default paragraph-begin-re "")
;(setq-option-default &paragraph-delimiters-seed "^\n")
(setq-option-default &paragraph-delimiters-seed "^[ \t]*\n")

;======================================================================
; minor modes
;----------------------------------------------------------------------

; A minor mode is a buffer-specific mode that is independent of the type of
; text that the buffer contains.  A given minor mode will have the same effect
; on a buffer regardless of the buffer's major mode.  Minor modes typically
; affect the way a buffer is displayed, how it behaves with respect to files,
; whether it may be modified.
; 
; Each minor mode has an entry function that places the buffer in the minor
; mode if given a nonzero prefix argument and turns off the minor mode if
; given a zero prefix argument.  If given no prefix argument, the minor mode
; is toggled (turned off if it's on, and on if it's off).  Examples of such
; minor modes are literal-character-mode, auto-fill-mode, read-only-mode, and
; abbrev-mode.
; 
; Other minor modes are simply variables that may be set to values that
; immediately affect the buffer, such as case-fold-search and wrap-long-lines.
; The existence of these two types of minor modes is confusing, and the second
; type will eventually be made redundant and will later disappear.

;----------------------------------------------------------------------
; functions useable by all minor modes
;----------------------------------------------------------------------

; #enter-minor-mode is called by minor-mode entry functions to turn minor
; modes on and off.  The first argument is the name of a variable that will be
; set nonzero if the minor mode is active and zero if it is not.
; 
; If the caller of #enter-minor-mode was invoked interactively then the
; minor mode is enabled according to the prefix-argument or toggled if no
; prefix-argument was provided. If said caller was invoked non-interactively
; then the minor mode is enabled if no mlisp args were provided or the first
; mlisp arg was non-zero, and disabled otherwise.

(defun (#enter-minor-mode	$mvar	$mvalue  $interactive
    (setq $mvar (arg 1))
    (setq $mvalue (execute-mlisp-string $mvar))
    (if (in-callers-environment
	    (if (setq $interactive (interactive))
		(if prefix-argument-provided prefix-argument (! $mvalue))
		(if (> (nargs) 0) (arg 1) 1)
	    )
	)
	; turn it on if it isn't already
	(if (! $mvalue)
	    (progn
		(set $mvar 1)
		(if (> (nargs) 1)
		    (arg 2)
		)
	    )
	)
	; turn it off if it isn't already
	(if $mvalue
	    (progn
		(set $mvar 0)
		(if (> (nargs) 2)
		    (arg 3)
		)
	    )
	)
    )

    ; someday when we can be passed the execution environment of our
    ; caller (its prefix argument and interactiveness) we should return
    ; novalue so that the "on/off" message will appear if interactive, but
    ; the value of the minor-mode flag will be returned to an
    ; non-interactive caller.

    (if $interactive
	(progn
	    (message $mvar " is now "
		     (if (execute-mlisp-string $mvar) "on" "off"))
	    (novalue)
	)
	(execute-mlisp-string $mvar)
    )
))

; this needs to have edit-options accept arguments giving the variables to
; edit.
(defun (edit-minor-modes
    (edit-options
	"read-only"
	"overwrite-mode"
	"abbrev-mode"
	"wrap-long-lines"
	"case-fold-search"
	"needs-checkpointing"
	"display-line-numbers"
	"preferred-window-line"
	"scroll-step"
	"displayed-tab-size"
	"line-move-extends-column"
    )
))

;----------------------------------------------------------------------
; instances of minor modes
;----------------------------------------------------------------------

(declare-buffer-specific 
    literal-character-mode
)

; literal-character-mode places the current buffer in a mode so that when it is
; displayed in a window, all characters are displayed literally with each
; display line having a fixed width.  Newline and tabs appear as ^J and ^I,
; respectively, and newline is not treated as ending the display line.  Each
; display line will extend up to five columns before the right edge of the
; window.
; 
(defun (literal-character-mode
    (#enter-minor-mode	"literal-character-mode"
	; make newline show as ^J and tab as ^I
	(progn 
	    (setq wrap-long-lines   (- 5 (window-width)))
	    (setq displayed-tab-size	    -1)
	)
	; revert buffer to normal display mode
	(progn
	    (revert-to-default "wrap-long-lines")
	    (revert-to-default "displayed-tab-size")
	)
    )
))

(defun (read-only-mode
    (#enter-minor-mode "read-only")
))

(defun (overwrite-mode
    (#enter-minor-mode "overwrite-mode")
))

(defun (abbrev-mode
    (#enter-minor-mode "abbrev-mode")
))

(defun (case-fold-search
    (#enter-minor-mode "case-fold-search")
))

(defun (wrap-long-lines
    (#enter-minor-mode "wrap-long-lines")
))

(defun (display-line-numbers
    (#enter-minor-mode "display-line-numbers")
))


(defun (auto-fill-mode
    (#enter-minor-mode	"@auto-fill-mode"
	; turn it on
	(set-auto-fill-hook "#auto-fill-hook")
	; turn it off.  We use "novalue" instead of "nothing" to avoid
	; invoking the default auto-fill action.
	(set-auto-fill-hook "novalue")
    )
))


; edit-library edits the first library in library-search-path that matches the
; given library name.
; 
(defun (edit-library	$$lib
    (setq $$lib (arg 1 ": edit-library "))
    (if (&  (error-occurred (visit-file (path-of $$lib)))
	    (error-occurred (visit-file (path-of (concat $$lib ".ml"))))
	)
	(error-message "No library " $$lib " in " library-search-path)
	(current-file-name)
    )
))

; temp-use-file temporarily switches to a buffer that is visiting the given
; file without making that buffer visible in a window.  If given body
; arguments, it progns them with that buffer as the current buffer, and then
; switches back to the buffer that was current when temp-use-file was invoked.
; If not given body arguments, it leaves the buffer as the current buffer
; until the next screen update, exactly as temp-use-buffer would.
; temp-use-file works exactly like temp-use-buffer, except that it accepts a
; file name rather than a buffer name.
; 
(defun (temp-use-file	    $tuf-buf
    (setq $tuf-buf
	(save-window-excursion	    pop-up-frames
	    (visit-file (arg 1 ": temp-use-file "))
	    (current-buffer-name)
	)
    )
    (if (nargs)
	(temp-use-buffer $tuf-buf
	    (progn-args 2)
	)
	(temp-use-buffer $tuf-buf)
    )
))

(defun (visit-in-this-window	$pop-up-windows	    pop-up-frames
    (setq $pop-up-windows pop-up-windows)	; #%$! Mlisp
    (setq pop-up-windows 0)
    (visit-file (file-name-arg 1 ": visit-in-this-window (file) "))

    (setq pop-up-windows $pop-up-windows)	; #%$! Mlisp
))

(synonym-function "visit-in-this-window" "switch-to-file")

; visit-in-other-window pops up a new window and visits the given file in it
; 
(defun (visit-in-other-window	$pop-up-windows
    (setq $pop-up-windows pop-up-windows)	; #%$! Mlisp
    (setq pop-up-windows 1)

    (visit-file (file-name-arg 1 ": visit-in-other-window (file) "))
    (setq pop-up-windows $pop-up-windows)	; #%$! Mlisp
))

; visit-in-other-window-in-this-frame takes over a window in the current
; frame, or creates a new window in it, and displays the given file in it.
; 
(defun (visit-in-other-window-in-this-frame	
	$pop-up-windows	    $consider-other-frames
    (setq $pop-up-windows pop-up-windows)
    (setq $consider-other-frames consider-other-frames)
    (setq consider-other-frames 0)

    ; A bug in the pop-up-windows code causes this to think the buffer is
    ; visible even if it is in another frame.  To fix this, we could
    ; make pop-up-frames be a wired variable and have WindowLookingAt
    ; check it.  The switch-to-frame at least restores the right frame, even
    ; if it doesn''t make the buffer visible in it.
    ; 
    (switch-to-frame (current-frame)
	(setq pop-up-windows 1)
	(visit-in-this-frame
	     (file-name-arg 1 ": visit-in-other-window-in-this-frame (file) ")
	)
	(setq pop-up-windows $pop-up-windows)
    )
    (setq consider-other-frames $consider-other-frames)
))

(defun (visit-in-this-frame	pop-up-frames	$consider-other-frames
    (setq $consider-other-frames consider-other-frames)
    (setq consider-other-frames 0)
    (visit-file (file-name-arg 1 ": visit-in-this-frame (file) "))
    (setq consider-other-frames $consider-other-frames)
))

; visit-in-other-frame pops up a new frame and visits the given file in a
; window in it.
; 
(defun (visit-in-other-frame	pop-up-frames
    (setq pop-up-frames 1)
    (visit-file (file-name-arg 1 ": visit-in-other-frame (file) "))
))

; Exits without asking.  Better not bind it to a single keystroke.
(defun (exit-emacs-immediately
    (setq confirm-exit 0)
    (exit-emacs)
))

(define-global-abbrev "accomodate" "accommodate")
(define-global-abbrev "maintainence" "maintenance")


;======================================================================
; MLisp language extensions
;----------------------------------------------------------------------

; mlambda creates a function from its argument, gives it a unique name, and
; returns that name.
; 
(declare-global &mlambda-seq)

(defun (mlambda
    (function-from-arg 1 (concat ".mlambda-" (++ &mlambda-seq)))
))

;======================================================================
; tty special editing character support
;----------------------------------------------------------------------

; Set the default values of tty special characters if this Emacs doesn't
; read them from the existing settings when it starts up (see ttymodes.c,
; SetDsp).  If it does, then you only have to set the special characters
; with stty in your .login or .profile, which you probably have already
; done.  If your Emacs doesn't get the existing settings, you may set
; these in .emacs_pro rather than using these defaults, but note that you
; have to set all of them if you want to set any of them.
; These defaults should really be set by the guts of Emacs as soon as it
; realizes that it can't get settings from its controlling tty (perhaps
; because there isn't one, when Emacs is started over a network).
;
(if (= _tty-interrupt-char 0)
    (progn 
	(setq-default _tty-word-erase-char  '\^w')
	(setq-default _tty-line-kill-char   '\^u')
	(setq-default _tty-interrupt-char   '\^c')
	(setq-default _tty-quit-char	    0x1c)   ; control-backwhack
	(setq-default _tty-eof-char	    '\^d')
	(setq-default _tty-erase-char	    '\^h')
	(setq-default _tty-stop-char	    '\^s')
	(setq-default _tty-start-char	    '\^q')
	(setq-default _tty-break-char	    '\^@')
	(setq-default _tty-suspend-char	    '\^Z')
;	(setq-default _tty-dsuspend-char    '\^Y')
	(setq-default _tty-flush-output-char '\^O')
	(setq-default _tty-reprint-line-char '\^R')
    )
)

;======================================================================
; Minibuffer (default typein mechanism) initialization and operations
;----------------------------------------------------------------------
;
; This sets up the keybindings in the minibuffer.  Each user can set up
; custom minibuffer keybindings by calling the function
; for-each-minibuffer-keymap, which executes its arguments once for each
; keymap that may at some time be used in the minibuffer.
;
; For example, you might place the following in your .emacs_pro
;   (for-each-minibuffer-keymap
;	(local-bind-to-key (global-binding-of-key "\e") "\e")
;   )
; 
; To change which characters are considered to be parts of words in the
; minibuffer, use modify-sytax-entry on the syntax table called "Minibuf".
; You can do this in your .emacs_pro.
; 
;-------------------------------------------------------------------------

(defun  (remap-minibuf
    (for-each-minibuffer-keymap
	(use-syntax-table "Minibuf")
	(local-bind-to-key "self-insert"	    "\t")
	(local-bind-to-key "delete-previous-word"   "\^w")
	(local-bind-to-key "enlarge-window"	    "\^xz")
	(local-bind-to-key "shrink-window"	    "\^x\^z")
;	(local-bind-to-key "exit-emacs"		    "\e")

	; this should really be done by setting the point-help action, but we
	; don't want to have to load point.ml just to do that so we just bind
	; it here.
	; 
	(local-bind-to-key "#minibuf-help"	    #help-key)
	(local-rebind "#minibuf-help"		    "point-help")
;	(set-point-help-hook "#minibuf-help")
	
	(error-occurred (#minibuf-key-bind-hook))   ; compatibility
    )
))

(defun (for-each-minibuffer-keymap
    (temp-use-buffer (mini-buffer)
	(use-local-map "Minibuf-local-NS-map"
	    (progn-args 1)
	)
	(use-local-map "Minibuf-local-map"
	    (progn-args 1)
	)
    )
))

; #minibuf-help is installed as the point-help action in the minibuffer.  It
; tries to offer help on whatever is being typed into the minibuffer.
; If it can tell the name of the function to which you are typing arguments,
; it offers help about that function.  Otherwise, it tries to describe the
; first word encountered in the minibuffer.
; 
(defun (#minibuf-help
    (if (length (&typein-client))
	(progn	$desc
	    (setq $desc (#full-function-description (&typein-client)))
	    (temp-use-buffer "*help*" (erase-buffer)
		(insert-string
"You are typing an argument to the function " (&typein-client) ":\n"
$desc
"\nNow type the argument."
		)
		(beginning-of-file)
		(use-typeout-window (current-buffer-name))
	    )
	)
	(save-excursion 
	    (make-emacs-description-buffer)
	    (beginning-of-file)
	    (end-of-word)
	    (describe-word-in-buffer)
	)
    )
))

(defun (simulate-minibuf-input %minibuf-input
    (setq %minibuf-input (arg 1))
    (set-minibuf-entry-hook "#stuff-minibuf"
	(progn-args 2)
    )
))

(defun (#stuff-minibuf
    (temp-use-buffer (mini-buffer)
	(end-of-file)
	(insert-string %minibuf-input)
    )
))

(remap-minibuf)

;======================================================================
; Unix-specific functions
;----------------------------------------------------------------------

; These will eventually reside in unix.ml.

;----------------------------------------------------------------------
; file name operations
;----------------------------------------------------------------------

(defun (file-leaf-name $full $last $leafpos
    (setq $full (arg 1 ": file-leaf-name (file) "))
    (while (= (substr $full 1 1) "/")
	(setq $full (substr $full 2 10000))
    )
    (while (setq $last (index $full "/" (+ 1 $last)))
	(setq $leafpos $last))
    (substr $full (++ $leafpos) 10000)
))

; file-directory-name returns the directory component of the given file name.
; If the name has no directory component (i.e., it is a leaf name), returns
; the current working directory.
;
(defun (file-directory-name $path $file-name
    (setq $file-name (arg 1 ": file-directory-name (file) "))
    (setq $path (working-directory))	; in case no file
    ; can''t wait til index accepts negative skip arg to start from end!
    (if (& (length $file-name)
	    (index $file-name "/")
	)
	(temp-use-buffer "*scratch*"
	    (erase-buffer)
	    (set-mark)			; set mark at front
	    (insert-string $file-name)	; stuff in file name
	    (save-search
		(search-reverse "/")	; go back to last slash
	    )
	    (forward-character)		; move over it
	    (setq $path (region-to-string))
	)
    )
    (if (!= (substr $path -1 1) "/")	; force it to end with /
	(setq $path (concat $path "/")))
    $path
))

; #scratch-file-name returns name of unique scratch file based on the key
; string given as an argument.  The name is guaranteed to be unique within 14
; characters among all Emacs sessions on this machine and all invocations of
; #scratch-file-name.  Note this does not check the file's existence.
; 
(defun (#scratch-file-name
    (concat "/tmp/emacs-"
	(emacs-process-id) "-"
	(++ &tmpfile-serial-number) "-"
	(arg 1 ":_key: ") "-"
	(users-login-name)
    )
))
(setq-default &tmpfile-serial-number 0)

(defun (file-info   $fi-file
    (if (! (length (setq $fi-file (arg 1 ": file-info (on-file) "))))
	(setq $fi-file (current-file-name))
    )
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(fast-filter-region (concat "ls -l " $fi-file))
	(beginning-of-file)
	(mark-line)
	(region-to-string)
    )
))

; create-database creates an empty database with the given name.
; put-database-entry and fetch-database-entry may then be used to store and
; retrieve entries from the database; entries may be deleted by
; remove-database-entry.  create-database creates three system files whose
; names have the database name as their common prefix.  If the name of the
; database is "info", the three files that comprise it will be info.dat,
; info.dir, and info.pag.  create-database calls upon the dbcreate(1) utility
; that is supplied with Emacs.  dbcreate is expected to have been installed in
; some directory in the user's PATH.
; 
(defun (create-database	    $cd-dbfile
    (setq $cd-dbfile (expand-file-name (arg 1 ": create-database ")))
    (if (& (file-exists (concat $cd-dbfile ".dat"))
	    (! (confirm (concat 
		 "Discard entire contents of existing database "
		 $cd-dbfile
		 "? "
	    )))
	)
	(error-message
	    "Aborted -- existing database " $cd-dbfile " left intact"
	)
    )
    (message-for 0 (concat "Creating database " $cd-dbfile "..."))
    (if (temp-use-buffer "*scratch*"
	    (erase-buffer)
	    (set-mark)
	    ; use the dbcreate -u option so we won't zap someones
	    ; database if we are linked to it
	    (filter-region (concat "dbcreate -u " $cd-dbfile))
	    (buffer-size)
	)
	(message "Failed to create " $cd-dbfile ": " 
	    (buffer-to-string "*scratch*")
	)
	(message "Created database " $cd-dbfile)
    )
))

; comm-buffers <buffer1> <buffer2> <which> shows line that are common to two
; buffers, which are assumed to have been sorted.  This runs the unix comm(1)
; command on the given buffers.  The output is collected in the buffer "comm";
; use ESC-x yank-buffer comm to insert it into the current buffer.
; 
; The <which> argument specifies which columns to omit:
; 
;   shows lines only in buffer 1    (-23)
;   shows lines only in buffer 2    (-12)
;   shows line common to both	(-13)
; 
(defun (comm-buffers	$buf1 $buf2 $flags
    (setq $buf1 (arg 1 ": comm-buffers (buffer 1) "))
    (setq $buf2 (arg 2 ":_buffer 2: "))
    (setq $flags (arg 3 ":_flags "))
    (temp-use-buffer "comm" (erase-buffer))
    (execute-shell-command
	(concat "comm " $flags
	    " " (buffer-to-temp-file $buf1)
	    " " (buffer-to-temp-file $buf2)
	)
	"comm"
    )
))

;======================================================================
; Master entry and exit hooks
;----------------------------------------------------------------------
;
; This section defines the master entry and exit hooks that are invoked when
; the main editing session or a recursive edit is entered and exited,
; respectively.  These hooks decide whether they are being called for a
; recursive edit or for the entire session.  If it is the latter, they call
; the master session entry and exit hooks.  All of the master hooks call
; corresponding user-defined hooks, if the user has defined them in a startup
; file.
;
; The names of these user-defined hooks are given below.  To define your
; own entry and exit hooks, just add defuns for the hooks to some startup
; file (such as your .emacs_pro).
;
;   session-entry-hook
;
; 	Called at the start of the session, after all initialization files
; 	(Globalpro, .emacs_pro, and .emacs_init) have been executed but
; 	just before Emacs begins to read commands from the keyboard.  When
; 	this hook is invoked, the current buffer will be the empty buffer
; 	*startup-message*.  If the hook leaves any text in that buffer, the
; 	text will be displayed in a typeout window after the hook exits.
; 	If the hook leaves no text in the buffer, a "standard" startup
; 	message will be displayed instead.  The hook can prevent the
; 	message display altogether by setting non-zero the variable
; 	&startup-no-message.  
;
; 	The hook can set the variables typeout-more-prompt and
; 	typeout-end-prompt, which are the prompts displayed in the mode
; 	line of the typeout window (see typeout.ml).  The master hook will
; 	revert them to their normal values after the message has been
; 	displayed.  If the hook does not set them, they default to "type
; 	space to see more" and "type space to start Emacs".
;
; 	The hook can invoke the function #startup-insert-message to insert
; 	the standard startup message at dot in the current buffer.  This
; 	message usually consists of the version number and the contents of
; 	the file whose name is given by &startup-message-file.
;
;   session-exit-hook	Called at end of session
;   edit-entry-hook	Called at entry to main and recursive edit
;   edit-exit-hook	Called at exit from main and recursive edit
;
; The master entry hook, #edit-entry-hook, is installed as the
; enter-emacs-hook, so it will be invoked whenever an Emacs begins to read
; commands.  Since this includes recursive edits, it should see if
; recursion-depth is zero to tell whether it is at top-level.  The master
; exit hook, #edit-exit-hook, is installed as the exit-emacs-hook, so it
; will be invoked whenever an Emacs exits.
; 
;BUGS
;   The default exithook does not kill async processes, so
;   silently-kill-processes has no effect.
;

; &startup-message-file is usually defined in Globalpro, but just in case...
; 
(setq-option-default &startup-message-file
    (concat database-directory
	    (file-leaf-name (invisible-argv 0)) ".startup"
    )
)

(declare-global session-start-time)	; as returned by
					; current-numeric-time when
					; entry-hook is called

(declare-global recursive-edit-aborted)


;----------------------------------------------------------------------
; master entry and exit hooks, invoked for both outer and recursive edits
;----------------------------------------------------------------------
; invoked upon entry to all Emaces, both outer and recursive
;
(defun (#edit-entry-hook
    (setq recursive-edit-aborted 0)
    (if (! (recursion-depth))
	; else session entry (outermost)
        (#session-entry-hook)
    )
    (error-occurred (edit-entry-hook))	; call user-defined hook, if any
))


; BUG: the user exit hook cannot dictate whether the exit should be
; taken.  This will wait for an elegant solution.
;
(defun (#edit-exit-hook   $rv
    (if (recursion-depth)		    ; if not exiting the emacs
	(error-occurred (setq $rv (edit-exit-hook)))
	(setq $rv (#session-exit-hook))
    )
    $rv
))

;----------------------------------------------------------------------
; attach and detach hooks, invoked when display started and stopped
;----------------------------------------------------------------------

(defun (#session-attach-hook
    (error-occurred (#terminal-setup-hook))
))
(defun (#session-detach-hook
    (error-occurred (#terminal-reset-hook))
))
(set-attach-hook "#session-attach-hook")
(set-detach-hook "#session-detach-hook")

;----------------------------------------------------------------------
; master session entry and exit hooks, invoked only for outermost edit
;----------------------------------------------------------------------
; invoked upon entry to outermost Emacs
;

(defun (#session-entry-hook
    (if (& (= (current-file-name) "") (! (buffer-size)))
	; declare local instances of the typeout window variables so we can
	; set them and have them revert to previous values after progn
	(progn	    typeout-max-size typeout-more-prompt typeout-end-prompt
	      (setq typeout-max-size (window-height))
	      (setq typeout-more-prompt "--Type space to see more--")
	      (setq typeout-end-prompt  
		    (concat "--Type space to start "
			    (file-leaf-name (invisible-argv 0))
			    "--"))
	      (temp-use-buffer "*startup-message*"
		  (erase-buffer)
		  (error-occurred (session-entry-hook))
	      )
	      (if (& (! &startup-no-message)
		     (= (invisible-argc) 1)
		     (!= (invisible-argv 0) "emacsedit"))
		  (use-typeout-window "*startup-message*"
		      (if (! (buffer-size))
			  (#startup-insert-message))
		      (beginning-of-file)
		  )
	      )
	      (delete-buffer "*startup-message*")
	)
    )
    (setq session-start-time (current-numeric-time))
	(message (full-emacs-version)
	(if expert-user
	    ""
	    (concat
	    "   Type the help key " (keys-to-string #help-key)
	    " for help"
	    )
	)
    )
    (#parse-emacs-args)
))

; inserts a "standard" startup message in the current buffer
(defun (#startup-insert-message
      (insert-string (full-emacs-version) "\n\n")
      (if (file-exists &startup-message-file)
	    (insert-file &startup-message-file))
      (newline)
))

; #session-exit-hook is invoked by #edit-exit-hook
(defun (#session-exit-hook  $dontexit $t
;	(if confirm-exit
;		(setq $dontexit (! (confirm ":_really exit this session? "))))
;	(if (& (! $dontexit) (mod-exist))
;	    (setq $dontexit
;		  (if (& (! (error-occurred
;				(setq $t (ask-user-about-exit))))
;			 $t)
;		       0
;		      -1
;		  )
;	    )
;	)
;	(if (! $dontexit)
;	    (progn (error-occurred (session-exit-hook))
;	    )
;	)
;	$dontexit


    (setq $dontexit
	(|  (&  (bit& confirm-exit 4)
		(! (confirm ":_really exit this session? ")))
	    (if (& (! (error-occurred
			  (setq $t (ask-user-about-exit))))
		   $t)
		 0  ; should exit
		-1  ; should not exit
	    )
	)
    )
    (if (! $dontexit)
	(error-occurred (setq $dontexit (session-exit-hook)))
    )
    (if $dontexit -1 0) 
))

; conducts dialog with user about what to do with modified files and
; whether or not they really want to exit.  Returns nonzero if user wants
; to exit.
;
(defun (ask-user-about-exit	$me
    (setq $me (mod-exist))
;    (if (confirm (concat $me (if (> $me 1)
;			 	 " modified buffers exist,"
;			 	 " modified buffer exists,")
;		     	 " do you really want to exit? "))
	(progn
	    (if (bit& confirm-exit 1)
		(write-some-modified-files)
	    )
	    (if (& (mod-exist) (bit& confirm-exit 2))
		(confirm "Some changes haven't been saved.  Exit anyway? ")
		1
	    ) 
	)
;	0
;    )
))

(set-enter-emacs-hook "#edit-entry-hook")
(set-exit-emacs-hook "#edit-exit-hook")

; parse the emacs command line arguments. this obviates a bug with the emacs
; internal argument parser which doesn't properly handle multiple '+'
; arguments.

(defun (#parse-emacs-args $pea-i $pea-max $pea-done
    (switch-to-frame (current-frame)
	(setq $pea-max (argc))
	(while (& (< (++ $pea-i) $pea-max)
		  (index "+-" (substr (argv $pea-i) 1 1)))
	       ; skip over option args
	)
	(while (< $pea-i $pea-max)
	    (error-occurred
		(if (= "+" (substr (argv $pea-i) 1 1))
		    (if (= "/" (substr (argv $pea-i) 2 1))
			(error-occurred
			    (re-search-forward (substr (argv $pea-i) 3 10000))
			)
			(goto-line (+ (substr (argv $pea-i) 2 10000)))
		    )
		    (visit-file (argv $pea-i))
		)
		(++ $pea-i)
		(sit-for 0)
	    )
	)
    )
))

; (defun (#generate-startup-code
;     (temp-use-buffer "*startup-mlisp*"
; 	(erase-buffer)
; 	(insert-string
; 	    "  (defun (.startup\n"
; 	    "    (set-mini-string """")\n"
; 	    "    (sit-for 0)\n"
; 	)
; 	(while (< $pea-i $pea-max)
; 	    (if (= "+" (substr (argv $pea-i) 1 1))
; 		(if (= "/" (substr (argv $pea-i) 2 1))
; 		    (insert-string
; 			"\t(error-occurred (re-search-forward """
; 			(substr (argv $pea-i) 3 10000)
; 			"""))\n"
; 		    )
; 		    (insert-string
; 			"\t(goto-line "
; 			(+ (substr (argv $pea-i) 3 10000))
; 			")\n"
; 		    )
; 		)
; 		(insert-string
; 		    "    (visit-file """ (argv $pea-i) """)\n"
; 		)
; 	    )
; 	    (insert-string "    (sit-for 0)\n")
; 	    (++ $pea-i)
; 	)
; 	(insert-string
; 	    "    (novalue)\n"
; 	    "  ))\n"
; 	    "\n"
; 	    "(push-back-string (concat\n"
; 	    "    (char-to-string meta-prefix-char)\n"
; 	    "    ""x.startup\\n""\n"
; 	    "))\n"
; 	)
; 	(execute-mlisp-buffer)
;     )
;    (funcall @key-timeout-hook)
; ))

;----------------------------------------------------------------------
; checkpoint hook
;----------------------------------------------------------------------

; #checkpoint-hook is installed as the session checkpoint hook by
; set-checkpoint-hook.  This is invoked with a nonzero prefix argument
; upon system signals.
;
(defun (#checkpoint-hook
    (if prefix-argument
	(save-excursion
	    (save-session)
	    (temp-use-buffer "*scratch*"
		(erase-buffer)
		(set-mark)
		(insert-string	"Signal " prefix-argument
				    " at "	  (current-time) "\n")
		(error-occurred (append-region-to-file "/tmp/ckplog"))
	    )
	)

    )
    (error-occurred (#terminal-checkpoint-hook))
;   0	; return 0 so session will not do default checkpoint action
    1	; return 1 so session will do default checkpoint action
))

(set-checkpoint-hook "#checkpoint-hook")

;======================================================================
; syntax tables used by various things.  Different settings can be made in
; .emacs_pro.
;
;   file-name	    words are full path names, including /
;   file-component  words are single component, not including /
;   buffer-name	    words are all characters except tab
;   Minibuf	    / is word separator, other punctuation 
;		    part of words, for file names.
; 
(temp-use-buffer "*scratch*"	    ; don't change table of current buffer
    (use-syntax-table "file-name")	    ; file names consists of
    (modify-syntax-entry "w    !-~")
    (modify-syntax-entry "     \t ")

    (use-syntax-table "file-component")
    (modify-syntax-entry "w    .~-,")
    (modify-syntax-entry "     /")

    (use-syntax-table "buffer-name")    ; buffer names consists of
    (modify-syntax-entry "w    !-~")    ; all printing chars
    (modify-syntax-entry "w     ")	    ; and space
    (modify-syntax-entry "     \t")	    ; but not tab

    (use-syntax-table "Minibuf")
    (modify-syntax-entry "w    .~-,")
    (modify-syntax-entry "     /")

)
(novalue)
