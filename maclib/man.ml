; man.ml    access to the Unix on-line documentation from Emacs
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; manual-entry prompts for a subject or accepts one as a first argument.
; It uses the system man command to get the text for the entry into the
; "Manual Entry" buffer and then massages it to make it readable from
; within emacs (removing backspace-underlines and so on).
; 
; FUNCTIONS
; 
; manual-entry	    displays a formatted version of the system manual page
;		    produced by the man(1) command.
; 
; VARIABLES
; 
; manual-entry-command	gives the system command used to produce the formatted
;			system man page on standard output.
; 
; SEE ALSO
;	man(1)
;
; FILES
;	/usr/man/man?/*
;	/usr/man/cat?/*
;
; HISTORY
;  {3}  19-Feb-88	Tp Brisco (brisco@unipress)
;	Changed to filter out ^B^O's from man output. Also filters out
;	the regular expression "\e." -- i.e. ESC-8's and ESC-9's.
;  {2}  21-Jun-85	Glenn Skinner (glenn) at nsc
;	Complete rewrite to avoid using whereis(1).  Instead, we use the
;	man program directly and let it worry about where to find the entry.
;	It now accepts the same arguments that man(1) itself does, that is,
;	an optional section followed by the subject name.
;  {1}	 4-Jul-84	Eric S. Raymond (eric) at Rabbit Software
;	Added this documentation header. The original was written by
;	James Rees at some time in the undated past.
;----------------------------------------------------------------------

(setq-default manual-entry-command (if (| sys_4.2bsd sys_4.1bsd)
			    "/usr/ucb/man "
			    "man "
))

(defun (manual-entry	$subj
    ; Get subject and optional section.  They should be
    ; presented as they would be to man(1).
    (setq $subj (arg 1 ": manual-entry ([section] subject) "))

    ; Fire up the man command to deliver the entry to us.
    (message-for 0 "Invoking the man program for " $subj ", wait...")
    (save-excursion
	(temp-use-buffer "Manual Entry")
	(setq @subsys-start-program (concat
		"(manual-entry \"" $subj "\")"
	))
	(setq needs-checkpointing 0)
	(erase-buffer)
	(set-mark)
	(fast-filter-region (concat manual-entry-command " " $subj))
	; Check the results to see whether man cound not find the entry.
	(if (< (buffer-size) 80)
	    (progn
		(beginning-of-file)
		(set-mark)
		(end-of-line)
		(error-message (region-to-string))
	    )
	)
    )
    ; At this point, we have the man page sitting in "Manual Entry".
    ; Munch on it a bit to make it prettier.
    (pop-to-buffer "Manual Entry")
    (beginning-of-file)
    (set-mark)
    (if (looking-at "Reformatting")
	(progn
	    (next-line)
	    (erase-region)
	)
    )
;   (message-for 0 "Still working, be patient ...")
    (#clean-nroff-output)
    (setq buffer-is-modified 0)
    (#manual-entry-mode)
    (message "")
    (novalue)
))

; #clean-nroff-output assumes that the current buffer contains text produced
; by nroff.  It turns the buffer into "plain text" by replacing overstriking
; and carriage control codes produced by nroff.
; 
(defun (#clean-nroff-output
    (beginning-of-file)
    (error-occurred (re-replace-string "_\b"			""))
    (error-occurred (re-replace-string "^ *[A-Z][A-Z]*([0-9]*).*)$"	""))
    (error-occurred (re-replace-string "^ *Printed [0-9].*[0-9]$"	""))
    (error-occurred (re-replace-string "^ *Sun Release [0-9].*[0-9]$"	""))
    (error-occurred (re-replace-string "[\^n\^o]"			""))
    (error-occurred (re-replace-string "\e."				""))
    (error-occurred (re-replace-string "\n\n\n\n*"		"\n\n"))
    (if (looking-at "\n\n*")
	(progn
	    (region-around-match 0)
	    (erase-region)
	)
    )
))

; #manual-entry-mode sets up the current buffer for editing formatted system
; manual pages.  Clicking on a word will bring up a description of that word.
; 
(defun (#manual-entry-mode
    (set-point-select-hook "#manual-entry-select")
))

; #manual-entry-select pops up the manual page describing the word before or
; around dot.
; 
(defun (#manual-entry-select
    (manual-entry (get-word-in-buffer))
))
