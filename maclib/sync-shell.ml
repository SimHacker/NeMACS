; sync-shell.ml	    pseudo-shell-windows for non-asyncproc Emaces
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;
;      Enables you to execute shell commands without having to start a
; real shell.  This is for systems on which asynchronous processes
; do not work.
;
;DESCRIPTION
; NOTE: This package is only used on systems on which asynchronous
; processes are not supported.  If your system supports asynchronous
; processes, you should use the shell command from process.ml instead.
;
; This package implements a synchronous shell buffer, which simulates
; (although not very well) a shell.  Lines that you type into a shell
; buffer are executed by a shell when you type RETURN.  Emacs inserts
; a '%' at the beginning of a new line as a prompt to let you know it
; is ready for you to type a shell command.  (The line must begin with
; the '%', so don't delete it.)  The command is executed synchronously
; (using filter-region) so you must wait for it to finish before you can
; type anything else.
;
; Note that each command is executed by a separate shell, so that commands
; like cd or assignments to shell variables do not affect subsequent
; commands.  To 'cd' temporarily for a single command, you can
; type, for instance, "cd /tmp	; diff -b orn orn2"
; To 'cd' for many commands, you can simply change Emacs's own current
; directory, so that the shells will inherit it, by typing, for instance,
;   ESC-x cd /tmp<RETURN>
; 
;KEY BINDINGS
;
;   ^X^P    shell-mode		makes the current buffer be a shell buffer
;   RETURN  #sync-shell-exec	executes the current line as a shell command
;
;SEE ALSO
;
;     process.ml
;
;     The description for the use-async-processes variable.
;
;HISTORY
;
; error checking and general changes done by David Medinets in 1984
;----------------------------------------------------------------------

(declare-global &shell_old_buff)

(defun (shell
     (bind-to-key "shell-mode" "\^x\^p")
     (setq &shell_old_buff (current-buffer-name))
     (pop-to-buffer "shell")
     (local-bind-to-key "#sync-shell-exec" "\^m")
     (pop-to-buffer &shell_old_buff)
     (shell-mode)
  )
)
		
(defun (shell-mode
     (if (= (current-buffer-name) "shell")
        (pop-to-buffer &shell_old_buff)
        (progn 
           (setq &shell_old_buff (current-buffer-name))
           (pop-to-buffer "shell")
           (end-of-file)
           (newline)
           (insert-string "% ")
        )
     )
  )
)


(defun (#sync-shell-exec    command
      (beginning-of-line)
      (if (looking-at "% ")
         (progn 
            (forward-character)
	    (set-mark)
	    (end-of-line)
	    (setq command (region-to-string))
	    (newline)
	    (set-mark)
	    (message "Working on your command.")
	    (sit-for 10)
	    (filter-region command)
	    (insert-string "% ")
         )
	 (progn 
	   (end-of-line)
	   (message "That was not a command line")
	   (sit-for 20)
	   (next-line)
         )
      )
   )
)
