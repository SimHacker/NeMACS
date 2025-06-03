; rmail.ml    facility for reading and answering electronic mail
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; Rmail is used for reading electronic mail.  The usual way to use rmail is
; to read from your regular mail spool (/usr/spool/mail/username on most Unix
; systems).  However, rmail can also be used to read mail from other
; already-created mailbox files.  Each of these mailbox files is called a
; folder.  See also smail.ml for a companion mail-sending package.
; 
;SYNOPSIS
;   rmail	calls up mail-reading mode
;   smail	sends mail message (see smail.ml)
;
;KEY BINDINGS
;   rmail-exit						^C
;   rmail-close-folder					q
;   rmail-switch-to-folder				ESC-s
;   rmail-list-folders					ESC-l
;   rmail-next-message		next-line		n
;   rmail-previous-message	previous-line		p
;   rmail-search-forward	search-forward		^S
;   rmail-search-reverse	search-reverse		^R
;   rmail-first-message		beginning-of-file	<
;   rmail-last-message		end-of-file		>
;   rmail-find-new-message	next-error		^n
;   rmail-goto-message		goto-line		g
;   rmail-skip						s
;   rmail-previous-page		backward-character	b
;   rmail-next-page		forward-character	f, <space>
;   rmail-delete-message				d
;   rmail-undelete-message				u
;   rmail-edit-message					e
;   rmail-append		append-to-file		a
;   rmail-copy						c
;   rmail-hold						h
;   rmail-holdall					ESC-h
;   rmail-classify					i
;   rmail-find-classified				l
;   rmail-query-exit		illegal-operation	^G
;   rmail-mail						m
;   rmail-reply						r
;   rmail-help						?
;   shell						!
;   execute-extended-command				:
; 
;  Message Buffer Key Bindings
; 
;   rmail-update-message	write-current-file	^x^s
;   rmail-quit-message					q
; 
;DESCRIPTION
; 
;Folders can be opened and closed.  Once a folder is opened, it is
;associated with a buffer and you can access that buffer at any time during
;the Emacs session, just as with any file you visit.
; 
;There are two types of folders:  the unix-style folder (one file containing
;many messages), and the rmail-style folder (a directory containing one
;file for each message, and a directory-listing file containing information
;about each message).   Two familiar examples of unix-style folders are
;the files ~/mbox and your mail spool file that is read with the
;mail(1) command.
; 
;Invoking Rmail
; 
;Rmail is initially invoked during an Emacs session by typing "ESC-x rmail".
;By default, rmail opens your &delivery-folder (the regular mail spool).
;You can open a different folder by invoking rmail with a prefix argument
;(^U-ESC-x rmail); you will then be prompted for the name of the folder.
;The procedure for specifying a different folder is discussed later.
; 
;Opening a Folder
; 
;You can open as many folders as you want, unix- or rmail-style.  When you
;open each unix-style folder, it is converted into an rmail-style folder,
;called a @snapshot-folder.  @snapshot-folders are contained in the
;&snapshot-directory.
; 
;Once opened, a folder also has an associated @storage-folder and a
;@log-folder.  The @storage-folder is where rmail will store your processed
;mail when it closes the folder.  Messages that are copied or moved are sent
;to the @log-folder.
; 
;Reading the Messages Within a Folder
; 
;When you open a folder, rmail will display three windows.  The top two
;windows contain the message separated into header and body.  The cursor is
;placed in the folder buffer, which contains the directory-listing of all
;the messages.  A typical listing for the &delivery-folder might look like
;the following:
; 
;>n  17-Feb-86(01)  skywalker        may the source be with you
;  B 17-Feb-86(02)  =>spam!rehmi     croutons?
; N  17-Feb-86(03)  moscow!gorbache  first strike
; N  17-Feb-86(04)  liz@topaz.RUTGE  new Emacs functions
; 
;The '>' marks the message you are currently reading.  You can only read one
;message at a time.  The 'B' indicates that the message is a Blind carbon
;copy.  'N' indicates that the message has not been read.  As you read each
;message, the 'N' is changed to 'n'.
; 
;A listing for any other folder would look like the following:
; 
;>   18-Feb-86(01)  bubba           my new pickup truck
;  A 18-Feb-86(02)  bubba           Shiner Bock
;    18-Feb-86(03)  bubba           Why did the Aggie cross the road?
; 
;In this case, the 'A' indicates that the message has been answered.
; 
;Editing a Message
; 
;You can edit any message that you receive by invoking rmail-edit-message
;(e).  This places the cursor in the message body buffer (the header
;buffer can be accessed by using next-window or top-window).  Besides
;the regular Emacs editing commands, two other commands are available
;in these buffers:
; 
;^X-^S	rmail-update-message:  saves the current message
;q	rmail-quit-message:  returns you to the folder buffer.  If
;	the message has been modified, you will be asked if you want
;	to save it.
; 
;Saving Messages 
; 
;When you close a folder, all its messages are saved in the @storage-folder
;unless specifically marked for deletion.   By default, the @storage-folder
;is the same as the current folder, with one exception:  
; 
;When the current folder is the &delivery-folder, all messages are saved in
;the file "mbox" in your home directory.  If you wish to save them in the
;&delivery-folder itself, you must execute one of the following commands:
; 
;rmail-hold 	holds only the current message.  It is marked with 'H' in
;		the directory listing, and stays in the &delivery-folder
;		when you close that folder.  This function will have no
;		effect if you are not reading the &delivery-folder.
; 
;rmail-holdall 	holds all the messages in the &delivery-folder.  This
;		function can be invoked from any open folder.
; 
;To move messages from one folder to another, the following commands are
;available:
; 
;rmail-append 	appends the current message to the @log-folder.  The default
;		folder is "TextMessage" in your home directory.  If you
;		want to append it to a different folder, type its name at
;		the prompt.  This will then become the new default until
;		you specify otherwise.  The current message is then marked
;		for deletion from the current folder.
; 
;rmail-copy 	copies the current message to the @log-folder in the same
;		manner as rmail-append, except that the current message is
;		not marked for deletion from the current folder.
; 
; 
;Opening Multiple Folders
; 
;Once rmail is invoked, you can open more than one folder and switch between
;them with the following command:
; 
;rmail-switch-to-folder	(ESC-s) You will be prompted for the name of a
;     			folder, which by default is your &delivery-folder.
;			The folder will be opened if necessary; if it is
;			already open, you will be notified of any new
;			messages.
; 
;rmail-list-buffers  (ESC-l) This command lists all the currently open
;		    folders in a typeout window.  Type [SPACE] to see more
;		    of the list, [BACKSPACE] to see the previous page of
;		    the list, and [RETURN] or q to remove the typeout
;		    window altogether.
; 
;Specifying Folder Names
; 
;Unix-style folder names can be specified in several ways.  Any simple name
;you type (for example, "donut") will be expanded to its full pathname
;relative to the current working directory according to Emacs (if you are in
;/usr/u1/duncan, it will expand to "/usr/u1/duncan/donut").  If you specify
;a full pathname, it will be treated as such.  
; 
;If your unix-style folders are located in one directory, you can set a
;variable which serves the same function as the &snapshot-directory for
;rmail-style folders.  If you set the value of &FOLDER in your .emacs_pro to
;this directory, you can open folders located here by prepending '+' to the
;name of that folder.  For example, if the value of &FOLDER is
;/usr/u1/varsity/Letters and the folder is "personal", you would type
;'+personal'.  Rmail will open /usr/u1/varsity/Letters/personal.
; 
;To open an rmail-style folder (that is, a @snapshot-folder), its name must
;be preceded by '#'.  The named folder is assumed to be in the
;&snapshot-directory.  For example, if the value of &snapshot-directory is
;/usr/u1/zippy/Messages and the @snapshot-folder is Folder-2-Feb3, you would
;type '#Folder-2-Feb3'.  Rmail will open the folder
;/usr/u1/zippy/Messages/Folder-2-Feb3.
; 
;Sending and Replying to Mail
; 
;rmail-send (m) will clear the screen and set you up to send mail.  You
;		will be presented with two buffers.  One contains the
;		message headers and the other is used to compose the body
;		of the message.  For more information on sending mail, see
;		the documentation for smail.
; 
;rmail-reply (r) 	sends a reply to the current message.  The setup is
;			similar to smail except that an additional window
;			displays the body of the message being answered.
;			Messages which have been answered will be marked as
;			such in the directory-listing file, and an Answered
;			field containing the date and time is added to the
;			message.
; 
;Closing Folders
; 
;rmail-close-folder (q) closes the current folder.
; 
;rmail-exit (^C) closes all folders.
; 
;When folders are closed, the messages are placed in the @storage-folder.
;If the folder used was the &delivery-folder, all held or unread messages
;are returned to it.  The @folder-delete-option associated with each
;@snapshot-folder determines whether that folder is deleted when it is
;closed.
; 
;Miscellaneous
; 
;The following commands can also be executed from non-rmail buffers:
; 
;rmail-switch-to-folder
;rmail-close-folder
;rmail-list-folders
;rmail-exit
;rmail
; 
;VARIABLES:
; 
;&FOLDER  	specifies a directory path where rmail searches for
;		unix-style folders prefixed with '+'.  A value of &FOLDER
;		may NOT end in a trailing '/'.  No default is provided for
;		this variable; if it is not set, prefixing a folder name
;		with '+' will have no effect, causing rmail to look for
;		'+foldername'.
; 
;&snapshot-directory 	specifies the directory containing the rmail-style
;			folders.  The default value is "~/Messages/" and
;			any value must always end in a trailing '/'.
; 
;&rmail-delete-option 	If set to 1, the &snapshot-directory will be
;			deleted by rmail-exit if it does not contain any
;			folders.  This variable also sets the default value
;			of the buffer-specific variable
;			@folder-delete-option.
; 
;&check-mail-frequently  If set to 1, this variable causes rmail to
;			check for new messages whenever you finish
;			sending mail.
; 
;@folder-delete-option 	When set to 1, this buffer-specific variable causes
;			the associated @snapshot-folder to be deleted when
;			it is closed.  The default value is determined by
;			the value of &rmail-delete-option.
; 
;@storage-folder This variable specifies the unix-style folder where
;		messages are stored when a folder is closed.  The
;		default value is the name of the folder itself
;		unless the folder is the &delivery-folder, in which
;		case the default is "~/mbox".  The value of
;		@storage-folder can be set at any time while that
;		folder is open, and lasts only for the length of
;		that rmail session.
; 
;@log-folder  	Specifies the folder where messages are moved with
;		rmail-append and rmail-copy.  The default value is
;		"~/TextMessage" and can be changed at any time by typing a
;		different folder name when either of these commands prompt
;		for one.
; 
;BUGS
; 
;There is no way to save the state of your Emacs before invoking rmail.
; 
;The commands ^V and ESC-v tend to work somewhat slowly within an open
;folder.
; 
;
;SEE ALSO
;   smail.ml	-- used to reply to incoming mail
;   collectmail.c  -- creates a snapshot folder from a unix style folder.
;   mergemail.c -- merges a snapshot folder with a unix style folder.
; 
;FILES
;   ~/TextMessage		-- default @log-folder
;				   (file to append/copy message text to)
;   Directory			-- default mail directory file 
;				   (where the message list is generated to)
;				   This file exists in each snapshot
;				   folder.
;				   NOTE:  Any change to this filename must
;					  be made in BOTH the rmail function
;					  open-folder and in collectmail.c
;   /usr/spool/mail/$USER	-- default &delivery-folder (non Sys V)
;   /usr/mail/$LOGNAME		-- default &delivery-folder (Sys V)
;				   (user's system mailbox)
; 
;INTERNALS
;   Rmail uses two tools which are C programs - collectmail and mergemail.
; 
;   COLLECTMAIL
;	This program is responsible for converting a folder in Unix mail
; format to a snapshot folder, which is Rmail mail format.  It creates the
; snapshot folder (a directory) and "explodes" the unix mail folder into
; its separate messages, each of which is put in the snapshot folder (as
; a file in the directory).  Collectmail also creates a directory listing
; containing information about each message.  The first line of this 
; listing has the name of the unix mail folder from which the snapshot
; folder was created.  This listing is included in the snapshot folder
; (that is, there is a file called "Directory" in the directory that is
; the snapshot folder).  After the conversion is complete, collectmail
; truncates the unix mail folder (file).
; 
;	The call to collectmail is handled by the rmail function
; "check-new-mail".  The format of a call to collectmail is:
; 
;	collectmail [message-directory] [mailbox...]
; 
; where "mailbox" refers to file(s) in unix mail format, and 
; "message-directory" refers to a snapshot folder.  Collectmail
; will generate a default message-directory ("~/Messages/Folder-XXXXXXXX/",
; where XXXXXXXX is a unique hexadecimal number) if none is provided.
; The default mailbox is the &delivery-folder.
; 
;   MERGEMAIL
;	This program is responsible for merging a snapshot folder in 
; Rmail mail format (that is, a directory containing many message files)
; with a folder in unix mail format (that is, a file containing many
; messages).  Within rmail, this file is the @storage-folder.  
; 
;	Normally, mergemail appends the contents of the snapshot folder to
; the storage folder.  However, there is an option which tells mergemail
; to check for message collisions between the two folders.
; If told to do so, mergemail replaces a message in the unix folder with 
; the rmail version of that message, if it exists.  (Messages common to 
; both folders are determined by the Message-Id field.)  Messages existing 
; only in the snapshot folder are appended to the storage folder.
; The variable, &folder-chkmsg-collision-option, controls whether mergemail
; receives this option when rmail closes a folder.  The default value of
; this variable is 0, which means that the option is OFF.
; 
;	Another option controls whether the snapshot folder is deleted
; after its contents are merged with the storage folder.  The variable,
; &rmail-delete-option, controls the default value of the buffer-specific
; variable, @folder-delete-option, which determines whether a snapshot
; folder is deleted when it is closed.  The default value of 
; &rmail-delete-option (and hence @folder-delete-option) is 1, which means
; that snapshot folders are deleted after they are closed.
; 
;	The call to mergemail is handled by the rmail function
; "merge-mail".  Merge-mail expects four arguments.  If the first argument
; is non-zero, the delete option is given with the call to mergemail.  If the
; second argument is non-zero, the "check for message collisions" option is
; given with the function call.  The third argument is the snapshot folder 
; and the fourth is the storage folder.
; A call to mergemail has the following format:
;
;	mergemail [-d] [-c] emacs-folder [unix-folder]
;
; where -d is the delete option, -c is the "check for collisions" option,
; "emacs-folder" is the snapshot folder (that is, a directory)
; and "unix-folder" is the storage folder (that is, a file).  
; If this last argument is not provided, mergemail assumes it is ~/mbox.
; ---------------------------------------------------------------------
; CHANGES
;      Mar-85	Added rmail-list-folders.    
;      Feb-85	Introduced the concept of mail folders, of which there
;		are two kinds:  The unix-style mail folder is one file
;		containing many messages.  The rmail-style mail folder
;		is a directory which contains one file for each message
;		and a directory-listing file.  Rmail converts unix-style
;		mail folders to rmail-style mail folders.
; 
;		The rmail-style folder is called the &snapshot-folder.
;		Each snapshot folder is contained in the
; 		&snapshot-directory.  The value of &snapshot-directory
;		can be set in your .emacs_pro file.
;	        (The default is ~/Messages/).
; 
;		There are several unix-style folders:
; 
;		The &system-folder is analogous to the &snapshot-directory.  
;		Its value is system dependent and it is the directory where 
;		Unix looks for your mail.
; 
;		The &delivery-folder is what Unix considers to be your
;		mailbox.  It is the concatenation of the &system-folder
;		and your login name.  This is the file that Unix reads
;		when you use the Unix commmand "mail".
;
;		The @storage-folder is where Rmail will store your
; 		processed mail when it finishes a session.  Each 
;		&snapshot-folder has an associated @storage-folder.
; 
;		The @log-folder is the destination of the copy and move
;		(message) commands.
; 
;		It is now possible to read both types of folders from
;		rmail and to have multiple open folders.  Once one folder
;		has been opened, others can be opened using the 
;		rmail-switch-to-folder command (bound to ESC-s in an
;		rmail buffer).  
;
;		Folders can be closed individually or all at once. 
;		Closing a folder merges the &snapshot-folder
;		with its associated @storage-folder.  (This is a major
;		change from the previous version of rmail, which always
;		left the snapshot folder intact and provided no way
;		to revert it back to a unix style folder.)
;
;		There is now an option to delete the &snapshot-folder
;		when you close it.  (The default value is 1, which means
;		it is deleted.)  There is also an option which determines
;		whether a check for message collisions between the
;		&snapshot-folder and the @storage-folder is performed 
;		when a folder is closed.  (The default value is 0, which 
;		means that no check is made and the messages in the 
;		&snapshot-folder are appended to the @storage-folder.)
;   
;		Messages from the &delivery-folder can be held now.
;		All held or unread messages are returned to the 
;		&delivery-folder when it is closed.
; 
;		Messages are now displayed in two windows - a header window
;		and a body window.  The variable &show-whole-headers
;		and the function rmail-wholeheaders are no longer used.
; 
;		Messages can be editted and answered.
;		Messages to which replies have been made will be marked
;		as such in the directory-listing file and an Answered field
;		containing the date and time is added to the message.    
;   12-Dec-85	Changed &delivery-folder to  &system-folder so that
;		I could then change &mailbox-name to &delivery-folder
;		Changed &mail-directory to &snapshot-folder
;   04-Dec-85	Added an "&" to all the default variable names
;		Put the declaration of &delivery-folder at the top
;		of the source file in a system dependent section.
;		Using the function (users-login-name) instead of
;		$USER
;		Wherever (getenv "HOME") was used, used ~ instead.
;   02-Dec-85	Changed binding of rmail-classify to "i"
;		Added the delete message to rmail-append
;		Created rmail-copy and bound it to "c"
;		Included code to hold-messages before mergemail execution.
;		Deleted the lines
;		    (declare-global rmail-default-log)
;		    (setq rmail-default-log "~/TextMessage")
;		  from before the rmail-append definition.  Added the lines
;		    (if (! (is-bound &log-folder))
;		    (setq-default &log-folder "~/TextMessage"))
;		  where the rest of the default declarations are made and
;		  changed all references to rmail-default-log to
;		  &log-folder.
;		Changed the declaration of &mailbox-name by:
;		    (setq &delivery-folder 
;				(expand-file-name "/usr/spool/mail/$USER"))
;		    (if (! (is-bound &mailbox-name))
;		    (setq-default &mailbox-name &delivery-folder))
;   26-Sep-85	Fixed the bug in rmail-find-classified that was creating
;		multiple message markers.  Also made it search backwards
;		for the classification if it was not found in forward search.
;   25-Sep-85   Rmail-query-exit now displays goodbye message properly.
;----------------------------------------------------------------------------

; 
;HISTORY
;   16-Oct-84  Eric S. Raymond at Rabbit Software
;	Removed "In-Reply-To:" from the default garbage-headers list.
;   16-Oct-84  Eric S. Raymond at Rabbit Software
;	Fixed bug that was preventing message deletion from working.
;   27-Jul-84  Eric S. Raymond at Rabbit Software
;	Added mail directory cursor wraparound, minor bug fixes.
;   20-Jul-84  Eric S. Raymond at Rabbit Software
;	Dyked out the original code's attempt to read your home directory
;	as a mailbox. Someone was an idiot.
;   4-Jul-84   Eric S. Raymond at Rabbit Software
;	Added this documentation header.
;   The undated past:
;	Modified by Jerry Agin
;	Written by James Gosling
;----------------------------------------------------------------------------

; *SYSTEM-DEPENDENT* definitions

(if sys_4.2bsd
	(progn		; Berkeley 4.2bsd definitions
	    (setq-default &system-folder	"/usr/spool/mail/")
	)
    sys_4.1bsd
	(progn		; Berkeley 4.1bsd definitions 
	    (setq-default &system-folder	"/usr/spool/mail/")
	)
    sys_sysv
	(progn		; Unisoft System V definitions
	    (setq-default &system-folder	"/usr/mail/")
	)
)
; 
;  End of -SYSTEM-DEPENDENT- code

; ********************   DEFAULT  DECLARATIONS   *********************

(declare-global &folder-count
		&entry-name
		&current-message
)
(setq-default &message-buffer "current-message")

(if (! (is-bound &rmail-holdall))
    (setq-default &rmail-holdall 0))

(if (! (is-bound &delivery-folder))
    (setq-default &delivery-folder 
		  (concat &system-folder (users-login-name))))

;(if (! (is-bound &show-whole-headers))
;    (setq-default &show-whole-headers 0))

(if (! (is-bound &check-mail-frequently))
    (setq-default &check-mail-frequently 1))

; &snapshot-directory:	This variable must specify a directory where you
;			want the snapshot folders to be placed.  The
;			pathname should include a trailing slash.  The
;			snapshot folders will be subdirectories where
;			the individual messages will be placed.
(if (! (is-bound &snapshot-directory))
    (setq-default &snapshot-directory (concat (expand-file-name "~")
				          "/Messages/")))

; &rmail-delete-option: This variable sets the default value of the
;			buffer-specific variable @folder-delete-option.
;			If set to 1, the &snapshot-directory will
;			be deleted by rmail-exit if it does not contain
;			any folders.
;@folder-delete-option: If set to 1, the @snapshot-folder is deleted
;			when the folder	is closed.
;			If you want to keep the @snapshot-folder intact,
;			change the value of @folder-delete-option to 0
;			once the folder has been opened.    
(if (! (is-bound &rmail-delete-option))
    (setq-default &rmail-delete-option 1))
(if (! (is-bound @folder-delete-option))
    (setq-default @folder-delete-option &rmail-delete-option))
(if (! (is-bound &folder-chkmsg-collision-option))
    (setq-default &folder-chkmsg-collision-option 0))

; @storage-folder:	This variable must specify a filename.  This file
;			is assumed to be a Unix format mail file.  When
;			rmail is exited, the messages in the
;			@snapshot-folder are "merged" into the
;			@storage-folder.
(if (! (is-bound @storage-folder))
    (setq-default @storage-folder (expand-file-name "~/mbox")))

; @log-folder:		This variable must specify a filename.  It is the
;			default destination for the append(store) and
;			copy commands.  Each time these commands are
;			invoked, the value of this variable is displayed
;			as the destination; if you want to send the 
;			message elsewhere, enter the new destination and
;			that will become the value of @log-folder.
(if (! (is-bound @log-folder))
    (setq-default @log-folder "~/TextMessage"))

(if (! (is-bound &rmail-numsgs-msg))
    (setq-default &rmail-numsgs-msg
		    "There are new messages in this folder"))

(declare-buffer-specific @storage-folder
			 @log-folder
			 @mail-index-file
			 @snapshot-folder
			 @foldername
			 @snapshot-buffer
			 @folder-delete-option
			 @folder-just-opened
)


; End of Default Declarations   ******************************************


(defun
    ; The top level mail reader
    (rmail
        $mailbox
	(if prefix-argument-provided
	 ; then the user wants to specify a mailbox
	    (progn 
		(setq $mailbox (get-tty-string "Mailbox:  "))
		(if (= $mailbox "")
		    (setq $mailbox &delivery-folder))
	    )
	 ; else use the default, which is the users system mailbox
	    (setq $mailbox &delivery-folder)
	)
        (read-mail $mailbox)
    )

    ; create the rmail buffer and check mail in the given mailbox
    (read-mail
	$m-folder  $rm-folder  %rm-bufin
	(setq %rm-bufin (current-buffer-name))
	(setq $m-folder (arg 1 "Folder:  "))    ; initialize unix mail folder
	(setq $rm-folder "")	    ; initialize rmail mail folder
	; Check for options in specification of $m-folder
	; A "+" in front of the name indicates that the folder name
	; exists in the directory specified by the user-defined variable
	; &FOLDER 
	(if (& (= (substr $m-folder 1 1) "+") (is-bound &FOLDER))
	    (setq $m-folder (concat &FOLDER "/"
				    (substr $m-folder 2 10000))))
	(if (= (substr $m-folder 1 1) "#")
	    ; A "#" indicates that the folder is in Rmail format.
	    ; It is assumed to exist under the directory specified
	    ; by &snapshot-directory.  In this case the name of the
	    ; Unix mail folder is taken from the first line of 
	    ; the file "Directory" which exists in the Rmail folder.	
	    (progn 
		(temp-use-buffer "*scratch*"
		    (setq needs-checkpointing 0)
		    (erase-buffer)
		    (setq $rm-folder (concat 
					&snapshot-directory 
					(substr $m-folder 2 10000)
					"/"))
		    (insert-file (concat $rm-folder "Directory"))
		    (beginning-of-file)
		    (set-mark)
		    (end-of-line)
		    (setq $m-folder (region-to-string))
		)
	    )
	)

        (if (folder-is-open $m-folder)
	    (progn 
		(message (concat "Switching to folder " $m-folder))
		(sit-for 0)
		(switch-to-folder $m-folder))
	    (progn 
		(message "Please wait while I read your mail folder...")
		(sit-for 0)
		(open-folder $m-folder $rm-folder)))
	(check-mail)
	(novalue)
    )

    (open-folder
	;  local variables:
	$sfname  $of-folder
		
	(setq $of-folder (arg 1))
	(if (= (setq $sfname (arg 2)) "")
	    (setq $sfname (concat (make-rmail-foldername) "/")))
	(switch-to-folder $of-folder)
	(setq @foldername (expand-file-name $of-folder))
	(setq @snapshot-folder $sfname)
	(if (!= @foldername &delivery-folder)
	    (setq @storage-folder @foldername)
	    ; if &delivery-folder, declare @holdall
	    (progn 
		(if (! (is-bound @holdall))
		    (setq-default @holdall &rmail-holdall))
		(declare-buffer-specific @holdall)
	    )
	)
	(setq @mail-index-file (concat @snapshot-folder "Directory"))
	(setq @folder-just-opened 1)
	(setq mode-line-format
	    (concat " RMail: reading mail from folder \"" 
		    $of-folder
		    "\"	    %M   %[%p%]   %<L--More--%>"))
	(setq needs-checkpointing 0)
	(setq case-fold-search 1)
	(setq mode-string "RMail")
	(folder-mode)
    )				; open-folder

    (folder-is-open
	(buffer-exists (make-rmail-buffername (arg 1)))
    )

    (folder-is-empty
	(= (buffer-size) 0)
    )

    (rmail-switch-to-folder
	$rsf-folder
	(setq $rsf-folder (arg 1
				(concat "Switch to folder [" 
					&delivery-folder "] : ")))
	(if (= $rsf-folder "")
	    (read-mail &delivery-folder)
	    (read-mail $rsf-folder)
	)
    )

    (switch-to-folder
	;   arg 1 - the name of the folder			
        (pop-to-buffer 
	    (make-rmail-buffername (arg 1)))
    )
)

(defun 
    ; bring in both old and new mail; takes a mailbox name as argument
    (check-mail
	$remember  $empty  $oldbufsize  $cm-newmail
	(setq read-only 0)
	(setq $empty 0)
	(setq $cm-newmail 0)
	(save-restriction
	    (widen-region)
	    (setq $empty (folder-is-empty))
	)
	; Ensure that $remember will be correct for an empty folder
	(if $empty 
	    (progn 		
		(insert-folder-name)
		(setq buffer-is-modified 0)
	    )
	)
	(setq $remember (+ (dot)))
	(if buffer-is-modified (write-current-file))
	(setq $oldbufsize (buffer-size))
	(check-new-mail)
	(widen-region)
	(erase-buffer)
	(insert-file @mail-index-file)
	(change-current-filename @mail-index-file)
	(insert-folder-name)
	(if (folder-is-empty)
	    (progn 
		(message (concat "No messages in folder " @foldername))
		(sit-for 10)
 		(close-folder (current-buffer-name))
		(pop-to-buffer %rm-bufin)
		(if (is-Rmail-buffer (current-buffer-name))
		    (pick-up-message))
	    )
	    (progn 
		; unlink the file because emacs does not realize the newest
		; version has already been read.
		(delete-file (current-file-name))
		(write-current-file)
		(setq $cm-newmail (!= $oldbufsize (buffer-size)))
		(beginning-of-file)
		(setq read-only 1)
		(goto-character $remember)
		(rmail-mark)
		(error-occurred (rmail-hook))
		(if @folder-just-opened
		    (progn 
			(message 
        	"Type ^C to exit rmail; q to close current folder; ? for help")
		    (setq @folder-just-opened 0)
		    )
		    (if $cm-newmail
			(message &rmail-numsgs-msg))
		)
	    )
	)
    )

    ; bring in new mail from a folder
    (check-new-mail
	(set-mark)
	(fast-filter-region
	    (concat
		emacs-library-directory "collectmail "
		@snapshot-folder " " @foldername
	    )
	)
	(delete-to-killbuffer)
    )

    (insert-folder-name
	(beginning-of-file)
	(set-mark)
	(end-of-line)
	(exchange-dot-and-mark)
	(if (!= (region-to-string) @foldername)
	        (insert-string (concat @foldername "\n")))
	(beginning-of-file)
	(next-line)
	(set-mark)
	(end-of-file)
	(narrow-region)
    )

    (rmail-exit
	$confirm  $return-buffer  $old-dot
	(setq $confirm "y")
	(if (interactive) 
	    (setq $confirm (substr (get-tty-string
			            "Exit rmail and close all folders? ")
			    1 1)))
	(if (| (= $confirm "y") (= $confirm ""))
	    (progn 
		(message "Exiting rmail and closing all folders.....")
		(sit-for 10)
		(if (is-Rmail-buffer (current-buffer-name))
		    (setq $return-buffer "")
		    (setq $return-buffer (current-buffer-name)))
		(if (!= $return-buffer "")
		    (setq $old-dot (+ (dot))))
		(remove-folders)

		; Remove the @snapshot-directory
		(if (= &rmail-delete-option 1)
		    (progn (temp-use-buffer "*scratch*"
			(set-mark)
			(fast-filter-region
			    (concat "rmdir " 
				    (substr &snapshot-directory 1 -1)))
			(delete-to-killbuffer)
		    ))
		)

		; If rmail-exit is invoked from a non-rmail-buffer, 
		; it returns to that buffer after the folders have been 
		; removed.  Save-window-excursion cannot be used because 
		; buffers are being deleted.
		(if (!= $return-buffer "")
		    (progn 
			(pop-to-buffer $return-buffer)
			(goto-character $old-dot)
		    )
		)	
	    )
	)
    (novalue)
    )
 
    (remove-folders
	(set-buffer-apropos-hook "#set-up-close-folder"
	    (buffer-apropos &rmail-buffername-head)
	)
	(novalue)
    )
    
    (#set-up-close-folder
	$sucf
	(setq $sucf (_apropos-match))
	(close-folder $sucf)
    )

    (rmail-close-folder
	$cf-folder
	(setq $cf-folder (current-buffer-name))
	(if (! (is-Rmail-buffer $cf-folder))
	    (setq $cf-folder 
		(make-rmail-buffername (get-tty-string "Folder:  "))))
	(close-folder $cf-folder)
	(if (is-Rmail-buffer (current-buffer-name))
	    (pick-up-message)
	)
	(novalue)
    )

    (close-folder
	$cf
	(rmail-quit-message)
	(setq $cf (arg 1))
	(pop-to-buffer $cf) 
	(if (folder-is-empty)
	    (progn 
		(delete-directory (substr @snapshot-folder 1 -1))
		(delete-buffer $cf)
	    )
	    (progn 
		(pick-up-message)
		(#close-folder $cf)
		(delete-buffer $cf)
		(delete-message &current-message)
		(setq &current-message "")
	    )
	)
    )
        

    (#close-folder
	; local variables:
	(message (concat "Closing folder " @foldername "..."))
	(sit-for 0)
	(rmail-unmark)
	(setq read-only 0)
	(erase-messages)
	(if buffer-is-modified (write-current-file))

	(if (= @foldername &delivery-folder)
	    (progn 
		(hold-messages)
		(if buffer-is-modified (write-current-file))
	    )
	)

	; Merge the snapshot folder into the storage folder
	(merge-mail @folder-delete-option &folder-chkmsg-collision-option 
		    @snapshot-folder @storage-folder)
        (novalue)
    )    

    (merge-mail
	$mm-do  $mm-cmc
	(if (arg 1)
	    (setq $mm-do "-d")
	    (setq $mm-do "")
	)
	(if (arg 2)
	    (setq $mm-cmc "-c")
	    (setq $mm-cmc "")
	)
	(set-mark)
	(fast-filter-region
	    (concat
		emacs-library-directory "mergemail "
		$mm-do " " $mm-cmc " " (arg 3) " " (arg 4)
	    )
	)
	(delete-to-killbuffer)
    )
    
)

(setq-default &rmail-buffername-head "%<Rmail:")
(setq-default &rmail-buffername-tail ">%")
(defun  
    (make-rmail-buffername
    	(concat &rmail-buffername-head 
	        (expand-file-name (arg 1)) 
		&rmail-buffername-tail)
    )
    (make-rmail-foldername
	$name $time
	(temp-use-buffer "*scratch*"
	    (setq needs-checkpointing 0)
	    (erase-buffer)
	    (insert-string (current-time))
	    (beginning-of-line)
	    ; Get the month and day portion of the string : mmm dd
	    (provide-prefix-argument 4 (forward-character))
	    (set-mark)
	    (provide-prefix-argument 6 (forward-character))
	    (narrow-region)
	    (beginning-of-line)
	    ; Get rid of the blanks
	    (error-occurred (re-replace-string " " ""))
	    (set-mark)
	    (end-of-line)
	    (setq $time (region-to-string))
	    (widen-region)
	)
	(while (file-exists (setq $name (concat 
		&snapshot-directory "Folder-" (++ &folder-count) "-" $time))))
	$name
    )

    (is-Rmail-buffer
	; local variables:
	     $buffer
	(setq $buffer (arg 1))
	(& (buffer-exists $buffer)
	   (= (index $buffer &rmail-buffername-head) 1)
	)
    )
)

(defun
    (position-on-dirent
	$messages
	(if (folder-is-empty)
	    (setq $messages 0)
	(progn 
	    (setq $messages 1)
	    (beginning-of-line)
	    (if (! (looking-at "^... \\([^\ \t][^\ \t]*\\)"))
		(progn 
		    (beginning-of-file)
		    (if (error-occurred (re-search-forward "^ N"))
			(end-of-file))
		    (rmail-mark)
		    (if (! (looking-at "^... \\([^\ \t][^\ \t]*\\)"))
			    (setq $messages 0))))
	    (if $messages
		(progn 
		    (region-around-match 1)
		    (setq &entry-name (region-to-string))
		    (beginning-of-line)
		)
	    )))
    $messages
    )
)

;(defun
;    (rmail-wholeheaders
;	(if &show-whole-headers
;	    (progn
;		(setq &show-whole-headers 0)
;		(message "Headers will be abbreviated.")
;	    )
;	    (progn
;		(setq &show-whole-headers 1)
;		(message "Headers will not be abbreviated")
;	    )
;	)
;	(error-occurred
;	    (save-excursion 
;		(temp-use-buffer &message-buffer)
;		(read-file "/dev/null")
;	    )
;	)
;	(pick-up-message)
;	(novalue)
;    )
;)

;(if (! (is-bound &garbage-headers))
;    (setq-default &garbage-headers
;	(concat
;	    "^via:.*\n\\|^mail-from:.*\n\\|^origin:.*\n\\|^received:.*\n\\|"
;	    "^message-id:.*\n\\|^remailed-.*\n\\|^return-path:.*\n\\|"
;	    "^article-.*\n\\|^debug-trace:.*\n\\|^[ \t]*id .*\n"
;	)
;    )
;)

(defun
    (pick-up-message
	$fbufin
	(setq $fbufin (current-buffer-name))
	(if (position-on-dirent)
	    ; position-on-dirent sets the value of &entry-name
	    (progn (save-excursion $nname
	        (delete-message &current-message)
		(setq $nname (expand-file-name 
			    (concat @snapshot-folder &entry-name)))
		(setup-rmail-screen)
		(setup-rmail-msg-buf $nname $fbufin)
		(display-rmail-message &entry-name)
		(setq &current-message &entry-name)
	    ))
	)
    )

    (setup-rmail-msg-buf
	$rmail-mode-string
	(visit-file (arg 1))
	(setq @snapshot-buffer (arg 2))
	(setq needs-checkpointing 0)
	(setq $rmail-mode-string 
	    (rmail-message-mode-string (current-file-name)))
        (setq mode-line-format (concat 
	    " Message: %b%* From: " $rmail-mode-string 
	    " %m %[%p%]   %<L--More--%>"))
    )

    (rmail-message-mode-string 
	$rms
	(setq $rms (arg 1))
	(temp-use-buffer "*scratch*"
	    (erase-buffer)
	    (insert-string $rms)
	    (beginning-of-line)
	    (search-forward &snapshot-directory)
	    (set-mark)
	    (search-forward "/")
	    (backward-character)
	    (region-to-string)
	)
    )

    (setup-rmail-screen
	(delete-other-windows)
	(split-current-window)
    )
)

(defun
    (erase-messages			; erase messages marked with D
	(save-excursion
	    (beginning-of-file)
	    (setq case-fold-search 0)
	    (error-occurred (re-replace-string "^.n" "  "))
	    (setq case-fold-search 1)
	    (error-occurred $fn
		(while 1
                    (re-search-forward "^.D. \\([^\ \t][^\ \t]*\\)")
		    (region-around-match 1)
		    (setq $fn (concat @snapshot-folder (region-to-string)))
                    (error-occurred  ; fixes a bug in the 2.0 version
			(if (delete-file $fn)
			    (progn 
				(message "Couldn't unlink " $fn) 
				(sit-for 2)
			    )
			)
		    )
		    (beginning-of-line)
		    (set-mark)
		    (end-of-line)
		    (forward-character)
		    (erase-region)
		)
	    )
	)
    )

    (hold-messages 
	$temp-snapshot-folder  $temp-storage-folder  $held  $newmail
	(save-excursion
	    (setq $held 0)
	    (setq $temp-snapshot-folder (concat
		@snapshot-folder "#Temp-Snapshot#"))
	    (create-directory $temp-snapshot-folder)
;	    (set-mark)
;	    (fast-filter-region (concat 
;		"mkdir " $temp-snapshot-folder))
;	    (delete-to-killbuffer)
	    (setq $temp-storage-folder (concat
		@snapshot-folder "#Temp-Storage#"))
	    (beginning-of-file)
	    (error-occurred $fn 
		(while 1
	    	    (if (| &rmail-holdall @holdall)
			(re-search-forward "^... \\([^\ \t][^\ \t]*\\)")
			(re-search-forward "^.[HN]. \\([^\ \t][^\ \t]*\\)"))
		    (setq $held 1)
		    (region-around-match 1)
		    (setq $fn (concat @snapshot-folder (region-to-string)))
		    (set-mark)
		    (fast-filter-region (concat 
			"mv " $fn " " $temp-snapshot-folder))
		    (delete-to-killbuffer)
		    (beginning-of-line)
		    (set-mark)
		    (end-of-line)
		    (forward-character)
		    (erase-region)
		)
	    )
	    (if $held
		(merge-mail 1 0 $temp-snapshot-folder $temp-storage-folder))

	    (save-excursion 
		(pop-to-buffer "*scratch*")
		(erase-buffer)
		(setq $newmail 
		    (| (error-occurred (read-file &delivery-folder))
		       (= (bobp) (eobp))))
		(if $held
		    (progn 
			(error-occurred (insert-file $temp-storage-folder))
			(write-named-file &delivery-folder)
		    )
		    (progn
			(delete-directory $temp-snapshot-folder)
		    )
		)
		(delete-buffer "*scratch*")
	    )
	    (set-mark)
	    (fast-filter-region (concat 
		"rm " $temp-storage-folder))
	    (delete-to-killbuffer)
	)
	(if (! $newmail)
	    (message "New mail has arrived."))
	(novalue)
    )
)

(defun (rmail-list-folders
    (set-buffer-apropos-hook "#list-folders"
	(buffer-apropos &rmail-buffername-head))
    (use-typeout-window "*help*"
	(beginning-of-file)
	(insert-string "Rmail:  Open Folders\n\n")
	(beginning-of-file)
    )
    (novalue)
))

(defun (#list-folders
    $lf-buffer
    (setq $lf-buffer (temp-use-buffer (_apropos-match) 
			   (concat @foldername)))
    (insert-string $lf-buffer)
    (insert-string "\n")
))

(defun 
    (rmail-com
	(argc) (rmail) (exit-emacs))

    (rmail-next-page
	(save-excursion
	    (pop-to-buffer (#msg-body-buf &current-message))
	    (next-page)
	)
    )

    (#next-page
	(rmail-unmark)
	(next-page)
	(sit-for 0)
	(rmail-mark)
    )
	
    (rmail-previous-page
	(save-excursion
	    (pop-to-buffer (#msg-body-buf &current-message))
	    (previous-page)
	)
    )

    (#previous-page
	(rmail-unmark)
	(previous-page)
	(sit-for 0)
	(rmail-mark)
    )
 
    (rmail-previous-line
	(beginning-of-line) (backward-character)
	(if (bobp)
	    (end-of-file)
	)
    )

    (next-line-wrap
	(end-of-line) (forward-character)
	(if (eobp)
	    (beginning-of-file)
	)
    )

    (rmail-next-message
	(save-excursion (rmail-unmark))
	(provide-prefix-argument prefix-argument (next-line-wrap))
	(rmail-mark)
    )

    (rmail-previous-message
	(save-excursion (rmail-unmark))
	(error-occurred 
	    (provide-prefix-argument prefix-argument
		(rmail-previous-line)))
	(rmail-mark)
    )

    (rmail-delete-message
	(beginning-of-line)
	(setq read-only 0)
	(error-occurred
	    (prefix-argument-loop
		(forward-character)
		(delete-next-character)
		(insert-character 'D')
		(beginning-of-line)
		(next-line)
	    )
	    (previous-line)
	)
	(setq read-only 1)
	(rmail-check-mark)
    )

    (rmail-undelete-message
	(beginning-of-line)
	(setq read-only 0)
	(error-occurred
	    (prefix-argument-loop
		(forward-character)
		(delete-next-character)
		(insert-character ' ')
		(beginning-of-line)
		(next-line)
	    )
	    (previous-line)
	)
	(setq read-only 1)
 	(rmail-check-mark)
    )

    (rmail-classify char
	(rmail-check-mark)
	(message "Character: ")
	(setq char (get-tty-character))
	(if (< char ' ')
	    (error-message "Control characters not allowed!")
	    (if (& (>= char '0') (<= char '9'))
		(error-message "Numeric identifiers not allowed!")
		(progn
		    (setq read-only 0)
		    (forward-character)
		    (forward-character)
		    (delete-next-character)
		    (insert-character char)
		    (beginning-of-line)
		    (setq read-only 1)
		)
	    )
	)
    )

    (rmail-find-new-message 
	; local variables:
	$start-pos
	(rmail-unmark)
	(setq $start-pos (dot))
	(setq case-fold-search 0)
	(if (error-occurred 
		(progn 
		       (beginning-of-file)
		       (re-search-forward "^ N")
		)
	    )
	    (progn
		  (goto-character $start-pos)
		  (provide-prefix-argument prefix-argument
		      (next-line))
		  (if (eobp) (progn (previous-line)
				    (message "You're at the last message")))
	    )
	)
	(rmail-mark)
    )

    (rmail-find-classified
	char search-string
	(message "Character: ")
	(setq char (get-tty-character))
	(setq search-string (concat "^.." (char-to-string char)))
	(save-excursion (rmail-unmark))
	(beginning-of-line)
	(next-line)
	(setq case-fold-search 0)
	(if (& (error-occurred (re-search-forward search-string))
               (error-occurred (previous-line)
                               (re-search-reverse search-string)))
            (message "Can't find it!"))
        (rmail-mark)
    )
)

(autoload "&info" "info.ml")

(defun (rmail-help
    (use-typeout-window "*rmail-help*"
	(erase-buffer)
	(insert-string
"You are in rmail read-message mode.  The following commands are valid:\n"
"   Folder commands\n"
"	^C	quit out of RMail, removing all folders\n"
"	q	dispose of the current folder\n"
"	ESC-s	switch to another folder - folder is opened if necessary\n"
"	ESC-l   list the open folders in a transient window\n"
"\n"
"	p	move to the previous message (up-arrow is rebound to this).\n"
"	n	move to the next message (down-arrow is rebound to this).\n"
"\n"
"	^N	move to the first \"unseen\" message.\n"
"	<	move to the first message.\n"
"	>	move to the last message.\n"
"	^S	search for a given string in a message header.\n"
"       ^R	search backwards for a given string in a message header\n"
"	g	go to message number <n>.\n"
"	s	skip the next <n> messages.\n"
"\n"
"	f	move forward in the current message (left-arrow, space also).\n"
"	b	move backward in the current message (right-arrow also).\n"
"\n"
"	d	delete the current message.\n"
"	u	undelete the last deleted message.\n"
"	e	edit the current message - puts you in the message buffer.\n"
"\n"
"	i	classify current message with a single non-numeric character.\n"
"	l	locate previously classified messages.\n"
"\n"
"	a	append the current message to a file (folder), then delete it.\n"
"	c	copy the current message to a file (folder).\n"
"	h	hold the current message in the mailbox after the session\n"
"		ends.  (Applicable only if reading from the delivery folder)\n"
"	ESC-h	hold all the messages in the mailbox after the session\n"
"		ends.  (Applicable only if the delivery folder is open)\n"
"\n"
"	m	send mail.\n"
"	r	reply to the current message.\n"
"\n"
"       ?	interactive help\n"
"       !       spawn a shell\n"
"       :	execute extended command      \n"
"\n"
"   Message commands\n"
"	^x^s	update the message (write out changes)\n"
"	q	leave message buffer and return to the folder buffer\n"
	)
	(beginning-of-file)
    )
))

(defun
    ; remove the > mark on the current line
    (rmail-unmark
	(if (position-on-dirent)
	    (progn 
		(rmail-quit-message)
		(setq read-only 0)
		(delete-next-character)
		(insert-character ' ')
		(setq read-only 1)
	    )
	)
    )

    ; update the status mark on the current line
    (rmail-check-mark
        (if (! (looking-at "^... [^\ \t][^\ \t]*"))
	    (progn
		  (save-excursion (rmail-unmark))
		  (rmail-mark)
	    )
	)
    )

    ; set the status mark on the current line
    (rmail-mark
	  (if (error-occurred
		(beginning-of-line)
		(if (eobp)
		    (re-search-reverse "^.")
		    (progn
			(re-search-forward "^.")
			(beginning-of-line)))
		(setq read-only 0)
		(delete-next-character)
		(insert-character '>')
		(if (= (following-char) 'N')
		    (progn
			  (delete-next-character)
			  (insert-character 'n')
		    )
		)
		(setq read-only 1)
		(beginning-of-line)
		(pick-up-message)
		(novalue)
	      )
	    (message "No messages")
	  )
    )
)

(declare-global &rmail-search-string)

(defun
    (rmail-search-forward ss
	(setq case-fold-search 1)
	(setq ss (get-tty-string "Search forward: "))
	(if (= ss "")
	    (setq ss &rmail-search-string)
	    (setq &rmail-search-string ss))
	(save-excursion (rmail-unmark))
	(next-line)
	(if (error-occurred (re-search-forward ss))
	    (progn
		  (previous-line)
		  (rmail-mark)
		  (error-message "Can't find it!")
	    )
            (rmail-mark)
	)
    )

    (rmail-search-reverse ss
	(setq case-fold-search 1)
	(setq ss (get-tty-string "Search reverse: "))
	(if (= ss "")
	    (setq ss &rmail-search-string)
	    (setq &rmail-search-string ss))
	(save-excursion (rmail-unmark))
	(if (error-occurred (re-search-reverse ss))
	    (progn 
		(rmail-mark)
		(error-message "Can't find it!")
	    )
            (rmail-mark)
	)
    )
    (rmail-goto-message n
	(if prefix-argument-provided
	    (setq n prefix-argument)
	    (setq n (arg 1 "Goto message: "))
	)
	(rmail-unmark)
	(beginning-of-file)
	(provide-prefix-argument (-- n) (next-line))
	(rmail-mark)
    )
    (rmail-first-message
	(rmail-unmark)
	(beginning-of-file)
	(rmail-mark)
    )
    (rmail-last-message
	(rmail-unmark)
	(end-of-file)
	(rmail-mark)
    )
    (rmail-skip n
	(setq n (get-tty-string "Skip messages: "))
	(save-excursion (rmail-unmark))
	(provide-prefix-argument n (next-line))
	(rmail-mark)
    )
)
    

(defun
    (rmail-copy 
	$rc-file $message-file
	(setq $rc-file (get-tty-file ": copy-message-to-file ["
				       @log-folder "]  "))
	(if (= $rc-file "") (setq $rc-file @log-folder))
	(if (& (= (substr $rc-file 1 1) "+") (is-bound &FOLDER))
	    (setq $message-file (concat &FOLDER "/"
				    (substr $rc-file 2 10000)))
	    (setq $message-file $rc-file)
	)
	(uncook-message &current-message
	    (append-to-file (expand-file-name $message-file))
	)
	(setq @log-folder $rc-file)
    )

    (rmail-append $ra-file $message-file
	(setq $ra-file (get-tty-file ": append-message-to-file ["
				       @log-folder "]  "))
	(if (= $ra-file "") (setq $ra-file @log-folder))
	(if (& (= (substr $ra-file 1 1) "+") (is-bound &FOLDER))
	    (setq $message-file (concat &FOLDER "/"
				    (substr $ra-file 2 10000)))
	    (setq $message-file $ra-file)
	)
	(uncook-message &current-message
	    (append-to-file (expand-file-name $message-file))
	)
	(setq @log-folder $ra-file)
	(rmail-delete-message)
    )

    (rmail-hold 
	(beginning-of-line)
	(setq read-only 0)
	(error-occurred
	    (prefix-argument-loop
		(forward-character)
		(delete-next-character)
		(insert-character 'H')
		(beginning-of-line)
		(next-line)
	    )
	    (previous-line)
	)
	(setq read-only 1)
	(rmail-check-mark)
    )

    (rmail-holdall
	; applicable only to delivery folder
	(if (! (is-Rmail-buffer (make-rmail-buffername &delivery-folder)))
	    (error-message (concat "rmail-holdall:  Folder " &delivery-folder
				   " is not open.")))
        (save-window-excursion
	    (switch-to-folder &delivery-folder)
	    (setq @holdall 1)
	    (beginning-of-file)
	    (while (! (eobp))
		(rmail-hold)
		(next-line)
	    )
	)
    )
    
    (rmail-query-exit
	   (if (= "y" (substr (get-tty-string
			   "Do you really want to abort mail reading? ")
			       1 1))
               (progn 
	           (message "Oh very well then...goodbye!")
		   (rmail-exit)
	       )
	   )
    )
)

(autoload "smail-reply" "smail.ml")
(autoload "smail" "smail.ml")

(defun 
    (rmail-mail
	(smail)
	(if &check-mail-frequently (check-mail))
    )

    (rmail-reply
	(save-window-excursion 
	    (if (smail-reply &current-message)
		(mark-message-answered)
	    )
	)
	(if &check-mail-frequently (check-mail))
    )
)
;---------------------------------------------------------------------------
;mark-message-answered
;   This function marks the current message answered.
;---------------------------------------------------------------------------
(defun
    (mark-message-answered
        (save-window-excursion
            (position-on-dirent)
	    (re-search-forward "^..")
	    (setq read-only 0)
	    (delete-next-character)
	    (insert-character 'A')
	    (write-current-file)
	    (setq read-only 1)
	    (beginning-of-line)
	    (modify-message-header "Answered: " (current-time))
	    (rmail-update-message)
	)
    )

    (rmail-edit-message
	(goto-message-body &current-message)
    )
    
    (modify-message-header
	$header  $content
	(setq $header (arg 1))
	(setq $content (arg 2))
	(cook-message &current-message)
	(save-window-excursion 
	    (goto-message-header &current-message)
	    (setq case-fold-search 1)
	    (beginning-of-file)
	    (if (error-occurred (search-forward $header))
		(progn 
		    (end-of-file)
		    (insert-string $header)
		)
		(progn 
		    (kill-to-end-of-line)
		    (delete-next-character)
		)
	    )
	    (insert-string (concat $content "\n"))
	)
    )

    
    (rmail-update-message
	; can be called from the folder buffer, or the message buffer(s)
	(if (message-is-modified &current-message)
	    (save-window-excursion 
		(temp-use-buffer (#msg-body-buf &current-message)
		    (insert-message-end)
		)
		(uncook-message &current-message
		    (call-interactively (write-current-file))
		    (setq buffer-is-modified 0)
		)
	    )
	)
    )
    
    (rmail-quit-message
	; Can be invoked from either the folder buffer or the message
	; buffer(s)
	$confirm
	(if (message-is-modified &current-message)
	    (progn 
		(if (error-occurred (setq $confirm (get-tty-string 
			(concat "Message "
				&current-message
				" has been modified, save changes? [y/n] "))))
		    (illegal-operation))
		(if (= (substr $confirm 1 1) "y")
		    (rmail-update-message)
		    (progn 
			(temp-use-buffer (#msg-body-buf &current-message)
			    (setq buffer-is-modified 0))
			(temp-use-buffer (#msg-header-buf &current-message)
 			    (setq buffer-is-modified 0))
		    )
		)
	    )
	)
	(if (= (current-buffer-name) (#msg-header-buf &current-message))
	    (goto-message-body &current-message))
	(if (= (current-buffer-name) (#msg-body-buf &current-message))
	    (pop-to-buffer @snapshot-buffer))
    )
    (insert-message-end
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



; *************************  SET  BINDINGS *************************
(defun
    (bind-and-rebind
	(local-rebind (arg 1) (arg 2) (arg 3))
	(local-bind-to-key (arg 1) (arg 3))
    )
)

(with-local-map "@rmail-folder-commands-keymap"

    ; elementary commands to change current message
    (bind-and-rebind "rmail-next-message" "next-line" "n")
    (bind-and-rebind "rmail-previous-message" "previous-line" "p")

    ; smart message-move commands
    (bind-and-rebind "rmail-first-message" "beginning-of-file" "<")
    (bind-and-rebind "rmail-last-message" "end-of-file" ">")

    (bind-and-rebind "rmail-find-new-message" "next-error" "\^n")
    (bind-and-rebind "rmail-goto-message" "goto-line" "g")
    (local-bind-to-key "rmail-skip" "s")

    (bind-and-rebind "rmail-search-forward" "search-forward" "\^s")
    (bind-and-rebind "rmail-search-reverse" "search-reverse" "\^r")
    (local-bind-to-key "#next-page" "\^v")
    (local-bind-to-key "#previous-page" "\ev")

    ; elementary commands to move about within a message
    (bind-and-rebind "rmail-previous-page" "backward-character" "b")
    (bind-and-rebind "rmail-next-page" "forward-character" "f")
    (local-bind-to-key "rmail-next-page" " ")    

    ; delete and undelete commands
    (local-bind-to-key "rmail-delete-message" "d")
    (local-bind-to-key "rmail-undelete-message" "u")

    (local-bind-to-key "rmail-edit-message" "e")

    (bind-and-rebind "rmail-append" "append-to-file" "a")
    (local-bind-to-key "rmail-append" "a")
    
    (local-bind-to-key "rmail-copy" "c")
    (local-bind-to-key "rmail-hold" "h")
    (local-bind-to-key "rmail-holdall" "\eh")

    (local-bind-to-key "rmail-classify" "i")
    (local-bind-to-key "rmail-find-classified" "l")

    (bind-and-rebind "rmail-query-exit" "illegal-operation" "\^G")
    (local-rebind "rmail-exit"	"exit-emacs")
    (local-bind-to-key "rmail-close-folder" "q")
    (local-bind-to-key "rmail-switch-to-folder" "\es")
    (local-bind-to-key "rmail-list-folders" "\el")

    (local-bind-to-key "rmail-mail" "m")
    (local-bind-to-key "rmail-reply" "r")

    (local-bind-to-key "rmail-help" "?")

    (local-bind-to-key "shell" "!")
    (local-bind-to-key "execute-extended-command" ":")
)

(with-local-map "@rmail-message-commands-keymap"

    (bind-and-rebind "rmail-update-message" "write-current-file" "\^x\^s")  
    (local-bind-to-key "rmail-quit-message" "q")
)
				    
(defun 
    (folder-mode
	(use-local-map "@rmail-folder-commands-keymap"))
    (message-mode
	(use-local-map "@rmail-message-commands-keymap"))
)

(if (! (is-bound &smail-is-loaded))	; This hack is necessary because
    (defun				;  the autoload function will not
	  (smail			;  allow redeclaration
		(load  "smail.ml")
		(smail)
	  )
    )
)


(load  "maildisplay.ml")

(defun (display-rmail-message
	&header-window-size
	&body-window-size
	#display-message-body-hook-function
	#display-message-header-hook-function
	; Set up local rmail message hooks
	; This prevents rmail and smail message display hooks from stepping
	; on each other.
	(setq #display-message-body-hook-function 
	    "#rmail-message-body-hook")
	(setq #display-message-header-hook-function
	    "#rmail-message-header-hook")
	(setq &header-window-size 3)
	(setq &body-window-size 7)
	(display-message (arg 1))
	(novalue)
))

(defun (#rmail-message-body-hook
    (text-mode)
    (message-mode)
))
(defun (#rmail-message-header-hook    
    (message-mode)
    (setq track-indent 0)
    (setq mode-line-format " %b%* ")
))


;  rmail.ml ends here ---------------------------------------------------------
