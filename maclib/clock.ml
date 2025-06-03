; clock.ml	maintains clock in the mode line
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This package maintains a continuously-updating clock on the mode line.  It
; will also notify you when you have mail.  To start it, execute the function
; clock.  To stop the modeline display, execute clock again.
;
;SYNOPSIS
;
;   clock	toggle the mode-line clock on and off
;
;DESCRIPTION
;
; The loadst program runs in an asynchronous process to generate the
; information that is displayed in the modeline.  The loadst-options
; variable is passed to the loadst program to specify the interval to check
; and what information to display in the modeline.  By default it is "-t
; 60", specifying a time and mail check once per minute.  The decimal
; number is the number of seconds between checks.  To get other
; information, add a line in your .emacs_pro to set the variable.  For
; example, to see the time and load average, add to your .emacs_pro the
; line
;
;	(setq-default loadst-options "-t -a 60")
; 
; The options you can place in loadst-options are as follows.  Note
; they must be separate switches, as in "-a -t" rather than "-at".
; 
;	-a	    display system load average
;	-x	    display disk transfer statistics
;	-t	    print the current time
;	-u	    causes it to use your real uid rather than the value of
;		    the  USER  shell  variable (which may not be defined on
;		    non-BSD systems) to figure out the name  of  your  mail
;		    file.
;	-n	    prevents a newline from being added to the end  of  the
;		    status line.  Otherwise, a newline is appended (clock.ml
;		    sets this option automatically; you needn't specify it
;		    in loadst-options).
;
;SEE ALSO
;    loadst(1)	-- Emacs helper for displaying time and statistics.
;
;ERRORS
;   can't execute loadst
;	    The loadst program has not been installed in the emacs helper
;	    directory (usually /usr/lib/emacs; see the file Globalpro.ml
;	    to see the setting of emacs-library-directory on your system).
;	    See the Emacs Installation Guide for more information.
;BUGS
;   Output that accumulates from loadst while Emacs is paused is stuck into
; the modeline all at once when it is continued.  This fixes itself the next
; time loadst prints, but it is annoying.
;
;HISTORY
;   20-July-84  Eric S. Raymond at Rabbit Software
;	Added loadst-options variable
;   05-July-84  Eric S. Raymond at Rabbit Software
;	Added documentation, changed time to act as a toggle.
;----------------------------------------------------------------------------

(setq-default &clock-running 0)
(setq-option-default loadst-options "-t 60")

(defun (clock	$dead
	(if (| (setq $dead (< (process-status "_clock-process_") 0))
	       (! &clock-running))
	    (save-excursion $loadst-prog	; It''s dead,  (re)start it
		(setq $loadst-prog (concat emacs-library-directory "loadst"))
		(if (! (file-exists $loadst-prog))
		    (error-message "clock: can't find " $loadst-prog))
		(if (! $dead)
		    (progn 
			(set-process-sentinel	"_clock-process_"
						"#clock-sentinel")
			(kill-process "_clock-process_")
		    )
		)
		(setq &clock-running 0)
		(save-excursion 
		    (temp-use-buffer "_clock-process_")
		    (erase-buffer)
		    (setq needs-checkpointing 0)
		    (start-filtered-process 
			(concat "exec " $loadst-prog " " loadst-options)
			"_clock-process_" "#clock-filter")
		    (set-process-sentinel "_clock-process_" "#clock-sentinel")
		)
	    )
	    (if (= (process-status "_clock-process_") 1) ; it''s alive, kill it
		(progn 
		    (kill-process "_clock-process_")
		    (setq global-mode-string "")
		    (message """clock"" killed")
		)
		(error-message """clock"" already dead")
	    )
    )		; end if
    (novalue)
))		; end defun time

(defun (#clock-filter $output $pos
    (setq $output (substr (process-output) 1 -1))
    (while (setq $pos (index $output "\n"))
	(setq $output (substr $output (+ $pos 1) -1))
    )
    (setq global-mode-string $output)
    ; If you define, say, (defun (7:02am (message-for 0 "Good morning")))...
    ; This only works if the loadst flags are left at their default.
    (error-occurred (funcall $output))
    (setq &clock-running 1)

    ; to avoid screwing code in some temp-use-buffer that might depend on
    ; dot being different than where its window's cursor lies, we
    ; move to a buffer that doesn't care.  Otherwise the screen update
    ; would force dot to the window's cursor, possibly confusing code in
    ; the temp-use-buffer.
    ; 
    (temp-use-buffer "*scratch*"
	(sit-for 0)
    )
))

(defun (#clock-sentinel
    (setq &clock-running (>= (process-status "_clock-process_") 0))
    (setq global-mode-string
	(if &clock-running "/Watch this space\\" ""))
    (temp-use-buffer "*scratch*"
	(sit-for 0)
    )
))

(novalue)

; clock.ml -------------------------------------------------------------------
