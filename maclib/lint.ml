; lint.ml	step through files directed lint error messages
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; An interface to the Unix lint(1) program which allows you to visit the site
; of each complaint in turn, so you can fix the errors and try again.
; 
;SYNOPSIS
;
;    lint	    executes a "make lint" and sets up error log
;
;KEY BINDINGS
;
;    None.
;
;DESCRIPTION
;
; The function "lint" executes a lint command using execute-shell-command,
; so that next-command-error can be used to visit the site of each error.
; By default, lint executes the command "make lint", on the assumption that
; you have a make production in a makefile in the current directory (see
; make(1)).  If you want lint to execute some other command, set the string
; variable lint-production (in your .emacs_pro, for instance) to the shell
; command you want lint to execute.
;
; For example, you might have the following in your makefile:
; 
;lint:
;	lint -h $(CSRCS)
;
; where  $(CSRCS)  is  the  list  of  C  files  to  be linted.
; 

; To use this package, add the following line to your .emacs_pro:
;	    (autoload "lint" "lint.ml")
;
; Thereafter you can start a lint command by typing "ESC-x lint".
;
;BUGS
;
;   Execution time is slow.
;
;HISTORY
; {2}	18-Jan-85  Mike Gallaher (mg) at unipress
;	modified to use execute-shell-command defined in execute.ml
;
; {1}	29-Jul-84  Eric S. Raymond (eric) at Rabbit Software
; 	Created.
;-----------------------------------------------------------------------------

(setq-option-default	lint-production		"make lint")
(setq-option-default	&lint-buffer		"lint-log")

(defun (lint
    (execute-shell-command
	lint-production
	&lint-buffer
	"%f(%l)"
    )
))

(declare-buffer-specific @lint-bsd)

(load "info.ml")				; for body stuff
(autoload "to-selected-locus" "execute.ml")

; lint-mode prepares the current buffer for editing a listing produced by the
; Unix lint(1) program.  Point-selecting a reference
; a line in a file visits that line, the same way next-command-error does.
; point-select is bound to MouseMiddle and to RETURN in lint-mode
; 
(defun (lint-mode
    (use-syntax-table "file-name")
    (save-excursion
	(if (setq @lint-bsd 
		(error-occurred
		    (beginning-of-file)
		    (re-search-forward "^=====")
		)
	    )
	    (progn  ; bsd
		(setq error-message-format "%f(%l)")
	    )
	    (progn
		; the next-error facility will not work here yet..
		(message "Warning: next-command-error won't work")
		(setq body-regexp "^.*\n=====")
		(set-point-select-hook "#lint-point-select")
		(local-bind-to-key "point-select" "\r")
	    )
	)
    )
))

(defun (#lint-point-select
    (if @lint-bsd
	(to-selected-locus)
	(progn   $line $file
	    (save-excursion
		(if (! (looking-at "(\\([0-9]+\\))"))
		    (re-search-reverse "")
		)
		(region-around-match 1)
		(setq $line (region-to-string))
		(mark-body)
		(setq $file (get-word-in-buffer))
	    )
	    (visit-file $file)
	    (goto-line $line)
	)
    )
    (update-buffer-frame)
))

; lint.ml ends here ---------------------------------------------------------
