; smail.ml	send mail from Emacs
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;   smail	    calls up this mode to send a message
;   smail-reply	    calls this mode to reply to a message
;   smail-com	    calls this mode to run from the Emacs command line
;
;DESCRIPTION
;   The "smail" mode is used for sending mail. When brought up it reads
;the file /usr/lib/Mail.rc and then your ~/.mailrc file looking for commands
;that set and unset the following options (the default of boolean options is
;given in parens):
;
;    asksub       controls whether a Subject: field is always asked for (on).
;    askcc        controls whether a Carbon Copy field is asked for (off).
;    bang         replace ! with \! in addresses for C shell (off).
;    metoo        leave sender's name in group expansions (off).
;    record       enables recording of outgoing mail to filename following.
;    alias        first token expands to the list that follows (see below).
;    cmd          set the filter to be used in the pipe command
;
;   Each boolean option may occur in a 'set' command (which turns it on) or
;an 'unset' command (which turns it off). One set or unset may contain many
;options.
;   The abbrev facility is used for mail address expansion. An 'alias'
;command in either of the initialization files may be followed by a list
;of tokens; the first token in the list is expanded to the list of all
;following tokens. This expansion only occurs in address fields.
;   Note that these options are a subset of those supported in System V Rel 2
;mailx(1). The 'askcc' 'record' 'metoo' and 'alias' options are supported by
;the Berkeley 4.1 mailer (which also has an 'ask' equivalent to 'asksub'
;above).
;
;   When the mode entry point (smail) is executed, two buffers appear on the 
;screen - one contains the message headers and the other is used to compose
;the body of the message.  In the header buffer, Date and From fields in
;RFC 822 format will be generated. The format of your 'From' line is
;determined by the &use-internet-domains variable. If this variable is false,
;user J. Fred Muggs aka 'muggs' at system 'foo' will see this:
; 
;       From:   foo!muggs (J. Fred Muggs)
;
;If &use-internet-domains is true, he will see
; 
;       From:   muggs@foo.UUCP (J. Fred Muggs)
; 
;and an RFC-822 style message ID field will be generated. The UUCP domain
;name may be changed by setting &domain-name, and an older-style format
;reversing the two fields and using angle-brackets will be generated if
;you set &old-style-from.
;
;   You are first placed in the To field of the header buffer.  After you
;supply an address-list, hitting the <CR> will place the cursor at the
;next empty header field.  (Depending on what options are set, this will
;be the subject or carbon-copy field.)  If you wish to leave a field empty,
;typing <CR> will remove that field from the header buffer.  Typing a <CR>
;after the last header field places you in the message buffer where you
;compose your message.
; 
;   The following useful commands are locally defined in this buffer.
;
;  ^C   send the mail -- if all went well the window will disappear,
; ^X^S  otherwise a message indicating which addresses failed will appear
; ^X^F  at the bottom of the acreen.  Unfortunately, the way the mailers on
;       Unix work, the message will have been sent to those addresses which
;       succeeded and not to the others, so you have to delete some
;       addresses and fix up the others before you resend the message.
;       ^X^F and ^X^S will also do this, as will anything normally bound to
;	(exit-emacs).
; 
;  ^XI  inserts the contents of a file at dot. (if a prefix argument is 
;	provided (^U^XI), it inserts the contents of a buffer).  
;	It will ask if you want the inserted text to be surrounded 
;	by "cut marks".
;
;  ^X|  filters the text of the message through the command given by
;       the unix mail option variable cmd.  A default value is provided
;	by the smail variable pipe-command.
; 
;  ^X^A abort the message - saves the message, but does not send it.
;	(also bound to ^Xq and ^X])
; 
;   There are a couple more commands that only make sense if you are replying
;to a message (i.e. smail was called from a mail reader). These are:
;
;  ^Xf  prompts you for a fieldname, fetches that field from the current
;       message, and inserts it at dot.
;
;  ^Xi  inserts the text (headers and body) of the current message at dot 
;	with each line preceded by a > and tab.
;
;  ^Xb  inserts only the body of the current message at dot with each line
;	preceeded by a > and tab.
; 
;   All other commands will work normally. 
;
;   There is an 'smail-hook' call that can be used for customization that
;is called at the end of the mode initialization.
;
;SEE ALSO
;   finger.ml	used to get user's actual full name'
;   info.ml	used to provide interactive help
;
;FILES
;   /usr/lib/Mail.rc	file with system-wide initial options in it
;   ~/.mailrc		file with your personal initial options in it
;
;NOTE
;  The smail-insert-msg, get-field and smail-reply commands rely
;on the existence of a message being replied to.  
;
;LATER
; look into providing a way to fake the sending machine name (most mailers
; ignore the Reply-To: header and use the From: line...)
;
;HISTORY
; {2}	4-Nov-85  Eric S. Raymond (eric) at silver
;	Changed the From:  line generation logic, adding the
;	&use-internet-domains and &old-style-format variables.  
;
; {1}	07-Feb-85   Eric S. Raymond at Rabbit Software
;       Totally rewrote this mode to resemble System V mailx(1) and its
;       ancestor BSD mail(1).
;---------------------------------------------------------------------------

