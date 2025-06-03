; berkmail.ml	emacs mail system
; 
;		Copyright (c) 1988 Unipress Software, Inc.
;
;SYNOPSIS
;
; The berkmail library is based on a mailer used at the University of
; California at Berkeley.  The command mail checks your mailbox file for
; new mail.  If there is none, it prints "No mail" in the minibuffer and
; returns to what you were doing.  If you do have new mail, it enters a
; mail reading mode in which there are two windows on the screen.  One
; window displays the headers of the messages in your mailbox; one of the
; messages (initially the first one) is designated the current message and
; is displayed in the other window.  In mail reading mode, keys are bound
; to commands to scroll the current message forward and backward, to read
; the next message or the previous message, and to delete the current
; message (see below).
; 
; The format of the message headers will look like this:
; ----------------------------------------------------------------
; DA1	random!path!host!user	Fri Oct 18 12:44:24 1985   "yo mama"
; > 2	another!path!host!user  Fri Oct 18 18:02:00 1985   ""
; H 3	yet!another!different   Fri Oct 18 18:56:13 1985   "sheep in my office"
; . 4   turist                  Sat Oct 19 02:37:55 1985   "new Emacs features"
; -----------------------------------------------------------------
; 
; The cursor (">") is at the current message, message number 2.  Message
; number 1 is marked Deleted and Answered, and message number 3 is being
; Held (see below for a description of these commands).  Message number 4
; is still unread, as shown by the period.
; 
; The next field after the message number in each header contains as much
; of the pathname of the sender as will fit in the field; the following
; field contains the day, date, and time the message was received; and the
; last field contains the subject, in quotation marks.  If there is no
; subject, the field will simply display "".
; 
; The command send-mail creates a window with a special buffer used for
; constructing a message.  It starts you out with a To:  header, which you
; can then fill in.  When you type a carriage return, that header is
; completed and a Subject:  header is offered on the next line.  After you
; end the Subject:  line, also with a carriage return, it inserts a blank
; line and lets you type the message body.  If you type nothing in the
; Subject:  line, that header disappears, and the message is sent without a
; subject.  To send the message, type ^C to exit the recursive edit.
; 
; KEY BINDINGS
; 
; The commands used to manipulate messages in the mailbox are similar to
; regular Emacs commands:
; 
; p, ^P	            mail-backward: move to the previous message and display it 
; n, ^J, ^N, ^M	    mail-forward: move to the next message and display it 
; <		    mail-first-message:  move to the first message and 
;		    display it 
; >		    mail-last-message:  move to the last message and 
;		    display it 
; [SPACE], f	    mail-next-page:  display the next page of the 
;		    current message 
; b, ^H		    mail-previous-page:  display the previous page of 
;		    the current message 
; s, o		    mail-append-to-file:  append the current message 
;		    to a file (you will be prompted for a filename) 
; d, [DELETE]	    mail-delete-current:  delete the current message.  
;		    Messages marked as deleted in the mailbox will not 
;		    actually disappear until you exit the mail session.
; u		    mail-undelete-current:  undelete the current message 
;		    (undoes the effects of d, above) 
; e		    mail-edit-message:  edit the current message 
; g		    mail-goto-message:  goto message (you will be prompted 
;		    for the message number) 
; h		    mail-hold-current:  hold the current message.  
;		    When you exit the mail session, it will not append 
;		    the message to your mailbox, but will treat it as though
;		    it were unread, saving it for the next mail session.  
; r		    mail-reply-1:  reply to the current message and include
;		    everyone who received it in the address. This puts you 
;		    into send-mail mode (see above), and constructs a 
;		    To:  header for you out of the return path in the 
;		    current message (the guess at the header is not always 
;		    perfect, and you may need to edit it).  The message you 
;		    are answering is displayed in the other window and can 
;		    be accessed and edited using regular Emacs commands.  The
;		    command ^X-i inserts the text of the current message 
;		    into your response.
; R		    mail-reply-2:  same as above, except the reply is only
;		    to the sender.
; m		    send-mail:  this puts you into send-mail mode with 
;		    an empty To:  header (see above).  
; ^X-q		    mail-abort:  Abort this message without sending it 
;		    (you will be asked for confirmation).  
; q		    exit-emacs:  quit the mail session.  All read
;		    messages are appended to a file in your home directory 
;		    called "mbox", unless they have been deleted; unread 
;		    messages remain in the mail spool and will reappear 
;		    in the next mail session.  
; x		    mail-oops-i-didnt-mean-it: exit the mail session (you
;		    will be asked for confirmation).  You will then see 
;		    a message notifying you that your mail spool has been 
;		    modified and asking if you wish to overwrite it.  Saying 
;		    "yes" will save all your messages, read and unread,
;		    for the next session; saying "no" will dispose of all 
;		    the messages in the spool, read and unread, including 
;		    any mail you may have received since the mail session 
;		    was started.  
; !		    line-to-top-of-window
; +		    mail-directory-+:  scrolls one page forward in the list
;		    of message headers
; -		    mail-directory--:  scrolls one page backward in the
; 	            list of message headers
; ^L		    redraw-display
; :		    execute-extended-command 
; ?		    mail-help:  print out a very limited list of 
;		    command options
;
;SEE ALSO
;
; Mail(1)		Berkeley Unix Documentation
; Mail User's guide	Berkeley Unix Documentation
;
;SYSTEMS
;
;	4.1bsd, 4.2bsd, Unisoft System V
;
;FILES
;
; 	user's mail spool file	(normally /usr/spool/mail)
;	message temp directory	(normally /usr/tmp/m-<userid>)
;
;BUGS
;
;	Extracting the messages from the spool file into separate files
;	and collecting them back can be excruciatingly slow.
;
;	The spool file is not locked in any way, so the mailer
;	and berkmail interfere with each other.
;
;	berkmail really ought to send things through Mail instead of
;	sendmail, to expand local .mailrc aliases.
;LATER
;
;	For speed, use database functions to store/retrieve messages
;	instead of exploding the mail file into separate files for each
;	message.
;
;HISTORY
; {6}   17-Aug-89 Joe Miklojcik at unipress
;       Preliminary fixes to make mail work under V2.20.  Needs more to work
;	with windows.
; 
; {5}	18-Feb-86  Wendy Nather at unipress
; 	Added some badly needed documentation.
; 
; {4}	 5-Dec-84  Mike Gallaher at unipress
; 	Added code for Berkeley 4.1bsd and System V.  Added the
;	&mail-force-slowmail variable to keep System V happy.
;
; {3}	28-Nov-84  Mike Gallaher at unipress
;	replaced absolute path names by variables &mail-mailer-prog,
;	&mail-spool-dir, &mail-temp-prefix.  On some systems the mail
;	spool directory is protected so that users can't remove their
; 	mail files, so instead of unlinking the spool file when we've
;	read it, make it empty.  Also, to see if new mail has arrived,
;	(in mail-exit) check to see if spool file is empty as well as
;	checking to see	if it exists.
;
; {2}	28-Nov-84  Andrew Scott Beals at bedford
;	added mail-append-to-file
;
; {1}	The epoch  Chris Torek at maryland
;	Created.
;----------------------------------------------------------------------

