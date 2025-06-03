; eipc.ml	handles requests from foreign processes
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This file defines handler procedures for foreign processes (sometimes
; called "unexpected processes"), which are not necessarily (though they
; often are) children of the Emacs session.  Through the eipc facility,
; any process can open a connection to a willing Emacs session, which
; opens its end of the connection and sets up the eipc channel as if it
; were an asynchronous child process (see start-process).  Thereafter,
; the foreign process can send data to the Emacs session, which 
; retrieves it using the same primitives it uses to get data from
; asynchronous children (sending-process, process-output, etc.).
;
; The Emacs session is notified of a request by a foreign process for an
; eipc channel by its eipc sentinel function, which is invoked whenever the
; channel is opened or closed.  When the connection is opened, it is
; attached to a buffer, whose name identifies the channel.  The eipc filter
; function is invoked whenever any foreign process (on any channel) sends
; data into its channel.  Note that there is only one filter function and
; one sentinel function, each of which serves all eipc channels.  That is,
; the same sentinel or filter function is invoked for requests on all
; channels.  The filter or sentinel function can determine the channel name
; (i.e., the name of its associated buffer) by invoking sending-process.
;
; Note how the eipc filter and sentinel parallel the asynchronous child
; filter and sentinel.  Both asynchronous process channels and eipc
; channels use their associated buffer to store information about
; themselves, and their output is inserted into that buffer by default if
; no filter function has been installed.  However, there is only one set of
; eipc handlers, whereas each asynchronous child process can potentially
; have its own set of handler functions.  (This is because the eipc handler
; names are stored internally as global variables, but the async child
; handler names are stored in a per-process structure attached to each
; buffer that has an associated process.)
;
; eipc.ml provides a way to specify different handlers for different
; channels by storing the name of the channel's handler function as a
; buffer-specific variable in the channel's buffer.
;
;SERVICES
;
; Foreign processes connect to Emacs to use some service.  A service is a
; facility within Emacs that performs some task on behalf of a foreign
; process.  For example, the "send" service pops up a window with a message
; from another user.  Conceptually, eipc.ml provides a service protocol on
; top of the raw eipc channels.  It acts to route all eipc requests from
; all foreign processes routes them to the proper recipient service inside
; of Emacs.
;
; Once a connection is established, the foreign process sends a header
; identifying the service within Emacs to which it wishes to connect.  At
; present, the header is the name of the service followed by a newline.
; The header is read by the eipc filter, which first decides whether the
; service is known.  If it is, it sets the channel up for that service (an
; operation known as "opening the service") and sends a "service ok"
; message to the foreign process.  If the service is unknown, it sends a
; "service unknown" message; the channel remains with no open service, and
; the foreign process can try again by sending another service name.
;
; Once a service is open on a channel, subsequent output from that process
; is intercepted by the service handler.  (The eipc filter responds to
; input on that channel by invoking the service handler.)
;
; The service handler is a function named #eipc-service-<servicename>.  To
; define a service, simply define a function by that name, and the eipc filter
; will invoke it when a foreign process tries to open that service.  If the
; handler function is not defined, an error message is returned to the foreign
; process.  If it is defined, a "service ok" message is sent.  If you also
; define a function named #eipc-service-<servicename>-sentinel, that function
; will be called when the service is first opened and when it terminates
; (i.e., when it is killed or the remote takes down the connection).  The
; sentinel function may determine which is the case by invoking
; process-status; if it returns negative, the service is exiting.  Both of
; these functions are invoked with the channel buffer as the current buffer.
;
; The service handler is invoked within the eipc channel buffer via
; temp-use-buffer, so if it causes a screen update, the buffer associated
; with the current window will become the current buffer again.  The name
; of the foreign process (i.e., the name of its channel buffer) will be
; returned by sending-process.  The handler can send data to the process via
; (string-to-process (sending-process)).  Should the handler need to know
; the name of the buffer that was current when the service was opened (so
; that it can return to it upon termination, for instance), the name is
; stored in the global &eipc-suspended-buffer.
;
; Receiving input from a process is a little trickier, because the protocol
; tries to assume that the raw EIPC mechanism will not send service
; messages all at once, or that it may send more than one service message
; at a time.  It tries to avoid problems by buffering the input by line.
; The function #eipc-with-buffered-input reads the pending data from the
; foreign process and assembles it in the channel buffer.  If a full line
; has not yet accumulated, it then returns.  If a full line of input has
; accumulated, it executes its argument.  The argument may invoke
; #eipc-get-line to return the line of input.
;
; The handler can shut down its service by calling #eipc-terminate-service,
; which resets the channel to the "listening for service name" state.  The
; process may then open another service by sending a new service name.
; Many services conventionally shut down when they receive as input a blank
; line input, or a line containing only a period.
;
; The services defined so far are:
;
;   eipcedit	the in-subprocess editor.  Reads "command line arguments"
;		and visits files, processes switches, etc.  The emacsedit
; 		program opens this service and writes its command line
; 		arguments into it.
; 
;   send	pops up a window and displays text, allowing other users to
;		send messages to the person running Emacs.
;
;   talk	similar to send, but enables two-way interactive
;		nearly real-time communication.
;
; The following is reserved, but is generally dangerous enough that most
; people don't want to turn it on.
; 
;   execute	reads and executes MLisp expressions (think of the fun you can
;		have with *that*!).
;
;CHANNEL BUFFER NAMES
;
; Most of the EIPC code need only use the buffer names as returned
; by sending-process without caring what format the names are in.  However,
; the list-eipc-channels command needs to know this format.
;
;NOTE
;
; This implementation assumes that the filter function will be called once
; for each write() done to the channel by the foreign process.  That is, it
; assumes that process-output will return only the data that was written by
; a single write call by the foreign process.  This will not be the case if
; the eipc channel buffers data.  Although the process data buffering
; mechanism (implemented by #eipc-with-buffered-input and #eipc-get-line)
; tries to compensate for this, it is not designed for the case where the
; raw EIPC messages contain more than one service messages (i.e., lines of
; input) or fragments thereof.  The function #eipc-get-line, for instance,
; may discard everything after the first line retrieved by process-output.
; The service protocol also tries to avoid this potential problem by
; requiring the foreign process to wait for a reply after opening the
; service before sending service data, but this may not be adequate.
;
;LATER
;
; Apparently the "global" eipc handler is merely a default -- new processes
; have that handler initially, but they may change to a new one by using
; set-process-filter.  See how well this works, and use this feature to
; simplify the logic for setting handlers.
;
; 
(setq-option-default &eipc-report 0)	;  nonzero to report EIPC activity

(declare-global &eipc-suspended-buffer)	; name of buffer that was current
					; when eipc message received,
					; available to service handlers
(declare-buffer-specific 
    @eipc-service-name			; set by #eipc-filter to the name
					; of the service open in a buffer.
					; null if no open service
    @eipc-service-filter		; set by #eipc-open-service to the name
					; of the buffer's service handler.
					; Undefined if no open service.
    @eipc-service-sentinel		; set by #eipc-open-service to the name
					; of the buffer's service sentinel.
					; Undefined if no open service.
)
(setq-default @eipc-service-name "")	; no service open by default

;----------------------------------------------------------------------
; EIPC filter and sentinel functions
;----------------------------------------------------------------------

; #eipc-filter is the default eipc filter.  It gets called whenever a
; foreign process generates output.  If there is no service open in that
; buffer, invokes #eipc-open-service to read the service name from the
; process and to send a reply indicating whether the service is known.
;
; If there is already a service open, invokes its handler with the
; channel's buffer as the current buffer.  The service handler can get the
; process output by invoking sending-process, etc.  The name of the buffer
; that was current when the eipc process was invoked is stored in the
; global &eipc-suspended-buffer.
;
(defun (#eipc-filter
    (setq &eipc-suspended-buffer (current-buffer-name))
    (temp-use-buffer (sending-process)
	(if (= @eipc-service-name "")
	    (#eipc-open-service)
	    ; else the service is already open
	    (funcall @eipc-service-filter)
	)
    )
))

(defun (#eipc-sentinel
    (temp-use-buffer (sending-process)
	(if (> 0 (process-status (sending-process)))
	    (#eipc-channel-closed)
	    (#eipc-channel-opened)
	)
    )
))

(defun (#eipc-channel-opened
    (#eipc-greeting)
    (#eipc-solicit-service)
    (#eipc-report "open")
))

(defun (#eipc-channel-closed
    (setq @eipc-service-name "")
    (#eipc-report "closed by foreign process")
    (error-occurred (funcall @eipc-service-sentinel))
    (delete-buffer (sending-process))
))


;----------------------------------------------------------------------
; Service "protocol" functions.  These must be invoked from within an eipc
; channel buffer.  Note that this implementation is foul, and not robust.
; A better one is forthcoming.
;----------------------------------------------------------------------
; 211	status messages, printed upon channel opening
; 220	ready to receive name of service
; 350	service name ok, starting service
; 502	unknown service
; 250	service terminated
; 221	closing connection
;----------------------------------------------------------------------

; called by #eipc-filter to open a service on a channel that has none as
; yet.  Reads service name, sets up handler name, responds to the foreign
; process with "service ok" or "service unknown".
;
(defun (#eipc-open-service
    (#eipc-with-buffered-input
	(setq @eipc-service-filter (concat
		"#eipc-service-"
		(setq @eipc-service-name (#eipc-get-line))
	))
	(setq @eipc-service-sentinel (concat
		"#eipc-service-" @eipc-service-name "-sentinel"
	))
	(if (| (= "bye" @eipc-service-name) (= "quit" @eipc-service-name))
	    (progn
		(#eipc-farewell)
		(kill-process (current-buffer-name))
	    )
	    (= "list" @eipc-service-name)
		(#eipc-service-list)
	    ; send reply to foreign process
	    (if (error-occurred (function-type @eipc-service-filter))
		(progn
		    (string-to-process (sending-process) (concat
"502 Unknown service " @eipc-service-name "\n"))
		    (#eipc-report (concat
			" requested unknown service " @eipc-service-name))
		    (setq @eipc-service-name "")
		)
		(progn
		    (string-to-process (sending-process) (concat
"350 Service " @eipc-service-name " starting\n"))
		    (#eipc-report (concat "starting service "
				      @eipc-service-name))
		    (error-occurred (funcall 
					@eipc-service-sentinel))
		)
	    )
	)
    )
))

(defun (#eipc-greeting
    (string-to-process (current-buffer-name) (concat 
"211 Welcome to " (session-program-name) " on " (system-name)
				    ", terminal " (tty-name) "\n" 
"211 Connected to EIPC channel " (sending-process) "\n"
"211 User is " (users-login-name) " (" (users-full-name) ")\n"
    ))
))

(defun (#eipc-farewell
    (string-to-process (current-buffer-name)
"221 Closing connection.\n"
    )
))

; must be invoked from channel buffer, but need not be within EIPC handler
; context
(defun (#eipc-solicit-service
    (string-to-process (current-buffer-name)  (concat
"220 Send name of service to open, quit, or list\n"
    ))
))

; shuts down service on given channel buffer.  If no arg given, uses
; current buffer.  may be invoked by service handler to terminate service
; so another can take over the channel.
;
(defun (#eipc-terminate-service $ets-buf
    (setq $ets-buf (current-buffer-name))
    (error-occurred (setq $ets-buf (arg 1)))
    (temp-use-buffer $ets-buf
	(#eipc-report (concat "terminating service " @eipc-service-name))
	(erase-buffer)
	(setq @eipc-service-name "")
	(string-to-process (current-buffer-name)
"250 Service terminated\n")
	(#eipc-solicit-service)
    )
))

;----------------------------------------------------------------------
; Reporting and information functions
;----------------------------------------------------------------------

(defun (#eipc-report	$rpt
    (setq $rpt (concat "EIPC " (sending-process) " "
		    (arg 1) ", status "
			 (process-status (sending-process))
    ))
    (if &eipc-report
	(save-excursion
	    (temp-use-buffer "*eipc-log*"
		(end-of-file)
		(insert-string $rpt "\n")
		(message-for 0 $rpt)
	    )
	)
    )
))

(defun (list-eipc-channels
    (#insert-or-typeout (interactive) "*channels*"
	(erase-buffer)
	(set-buffer-apropos-hook "#eipc-insert-chan-info"
	    (buffer-apropos "_EIPC")
	)
    )
))

; #eipc-insert-chan-info is used only by list-channels.
; The channel buffer name is of the form "_eipc-host/nnn_".
;
(defun (#eipc-insert-chan-info	$service
    (temp-use-buffer (_apropos-match)
	(setq $service @eipc-service-name)
    )
    (if (= "" $service) (setq $service "-- listening for service --"))
    (insert-string (_apropos-match) "  " (process-id (_apropos-match)))
    (slide-to-column 25)
    (insert-string $service)
    (newline)
))

;======================================================================
; Buffering incoming Channel data
;----------------------------------------------------------------------

; #eipc-with-buffered-input is invoked by eipc service handlers.  If a
; complete line from the process has been assembled, this progns its args so
; they may call #eipc-get-line to get the line.  If a complete line has not
; yet been assembled, the arguments are not evaluated at all.  Note that at
; the moment it just leaves dot and mark around the line, so the argument
; should not switch to a different buffer nor move dot or mark before calling
; #eipc-get-line.
;
(defun (#eipc-with-buffered-input
    ; append text read from eipc channel to end of buffer
    (end-of-file)
    (insert-string (process-output))
    (beginning-of-file) (set-mark)
    (error-occurred (re-replace-string "\r" ""))
    (if (! (error-occurred
	       (search-forward "\n")
	       (backward-character) ; back up over the newline
	))
	(progn-args 1)
    )
))

; #eipc-get-line is invoked by eipc service handlers within the context of an
; #eipc-with-buffered-input.  It returns a line of text read from the eipc
; channel, without the terminating newline.  It will still contain embedded
; newlines (note that valid service protocol argument strings are not supposed
; to contain newlines).  #eipc-get-line must be called from within the eipc
; channel buffer (the one that is current when the service handler is called).
; Removes the line from the buffer after reading it.
;   (#eipc-with-buffered-input
;	(setq $cmd (#eipc-get-line))
;   )
;
(defun (#eipc-get-line	$line
    (setq $line (region-to-string))
    (erase-region)
    (delete-next-character)	; remove terminating newline too
    $line
))

;----------------------------------------------------------------------
; The list service
;----------------------------------------------------------------------

; #eipc-service-list is the service handler that implements the "list"
; service, which is always available.
; 
(defun (#eipc-service-list  %show-internal-functions
    (setq %show-internal-functions 1)
    (temp-use-buffer "*help*"
	(erase-buffer)
	(function-apropos "#eipc-service-")
	(mark-whole-buffer)
	(error-occurred (re-replace-string "^#eipc-service-" ""))
	(region-to-process (sending-process))
    )
    (#eipc-terminate-service)
))
