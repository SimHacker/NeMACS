; maildisplay.ml	display mail messages
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package converts mail messages between an internal "raw" format and a
; "cooked" format for displaying to the user.  It tries to provide a way to
; manipulate messages without having to worry about which format the
; message actually exists in at the moment.  If the message must be in a
; certain format to perform an operation, it automatically converts it if
; necessary.  The raw format is simply the format used to store the
; messages externally, i.e., Unix mail file format or RFC 822 format.  In
; cooked format, the message is stored in two buffers, one containing the
; message header and the other containing the message body.  The message
; never exists in both formats at once to avoid confusion arising from
; changes made to both raw and cooked versions that might otherwise occur.
; A message is named by giving the buffer where its raw version resides,
; whether the message currently exists in cooked format or not.  That is,
; although the raw message buffer may not actually exist, the functions
; that operate on the cooked message (uncook-message, message-is-modified)
; still accept the "raw" name.
;
; cook-message		cooks the raw message given by first argument,
; 			removing the raw version.  The file associated with
; 			the uncooked message is left associated with the
; 			body buffer.  Does nothing if the message is already
;			cooked.  To revert to raw form, invoke uncook-message.
;			The raw message buffer is guaranteed to
;			retain its file association and buffer-specific
;			variables across cook/uncook-message conversions.
;			The message-is-modified state is also preserved
;			across raw/cooked conversions (both directions).
;  
; uncook-message	converts message given by first argument to raw
;			format, if it is not in it already.
; 			If given no other arguments, leaves it in raw form.
;			If given other args, executes them with the
; 			uncooked message buffer as the current buffer, then
; 			reverts it to cooked form.  This is useful if you
;			need to do something with the raw version of a
;			message without permanently uncooking it.
;			The arguments cannot change the raw message, but
;			they can make it unmodified.  If they do, then the
;			message will thereafter be unmodified.
;			For example,
;  
; 			    (uncook-message
; 				(append-to-file "skrot")
; 			    )
;  
; message-is-modified	returns true if either the raw message or either
;			the body or header components of the cooked message
;			is modified.
;
; delete-message	deletes the message, in whatever format it happens
;			to exist at the moment
;
; display-message	cooks and displays the given message.  If given no
;			other arguments, leaves the message cooked.
;			Leaves dot in the body window.
;			Otherwise, displays the message, executes the
;			remaining arguments, and uncooks the message.
;			When the remaining args are executed, dot will be
;			in the body window.  Invokes
;			#display-message-body-hook at the beginning of the
;			message body buffer in the current window, and
;			#display-message-header-hook at the beginning of
;			the header buffer in the current window.
;  
; raw-message-name	returns the raw name of the message associated with
;			the current buffer, whether the current buffer is
;			the raw message buffer, the cooked header buffer, or the
;			cooked body buffer.
;
; #msg-header-buf	returns name of buffer where header of cooked
; 			message resides
;
; #msg-body-buf		returns name of buffer where body of cooked message
; 			resides
; 
; If the following functions are defined, they will be invoked at the
; indicated times.
;
; #cook-headers-hook	invoked by #cook-headers with the headers in the
;			current buffer, after the From line has been
;			converted to a Unix-header line.  The buffer may
;			have been narrowed, so this must not do
;			widen-region.
;
; #uncook-headers-hook	invokded by #uncook-headers with the header in the
;			current buffer, after the From line has been
;			restored from the Unix-header line.  The buffer may
;			have been narrowed, so this cannot do widen-region.

