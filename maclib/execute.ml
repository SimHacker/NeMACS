; execute.ml	execute shell command asynchronously
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package allows you to execute a shell command and collect its output
; in a buffer so that the next-error facility can be used to visit the site
; of each error.  It can manage many such processes simultaneously so that
; they do not interfere with one another.  This facility is used by other
; packages, such as grep, lint, and spell, which do specialized things with
; the process output.
;
;SYNOPSIS
;
;   execute-shell-command   ^X-!    do a command, pipe output to given buffer
;   kill-command-execution  ^X-^K   interrupt a running asynchronous command
;   next-command-error	    ^X-^N   go to site of next error in output log
;
;DESCRIPTION
;
; execute-shell-command gives the command to an instance of the shell named
; by non-interactive-shell-name.  It will be run in an asynchronous
; process, so you can do other things while the process is running -- you
; needn't even leave a buffer looking at it if you don't want to watch it
; run.  You can tell when it has finished by the notification message that
; will appear in the minibuffer.  You can kill the process before it has
; finished by switching to its associated buffer and executing the function
; kill-command-execution.
;
; NOTE:  On systems that do not support asynchronous processes, the command
; is run in a synchronous process using start-sync-process.  On such
; systems, Emacs sets the variable use-async-processes to zero.  You can
; force execute-shell-command to use synchronous processes by setting
; use-async-processes to zero yourself.  Synchronous processes block the
; user from doing anything else until the command has finished.  There is
; no way as yet to kill synchronous processes; you must wait until they
; finish of their own accord.
; 
; If the command generated a list of messages that contain file names and
; line numbers, such as compiler error messages, you can use the function
; next-command-error to visit the site of each error, as indicated by the
; filename/linenumber pairs in the process output.  next-command-error only
; works after the command has finished executing.  The error message
; template given as the third argument to execute-shell-command is used to
; pick the filenames/linenumbers of the errors out of the process output.
; If the third argument is omitted, the default value of the
; buffer-specific variable error-message-format will be used.
; 
; You can also set the message format by setting the variable
; error-message-format inside a command buffer after execute-shell-command
; has started the process but before next-command-error is invoked.  To
; reparse all the errors in a buffer using a different message format,
; assign the new format to error-message-format and invoke
; next-command-error with a prefix argument.  If you only want to do it for
; part of the output log, first narrow the region to that part; you can
; widen it again after next-command-error is done parsing the messages.
;
; The next-command-error function checks the current buffer to see if it
; has a command associated with it.  If it does not, it will pop to the
; last buffer that was associated with a command.  The first time
; next-command-error is called in a buffer, it builds an internal list of
; errors, does a visit-file for each of the files referenced, and visits
; the file/line of the first error.  Subsequent calls to next-command-error
; get the next error on that internal list, which is unaffected by anything
; that happens to the command's output buffer.  Before the first call to
; next-command-error, you may edit the command output to remove
; uninteresting error messages.
; 
; If called with a prefix argument, next-command-error parses the error
; messages in the current buffer according to error-message-format, even if
; it had no associated command.  This is useful if you want to switch back
; to an old error list after having used a different one, or if you want to
; step through a list of error messages read from a file rather than
; produced by a process.
;
;INTERNALS
;  For asynchronous commands, the state of the command is stored in
;  the buffer-specific variable @excmd-cmd-active.  If the buffer
;  has a command associated with it, @excmd-cmd-active will be non-zero.
;  It will be 1 if the command is still executing, and -1 if it has
;  finished executing or was killed.  It may have been killed by
;  kill-command-execution or by a next-command-error issued while it was
;  still running.
;
;FUNCTIONS
; 
; execute-shell-command	Runs a shell command, collects output in a buffer.
; 			Accepts a command string that will be passed to a
; 			command interpreter (shell) and the name of the
; 			associated buffer into which its output will be
; 			collected.  If invoked from MLisp, it accepts an
; 			optional third argument that gives the error-message
; 			format.  (It is not an error to omit the third
; 			argument.  If invoked interactively, it does not prompt
; 			for the third argument unless given a prefix argument.)
;
; 
; 			The third argument is a string error message format to
; 			be used when scanning the output for errors.  The
; 			command is said to be associated with the buffer into
; 			which its output is (or has been) collected.  While the
; 			command is executing, the mode-string for that buffer
; 			will be set to "Executing".  An asynchronous command
; 			can be killed by switching to its associated buffer and
; 			executing the kill-command-execution function.  When a
; 			command exits or is killed, its buffer's mode-string is
; 			set to "Done".
; 
; set-error-message-format  Sets the current buffer's error-message-format
; 			    template (used by next-command-error) appropriately
; 			    for the given language.  Language may be one of
; 			    "c", "grep", "lint", or "spell".
; 
;SEE ALSO
;
; 	grep.ml
;	compile.ml
;
;VARIABLES
;
; error-message-format		The buffer-specific (hence
; 				command-process-specific) format that
; 				describes what the error messages produced
; 				by the command look like.  This is used by
; 				the next-error facility to extract the
; 				filename and line number from each error
; 				message.  This string is patterned to look
; 				like an error message, except that it has
; 				the characters "%f" where the filename
; 				would be in a real error message, and "%l"
; 				(lower case L) where the line number
; 				would be.
;
; use-async-processes		If nonzero, runs commands as asynchronous
; 				processes, otherwise as synchronous
; 				processes.  Must be FALSE on systems
; 				without asynchronous process capability.
;
; shell-command-use-temp-file 	If nonzero, asynchronous command processes
; 				started by execute-shell-command do not
; 				place their output in their buffer as it is
; 				generated, but instead write it into a
; 				scratch file.  When the process exits, the
; 				file is read into the buffer.  This
; 				minimizes async process channel activity
; 				for processes whose output you don't want
; 				to look at until it is finished.
;
; pop-up-process-windows	If nonzero, processes will pop up a window
; 				looking at their buffer when they are
; 				started.
; 
; non-interactive-shell-name	This variable names the shell to be used 
;				for non-interactive processes.  The file 
;				name can be relative to some directory
;				in your PATH.   The default value is taken 
;				from the environment variable ESHELL--or, 
;				if that is not defined, from SHELL.  If SHELL 
;				is not defined, it defaults to "/bin/sh".
;
; non-interactive-shell-options	    This variable is given as the first 
;				    argument to non-interactive
;				    shells started by execute-shell-command.
;				    It must contain the -c option if you 
;				    are using /bin/sh or /bin/csh.
;
; _error-message-format 	This is the system variable used by the
; 				internals of next-command-error to pass the
; 				template to parse-error-messages-in-region.
;
;----------------------------------------------------------------------

