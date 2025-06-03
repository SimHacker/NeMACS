; eipcedit.ml	    Emacs half of the eipcedit utility
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This file defines the eipcedit eipc service handler.  This is the
; handler function that processes messages from the emacsedit utility.
;
; SEE ALSO
;   eipc.ml
;   emacsedit(1)

;---------------------------------------------------------------------
; user-settable options
;---------------------------------------------------------------------

(setq-option-default &eipcedit-delete-window 1)	; zap edit window when leaving

;----------------------------------------------------------------------
(declare-buffer-specific @eipcedit-return-buffer)  ; buffer to return to after
						   ; done editing message
(declare-buffer-specific @eipcedit-process-name)   ; name of foreign process
						   ; that caused us to be
						   ; invoked.

(defun (#eipc-service-eipcedit	    $file
    pop-up-frames	; leave this zero to avoid creating new frames
    (#eipc-with-buffered-input
	(setq $file (#eipc-get-line))
	(pop-to-buffer (concat &eipc-suspended-buffer "-edit"))
	(setq @eipcedit-process-name (sending-process))
	(setq @eipcedit-return-buffer &eipc-suspended-buffer)
	(if (! (file-exists $file))
	    (progn
		(erase-buffer)
		(write-named-file $file)
	    )
	)
	(read-file $file)	; force auto-executes to take effect
	(local-rebind "#eipcedit-done-edit" "exit-emacs")
	(local-rebind "#eipcedit-done-edit" "write-file-exit")
	(message "Type " (where-is-bound "#eipcedit-done-edit")
	    " to return to your program.")
	(sit-for 0)
    )
))

; #eipcedit-done-edit terminates the eipcedit "session" in the current buffer.
; It is bound to a key in eipcedit buffers.  This must be invoked from within
; eipcedit buffer, *not* eipc channel buffer
;
(defun (#eipcedit-done-edit $buf
    pop-up-frames	; leave this zero to avoid creating new frames
    (write-current-file)
    (setq $buf @eipcedit-return-buffer)
    (#eipc-terminate-service @eipcedit-process-name)
    (if &eipcedit-delete-window
	(delete-window))
    (pop-to-buffer $buf)
))