; #display-message-body-hook	invoked by display-message at the beginning
;				of the body buffer, which will be visible
;				in the current window.  This is useful for
;				setting up major mode for editing the message
;				body.
;
; #display-message-header-hook	invoked by display-message at the beginning
;				of the header buffer, which will be visible
;				in the current window.  This can be used to
;				set up a major mode for editing headers.
; 
; INTERNAL FUNCTIONS
;
; #cook-headers		invoked with the only the raw headers in the
;			current buffer.  The region may be narrowed, so do
;			not use widen-region - if you need to narrow the
;			region, do so inside a save-restriction.
;			Invokes #cook-headers-hook after changing the From
;			line to a Unix-header line.
;
; #uncook-headers	invoked with the cooked headers in the current
;			buffer.  Invokes #uncook-headers-hook after
;			restoring the From line from the Unix-header line.
;
; #setup-message-windows    Sets up windows on the screen for displaying a
;			cooked message.  Creates two windows, one for
;			header, one for body, leaves dot in top one.
;			Leaves both windows looking at some unspecified
;			buffer.
;ERRORS
; Message <raw-message> modified inside uncook-message
;   The code given as arguments to an uncook-message modified the raw
;   message buffer.  They should not do this.  The message will be left in
;   raw form if this error occurs, and the header buffer might still exist.
;   This is only detected if the buffer was unmodified before the
;   uncook-message.
;
; No such message <raw-message>
;   The given message does not exist in either raw or cooked form.
;
(defun (cook-message	$cm-msg
    (setq $cm-msg (arg 1 ": cook-message (raw message) "))
    (if (buffer-exists $cm-msg)
	(temp-use-buffer $cm-msg $cm-bufmod
	    (setq $cm-bufmod buffer-is-modified)
	    (beginning-of-file)
	    (set-mark)
	    (if (error-occurred (re-search-forward "^$")) (end-of-file))
	    (save-restriction (narrow-region)
		(save-excursion (#cook-headers))
	    )
	    (delete-next-character)	; remove blank line
	    (delete-region-to-buffer (#msg-header-buf $cm-msg))
	    (temp-use-buffer (#msg-header-buf $cm-msg)
		(setq buffer-is-modified $cm-bufmod))
	    (rename-buffer $cm-msg (#msg-body-buf $cm-msg))
	    (setq buffer-is-modified $cm-bufmod)
	)
	; message doesn't exist in raw form.  If it doesn't exist in cooked
	; form either, complain.
	(! (buffer-exists (#msg-header-buf $cm-msg)))
	(error-message "No such message " $cm-msg)
    )
))

; uncooks the message given by first arg.  If given no other args, leaves
; the message uncooked.  If given other args, executes them with the
; uncooked message buffer as the current buffer, and removes the uncooked
; version.  The arguments are not allowed to change the raw message, but
; they can make it unmodified.  If they do, the cooked message will
; thereafter be unmodified.
;
(defun (uncook-message	$um-msg $already-uncooked $um-bufmod
    (setq $um-msg (arg 1 ": uncook-message "))
    (setq $um-bufmod (message-is-modified $um-msg))
    (if (buffer-exists (#msg-body-buf $um-msg))
	; message is cooked, uncook it
	    (temp-use-buffer (#msg-body-buf $um-msg)
		(beginning-of-file)
		(set-mark)
		(yank-buffer (#msg-header-buf $um-msg))
		(insert-character '\n')	    ; replace blank line
		(save-restriction (narrow-region)
		    (save-excursion (#uncook-headers))
		)
		(rename-buffer (current-buffer-name) $um-msg)
		(setq buffer-is-modified $um-bufmod)
	    )
	; message is already uncooked if it exists at all.
	(buffer-exists $um-msg)
	    (setq $already-uncooked 1)
	(error-message "No such message " $um-msg)
    )
    ; now uncooked message is in $um-msg - either it was there already, or
    ; we uncooked it (in which case the cooked version still exists)
    (temp-use-buffer $um-msg
	(progn i (setq i 1) (while (<= (++ i) (nargs)) (arg i)))
    )
    ; if we had to uncook the message, and there were
    ; args to evaluate, re-cook it
    (if (& (! $already-uncooked) (> (nargs) 1))
	; revert raw buffer to cooked body
	(temp-use-buffer $um-msg
	    ; if message wasn't modified before, but it is now, complain
	    (if (& buffer-is-modified (! $um-bufmod))
		(error-message "Message " $um-msg
			" modified inside uncook-message"))
	    (setq $um-bufmod buffer-is-modified)
	    (beginning-of-file)
	    (set-mark)
	    (if (error-occurred (re-search-forward "^\n"))
		(end-of-file))
	    (erase-region)
	    (rename-buffer $um-msg (#msg-body-buf $um-msg))
	    (setq buffer-is-modified $um-bufmod)
	    (temp-use-buffer (#msg-header-buf $um-msg)
		(setq buffer-is-modified $um-bufmod))
	)
	; otherwise leave it uncooked and delete remnants of cookedness.
	; The message may have already been raw, hence the error-occurred.
	(error-occurred (delete-buffer (#msg-header-buf $um-msg)))
    )
))

(defun (goto-message-header
    (pop-to-buffer (#msg-header-buf (arg 1 ": goto-message-header ")))
))
(defun (goto-message-body
    (pop-to-buffer (#msg-body-buf (arg 1 ": goto-message-body ")))
))
; cook-headers and uncook-headers assume that the current buffer contains
; message headers and prepares them for display and storage, respectively.
(defun (#cook-headers
    (beginning-of-file)
    (error-occurred (re-search-forward "^From ")
	(beginning-of-line)
	(insert-string "Unix-header: ")
    )
    (error-occurred (#cook-headers-hook))
))
(defun (#uncook-headers
    (beginning-of-file)
    (error-occurred (re-search-forward "^Unix-header:")
	(region-around-match 0)
	(erase-region)
	(delete-white-space)
	(next-line)
	(beginning-of-line)
	(delete-region-to-buffer "*scratch*")
	(beginning-of-file)
	(yank-buffer "*scratch*")
    )
    (error-occurred (#uncook-headers-hook))
))

(defun (#msg-header-buf
    (concat (arg 1) "-header")
))
(defun (#msg-body-buf
    (concat (arg 1) "-body")
))
(defun (raw-message-name    $i
    (if (| (setq $i (index (current-buffer-name) "-body"))
	   (setq $i (index (current-buffer-name) "-header")))
	(substr (current-buffer-name) 1 (-- $i))
	(current-buffer-name)
    )
))
(defun (message-exists	$me-msg
    (setq $me-msg (arg 1 ": message-exists "))
    (| (buffer-exists $me-msg)
       (& (buffer-exists (#msg-body-buf $me-msg))
	  (buffer-exists (#msg-header-buf $me-msg))
       )
    )
))
(defun (message-is-modified $mm-msg
    (setq $mm-msg (arg 1 ": message-is-modified "))
    (if (buffer-exists $mm-msg)
	(buffer-is-modified $mm-msg)
	(| (buffer-is-modified (#msg-header-buf $mm-msg))
	   (buffer-is-modified (#msg-body-buf $mm-msg))
	)
    )
))
(defun (delete-message $dm-msg
    (setq $dm-msg (arg 1 ": delete-message "))
    (error-occurred (delete-buffer $dm-msg))
    (error-occurred (delete-buffer (#msg-body-buf $dm-msg)))
    (error-occurred (delete-buffer (#msg-header-buf $dm-msg)))
))

(setq-default &header-window-size 6)
(setq-default &body-window-size 7)

(defun (display-message	$dcm-msg
    (setq $dcm-msg (arg 1 ": display-message "))
    (cook-message $dcm-msg)
    (#setup-message-windows)
    (switch-to-buffer (#msg-header-buf $dcm-msg))
    (beginning-of-file)
    (line-to-top-of-window)
    (error-occurred (#display-message-header-hook))
    (next-window)		    ; goto body buffer
    (switch-to-buffer (#msg-body-buf $dcm-msg))
    (beginning-of-file)
    (line-to-top-of-window)
    (error-occurred (#display-message-body-hook))
    (progn i (setq i 1) (while (<= (++ i) (nargs)) (arg i)))
    (if (> (nargs) 1)
	(uncook-message $dcm-msg))
))

; set up windows in which to display a message.  Leaves dot in the window
; that is to display the header, so that next-window will go to the
; window that is to display the body.
(defun (#setup-message-windows
    $total-ws
    (goto-message-body $dcm-msg)
    (if (= (number-of-windows) 1)
	(setq $total-ws (window-height))
	(progn 
	    (setq $total-ws (+ &header-window-size &body-window-size 1))
	    (#adjust-window-size $total-ws)
	)
    )
    (split-current-window)	; dot is now in "bottom" window
    (previous-window)
    (#adjust-window-size &header-window-size)
;    (overlay-top-window (+ &header-window-size &body-window-size 1))
;    (overlay-top-window &header-window-size)
;    (provide-prefix-argument
;	    (- (window-height) &header-window-size)
;	(shrink-window))
))
(defun (#adjust-window-size
    $aws-size
    (setq $aws-size (arg 1 ": adjust-window-size (to) "))
    (if (< (window-height) $aws-size)
	(provide-prefix-argument (- $aws-size (window-height))
	    (enlarge-window))
	(> (window-height) $aws-size)
	(provide-prefix-argument (- (window-height) $aws-size)
	    (shrink-window))
    )
))
;----------------------------------------------------------------------
; Examples.  Note that the "write-message" function here that is rebound to
; write-current-file could be better implemented using a write-file-hook,
; if they were implemented yet...
;----------------------------------------------------------------------
; (defun (edit-message	$em-msg
;     (setq $em-msg (arg 1 ": edit-message "))
;     (save-window-excursion
; 	(display-message $em-msg
; 	    (save-excursion (recursive-edit))
; 	)
;     )
; ))
; (defun (#display-message-body-hook
;     (text-mode)
;     (local-rebind "#message-save" "write-current-file" "\^x\^s")
; ))
; (defun (#display-message-header-hook
;     (use-abbrev-table "message-headers")
;     (local-rebind "#message-save" "write-current-file" "\^x\^s")
; ))
; (defun (#message-save
;     (if (message-is-modified (raw-message-name))
; 	(uncook-message (raw-message-name)
; 	    ; call interactively to display "Wrote file..."
; 	    (call-interactively (write-current-file))
; 	)
;     )
; ))
; ; do not expand abbrevs if in header field name rather than contents.
; (defun (#message-header-abbrev-hook
;     (if (dot-in-header-field-contents)
; 	(progn
; 	    (delete-previous-word)
; 	    (insert-string (abbrev-expansion))
; 	)
;     )
;     1
; ))
; ; return true if dot is after a ':' on the line
; (defun (dot-in-header-field-contents $:-dot
;     (setq $:-dot
; 	(save-excursion
; 	    (if (error-occurred 
; 		    (beginning-of-line)
; 		    (search-forward ":")
; 		)
; 		0
; 		(dot)
; 	    )
; 	)
;     )
;     (if $:-dot
; 	(> (dot) $:-dot)
; 	0
;     )
; ))
; ; set up the abbrev table
; (temp-use-buffer "*scratch*"
;     (use-abbrev-table "message-headers")
;     (define-hooked-local-abbrev "lm" "lm@unipress.uucp (Eliz)"
; 	"#message-header-abbrev-hook")
; )
;----------------------------------------------------------------------
; end of example code.
;----------------------------------------------------------------------
(declare-global #display-message-body-hook-function)
(declare-global #display-message-header-hook-function)

(defun (set-display-hook
    ; Sets the display hook function for a message body or header (arg 1)
    ; to arg 2.  Returns the value of the old hook function.
    $sdh-type $sdh-oldhook
    (setq $sdh-type (arg 1))
    (if (= $sdh-type "body")
	(progn 
	    (if (error-occurred 
		    (setq $sdh-oldhook
			  #display-message-body-hook-function))
		(setq $sdh-oldhook "nothing"))
	    (setq-default #display-message-body-hook-function (arg 2))
	)
    )
    (if	(= $sdh-type "header")
	(progn 
	    (if (error-occurred 
		    (setq $sdh-oldhook
			  #display-message-header-hook-function))
		(setq $sdh-oldhook "nothing"))
	    (setq-default #display-message-header-hook-function (arg 2))
	)
    )
    $sdh-oldhook
))    

(defun (#display-message-body-hook
    (funcall #display-message-body-hook-function)
))
(defun (#display-message-header-hook
    (funcall #display-message-header-hook-function)
))