; By default, use UUCP pathnames
(if (! (is-bound &use-internet-domains))
    (setq-default &use-internet-domains 0))

; By default, use an RFC 822 comment field for the full name
(if (! (is-bound &old-style-from))
    (setq-default &old-style-from 0))

; Even if we know about Internet domains, our domain is probably UUCP.
(if (! (is-bound &domain-name))
    (setq-default &domain-name "UUCP"))

;  Start of -SYSTEM-DEPENDENT- code

(if sys_4.2bsd
   (progn               ; Berkeley 4.2bsd definitions
        (setq-default mail-sender       "/usr/lib/sendmail -i -s -p ")
        (setq-default pipe-command "fmt")
        (setq &use-internet-domains 1)	; The 4.2/4.3 mailer knows FTP
   )
    sys_4.1bsd
   (progn               ; Berkeley 4.1bsd definitions 
        (setq-default mail-sender       "/etc/delivermail -i -s -p ")
        (setq-default pipe-command "fmt")
   )
    sys_sysv
   (progn               ; Unisoft System V definitions
        (setq-default mail-sender       "/bin/mail ")
        (setq-default pipe-command "")
   )
)
 
;  End of -SYSTEM-DEPENDENT- code

; This controls whether or not old-style From: line syntax is used
(if (! (is-bound &old-style-from))
    (setq-default &old-style-trom 0))

(setq-default asksub 1)
(setq-default &smail-first-time 1)
(setq-default &smail-cut-mark "----")
(setq-default &smail-current-message "send-mail")

(declare-global &smail-is-loaded 
		&smail-is-active
		&mail-send-ok 
		&rmail-message
		record 
		recordfile 
		askcc 
		bang 
		metoo
)

;(declare-global 
;		&last-loc 
; 		&field-loc 
;)

(autoload "finger-name" "finger.ml")    ; So we know about user names
(autoload "&info" "info.ml")            ; So we can get help

;---------------------------------------------------------------------------
;smail-init
;   The send-mail mode uses two keymaps, one for header entry and another
;for body entry. The field-entry keymap maps all the normal line and
;session-termination keys to field-exit, which will leave the edit of the
;field. The message keymap holds the mail commands. This function sets
;up both keymaps and sets options based on the system and user's option'
;files.
;---------------------------------------------------------------------------

(defun
    (smail-init
        (if &smail-first-time
	    (progn
		(setq &smail-first-time 0)
		(setq &mail-send-ok 1)

		(define-keymap "@smail-header-keymap")
		(use-local-map "@smail-header-keymap"
		    (local-rebind "#smail-next-field" "newline"	    "\n")
		    (local-rebind "#smail-beginning-of-field"
					    "goto-current-indent" "\e\r")
		    (local-bind-to-key "smail-abort-send"	"\^]" "\^xq" "\^X\^A")
		)
		(define-keymap "@smail-body-keymap")
		(use-local-map "@smail-body-keymap"
		    (local-bind-to-key "smail-help"		"\^X?")
		    (local-bind-to-key "smail-get-field"	"\^Xf")
		    (local-bind-to-key "smail-insert-msg"	"\^Xi")
		    (local-bind-to-key "smail-insert-body"	"\^Xb")
		    (local-bind-to-key "smail-insert"		"\^XI")
		    (local-bind-to-key "smail-filter"	        "\^X|" "\^x|")
		    (local-bind-to-key "smail-abort-send"	"\^]" "\^xq" "\^X\^A")
		    (local-bind-to-key "exit-emacs"		"\^X\^S"   "\^X^F")
		)
		(smail-read-options "/usr/lib/Mail.rc")
		(smail-read-options "~/.mailrc")
	    )
	)
    )
)

(load "maildisplay.ml")
;(set-display-hook "header" "#smail-msg-header-hook")
;(set-display-hook "body" "#smail-msg-body-hook")

