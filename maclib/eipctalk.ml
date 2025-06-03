; eipctalk.ml	converse with other people running Emacs
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; The talk facility allows you to hold real-time conversations with other
; people that are running Emacs.
; 
; To open a talk connection to someone's Emacs session:
;
;	ESC-x talk <addr>
;   
;   where <addr> is of the form	    /dev/ttyp0@localhost:4096
;   
; Their Emacs session will inform them that someone is calling them and that
; they should answer by typing
;
;	ESC-x answer-talk
;
; or
;
;	ESC-x refuse-talk
;   
;FUNCTIONS
; 
; answer-talk	    answers the talk channel that is ringing.  This is used
;		    only when talk-answer-automatically is zero.
; 
; refuse-talk	    hangs up on the talk channel that is ringing.  This is
;		    used only when talk-answer-automatically is zero.
; 
;VARIABLES
; 
; talk-answer-automatically	If nonzero, incoming calls will be answered
;				automatically, so the conversation window(s)
;				will appear whenever anyone calls you.
;				If zero, incoming calls will display a
;				message informing you that someone is
;				calling.  You can choose to ignore it, or
;				you can answer the call by invoking
;				answer-talk or refuse it by refuse-talk.
; 
; talk-log-conversations	If nonzero, talk sessions will be recorded
;				in a file.  The next time you talk to that
;				person, the file will be read back in so
;				you will apparently pick up the conversation
;				where you left off.  The log file is named
;				"Talk-<name>" in the directory given by
;				talk-log-directory.
;
;				The log buffer is written out at the end of
;				each conversation.  If, during the
;				conversation, you write the buffer to a
;				different file, then that file becomes the
;				log file for that session thereafter.
; 
; talk-log-directory		The directory in which talk session logs are
;				kept.  If the directory does not exist,
;				Emacs will try to create it the first time a
;				conversation is saved.
; 
;FACTORY TESTING VARIABLES
; 
; Try not to use these.  They are for factory use only.
; 
; talk-defer-display		If nonzero, calls that you place will create
;				the conversation window(s) only after the
;				called party has answered.  If zero, they
;				will be created immediately.
;				
; talk-split-windows		If nonzero, each conversation will have two
;				windows, one each for outgoing and incoming
;				traffic.  If zero, each conversation has
;				only one window, in which outgoing and
;				incoming traffic are interspersed.
; 
;SEE ALSO
;   eipc.ml
; 
;PROTOCOL MESSAGES
; 220 Send your name
; 351 Name ok, my name is: <name>
; 500 Connection refused: <reason>
; 
;BUGS
;   Does not report why a call failed if it was due to an invalid or
;   unreachable address.
;----------------------------------------------------------------------

(setq-option-default talk-answer-automatically	0)
(setq-option-default talk-log-conversations	1)
(setq-option-default talk-log-directory		"~/Talk/")

(setq-option-default talk-split-windows		0)
(setq-option-default talk-defer-display		1)

(setq-option-default talk-me
		(concat (users-login-name)  "@" (system-name)))

(declare-buffer-specific
    @eipc-output-marker		; in channel buffer

    @talk-state			; in channel buffer
    @talk-remote-name		; in channel buffer
    @talk-outbound-buffer	; in channel buffer
    @talk-inbound-buffer	; in channel buffer
    @talk-channel		; in outbound buffer
)

; @talk-channel is used both in the originator and the answeror.
; In the originator, it refers to the process in which the eipccat
; is running.  In the answeror, it refers to the incoming EIPC channel
; buffer.  In either case, it is the channel connected to the remote side,
; so that sending a string to it will send the string to the remote.
; 
(setq-default @talk-channel		"")
(setq-default @talk-remote-name		"")

(setq-default @talk-outbound-buffer	"")	; may be same as inbound
(setq-default @talk-inbound-buffer	"")	; may be same as outbound


;----------------------------------------------------------------------
; user-callable functions
;----------------------------------------------------------------------

