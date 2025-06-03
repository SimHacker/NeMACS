; globalrep.ml	    global query replace
; 
; This library is UNSUPPORTED - it is not guaranteed to work.
; 
;		Copyright (c) 1989 UniPress Software, Inc.
; 
; This package uses grep to find instances of a target string,
; then does a query replace on each file in which they occur.
; First run global-replace, which reads the target and replacement strings
; via a transient recursive edit.  Then it invokes execute-command
; (in execute.ml) to run grep in an asynchronous process.  When the grep
; has finished, you can run the command do-replace, which visits each file
; in turn and does a query replace for each pair of target/replacement
; strings.  Once all the targets have been processed, you can invoke
; next-command-error (bound to ^X^N by default) to look at the site of
; each replacement to make sure it worked ok, to fix formatting glitches
; caused by different lengths of the replaced strings from the originals,
; etc.
;
(autoload "execute-command" "execute.ml")
(defun (global-replace	$grfiles
    (setq $grfiles (arg 1 ": global-replace (in files) "))
    (do-grep $grfiles)
    (message "When this process finishes, execute do-replace.")
))

; starts a grep on the target strings found in the "Replace" buffer.
;
(defun (do-grep	    $cmd $dgfiles
    (setq $dgfiles (arg 1 ": do-grep (through files) "))
    (#start-editor-window "Replace" " Editing replacement strings"
	(setq @editor-description (concat 
"You are editing a list of target/replacement strings.\n"
"You got here by invoking do-grep.\n"
	))
	(make-buffer-word-list)
	(beginning-of-file)
    )
    (temp-use-buffer "*do-grep*"
	(erase-buffer)
	(yank-buffer "Replace")
	(beginning-of-file)
	(re-replace-string "^\\([^ \t]*\\)[ \t]*.*" "\\1")
	(write-named-file "/tmp/a")
    )
    (setq $cmd (concat "fgrep -n -f /tmp/a " $dgfiles))
    (execute-command $cmd "fgrep" "%f:%l:")
))
(defun (do-replace  target
   (while (! (error-occurred (next-command-error)))
	(for-each-word "Replace" "target"
	    (error-occurred
		(query-replace-string target (get-word-in-buffer "Replace"))
	    )
	)
   )
))