;----------------------------------------------------------------------
; functions of general use
;----------------------------------------------------------------------

;----------------------------------------------------------------------
; user-settable options
;----------------------------------------------------------------------

(declare-global shell-command-use-temp-file)
(declare-buffer-specific
    error-message-format
    last-shell-command
)

(setq-option-default	error-message-format	"\"*%f\"*, line %l")
(setq-option-default	pop-up-process-windows	1)
(setq-option-default	non-interactive-process-icon "bulb_1")


(setq-default last-shell-command "")	; for non-command buffers

;----------------------------------------------------------------------
; internal variables
;----------------------------------------------------------------------

(setq-default &excmd-last-buf "Command execution") ; the last buffer in which
						   ; a command was started
(declare-buffer-specific
    @errlog-frame
    @excmd-cmd-active
    @excmd-first-error
    @excmd-tmpfil			; name of tempfile this
					; command''s output is stored in
    @excmd-exit-status			; exit status of last command
					; process run in this buffer
)

(setq-default @excmd-first-error 1)		; nonzero if
						; next-command-error has not
 						; yet been called in this
						; buffer
(setq-default @excmd-cmd-active 0)		;  1 if active process
						;  0 if no command associated
						;    with this buffer
						; -1 if exited process
(setq-default @excmd-exit-status -1)		; exit status of last command
						; process executed in this
						; buffer

