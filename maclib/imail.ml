; imail.ml	Emacs mail reader using Berkeley mail(1) as engine process
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; 

(autoload "#start-engine" "engine.ml")

;----------------------------------------------------------------------
; mail filter
;----------------------------------------------------------------------

(setq-default &mail-last-command "initial output")

(setq-default &mail-command-buffer  "*mail-command*")
(setq-default &mail-message-buffer  "*mail-message*")
(setq-default &mail-header-buffer   "*mail-headers*")
(setq-default &mail-output-buffer   &mail-message-buffer)

(setq-default &mail-invoking-command "mail")	; shell command run as engine

; This is called when the output produced by the last command has been
; completely read.  That output lies between dot and mark.
; 
(defun (#mail-output-hook
    (if (region-size)
	(progn
	    (delete-region-to-buffer &mail-output-buffer)
	    (temp-use-buffer &mail-output-buffer
		(if (= (current-buffer-name) &mail-header-buffer)
		    (progn
			; in header window
			(end-of-file)
			(line-to-bottom-of-window)
		    )
		    (progn 
			; in message window
			(beginning-of-file)
			(line-to-top-of-window)
			(setq mode-string &mail-last-command)
		    )
		)
	    )
	    (setq &mail-output-buffer &mail-message-buffer)
	    (sit-for 0)
	)
    )
))
;----------------------------------------------------------------------
; input
;----------------------------------------------------------------------

; This is installed as the command-read-hook by #mail-send-input, so it
; will be invoked the first time Emacs reads a command (after it has
; finished processing the output, hopefully, since we set the destination
; buffer for the output after doing the #engine-send-input).
; 
(defun (#mail-update-headers
    (set-command-read-hook "nothing")
    (#engine-send-input "mail" "h")
    (setq &mail-output-buffer &mail-header-buffer)
))

; This is bound to RETURN in the mail command buffer.  It should allow for
; re-entering previous commands.
; 
(defun (#mail-send-input
    (mark-line)
    (#engine-send-input "mail"  (setq &mail-last-command (region-to-string)))
    (exchange-dot-and-mark)
    (newline)
    (line-to-top-of-window)
    (set-command-read-hook "#mail-update-headers")
    (setq &mail-output-buffer &mail-message-buffer)
))

;----------------------------------------------------------------------
; main entry points
;----------------------------------------------------------------------

(defun (mail	    $mail-cmd
    (setq $mail-cmd (if prefix-argument-provided
			(get-tty-string ":_command to invoke mail-reader: ")
			&mail-invoking-command
		    )
    )
    (#start-engine "mail" $mail-cmd "#mail-output-hook" "flush-mail")
    (#engine-set-prompt "mail" "\n" "^& ")
    (#engine-send-input "mail" "set crt=9999999")  ; inhibit "more" mode
    (#mail-setup-windows)
    (pop-to-buffer &mail-command-buffer)
    (setq &mail-output-buffer &mail-message-buffer)
    (set-command-read-hook "#mail-update-headers")
    (local-bind-to-key "#mail-send-input" "\r")
))

; flush-mail kills the mail engine and deletes the buffers.
(defun (flush-mail
    (set-command-read-hook "nothing")
    (#engine-flush "mail")
    (delete-buffer "mail")
    (delete-buffer &mail-message-buffer)
    (delete-buffer &mail-header-buffer)
    (delete-buffer &mail-command-buffer)
))


;----------------------------------------------------------------------
; display
;----------------------------------------------------------------------

(defun (#mail-setup-windows
    (delete-other-windows)
    (switch-to-buffer &mail-command-buffer)
    (end-of-file)
    (line-to-top-of-window)
    (split-window-nicely 1)	    ; leave top window 1 line high
    (switch-to-buffer &mail-header-buffer)
    (end-of-file)
    (line-to-top-of-window)
    (split-window-nicely 5)	    ; leave middle window 5 lines high
    (switch-to-buffer &mail-message-buffer)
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