; talk opens a talk channel to the given recipient.
; 
(defun (talk	$addr	$chan
    (setq $addr (arg 1 ": talk (to whom) "))
    (setq $chan (concat "_EIPC-" $addr "_"))

    (temp-use-buffer $chan
	(setq @talk-state 0)
	(setq @talk-remote-name $addr)	; will be replaced by real name
    )
    (message "Dialing " $addr " ...")
    (start-process (concat "eipccat " $addr) $chan)
    (set-process-filter $chan "#originator-talk-filter")
    (set-process-sentinel $chan "#originator-talk-sentinel")
    (if (! talk-defer-display)
	(#setup-talk-windows $chan $addr)
    )
    (novalue)
))

;----------------------------------------------------------------------
; Presentation
;----------------------------------------------------------------------

; #setup-talk-windows <chan> <remote-name>
; 
; is called by both originator and answeror.  It need not be invoked in any
; particular buffer.
; 
(defun (#setup-talk-windows  $tw-chan   $tw-remote
    pop-up-frames	; leave this zero to avoid creating new frames

    (setq $tw-chan (arg 1))
    (setq $tw-remote (arg 2))
    (temp-use-buffer $tw-chan
	(if talk-split-windows
	    (save-excursion		    ; use two windows
		(setq @talk-outbound-buffer (concat "To-" $tw-remote))
		(setq @talk-inbound-buffer (concat "From-" $tw-remote))
		(overlay-top-window 10)
		(temp-use-buffer @talk-outbound-buffer
		    (#talk-send-mode)
		)
		(switch-to-buffer @talk-outbound-buffer)
		(save-excursion
		    (overlay-top-window 5)
		    (switch-to-buffer @talk-inbound-buffer)
		)
	    )
	    (progn  $outbound		    ; use one window
		(setq @talk-outbound-buffer (concat "Talk-" $tw-remote))
		(setq @talk-inbound-buffer @talk-outbound-buffer)
		(setq $outbound @talk-outbound-buffer)
		(overlay-top-window 10)
		(switch-to-buffer $outbound)
		(temp-use-buffer $outbound
		    (#talk-send-mode)
		    (change-current-filename (concat
			talk-log-directory "/" $outbound
		    ))
		)
		(error-occurred (visit-file (current-file-name)))
	    )
	)
	(temp-use-buffer $tw-chan)
	(setq @talk-remote-name $tw-remote)
	(temp-use-buffer @talk-outbound-buffer
	    (setq @talk-channel $tw-chan)
	)
	(temp-use-buffer @talk-inbound-buffer
	    (end-of-file)
	    (insert-string "-- Start\t" $tw-remote "\t" (current-time) "\n")
	)
    )
))

; #end-talk-session is invoked whenever the talk channel is closed.
; In the originator, it is invoked by the channel sentinel.
; In the answeror, it is invoked by the EIPC service sentinel.
; It is invoked with the channel buffer as the current buffer.
; It does not worry about closing the channels.
; 
(defun (#end-talk-session   $ets-remotename
    (setq $ets-remotename @talk-remote-name)	; cache bufspec before switch
    (setq @talk-state 0)
    (temp-use-buffer @talk-inbound-buffer
	(end-of-file)
	(insert-string "-- End\t\t"
	    $ets-remotename "\t" (current-time) "\n"
	)
    )
    (if (buffer-is-visible @talk-inbound-buffer)
	(save-excursion
	    (pop-to-buffer @talk-inbound-buffer)
	    (if talk-log-conversations
		(if (error-occurred (write-current-file))
		    (error-occurred
			(create-directory talk-log-directory)
			(write-current-file)
		    )
		)
		    
	    )
	    (end-of-file)
	    (update-current-frame)
	)
    )
))


;----------------------------------------------------------------------
; Outbound sending functions
;----------------------------------------------------------------------

; These are invoked in the outbound typein buffer.

; talk-send-mode places the current buffer into a mode such that RETURN will
; send the current line to the answering side.
; 
(defun (#talk-send-mode
    (local-bind-to-key "#talk-send-line"    "\r" "\n")
    (local-rebind "#talk-quit"		    "exit-emacs")
    (local-rebind "#talk-quit"		    "toggle-application-subsystem")
    (local-bind-to-key "#talk-quit"	    #toggle-edit-key)

    (setq mode-string "talk-mode")
))

; #talk-send-line sends to the answering side the line in which dot now lies.
; This is bound to RETURN in talk originating send buffers.
; 
(defun (#talk-send-line
    (beginning-of-line)
    (set-mark)
    (end-of-line)
    (insert-string "\n")
    (string-to-process @talk-channel (region-to-string))
))

; #talk-quit takes down (or hangs up) the talk connection.  This is bound to
; the tty interrupt character in talk originating send buffers (usually ^C).
; 
(defun (#talk-quit
    (int-process @talk-channel)
))

;----------------------------------------------------------------------
; filters and sentinels
;----------------------------------------------------------------------

; #originator-talk-filter is called in the originator for every batch of
; input from the answering side.
; 
(defun (#originator-talk-filter	 $gab $which
    (temp-use-buffer (sending-process)
	(if (= @talk-state 0)	; service not started, start talk service
	    (progn
		; wait for remote service dispatcher to ask for service name
		(end-of-file)
		(setq @eipc-output-marker (dot))
		(insert-string (process-output))
		(beginning-of-file)
		(if (! (error-occurred (re-search-forward "^220.*\n")))
		    (progn
			(++ @talk-state)
			(string-to-process (sending-process) "talk\n")
		    )
		)
	    )
	    (= @talk-state 1)	; service is started, send our name
	    (progn
		(end-of-file)
		(insert-string (process-output))
		(goto-character @eipc-output-marker)
		(if (! (error-occurred (re-search-forward "^350.*\n")))
		    (save-excursion
			(++ @talk-state)
			(string-to-process (sending-process)
			      (concat talk-me "\n")
			)
			(message-for 0 "Ringing " @talk-remote-name "...")
		    )
		)
	    )
	    (= @talk-state 2)
	    (progn
		; we've sent the name, waiting for "Name ok" or "Refused"
		(end-of-file)
		(insert-string (process-output))
		(goto-character @eipc-output-marker)
		(if (error-occurred (re-search-forward	"^351.*:[ \t]*"))
		    (if (! (error-occurred (re-search-forward "^500")))
			(save-excursion	 $reason
			    (set-mark)
			    (end-of-line)
			    (setq $reason (region-to-string))
			    (end-of-file)
			    (setq @talk-state 0)
			    (message-for 0 $reason)
			)
		    )
		    (progn
			(++ @talk-state)
			(set-mark)
			(end-of-line)
			(if talk-defer-display
			    (save-excursion
				(#setup-talk-windows
				    (sending-process)
				    (region-to-string)
				)
				(message "Connection established.")
				(update-current-frame)
			    )
			)
			(end-of-file)
;			(erase-buffer)    ; now that handshake is complete...
		    )
		)
	    )
	    (temp-use-buffer @talk-inbound-buffer
		(end-of-file)
		(save-excursion
		    (insert-string (process-output))
		)
		(error-occurred (replace-string "\r" ""))
		(end-of-file)
		(update-current-frame)
	    )
	)
    )
))

; #originator-talk-sentinel is installed as the channel sentinel function in
; the originator.  It is invoked when the talk channel is opened or closed.
; 
(defun (#originator-talk-sentinel
    (if (<= (process-status (sending-process)) 0)
	(temp-use-buffer (sending-process)
	    (if (= @talk-state 3)
		(#end-talk-session)
	    )
	)
    )
))

;----------------------------------------------------------------------
; Answer side of talk connection
;----------------------------------------------------------------------

(setq-default	&talk-ringing-channel "")

; answer-talk answers the talk channel that is ringing.  This is used
; only when talk-answer-automatically is zero.
; 
(defun (answer-talk
    (if (length &talk-ringing-channel)
	(temp-use-buffer &talk-ringing-channel

	    (#setup-talk-windows &talk-ringing-channel @talk-remote-name)
	    (message "Connection established.")
	    (setq @talk-state 1)
	    (string-to-process &talk-ringing-channel
		(concat "351 Name ok, my name is: " talk-me "\n")
	    )
	    (setq &talk-ringing-channel "")
	)
	(message ": answer-talk - No incoming call to answer!")
    )
    (novalue)
))

; refuse-talk hangs up on the talk channel that is ringing.  This is used
; only when talk-answer-automatically is zero.
; 
(defun (refuse-talk $reason
    (if (length &talk-ringing-channel)
	(progn 
	    (setq $reason (arg 1 ": refuse-talk (reason, or RETURN) "))
	    (if (= $reason "")
		(setq $reason "abruptly")
	    )
	    (temp-use-buffer &talk-ringing-channel
		(string-to-process &talk-ringing-channel
		    (concat "500 Connection refused: " $reason "\n")
		)
		(message "Hung up on " @talk-remote-name)
		(kill-process &talk-ringing-channel)
		(setq &talk-ringing-channel "")
	    )
	)
	(message ": refuse-talk - No incoming call to refuse!")
    )
    (novalue)
))

; #eipc-service-talk is invoked by the eipc input dispatcher
; whenever input is read from the EIPC channel.
; This is invoked with the channel buffer as the current buffer.
; 
(defun (#eipc-service-talk
    (#eipc-with-buffered-input
	(if (= @talk-state 0)
	    (progn		$remotename   ; waiting for client to send name
		(setq $remotename (#eipc-get-line))
		(if (!= $remotename "")
		    (progn
			(setq @talk-remote-name $remotename)
			(setq &talk-ringing-channel (sending-process))
			(if talk-answer-automatically
			    (answer-talk)
			    (message "Phone is ringing: " @talk-remote-name
				"; use ESC-x answer-talk or ESC-x refuse-talk"
			    )
			)
			(update-current-frame)
		    )
		)
	    )
	    (progn	$line	; subsequent message from remote
		(setq $line (#eipc-get-line))
		(temp-use-buffer @talk-inbound-buffer
		    (end-of-file)
		    (insert-string $line "\n")
		    (update-current-frame)
		)
	    )
	)
    )
))

; #eipc-service-talk-sentinel is installed as the process sentinel in the
; answeror process.  It is invoked by the EIPC dispatcher when the
; service starts or terminates.
; This is invoked with the channel buffer as the current buffer.
; 
(defun (#eipc-service-talk-sentinel
    (if (<= (process-status (sending-process)) 0)
	(if (= @talk-state 1)
	    (#end-talk-session)
	)
	(progn
	    (string-to-process (sending-process) "220 Send your name\n")
	    (message-for 0 "Phone is ringing:")
	)
    )
))
