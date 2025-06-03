; adb.ml    Front end to Unix debugger
; 
; This library is UNSUPPORTED - it is not guaranteed to work.
; 
;		Copyright (c) 1989 UniPress Software, Inc.
;
(autoload "#start-engine" "engine.ml")

;----------------------------------------------------------------------
; adb filter
;----------------------------------------------------------------------

(setq-default &adb-last-command "initial output")

(setq-default &adb-command-buffer  "*adb-command*")
(setq-default &adb-message-buffer  "*adb-message*")
(setq-default &adb-header-buffer   "*adb-headers*")
(setq-default &adb-output-buffer   &adb-message-buffer)

(setq-default &adb-invoking-command "adb") ; shell command run as engine

; This is called when the output produced by the last command has been
; completely read.  That output lies between dot and mark.
; 
(defun (#adb-output-hook
    (if (region-size)
	(progn
	    (delete-region-to-buffer &adb-output-buffer)
	    (temp-use-buffer &adb-output-buffer
		(if (= (current-buffer-name) &adb-header-buffer)
		    (progn
			; in header window
			(end-of-file)
			(line-to-bottom-of-window)
		    )
		    (progn 
			; in message window
			(beginning-of-file)
			(line-to-top-of-window)
			(setq mode-string &adb-last-command)
		    )
		)
	    )
	    (setq &adb-output-buffer &adb-message-buffer)
	    (sit-for 0)
	)
    )
))
;----------------------------------------------------------------------
; input
;----------------------------------------------------------------------

; This is installed as the command-read-hook by #adb-send-input, so it
; will be invoked the first time Emacs reads a command (after it has
; finished processing the output, hopefully, since we set the destination
; buffer for the output after doing the #engine-send-input).
; 
(defun (#adb-update-headers
    (set-command-read-hook "nothing")
    (#engine-send-input "adb" "$r")
    (setq &adb-output-buffer &adb-header-buffer)
))

; This is bound to RETURN in the adb command buffer.  It should allow for
; re-entering previous commands.
; 
(defun (#adb-send-input
    (mark-line)
    (#engine-send-input "adb"  (setq &adb-last-command (region-to-string)))
    (exchange-dot-and-mark)
    (newline)
    (line-to-top-of-window)
    (set-command-read-hook "#adb-update-headers")
    (setq &adb-output-buffer &adb-message-buffer)
))

;----------------------------------------------------------------------
; main entry points
;----------------------------------------------------------------------

(defun (adb	    $adb-cmd
    (setq $adb-cmd (if prefix-argument-provided
			(get-tty-string ":_command to invoke adb: ")
			&adb-invoking-command
		    )
    )
    (#start-engine "adb" $adb-cmd "#adb-output-hook" "flush-adb")
    (#engine-set-prompt "adb" "0\n" "^adb\n")
    (#adb-setup-windows)
    (pop-to-buffer &adb-command-buffer)
    (setq &adb-output-buffer &adb-message-buffer)
    (set-command-read-hook "#adb-update-headers")
    (local-bind-to-key "#adb-send-input" "\r")
))

; flush-adb kills the adb engine and deletes the buffers.
(defun (flush-adb
    (set-command-read-hook "nothing")
    (#engine-flush "adb")
    (delete-buffer "adb")
    (delete-buffer &adb-message-buffer)
    (delete-buffer &adb-header-buffer)
    (delete-buffer &adb-command-buffer)
))


;----------------------------------------------------------------------
; display
;----------------------------------------------------------------------

(defun (#adb-setup-windows
    (delete-other-windows)
    (switch-to-buffer &adb-command-buffer)
    (end-of-file)
    (line-to-top-of-window)
    (split-window-nicely 1)	    ; leave top window 1 line high
    (switch-to-buffer &adb-header-buffer)
    (end-of-file)
    (line-to-top-of-window)
    (split-window-nicely 5)	    ; leave middle window 5 lines high
    (switch-to-buffer &adb-message-buffer)
    (end-of-file)
    (line-to-top-of-window)
))


;----------------------------------------------------------------------
; miscellaneous
;----------------------------------------------------------------------

; this is intended to be installed as the point-select-hook in header
; listing buffers.  It types the number of the moused message line for you.
; 
(defun (push-back-message-number    $num
    (beginning-of-line)
    (forward-character)
    (forward-character)
    (skip-blanks-forward)
    (push-mark)
    (forward-word)
    (forward-character)
    (setq $num (region-to-string))
    (end-of-file)
    (insert-string $num)
    (push-back-string "\e>")
    (sit-for 0)
))