;
; *SYSTEM-DEPENDENT* definitions
;
; &mail-mailer-prog	is the name of the program that will be used to send
;			the mail, along with any flags it should always get
;			for sending mail.  If the metoo .mailrc flag is set,
;			the flag given by &mail-metoo-flag will be appended to
;			this string.
;
;
(setq-default &mail-force-slowmail	(! use-async-processes))
(setq-default &mail-mailer-prog	"/bin/mail ")
(setq-default &mail-metoo-flag	"")
(setq-default &mail-temp-prefix	"/usr/tmp/m-")
(setq-default &mail-spool-dir	"/usr/mail/")
(if (! (file-is-directory &mail-spool-dir))
    (setq &mail-spool-dir "/usr/spool/mail/")
)

(if sys_4.2bsd
	(progn		; Berkeley 4.2bsd definitions
	    ; BEWARE: invoking sendmail directly (first line here) avoids
	    ; problems with ".." appearing in messages (troff files are full
	    ; of this), but mail sent when su'ed to root has "root" as the
	    ; from and reply-to addresses.  Using /bin/mail sets the from
	    ; and reply-to to the real person even if they are su'ed;
	    ; however, then messages with ".." may be truncated.
	    ; 
;	    (setq-default &mail-mailer-prog	"/usr/lib/sendmail -oi -os ")
;	    (setq-default &mail-metoo-flag	"-om ")
	)
    sys_4.1bsd
	(progn		; Berkeley 4.1bsd definitions 
;	    (setq-default &mail-mailer-prog	"/etc/delivermail -i -s -p ")
	)
)
; 
;  End of -SYSTEM-DEPENDENT- code
; 
(setq-default mail-unum 0)	; Unique number