; create-process-window <buffer> creates a window looking at the buffer
; as a process log.
; 
(defun (create-process-window		$puw   $frame	$cpw-buf
    (setq $cpw-buf (arg 1 ": create-process-window (on buffer) "))
    (setq $frame (current-frame))
    (setq $puw pop-up-windows)
    (setq pop-up-windows pop-up-process-windows)
    (pop-to-buffer $cpw-buf)
    (setq pop-up-windows $puw)
    (if (!= $frame (current-frame))
	(update-current-frame)
    )
    (save-command-context)	; make this new frame be the input focus frame
))

;----------------------------------------------------------------------
; user-callable functions
;----------------------------------------------------------------------

(defun (execute-shell-command		$excmd-cmd $excmd-buf $excmd-fmt
					$excmd-sent
	(if (& (interactive) offer-default-shell-command)
	    (push-back-string last-shell-command)
	)
	(setq $excmd-cmd	(arg 1 ": execute-shell-command "))
	(setq $excmd-buf	(arg 2 ":_buffer "))
	(if (= "" $excmd-cmd) (setq $excmd-cmd last-shell-command))
	(if (= "" $excmd-buf) (setq $excmd-buf &excmd-last-buf)
	    (= "." $excmd-buf) (setq $excmd-buf (current-buffer-name)))
	(if (| (>= (nargs) 3)
		prefix-argument-provided
	    )
	    (setq $excmd-fmt  (arg 3 ":_message format "))
	    (setq $excmd-fmt  ;(get-default "error-message-format")
			      error-message-format
	    )
	)
	(save-excursion-nicely
	  (if (| pop-up-process-windows (interactive))
	      (create-process-window $excmd-buf)
	      (temp-use-buffer $excmd-buf)
	  )
	  (erase-buffer)

	  (setq &excmd-last-buf		(current-buffer-name))
	  (setq @excmd-first-error	1)
	  (setq @excmd-cmd-active	1)

          (setq needs-checkpointing	0)
	  (setq last-shell-command	$excmd-cmd)
	  (setq error-message-format	$excmd-fmt)

	  (#error-log-editor)

	  (if shell-command-use-temp-file
	      (progn $excmd-tmpfil
		  (setq @excmd-tmpfil (#scratch-file-name $excmd-buf))
		  (setq $excmd-cmd 
			(concat $excmd-cmd
				(#shell-redirect-output-and-errors
				     @excmd-tmpfil)))
		  (setq $excmd-sent "#excmd-tmpfil-exit-hook")
	      )
	      (setq $excmd-sent "#excmd-exit-hook")
	  )
	  (set-buffer-icon-image non-interactive-process-icon)
	  (if use-async-processes
		(progn
		  (if (>= (process-status $excmd-buf) 0)
		      (kill-process $excmd-buf))
	          (start-process $excmd-cmd $excmd-buf)	; {3}
		  (set-process-sentinel $excmd-buf $excmd-sent)
		  (set-process-filter $excmd-buf "#excmd-filter")
		  (if (! (is-bound expert-user))
	          	(setq mode-string (concat
			  		mode-string " (^X^K to kill)")))
		)
		(progn			; not async process
		  (message-for 0 "Executing " $excmd-cmd ", wait...")
		  (start-sync-process $excmd-cmd $excmd-buf)
		  (message "")
		  (setq mode-string "Exited")
		  (setq buffer-is-modified 0)
		  (setq @excmd-cmd-active -1)
		  (mark-whole-buffer)
		)
	  )
	)
	(novalue)
))

(defun (#error-log-editor
    (#enter-subsystem "#error-log-editor"
	(progn
	    (setq @subsys-start-program (concat
		"(setq last-shell-command \"" last-shell-command "\") " 
		"(setq error-message-format \"" error-message-format "\")"
	    ))

	    (setq mode-string		"Executing")
	    (setq mode-line-format	(concat 
		"%S%b  %M (%m) " last-shell-command
	    ))
	)
    )
))

; returns a string which, when appended to a shell command, redirects the
; output and the errors into the given file.  This works for csh and
; clones, sh, and ksh.
;
(defun (#shell-redirect-output-and-errors
    (if (index non-interactive-shell-name "csh")
	(concat ">&" (arg 1))
	(concat ">" (arg 1) " 2>&1")
    )
))
; kill the shell command process in current buffer, or last one started if
; none associated with this buffer.
(defun (kill-command-execution		$kce-buf
    (if use-async-processes
	(save-excursion-nicely
	    (if @excmd-cmd-active
		(setq $kce-buf (current-buffer-name))
		(progn
		    (setq $kce-buf &excmd-last-buf)
		    (pop-to-buffer $kce-buf))
	    )
	    (if (& @excmd-cmd-active (>= (process-status $kce-buf) 0))
		(if prefix-argument-provided
		    (if (= prefix-argument 3)	(int-process $kce-buf)
			(= prefix-argument 9)	(kill-process $kce-buf)
			(= prefix-argument 15)	(int-process $kce-buf)
		    )
		    (int-process $kce-buf)
		)
	    )
	)
    )
))
	
; #report-process-status is intended to be called only from within process
; filters.  It reports changes in process status if it thinks the changes
; are not already obvious.
; 
(defun (#report-process-status
    (if (! (buffer-is-visible (sending-process)))
	(pop-up-message (arg 1))
    )
))

; sentinel function for shell command processes that place their output
; directly into their buffer
; 
(defun (#excmd-exit-hook		$excmd-stat $visible
    (save-excursion-nicely
	(if (setq $visible (buffer-is-visible (sending-process)))
	    (pop-to-buffer (sending-process))
	    (temp-use-buffer (sending-process))
	)
	(setq $excmd-stat (process-status (sending-process)))
	(if (= 1 $excmd-stat)	; just started
		(progn
		    (setq @excmd-cmd-active 1))
	    (= -1 $excmd-stat)	; just ended
		(if (= 1 @excmd-cmd-active)
		    (progn
			(setq mode-string (process-output))
			(setq @excmd-exit-status prefix-argument)
;			(setq mode-string (#excmd-exit-status-report))
			(#report-process-status
			    (concat "Command in " (sending-process)
				 " finished: " mode-string))
			(setq buffer-is-modified 0)
			(setq @excmd-cmd-active -1)
;			(mark-whole-buffer)
			; execute argument, if any -
			; #excmd-tmpfil-exit-hook calls us with one
			(error-occurred (arg 1))
		    )
		    (message "non-command process called command exit hook")
		)
	    (message "Bizzare process status value " $excmd-stat " "
		     (sending-process))
	)
    )
    (if $visible
	(update-buffer-frame (sending-process))
    )
    (novalue)
))

; #excmd-exit-status-report returns a user-presentable string that
; describes the fate of the last process run in the current buffer.
; 
(defun (#excmd-exit-status-report   $reason $status
    (setq $reason (bit& (>> @excmd-exit-status 16) 0xffff))
    (setq $status (bit& @excmd-exit-status 0xffff))
    (if (> (process-status (current-buffer-name)) 0)
	"in progress"
	(if (!= @excmd-exit-status -1)
	    (if (bit& $reason (<< 1 2))
		(concat "Exited" (if $status
				    (concat ", code " $status)
				    " normally")
		)
		(concat "Killed, signal " $status)
	    )
	    "No process yet"
	)
    )
))

; process sentinel (exit hook) for shell-command processes that generate
; their output into a file.  This reads the file into the buffer when the
; process finishes.
; It might be nice to have a variable delete-command-temp-files
; (called delete-subprocess-files in older releases) that would cause the
; temp file to be deleted after its contents are read into the buffer.
;
(defun (#excmd-tmpfil-exit-hook
    (provide-prefix-argument prefix-argument
	(#excmd-exit-hook 
	    (insert-file @excmd-tmpfil)
	)
    )
))

; This filter tries to avoid unnecessary screen updates.
; 
(defun (#excmd-filter	    $visible
    (setq $visible (buffer-is-visible (sending-process)))

    (temp-use-buffer (sending-process)		$filter-mark	$notend
	(setq $filter-mark (dot))
	(setq $notend (! (eobp)))
	(end-of-file)
; uncomment to avoid updating frame if changes are off-screen
;	(setq $visible (& $visible (dot-is-visible)))
	(insert-string (process-output))
	(set-mark)
	(if $notend (goto-character $filter-mark))
    )
    (if $visible
	(update-buffer-frame (sending-process))
    )
))

(defun (to-shell-command-buffer	    $tcb-buf
    (setq $tcb-buf (current-buffer-name))
    (if (! @excmd-cmd-active)
	(setq $tcb-buf &excmd-last-buf))
    (pop-to-buffer $tcb-buf)
    (setq &excmd-last-buf (current-buffer-name))
))

(defun (next-command-error  pop-up-frames
    (if prefix-argument-provided
	(setq @excmd-cmd-active 1)
	(to-shell-command-buffer)
    )
    (if (| prefix-argument-provided @excmd-first-error)
	(first-command-error)
	(next-error)
    )
))

(defun (first-command-error
    (to-shell-command-buffer)
    (if use-async-processes
	(progn
	    (if (&  (= @excmd-cmd-active 1)
		    (>= (process-status (current-buffer-name)) 0)
		    (confirm 
			"Command is still running, do you want to kill it? ")
		)
		(kill-command-execution (current-buffer-name))
	    )
	)
    )
    (setq @excmd-first-error 0)	    ; so next-command-error won't call us
    (setq @errlog-frame (current-frame))
    (message-for 0 "Parsing errors...")
    (mark-whole-buffer)
    (setq _error-message-format error-message-format)
    (parse-error-messages-in-region)
    (next-error)
    (message "Done!")
))

; set-error-message-format sets the error-message-format for the given
; language.  This is a crock but will have to wait for a more general facility
; to become available...
; 
(defun (set-error-message-format $smf-lang
    (setq $smf-lang (arg 1 ": set-error-message-format (language) "))
    (if (= $smf-lang "c")    (setq error-message-format "\"*%f\"*, line %l")
	(= $smf-lang "cpp")  (setq error-message-format "%f:[ \t]*%l:")
	(= $smf-lang "xenixc") (setq error-message-format "%f(%l)")
	(= $smf-lang "grep") (setq error-message-format "%f:%l:")
	(= $smf-lang "lint") (setq error-message-format "%f(%l)")
	(= $smf-lang "spell") (setq error-message-format "")
    )
    ; pretend this is a command buffer even if it isn't, so
    ; next-command-error will parse the errors
    (setq @excmd-cmd-active 1)
    (setq @excmd-first-error 1)
    (novalue)
))

;----------------------------------------------------------------------
; move to selected locus
;----------------------------------------------------------------------

; to-selected-locus visits the site of the error mentioned on the current
; line, as identified by the template error-message-format.  
; Thereafter, current-error will move to back to this locus.
; This destroys the previous ring of error sites, so that next-error will
; forget about it.
; 
(defun (to-selected-locus   $file   $pos
    (save-excursion
	(break-string-reverse " \t\n")
	(set-mark)
	(break-string-forward " \t\n")
	(narrow-bounds-region
	    (setq _error-message-format error-message-format)
	    (parse-error-messages-in-region)
	)
    )
    (next-error)
))

(novalue)
; execute.ml ends here ------------------------------------------------------