(defun 
    (#smail-msg-header-hook
	(smail-header-mode)
	(setq left-margin 9)
	(setq track-indent 0)
	(set-paragraph-delimiters "^[^ \t:]*:")
        (error-occurred (#smail-header-hook))
    )

    (smail-header-mode
        (use-abbrev-table "smail")	
	(setq abbrev-mode 1)
        (setq case-fold-search 1)
	(use-local-map "@smail-header-keymap")
    )
        
    (#smail-msg-body-hook
	(smail-body-mode)
    	(text-mode)
    )

    (smail-body-mode
        (use-local-map "@smail-body-keymap")
        (error-occurred (smail-hook))	;  for compatibility
        (error-occurred (#smail-body-hook))
    )
)

(defun (smail-goto-header
    (goto-message-header &smail-current-message)
))

(defun (smail-goto-body
    (goto-message-body &smail-current-message)
))

; ENTRY POINT FUNCTIONS BEGIN HERE =========================================

;---------------------------------------------------------------------------
;smail
;   This is the major entry point. It initiates mail sending. It returns 1
;if the send completed and was successful, 0 otherwise.
;---------------------------------------------------------------------------
(defun
    (smail  $mstatus		    &header-window-size
	    %smail-dest		    &body-window-size
	    %smail-subj		    #display-message-body-hook-function
	    %smail-additional	    #display-message-header-hook-function

        ; if it is the first call, initialize keymaps and read options
        (setq &smail-is-active 1)
	(smail-init)
	(setq #display-message-header-hook-function "#smail-msg-header-hook")
	(setq #display-message-body-hook-function "#smail-msg-body-hook")

	(setq %smail-dest (if (>= (nargs) 1) (arg 1) ""))
	(setq %smail-subj (if (>= (nargs) 2) (arg 2) ""))
	(setq %smail-additional (if (>= (nargs) 3) (arg 3) ""))

        ; start composing the message
        (save-window-excursion
	    (setup-smail-screen)
	    (display-message &smail-current-message
		(goto-message-header &smail-current-message)
		(smail-header)
		(setq @editor-description (concat
"Composing outgoing mail message.\n"
"When you exit this recursive edit, the mail message will be sent to\n"
"the recipients shown in the To: header field.  If you abort the edit,\n"
"the message will not be sent.\n"
		))
		(save-excursion (recursive-edit))
	    )
	    ; send the mail unless an abort has been called
	    (if (setq $mstatus (& (! recursive-edit-aborted)
				  (send-composed-message)))
		(delete-smail-message)
		(message "Aborted, message not sent but saved.")
	    )
        )
	$mstatus
    )
)

(defun 	(setup-smail-screen
    (pop-to-buffer &smail-current-message)
    ; there will be at least 2 windows on the screen, one containing
    ; the headers of the message being composed, and the other the body
    (if (is-bound %reply-mode)
	(progn 
	    ; reply mode requires 1 more window containing the body of
	    ; message to which the reply is being made
	    (setq &header-window-size 3)
	    (setq &body-window-size 10)
	)
	(progn 
	    (setq &header-window-size 6)
	    (setq &body-window-size 7)
	    (delete-other-windows)
	)
    )
))

; nuke any smail message being composed
(defun (delete-smail-message
    (setq &smail-is-active 0)
    (delete-message &smail-current-message)
))

;---------------------------------------------------------------------------
;smail-com
;   Assuming there is an (autoload "smail-com" "smail.ml") in your profile,
;typing 'emacs -esmail-com' will execute an EMACS specialized to be a mail
;writer; its argument list will be interpreted as a list of addressees. 
;---------------------------------------------------------------------------
(defun
    (smail-com i addresses
        (setq addresses "")
        (setq i 1)
        (while (> (argc) i)
            (if (!= (substr (argv i) 1 1) "-")
                (setq addresses (concat addresses (argv i)))
            )
            (++ i)
        )
        (newline)
        (smail addresses)
    )
)

;---------------------------------------------------------------------------
;smail-reply
;   Reply to the message currently being read. This MUST be called only from
;an active rmail.
;---------------------------------------------------------------------------
(defun
    (smail-reply
	%reply-mode %dest %subject %in-reply-to
	(save-window-excursion 
;	    (if  &smail-is-active
;		(error-message
;		    "You're already composing one message, finish it first."))
	    (setq &rmail-message (arg 1 ": smail-reply (to message) "))
	    (cook-message &rmail-message)
	    (compute-reply-fields &rmail-message)
	    (goto-message-body &rmail-message)
	    (delete-other-windows)
	    (smail %dest %subject %in-reply-to)
	)
    )
)
 

; RFC-822 HEADER-GENERATION CODE STARTS HERE ===============================

(defun (smail-header
    (if (| (! (buffer-size))
	   (confirm "Discard this existing message? ")
	)
	(progn
	    (temp-use-buffer (#msg-body-buf &smail-current-message)
		(erase-buffer)
	    )
	    (insert-header-template)
	    (end-of-line)
	)
    )
))

; insert-header-template 
; 
; Insert a message header template to be filled in by the user later.  The
; header contains the minimum fields mandated by RFC 822 (Date, From,
; Subject, and To fields) plus a Message-Id field if the variable
; &use-internet-domains is set.  This function accepts three arguments:  a
; destination string, a subject string, and an extra-fields string.  The
; first two arguments become the subject and destination fields of the
; message.  The third is for extra fields (such as an "In-Reply-To:"
; and/or "Cc:"  field).  All these arguments are optional; if they are not
; given, the user will be queried for the corresponding field by
; (smail-header)

(defun (insert-header-template	    $time $sm-initial-field

	(erase-buffer)
        (insert-string "To: ")
	(insert-string %smail-dest)
	(setq $sm-initial-field (dot))
        (insert-string "\n")

	(if (| (!= %smail-subj "")
	       asksub)
	    (progn 
		(insert-string "Subject: ")
		(insert-string %smail-subj)
		(insert-string "\n")
	    )
	)
        (setq $time (current-time))
        (insert-string
            "Date: "
            (substr $time 1 3) " "               ; Day
            (if (= (substr $time 9 1) " ")       ; Date
                (substr $time 10 1)              ;   (one-digit case)
                (substr $time 9 2))              ;   (two-digit case)
            " "
            (substr $time 5 3) " "               ; Month
            (substr $time -4 4) " "              ; Year
            (substr $time 12 8) " "              ; Time
            (current-timezone)
            "\n"
        )

        (insert-string "From: "
            (if &old-style-from
                 (concat (finger-name) " <" (smail-name) ">\n")
                 (concat (smail-name) " (" (finger-name) ")\n")
	    )
	)

        (if &use-internet-domains
            (insert-string "Message-Id: <"
                (current-numeric-time) "/"
                (users-login-name) "@" (system-name)
                "." &domain-name
                ">\n"))

        (insert-string %smail-additional)         ; In-Reply-to field (if any)

	(if askcc
	    (progn 
		(insert-string "Cc: ")
		(insert-string "\n")
	    )
	)
        (end-of-file)
        (newline)
        (backward-character)
        (if (! (bolp)) (newline))
	(goto-character $sm-initial-field)
))	

;-----------------------------------------------------------------------------
;smail-name
;   Return the sender''s name and site.
;-----------------------------------------------------------------------------
(defun
    (smail-name
        (if &use-internet-domains
             (concat (users-login-name) "@" (system-name) "." &domain-name)
             (concat (system-name) "!" (users-login-name))
        )
    )
)

    
(defun (#smail-next-field
    (error-occurred
	(beginning-of-line)
	(set-mark)
	(re-search-forward "^[^:]*:[ \t]*")
	(if (eolp)
	    (progn (search-forward "\n")
		   (erase-region))
	    (next-line)
	)
    )
    (end-of-line)
    (if (bolp)
	(smail-goto-body))
))
(defun (#smail-beginning-of-field
    (beginning-of-line)
    (error-occurred (re-search-forward ":[ \t]*"))
))
;----------------------------------------------------------------------
; Expand the abbrev if dot is in the field name, but not if it is in the
; contents.  Remove the user from expanded alias unless metoo is set.
;----------------------------------------------------------------------
(defun (#smail-abbrev-hook
    (if (dot-in-header-field-contents)
	(progn
	    (delete-previous-word)
	    (insert-string (abbrev-expansion))
	    (save-restriction
		(if (! metoo)
		    (progn
			(push-mark) (end-of-line)
			(narrow-region) (beginning-of-line)
			(error-occurred
			    (re-replace-string (concat (users-login-name) "[,]* ") "")
			    (re-replace-string ",[ \t]," ", ")
			)
			(exchange-dot-and-mark)
			(pop-mark)
		    )
		)
	    )
	)
    )
    1
))

; return true if dot is after a ':' on the line
(defun (dot-in-header-field-contents $:-dot
    (setq $:-dot
	(save-excursion
	    (if (error-occurred 
		    (beginning-of-line)
		    (search-forward ":")
		)
		0
		(dot)
	    )
	)
    )
    (if $:-dot
	(> (dot) $:-dot)
	0
    )
))

; THE MAIL-SENDING FUNCTION ================================================

;---------------------------------------------------------------------------
;send-composed-message
;   Send the message in the current buffer to the addressees indicates by
;its 'To:' list. Return 1 if successful, 0 otherwise.
;---------------------------------------------------------------------------
(defun
    (send-composed-message
        $addresses
	(uncook-message &smail-current-message

	    ; arrange for recording of outgoing mail if enabled
	    (end-of-file)
	    (if record
		(if
		   (error-occurred
		      (insert-string "\^C\n")
		      (append-to-file recordfile)
		      (delete-previous-word)
		    )
		    (progn
			(message "Could not append to " recordfile)
			(sit-for 0)
		    )
		)
	    )

	    ; while we are assembling $addresses, we only want to see header
	    (beginning-of-file)
	    (if (error-occurred (re-search-forward "^$"))   
		; find the text start
		(end-of-file))
	    (set-mark)
	    (beginning-of-file)

	    ; now assemble address info
	    (narrow-region)
	    (setq $addresses "")
	    (error-occurred
		(re-search-forward "^to:[ \t]*")
		(#smail-extend-field)
		(setq $addresses (region-to-string)))
	    (beginning-of-file)
	    (error-occurred
		(re-search-forward "^cc:[ \t]*")
		(#smail-extend-field)
		(setq $addresses (concat $addresses "," (region-to-string))))
	    (widen-region)

	    ; now strip out garbage in the address lists
	    (save-excursion (temp-use-buffer "*ScratchStuff*"
		(setq needs-checkpointing 0)
		(erase-buffer)
		(insert-string $addresses)
		(beginning-of-file)

		; whitespace is significant in RFC 822 but its parts are not
		(error-occurred (re-replace-string "[\t\n]" " "))
		(error-occurred (re-replace-string "  *" " "))

		; remove RFC 822 comments
		(error-occurred (re-replace-string " ([^)]*)" ""))

		; handle older-style ARPANET address brackets
		(error-occurred (re-replace-string "[^,]*<\\([^>,]*\\)>" "\\1"))

		; finish RFC 822 address processing
		(error-occurred (re-replace-string " at \\| @\\|@ " "@"))
; Ugh! why was this ever done?
;		(error-occurred (re-replace-string " " "."))

		; commas are valid address separators
		(error-occurred (re-replace-string "\\.*,\\.*" " "))

		; implement bang option for csh environments
		(if bang (error-occurred (replace-string "!" "\\!")))

		; leading and trailing blanks and trailing dots go away
		(error-occurred (re-replace-string "^  *\\|[ .][ .]*$" ""))

		(set-mark)
		(end-of-file)
		(setq $addresses (region-to-string))
	    ))

	    ; we are ready to send
	    (message "Sending...") (sit-for 0)
	    (end-of-file)
	    (smail-end-message)
	    (beginning-of-file)
	    (set-mark)
	    (end-of-file)
	    (fast-filter-region (concat mail-sender " " $addresses))

	    ; now report the send status
	    (if (= (buffer-size) 0)
		(progn
		      (setq &mail-send-ok 0)
		      (message (concat "Sent to " $addresses))
		      (sit-for 10)
		      1
		)
		(progn no-go
		       (beginning-of-file)
		       (set-mark)
		       (end-of-file)
		       (copy-region-to-buffer "Delivery-errors")
		       (beginning-of-file)
		       (error-occurred (re-replace-string "\n\n* *" "; "))
		       (end-of-line)
		       (setq no-go (region-to-string))
		       (erase-buffer)
		       (yank-from-killbuffer)
		       (beginning-of-file)
		       (error-occurred 
			   (re-search-forward "^to:[^>\n]*"))
		       (message no-go)
		       (sit-for 10)
		       0
		)
	    )
	)
    )
)

(defun
    (smail-end-message
	(end-of-file) 
	(provide-prefix-argument 3 (backward-character))
	(if (error-occurred (search-forward "\n"))
	    (progn 
		(end-of-file)
		(insert-string "\n\n")
	    )
	    (if (! (looking-at "\n"))
		(insert-string "\n")
	    )
	)
	(novalue)
    )
)

; REPLY AUXILLIARIES =======================================================

;---------------------------------------------------------------------------
;compute-reply-fields
;   This function's single argument is the name of the buffer holding the'
;current message to be replied to. It sets three variables inherited from
;smail-reply with the values of the reply's header fields.'
;---------------------------------------------------------------------------

(defun
    (compute-reply-fields
	$crf-msg
        (save-window-excursion
	    (setq $crf-msg 
		(arg 1 ": compute-reply-fields (from cooked message) "))
	    (goto-message-header $crf-msg)
	    (setq case-fold-search 1)
            (beginning-of-file)

            ; set the destination field
            (setq %dest "")
            (beginning-of-file)
            (error-occurred
                (if (error-occurred (re-search-forward
                                       "^reply-to:[ \t]*\\(.*\\)"))
                    (re-search-forward "^From:*[ \t]*\\(.*\\)"))
                (region-around-match 1)
                (setq %dest (region-to-string))
            )

            ; set the subject field
	    (beginning-of-file)
            (setq %subject "")
            (error-occurred
                (re-search-forward "^Subject:*[ \t]*\\(.*\\)")
                (region-around-match 1)
                (setq %subject (region-to-string))
                (if (!= (substr %subject 1 3) "Re:")
                    (setq %subject (concat "Re: " %subject))
                )
            )

            ; set the in-reply-to field
            (beginning-of-file)
            (setq %in-reply-to "")
            (error-occurred
                $edest
                (save-excursion (temp-use-buffer "*ScratchStuff*"
                    (setq needs-checkpointing 0)
                    (erase-buffer)
                    (insert-string %dest)
                    (set-mark)
                    (beginning-of-file)
                    (error-occurred 
                        (re-replace-string
                            "  *at  *[^,\n]*\\| *@ *[^,\n]*\\| *([^)\n]*)\\| *<[^>\n]*>"
                            ""))
                    (setq $edest (region-to-string))
		))
                (re-search-forward "^date:[ \t]*")
                (set-mark)
                (end-of-line)
                (setq %in-reply-to
                    (concat "In-Reply-To: " $edest "'s message of "
                                    (region-to-string)
                                    "\n"))
            )
	)
    )
)


;---------------------------------------------------------------------------
;smail-insert-msg
;   Insert the message currently being replied to in the message being
;composed. (inserts both header and body)
;This must be called from an active rmail.
;---------------------------------------------------------------------------
(defun
    (smail-insert-msg
        (save-excursion
            (set-mark)
            (if (error-occurred 
		    (yank-buffer (#msg-header-buf &rmail-message))
		    (insert-string "\n")
		    (yank-buffer (#msg-body-buf &rmail-message)))
                (error-message "There is no current message")
	    )
            (narrow-region)
	    (beginning-of-file)
            (error-occurred (re-replace-string "^" ">\t"))
	    (end-of-file)
            (widen-region)
        )
    )
)
;---------------------------------------------------------------------------
;smail-insert-body
;   Insert the message body (only) currently being replied to in the 
;message being composed.  This must be called from an active rmail.
;---------------------------------------------------------------------------
(defun
    (smail-insert-body
        (save-excursion
            (set-mark)
            (if (error-occurred 
		    (yank-buffer (#msg-body-buf &rmail-message)))
                (error-message "There is no current message")
	    )
            (narrow-region)
	    (beginning-of-file)
            (error-occurred (re-replace-string "^" ">\t"))
	    (end-of-file)
            (widen-region)
        )
    )
)
    
;---------------------------------------------------------------------------
;smail-get-field
;   Fetch a field from the current message header, insert it at dot.
;Only makes sense called with an active rmail.
;---------------------------------------------------------------------------
(defun
    (smail-get-field
        field-name field-contents
        (setq field-name (get-tty-string ": field name "))
        (save-excursion (temp-use-buffer (#msg-header-buf &rmail-message)
            (beginning-of-file)
            (setq case-fold-search 1)
            (re-search-forward (concat "^" field-name "[^\n:]*:[ \t]*"))
            (#smail-extend-field)
            (setq field-contents (region-to-string))
        ))
        (insert-string field-contents)
    )
)
    
; MICELLANEOUS FUNCTIONS ===================================================

;---------------------------------------------------------------------------
;smail-insert	^XI or ^U^XI
;   Insert a file or buffer in the current message.
;---------------------------------------------------------------------------
(defun
    (smail-insert
        $myinsert
        (setq
            $myinsert
            (arg 1 (if prefix-argument-provided "Buffer: " "File: "))
	)
	(if (confirm "Enclose insert in cut marks? ")
	    (progn 
		(insert-cut-marks)
		(set-mark)
		(insert-cut-marks)
		(exchange-dot-and-mark)
	    )
	)
        (if prefix-argument-provided
            (yank-buffer $myinsert)
            (insert-file $myinsert)
	)
    )
)

;---------------------------------------------------------------------------
;insert-cut-marks
;   Insert a line of cut marks before the current line.
;---------------------------------------------------------------------------
(defun
    (insert-cut-marks
        (beginning-of-line)
        (while (< (current-column) right-margin)
            (insert-string &smail-cut-mark)
	)
        (insert-character '\n')
    )
)
    
;---------------------------------------------------------------------------
;smail-filter
;   Filter the message to be sent through a command.
;---------------------------------------------------------------------------
(defun
    (smail-filter
	(goto-message-body &smail-current-message)
	(beginning-of-file)
	(set-mark)
	(end-of-file)
	(filter-region pipe-command)
    )
)

;---------------------------------------------------------------------------
;#smail-extend-field
;   If one is currently in a multi-line field, this will go to the end of it.
;Multi-line fields continuations are recognized by the fact that each line
;in them begins with a space or tab.
;---------------------------------------------------------------------------
(defun
    (#smail-extend-field
        (set-mark)
        (while (progn (end-of-line)
                      (looking-at "\n[ \t]"))
               (forward-character))
    )
)
    
;---------------------------------------------------------------------------
;smail-abort-send
;   Exit send-mail mode without sending the composed message.
;---------------------------------------------------------------------------
(defun
    (smail-abort-send
        (if (confirm "Abort the message (y/n)? ")
            (progn
                (setq &mail-send-ok 0)
		(setq recursive-edit-aborted 1)
		(if (recursion-depth)
		    (exit-emacs)
		)
	    )
	)
    )
)

;---------------------------------------------------------------------------
;smail-help
;   Get interactive help about the mail system.
;---------------------------------------------------------------------------
(defun
    (smail-help
	(use-typeout-window "*smail-help*"
	    (erase-buffer)
	    (insert-string 
"You are in smail mail-sending mode.\n\n"
"   General Commands\n"
"\n"
"	^C, ^X^S, ^X^F	    send mail.\n"
"	^], ^Xq, ^X^A	    abort smail, message saved but not sent.\n"
"\n"
"	^X?		    help\n"
"	^XI		    insert the contents of a file into the message\n"
"			    being composed.  If provided with a prefix\n"
"			    argument, inserts the contents of a buffer.\n"
"	^X|		    filter the message body through a command\n"
"\n"
"   Commands applicable when replying to a message\n"
"	^Xf		    get the contents of a header field\n"
"	^Xi		    insert the contents of the message being\n"
"			    replied to (headers and body)\n"
"	^Xb		    insert the body (only) of the message being\n"
"			    replied to.\n"
	    )
	    (beginning-of-file)
	)
    )
)

; OPTION-SETTING FUNCTIONS =================================================

;---------------------------------------------------------------------------
;mail-flag-option
;   This assumes we are looking at a .mailrc file. It takes an option name
;and looks for a set or unset of it anywhere in the file.
;---------------------------------------------------------------------------
(defun
    (mail-flag-option
        (beginning-of-file)
        (if (! (error-occurred (re-search-forward
                (concat "^unset\\b.*\\b" (arg 1) "\\b")
            )))
            (set (arg 1) 0)
        )
        (beginning-of-file)
        (if (! (error-occurred (re-search-forward
                (concat "^set\\b.*\\b" (arg 1) "\\b")
            )))
            (set (arg 1) 1)
        )
    )
)

;---------------------------------------------------------------------------
;mail-string-option
;   This assumes we are looking at a .mailrc file. It takes an option name
;and looks for a following token, to which the second argument is set. The
;follower may be separated by an = or whitespace or both.
;---------------------------------------------------------------------------
(defun
    (mail-string-option
        (beginning-of-file)
        (error-occurred
            (re-search-forward
                (concat "\\b" (arg 1) "\\b[ =\t]*\\([^ \t\n]*\\)"))
            (region-around-match 1)
            (set (arg 2) (region-to-string))
        )
    )
)

;---------------------------------------------------------------------------
;smail-read-options
;   Read a specified .mailrc-format file and interpret the options in it.
;---------------------------------------------------------------------------
(defun
    (smail-read-options
	$aliasname $aliasphrase
	(temp-use-buffer "*ScratchStuff*"
	    (setq needs-checkpointing 0)
	    (error-occurred
		(insert-file (arg 1 ": smail-read-options (from file) "))
		(mail-flag-option "askcc")
		(mail-flag-option "asksub")
		(mail-flag-option "bang")
		(mail-flag-option "metoo")
		(mail-string-option "record" "recordfile")
		(mail-string-option "cmd" "pipe-command")
		(beginning-of-file)
		(use-abbrev-table "smail")
		(while (! (error-occurred
				(re-search-forward
				   "^alias[ \t]*\\([^ \t]*\\)[ \t]*\\(.*\\)")))
			(region-around-match 1)
			(setq $aliasname (region-to-string))
			(region-around-match 2)
			(setq $aliasphrase (region-to-string))
			(define-hooked-local-abbrev
			    $aliasname $aliasphrase "#smail-abbrev-hook")
		)
	    )
	)
    ))

; smail.ml ends here -------------------------------------------------------



;---------------------------------------------------------------------------
;smail-to
;   Recursive-edit the addressees field of the current messages.
;---------------------------------------------------------------------------
;(defun
;    (smail-to 
;        (field-mode "To:" "^Message-Id:.*\n\\|^From:.*\n" 1)
;    )
;)
; 
;---------------------------------------------------------------------------
;smail-subject
;   Edit the subject field of the current message.
;---------------------------------------------------------------------------
;(defun
;    (smail-subject
;        (field-mode "Subject:" "^To:.*\n\\|^From:.*\n" 0)
;    )
;)
;
;---------------------------------------------------------------------------
;smail-cc
;   Edit a carbon-copy list. Create one following the "Subject:" or "To:"
;field if it does not exist. Abbreviations are enabled.
;---------------------------------------------------------------------------
;(defun
;    (smail-cc
;        (field-mode "Cc:" "^Subject:.*\n\\|^To:.*\n" 1)
;    )
;)
;-----------------------------------------------------------------------------
;smail-header
;   If any of the arguments to (insert-header-template) are not given,
; ask the user for the corresponding field.
;-----------------------------------------------------------------------------
;(defun
;    (smail-header               
;        ; Now decide what field to edit
;        (if
;            (= $sm-dest "")                (to-context)
;            (& asksub (= $sm-subj ""))     (subject-context)
;            askcc			   (cc-context)
;	    (smail-header-exit)
;        )
;    )
;    (smail-header-exit
;	(error-occurred (remove-local-binding &next-field "newline"))
;	(error-occurred (remove-local-binding &next-field 
;					      "newline-and-indent"))
;	(error-occurred (remove-local-binding &next-field "write-file-exit"))
;    )
;)
;
;---------------------------------------------------------------------------
;to-context
;    Edit the "To: " field, set up chaining to the next one.
;---------------------------------------------------------------------------
;(defun
;    (to-context
;       
;        (setq mode-string "addresses") (sit-for 0)
;        (setq &next-field
;            (if
;                asksub  "subject-context"
;                askcc   "cc-context"
;                1       "smail-header-exit"
;            )
;        )
;        (smail-to)
;    )
;)
;
;---------------------------------------------------------------------------
;subject-context
;   Edit the "Subject: " field, set up chaining to the next one.
;---------------------------------------------------------------------------
;(defun
;    (subject-context
;       
;        (setq mode-string "subjuct") (sit-for 0)
;        (setq &next-field
;            (if
;                 askcc "cc-context"
;                 1     "smail-header-exit"
;            )
;        )
;        (smail-subject)
;    )
;)
;
;---------------------------------------------------------------------------
;cc-context
;   Edit the "Cc: " field, set up chaining to the message edit.
;---------------------------------------------------------------------------
;(defun
;    (cc-context
;        (setq mode-string "Mail carbons") (sit-for 0)
;	(setq &next-field "smail-header-exit")
;        (smail-cc)
;    )
;)
;
;---------------------------------------------------------------------------
;smail-message
;   Exit field-edit mode and move to the end of the message.
;---------------------------------------------------------------------------
;(defun
;    (smail-message
;        ; now let the user edit the message body
;        (message
;                "Type ^C to send the message; ^X^A to abort; ^X? for help.")
;        (recursive-edit)
;    )
;)
;
;---------------------------------------------------------------------------
;field-mode
;   Set up to edit the field (arg 1). Create one if it is not present. The
;second argument is the name of the field this field should follow.
;The third argument controls whether abbreviations are enabled.
;---------------------------------------------------------------------------
;(defun
;    (field-mode
;        (setq &last-loc (dot))
;        (beginning-of-file)
;        (if (error-occurred (re-search-forward (concat "^" (arg 1) ".*")))
;            (progn
;                (error-occurred (re-search-forward (arg 2)))
;                (insert-string (concat (arg 1) " \n"))
;                (backward-character)
;            )
;        )
;        (setq &field-loc (dot))
;        (setq abbrev-mode (arg 3))
;    )
;)
;
;---------------------------------------------------------------------------
;field-exit
;   This is invoked if we hit exit keys while the field keymap is enabled.
;It restores the normal message keymap. It will delete the entered field
;if it contains only whitespace.
;---------------------------------------------------------------------------
;(defun
;    (field-exit
;        (if abbrev-mode (field-abbrev-hook))
;        (setq abbrev-mode 0)
;        (use-local-map "@smail-body-keymap")
;        (goto-character &field-loc)
;        (beginning-of-line)
;        (if (looking-at (concat "[A-Za-z0-9_]*:[ \t]*\n"))
;            (progn
;                (beginning-of-line)
;                (kill-to-end-of-line)
;                (kill-to-end-of-line)
;            )
;        )
;        (goto-character &last-loc)
;	(funcall &next-field)
;    )
;)
;