(defun (mail	tempfile msgn spoolfile metoo record recordfile holdall
		systempath oops-I-didnt-mean-it slowmail
	(save-window-excursion
	(setq tempfile (concat &mail-temp-prefix (users-login-name)))
 	(if (file-exists tempfile)
	    (error-message (concat tempfile " exists -- aborted"))
	)
	(setq holdall prefix-argument-provided)
	(if holdall
	    (setq spoolfile (get-tty-file ": mail (from file) "))
	    (setq spoolfile (concat &mail-spool-dir (users-login-name)))
	)
	(setq oops-I-didnt-mean-it 0)
	(message "Reading...")
	(pop-to-buffer "%berkmail%")
	(setq needs-checkpointing 0)
	(auto-fill-mode 0)
	(use-local-map "@berkmail-commands-keymap")
	(pop-to-buffer "Message")
	(setq needs-checkpointing 0)
	(error-occurred (read-file spoolfile))
	(set-mark) ; hack to make the filter-region work
	(if (is-last-line)
	    (progn
		  (filter-region (concat "rm -rf " tempfile))
		  (message "No mail.")
	    )
	    (progn
		(set-mark)
		(filter-region (concat "rm -rf " tempfile ";mkdir " tempfile))
		(filter-region (concat "chmod 700 " tempfile))
		(append-to-file (concat tempfile "/MAIL"))
		(setq msgn 1)
		(save-excursion
		(temp-use-buffer "*scratch*")
		(setq needs-checkpointing 0)
		(erase-buffer)	    ; {3} make spoolfile empty
		(write-named-file spoolfile))
		(while (! (eobp))
		    (if (error-occurred (search-forward "\n\nFrom "))
			(end-of-file)
			(provide-prefix-argument 5 (backward-character))
		    )
		    (narrow-region)
		    (error-occurred (mail-extract-header msgn))
		    (copy-region-to-buffer "*scratch*")
		    (save-excursion
			(temp-use-buffer "*scratch*")
			(write-named-file (concat tempfile "/" msgn))
		    )
		    (setq msgn (+ msgn 1))
		    (widen-region)
		    (set-mark)
		)
		(mail-set-vars)
		(delete-buffer "*scratch*")
		(pop-to-buffer "%berkmail%")
		(beginning-of-file)
		(mail-select-current)
		(message "Type ^C to exit, ? for help")
		(error-occurred
		    (setq @editor-description (concat
"Editing outgoing mail message\n"
"This recursive edit was entered by the send-mail function in the\n"
"berkmail package.  When you type " (where-is-bound "exit-emacs")
" to exit, the message\n"
"will be sent and the screen will be restored to the way it was\n"
"before send-mail was invoked.\n"
		    ))
		    (recursive-edit)
		)
		(if oops-I-didnt-mean-it
		    (progn
			(read-file (concat tempfile "/MAIL"))
			(end-of-file)
			(error-occurred (insert-file spoolfile))
			(write-named-file spoolfile)
			(error-occurred (read-file spoolfile))
		    )
		    (progn
			(message-for 0 "...exiting...")
			(mail-exit)
		    )
		)
		(set-mark)
		(filter-region (concat "rm -rf " tempfile))
	    )
	)
	(delete-buffer "Message")
	(delete-buffer "%berkmail%")
	)
	(novalue)
       )
)

(defun (mail-extract-header	date subj
	(save-excursion
	    (beginning-of-file)
	    (if (error-occurred (re-search-forward "^From [^ \t]* \\(.*\\)"))
		(setq date "")
		(progn
		    (region-around-match 1)
		    (setq date (region-to-string))
		)
	    )
	    (if (error-occurred (re-search-forward "^Subject: \\(.*\\)"))
		(setq subj "")
		(progn
		    (region-around-match 1)
		    (setq subj (region-to-string))
		)
	    )
	    (pop-to-buffer "%berkmail%")
	    (end-of-file)
	    (insert-string ".  ")         ; Status area
	    (insert-string (arg 1))
	    (slide-to-column 8)
	    (insert-string 
                   (substr (mail-originator) 1 (- 25 (current-column))))
	    (slide-to-column 26)
	    (insert-string (substr date 1 (- 54 (current-column))))
	    (slide-to-column 55)
	    (insert-character '"')
	    (insert-string (substr subj 1 (- 78 (current-column))))
	    (insert-character '"')
	    (insert-character '\^j')
	)
       )
)

