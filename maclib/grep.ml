; grep.ml   enables use of UNIX grep command from within EMACS
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This function is the interface to the grep program from within
; Emacs.  It prompts for a pattern and a list of files.  Any patterns
; with spaces must be quoted.  It then calls up /bin/grep
; with the given arguments and /dev/null at the end.  This is necessary
; because otherwise grep won't print the filename in the message line
; if there is only one file specified.  This just forces the filename
; display.
;
;SYNOPSIS
;
; grep <pattern> <filenames>	interface to UNIX grep
; egrep <pattern> <filenames>	interface to UNIX egrep
; fgrep <pattern> <filenames>	interface to UNIX fgrep
;
;VARIABLES
;
; use-async-processes	If TRUE, runs grep as asynchronous process,
;			otherwise uses filter-region.  Must be FALSE (0)
;			on systems without asynchronous process
;			capability.
;
; grep-buffer	    	gives the name of the grep process buffer in which
; 			grep output is to be collected.  Defaults to
; 			"grep-output".
; 
;----------------------------------------------------------------------


(setq-option-default grep-buffer	"grep-output")

(defun (grep	$pattern $files $cmd $grepper
    (save-excursion
	(setq $pattern (arg 1 ": grep (pattern) "))
	(if (= (length $pattern) 0)
	    (error-message "missing pattern to grep"))
	; check for switch, if there remove the dash
	; because we already send a switch to grep
	(if (= (substr $pattern 1 1) '-')                      ; {2}
	    (setq $pattern (substr $pattern 2 (length $pattern))) ; {2}
	    (setq $pattern (concat " " $pattern))
	)
	(setq $files (arg 2 ":_files "))
	(setq $files (concat $files " /dev/null"))              ; {2}
	(setq $grepper (if (> (nargs) 2) (arg 3) "/bin/grep"))
	(setq $cmd (concat $grepper " -n" $pattern " " $files))
	
	(execute-shell-command $cmd grep-buffer "%f:%l:")
    )
    (novalue)
))

(defun (egrep
    (grep (arg 1 ": egrep (pattern) ")
	  (arg 2 ":_files ")
	  "egrep")
))

(defun (fgrep
    (grep (arg 1 ": fgrep (pattern) ")
	  (arg 2 ":_files ")
	  "fgrep")
))