(defun (mail-originator	    whofrom whormt fromrempattern frompattern
	(setq fromrempattern "^>*From \\([^ \t]*\\) .* remote from \\(.*\\)")
	(setq frompattern    "^From \\([^ \t]*\\) \\(.*\\)")
	(save-excursion
	    (pop-to-buffer "Message")
	    (beginning-of-file)
	    (setq whormt "")
	    (setq systempath "")
	    (while (! (error-occurred (re-search-forward fromrempattern)))
		(region-around-match 1)
		(setq whormt (region-to-string))
		(region-around-match 2)
		(setq systempath (concat systempath (region-to-string) "!"))
	    )
	    (beginning-of-file)
	    (if (error-occurred (re-search-forward frompattern))
		(setq whofrom "[unknown]")
		(progn
		    (region-around-match 1)
		    (setq whofrom (region-to-string))
		)
	    )
	    (concat systempath (if (= whofrom "uucp") whormt whofrom))
	)
       )
)

(defun (mail-number	i j
	(setq j 0)
	(if (! (eobp))
	    (save-excursion
		(beginning-of-line)
		(provide-prefix-argument 3 (forward-character))
		(while (& (>= (setq i (following-char)) '0') (<= i '9'))
		    (setq j (+ (* j 10) (- i '0')))
		    (forward-character)
		)
	    )
	)
	j
       )
)

(defun (mail-select-current	j
	(setq j (mail-number))
	(pop-to-buffer "Message")
	(if j
	    (read-file (concat tempfile "/" j))
	    (erase-buffer)
	)
	(mail-set-mode)
	(pop-to-buffer "%berkmail%")
	(setq mode-line-format (concat "Mail Directory: message # "
				       j " of " (- msgn 1)
				       (if (= global-mode-string "") " "
					   "  -  %M")
			       )
	)
	(if (looking-at "\\.")
	    (save-excursion
		(delete-next-character)
		(insert-character mail-default-mark)
	    )
	)
       )
)

(defun (mail-set-mode
	(save-excursion
	    (pop-to-buffer "Message")
	    (end-of-file)
	    (if (! (dot-is-visible))
		(while (| (= (preceding-char) ' ') 
			  (= (preceding-char) '\t')
			  (= (preceding-char) '\n')
		       )
		    (backward-character)
		)
	    )
	    (if (dot-is-visible)
		(setq mode-line-format "%b%*  %f  %[%p%]  (%m)")
		(setq mode-line-format "%b%*  %f  %[%p%]  (%m)  --More--")
	    )
	)
       )
)

(defun (mail-help
    (message "n-ext, p-revious, d-elete, h-old, f-orward, b-ackward")
  )
)

(defun (mail-forward
    (if (eobp)
       (message "No more messages")
       (progn
         (next-line)
	 (mail-select-current)
       )
    )
  )
)

(defun (mail-backward
    (if (bobp)
       (message "At first message")
       (progn
	 (previous-line)
	 (mail-select-current)
       )
    )
  )
)

(defun (mail-edit-message
    (if (eobp)
      (message "I see no message here.")
      (progn
        (save-window-excursion
          (pop-to-buffer "Message")
          (setq mode-line-format "%b%*  %f  %[%p%]  (%m)")
          (recursive-edit)
        )
	(mail-select-current)
      )
    )
  )
)

(defun (mail-goto-message n
    (setq n (get-tty-string "Goto message: "))
    (beginning-of-file)
    (provide-prefix-argument (- n 1) (next-line))
    (mail-select-current)
  )
)   

(defun (mail-first-message
    (beginning-of-file)
    (mail-select-current)
  )
)

(defun (mail-last-message
    (end-of-file)
    (previous-line)
    (mail-select-current)
  )
)
 
(defun (mail-directory-+
    (next-page)
    (sit-for 0)		; This fixes a bug.
    (mail-select-current)
  )
)

(defun (mail-directory--
    (previous-page)
    (sit-for 0)		; Same bug.
    (mail-select-current)
  )
)

(defun (mail-delete-current
    (if (! (eobp))
       (save-excursion
         (beginning-of-line)
         (insert-character 'D')
         (delete-next-character)
       )
    )
  )
)

(defun (mail-hold-current
    (if (! (eobp))
       (save-excursion
         (beginning-of-line)
         (insert-character 'H')
	 (delete-next-character)
       )
    )
  )
)

(defun (mail-undelete-current
    (if (! (eobp))
       (save-excursion
	 (beginning-of-line)
	 (insert-character ' ')
	 (delete-next-character)
       )
    )
  )
)

(defun (mail-oops-I-didnt-mean-it
    (message "Sure you want to exit? ")
    (if (= 'y' (get-tty-character))
       (progn
	 (message "Sure you want to exit? yes")
	 (setq oops-I-didnt-mean-it 1)
	 (exit-emacs)
       )
    )
    (message "Continue")
  )
)

(defun (mail-exit	i del holdthis held newmail
    (pop-to-buffer "%berkmail%")
    (beginning-of-file)
    (setq held 0)
    (while (! (eobp))
      (setq i (mail-number))
      (beginning-of-line)
      (setq del (looking-at "D"))
      (setq holdthis (| holdall (looking-at "H\\|\\.")))
      (setq held (| held holdthis))
      (if (! del)	; Not deleteing.  Hold or save?
         (progn
	   (pop-to-buffer "Message")
           (read-file (concat tempfile "/" i))
	   (append-to-file (if holdthis (concat tempfile "/0") "~/mbox"))
	   (pop-to-buffer "%berkmail%")
         )
      )
      (next-line)
    )
    (pop-to-buffer "Message")
    (erase-buffer)					; {3}
    (if held
       (progn
	 (setq newmail (| (error-occurred (read-file spoolfile))
			  (= (bobp) (eobp))))
	 (error-occurred (insert-file (concat tempfile "/0")))
	 (write-named-file spoolfile)
	 (error-occurred (read-file spoolfile))
       )
       (setq newmail (| (error-occurred (read-file spoolfile))
			(= (bobp) (eobp))))
    )
    (if (! newmail)
       (message "New mail has arrived.")
    )
  )
)

(defun (mail-next-page
    (pop-to-buffer "Message")
    (next-page)
    (scroll-one-line-down)
    (mail-set-mode)
    (pop-to-buffer "%berkmail%")
  )
)

(defun (mail-prev-page
    (pop-to-buffer "Message")
    (previous-page)
    (if (! (save-excursion (beginning-of-file) (dot-is-visible)))
       (scroll-one-line-up)
    )
    (mail-set-mode)
    (pop-to-buffer "%berkmail%")
  )
)

(defun (mail-reply-1
    (mail-reply 1)		; normal reply
  )
)

(defun (mail-reply-2
    (mail-reply 0)		; reply to sender
  )
)

(defun (mail-reply	    subject dests ccs
    (setq subject "")
    (setq dests "")
    (setq ccs "")
    (if (eobp)
       (message "Reply to what???")
       (save-window-excursion
	 (pop-to-buffer "Message")
	 (beginning-of-file)
	 (error-occurred
           (re-search-forward "^Subject:[ \t]*")
	   (set-mark)
	   (end-of-line)
           (setq subject (region-to-string))
         )
	 (beginning-of-file)
	 (setq dests (mail-originator))
	 (if (arg 1)
	    (progn
	      (beginning-of-file)
	      (error-occurred
	        (re-search-forward "^To:[ \t]*")
	        (set-mark)
	        (end-of-line)
	        (setq dests (concat dests (mail-extract-whoto (region-to-string))))
              )
	      (beginning-of-file)
	      (error-occurred
	        (re-search-forward "^Cc:[ \t]*")
	        (set-mark)
	        (end-of-line)
	        (setq ccs (mail-extract-whoto (region-to-string)))
              )
            )
         )
	 (pop-to-buffer "send-mail")
	 (setq case-fold-search 1)
	 (erase-buffer)
	 (insert-string "To: ")
	 (insert-string dests)
	 (newline)
	 (insert-string "Subject: ")
	 (if (!= subject "")
            (insert-string subject)
         )
	 (newline)
	 (if (!= ccs "")
	    (progn
	      (insert-string "Cc:")
	      (insert-string ccs)
	      (newline)
            )
         )
	 (newline)
	 (if (= subject "")
            (mail-subject)
         )         
	 (if (mail-send 1)
	    (progn
	      (temp-use-buffer "%berkmail%")
	      (beginning-of-line)
	      (forward-character)
	      (delete-next-character)
	      (insert-character 'A')
            )
         )
       )
    )
  )
)

(defun (mail-extract-whoto	iam list temp remains char localpath
    (setq list "")
    (setq temp "")
    (setq localpath "")
    (setq remains (concat (arg 1) " "))
    (setq iam (users-login-name))
    (while (!= remains "")
      (setq char (substr remains 1 1))
      (setq remains (substr remains 2 1000))
      (if (= char "!")
	 (progn
	   (setq localpath (concat localpath temp char))
	   (setq temp "")
         )
         (if (| (= char " ") (= char "\t"))
            (progn
	      (if (& (!= temp "") (!= temp iam))
		 (setq list (concat list " " (if (= systempath localpath) "" (concat systempath localpath)) temp))
              )
	      (setq temp "")
	      (setq localpath ""))
	      (setq temp (concat temp char))
         )
      )
    )
    list
  )
)

(defun (send-mail	metoo record recordfile readmail slowmail
    (save-window-excursion
      (mail-set-vars)
      (delete-buffer "*scratch*")
      (pop-to-buffer "send-mail")
      (setq case-fold-search 1)
      (erase-buffer)
      (insert-string "To: ")
      (newline)
      (newline)
      (mail-to)
      (mail-send 0)
    )
    (novalue)
  )
)

(defun (mail-send	mail-do-send readmail mail-send-aborted
    (setq readmail (arg 1))
    (setq mode-string "<mail>")
    (setq mail-do-send 1)
    (setq mail-send-aborted 0)
    (local-bind-to-key "mail-to"                "\^xt")
    (local-bind-to-key "mail-to"                "\^x\^t")
    (local-bind-to-key "mail-append"            "\^xa")
    (local-bind-to-key "mail-cc"                "\^xc")
    (local-bind-to-key "mail-subject"           "\^xs" "\^x\^s")
    (local-bind-to-key "mail-insert"            "\^xi" "\^xm")
    (local-bind-to-key "exit-emacs"             "\^c")
    (local-bind-to-key "mail-abort"             "\^xq")
    (local-bind-to-key "mail-run-spell-program" "\^x?")
    (message "Hit ^C to send, ^Xq to abort")
    (temp-use-buffer "MailSpell"
      (setq needs-checkpointing 0)
    )
    (while mail-do-send
	(error-occurred
	    (setq @editor-description (concat
"Editing outgoing mail message\n"
"This recursive edit was entered by the send-mail function in the\n"
"berkmail package.  When you type " (where-is-bound "exit-emacs")
" to exit, the message\n"
"will be sent and the screen will be restored to the way it was\n"
"before send-mail was invoked.\n"
		    ))
		    (recursive-edit)
		    (if recursive-edit-aborted
			(setq mail-do-send 0)
		    )
	)
	(if mail-do-send
	   (mail-send-mail)
	)
    )
    (error-occurred (delete-buffer "send-mail"))
    (error-occurred (delete-buffer "MailSpell"))
    (if unlink-checkpoint-files
	(error-occurred (delete-file (map-file-name "send-mail"
					    checkpoint-name-template)))
    )
    (! mail-send-aborted)
  )
)

(defun (mail-to
    (mail-to-1)
    (setq left-margin 10)
    (local-bind-to-key "mail-subject" "\^M")
  )
)

(defun (mail-to-1
    (beginning-of-file)
    (if (error-occurred (re-search-forward "^To:.*"))
       (progn
         (insert-string "To: \n")
         (backward-character)
       )
    )
  )
)

(defun (mail-subject
    (beginning-of-file)
    (if (error-occurred (re-search-forward "^Subject:.*"))
       (progn
         (re-search-forward "^To:.*\n")
         (insert-string "Subject: \n")
	 (backward-character)
       )
    )
    (setq left-margin 10)
    (local-bind-to-key "mail-subject-cr" "\^m")
  )
)

(defun (mail-subject-cr
    (beginning-of-file)
    (if (! (error-occurred (re-search-forward "^Subject:")))
       (if (looking-at "[ \t]*\n")
	  (progn
	    (beginning-of-line)
	    (kill-to-end-of-line)
            (kill-to-end-of-line)
          )
       )
    )
    (mail-append)
  )
)

(defun (mail-cc-cr
    (beginning-of-file)
    (if (! (error-occurred (re-search-forward "^Cc:")))
       (if (looking-at "[ \t]*\n")
	  (progn
	    (beginning-of-line)
	    (kill-to-end-of-line)
            (kill-to-end-of-line)
          )
       )
    )
    (mail-append)
  )
)

(defun (mail-abort
    (message "Do you really want to abort?")
    (if (!= 'y' (get-tty-character))
       (message "Continue")
       (progn
         (message "Aborted.")
	 (setq mail-do-send 0)
	 (setq mail-send-aborted 1)
	 (exit-emacs)
       )
    )
  )
)

(defun (mail-append
    (end-of-file)
    (setq left-margin 1)
    (remove-local-binding "\^m")
  )
)

(defun (mail-cc
    (beginning-of-file)
    (if (error-occurred (re-search-forward "^Cc:.*"))
       (progn
         (re-search-forward "\n\n\\|^To:.*\n.")
         (backward-character)
         (backward-character)
         (if (looking-at "\nSubject:[ \t]*")
	    (progn
              (forward-character)
              (end-of-line)
            )
         )
         (insert-string "\nCc: ")
       )
    )
    (local-bind-to-key "mail-cc-cr" "\^m")
  )
)

(defun (mail-insert
    (if readmail
       (progn
	 (mail-append)
	 (save-excursion
	   (if (! (eolp))
              (newline)
           )
	   (insert-string "________________________________\n")
	   (yank-buffer "Message")
	   (delete-previous-character)
	   (insert-string "________________________________\n\n")
         )
	 (re-replace-string "^From \\|^Date:" ">&")
       )
       (message "What ARE you talking about?")
    )
  )
)

(defun (mail-run-spell-program
    (message "Running ""spell""...")
    (save-excursion
      (temp-use-buffer "MailSpell")
      (erase-buffer)
      (pop-to-buffer "send-mail")
      (beginning-of-file)
      (if (error-occurred (re-search-forward "^Cc:.*"))
	 (if (error-occurred (re-search-forward "^Subject:.*"))
	    (mail-to-1)
         )
      )
      (forward-character)
      (set-mark)
      (end-of-file)
      (append-region-to-buffer "MailSpell")
      (temp-use-buffer "MailSpell")
      (beginning-of-file)
      (set-mark)
      (end-of-file)
      (filter-region "/usr/bin/spell")
      (if (buffer-size)
         (pop-to-buffer "MailSpell")
	 (message "No spelling errors")
      )
    )
    (novalue)
  )
)

(defun (mail-send-mail	    addresses end mail-command
    (save-excursion
      (beginning-of-file)
      (setq end (if (error-occurred (re-search-forward "^$"))
                   (buffer-size)
		   (dot)
                )
      )
      (beginning-of-file)
      (setq addresses "")
      (re-search-forward "^To:[ \t]*")
      (if (< (dot) end)
	 (progn
	   (set-mark)
	   (end-of-line)
	   (setq addresses (region-to-string))
         )
      )
      (beginning-of-file)
      (error-occurred
        (re-search-forward "^Cc:[ \t]*")
	(if (< (dot) end)
	   (progn
	     (set-mark)
	     (end-of-line)
	     (setq addresses (concat addresses " " (region-to-string)))
           )
        )
      )
      (temp-use-buffer "*scratch*")
      (setq needs-checkpointing 0)
      (erase-buffer)
      (insert-string addresses)
      (beginning-of-file)
      (error-occurred (re-replace-string "\t\\|," " "))
      (error-occurred (re-replace-string "  *" " "))
      (error-occurred (replace-string "!" "\\!")); quote !s for csh
      (set-mark)
      (end-of-file)
      (setq addresses (region-to-string))
      (delete-buffer "*scratch*"))
      (if (| (= addresses "") (= addresses " "))
	 (message "No destination!?")
	 (save-excursion
	   (message "Message queued for sending")
	   (end-of-file)
	   (if (! (bolp)) (newline))
	      (beginning-of-file)
	      (if record
		 (progn
		   (insert-string (concat "From " (users-login-name) " " (current-time)))
		   (newline)
		   (end-of-file)
		   (newline)
		   (if (error-occurred (append-to-file recordfile))
		  	(message "Could not append to " recordfile)
                   )
		   (delete-previous-character)
		   (beginning-of-file)
		   (kill-to-end-of-line)
		   (kill-to-end-of-line)
                 )
              )
	      (set-mark)
	      (end-of-file)
	      (setq mail-command (concat
		    &mail-mailer-prog 
		    (if metoo &mail-metoo-flag "")
		    addresses
	      ))
	      (if slowmail	; ick.
		 (progn
		   (filter-region mail-command)
		   (if (buffer-size)
		      (progn
		 	(beginning-of-file)
		  	(set-mark)
			(error-occurred (re-replace-string "\n\n* *" "; "))
			(end-of-line)
			(message (region-to-string))
			(erase-buffer)
			(yank-from-killbuffer)
                      )
		      (setq mail-do-send 0)
                   )
                 )
		 (progn $ufile $deliverybuf
		   (++ mail-unum)
	           (setq $ufile (concat "/tmp/email"
					    (users-login-name)
					    mail-unum)
                   )
		   (write-named-file $ufile)
		   (setq $deliverybuf (concat "_mail-deliver" mail-unum "_"))
		   (start-filtered-process
		       (concat mail-command
				   "<"
				   $ufile
				   ";/bin/rm "
				   $ufile)
		       $deliverybuf
		       "mail-delivery-error"
		       "nothing"
                   )
	           (setq mail-do-send 0)
		   (temp-use-buffer $deliverybuf
		       (setq needs-checkpointing 0)
		   )
                 )
              )
         )
      )
  )
)

(defun  (mail-delivery-error
    (temp-use-buffer (sending-process)
       (end-of-file)
       (insert-string (process-output))
       (beginning-of-file)
       (error-occurred (re-replace-string "Mail in .*\\.\n" ""))
       (beginning-of-file)
       (if (! (error-occurred (re-search-forward "User unknown\\|Service unavailable\\|Can't create output")))
  	  (progn
            (pop-to-buffer (sending-process))
	    (message "Mail: just got wind of an error...")
          )
       )
    )
  )
)

(defun (mail-set-vars
    (temp-use-buffer "*scratch*")
    (setq needs-checkpointing 0)
    (error-occurred
      (read-file "~/.mailrc")
      (setq metoo (! (error-occurred (re-search-forward "[ \t]metoo[ \t\n]"))))
      (beginning-of-file)
      (setq slowmail (! (error-occurred
                          (re-search-forward "[ \t]slowmail[ \t\n]")
                        )
                     )
      )
      (beginning-of-file)
      (setq record (! (error-occurred
			 (re-search-forward 
                           "[ \t]record[ \t]*=[ \t]*\\([^ \t\n]*\\)")
                      )
                   )
      )
      (if record
	 (progn
           (region-around-match 1)
	   (setq recordfile (region-to-string))
         )
      )
    )
    (setq slowmail (| slowmail &mail-force-slowmail))	; {4}
  )
)

(defun (mail-append-to-file	j
    (temp-use-file (get-tty-file "Append to what file? ")
	(setq needs-checkpointing 0)
	(end-of-file)
	(pop-to-buffer "%berkmail%"
	    (setq j (mail-number))
	)
	(insert-file (concat tempfile "/" j))
	(write-current-file)
    )
))

(setq-option-default mail-default-mark ' ')

(with-local-map "@berkmail-commands-keymap"
    (local-bind-to-key "exit-emacs"		"\^c" "q")
    (local-bind-to-key "redraw-display"		"\^l")
    (local-bind-to-key "mail-forward"		"n" "\^j" "\^m" "\^n")
    (local-bind-to-key "mail-backward"		"p" "\^p")
    (local-bind-to-key "mail-delete-current"	"d")
    (local-bind-to-key "mail-delete-current"     0177)
    (local-bind-to-key "mail-hold-current"       "h")
    (local-bind-to-key "mail-undelete-current"   "u")
    (local-bind-to-key "mail-next-page"           "f" " ")
    (local-bind-to-key "mail-prev-page"           "b" "\^h")
    (local-bind-to-key "mail-help"                "?")
    (local-bind-to-key "line-to-top-of-window"    "!")
    (local-bind-to-key "execute-extended-command" ":")
    (local-bind-to-key "mail-append-to-file"      "s" "o")
    (local-bind-to-key "mail-reply-1"             "r")
    (local-bind-to-key "mail-reply-2"             "R")
    (local-bind-to-key "send-mail"                "m")
    (local-bind-to-key "mail-goto-message"         "g")
    (local-bind-to-key "mail-first-message"        "<")
    (local-bind-to-key "mail-last-message"         ">")
    (local-bind-to-key "mail-directory-+"          "+")
    (local-bind-to-key "mail-directory--"          "-")
    (local-bind-to-key "mail-edit-message"         "e")
    (local-bind-to-key "mail-oops-I-didnt-mean-it" "x")
)
(novalue)
