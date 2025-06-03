; dired.ml	a directory-editing package
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package allows you to "edit" a directory by moving the cursor around
; in a buffer that has a listing of the files in that directory and typing
; commands that do things to those files.
;
;SYNOPSIS
;
;   dired	use a listing of a directory to examine or delete its files
;
;   dired-mode	turns current buffer into a dired listing buffer, or, if it
;		already is one, suspends interpretation of dired commands 
;
;KEY BINDINGS
;
;   n		go to next file (all next-line key sequences work)
;   p		go to previous file (all previous-line key sequences work)
;   d		mark file on this line for deletion (upon exit from dired)
;   u		remove deletion mark from file
;   DEL		go back to previous file, remove deletion mark
;   e, v	Recursive-edit the current file
;   r		remove current listing line (file won't be deleted)
;   q		exit dired, querying before performing deletions
;   ?		show list of dired commands
;   ESC-^T	temporarily turn off dired commands
;   !		view file through shell command (file is not modified)
;   |		filter file through shell command (file *is* modified)
;
; 
;VARIABLES
;
;   dired-visit-recursively 	if nonzero, the 'e' and 'v' dired commands
; 				visit the file in a recursive edit, so you
; 				can return to the dired buffer by typing
; 				^C.  Otherwise, the file is visited at the
; 				current edit level, and you must return to
; 				the dired buffer "by hand" via ^X-^B,
; 				^X-^O, or moving to its window.
;
;DESCRIPTION
;
; dired creates a listing of a given directory in a buffer.  You can use
; Emacs commands, such as ^N, ^P, etc., to move the cursor around to point
; at the file listings in that buffer, and type commands to do things to
; those files.  The "current file" in this context is the file on whose
; listing line the cursor rests at any given time.  By typing one of the
; commands listed above, you can examine the current file, mark it for
; later deletion it, or undelete it.  Asking to examine a file that is
; really a directory will invoke another instance of dired on that
; directory.
; 
; After you have marked the files you want to delete, you can go ahead and
; delete them by typing 'q'.  This will remove all but the lines marked for
; deletion, and asks whether to delete each one, in turn.  If you type 'y'
; in response to the "Delete <file>? " prompt, that file will be deleted
; immediately, its line removed from the listing buffer, and dired will go
; on to ask about the next marked file.  If you type 'n', the file will not
; be deleted, but its line will be removed from the listing buffer.
; Typing '!' in response  to the prompt deletes the file it is asking
; about, and all the other marked files, without asking further.
;
; The functions flush-lines and keep-lines are useful in the dired listing
; buffer.  These functions delete all lines that contain or do not contain
; a given pattern.  Lines that are deleted from listing buffer are not
; considered for deletion, even if you had marked them as such while in
; dired. .  For example,
;	ESC-x flush-lines *.ml<cr>
; will keep dired from trying to delete any of the .ml files in a directory.
;
; The '|' command asks for a shell command and filters the current file
; through it.  The command is executed by the shell named by
; non-interactive-shell-name with the current file as standard input; the
; command's standard output replaces the contents of the file.  The
; original contents of the file are saved in a backup file, as created by
; visit-file (see backup-before-writing, backup-by-copying, and
; backup-by-copying-when-linked).  
; 
; Note 	to csh users:  the filter output is redirected directly into the
; 	file (after creating the backup) in order to preserve links.  This
; 	will fail if the shell refuses to redirect output into an existing
; 	file.  "csh" refuses to do it if the shell variable "noclobber" is
; 	set.  Setting non-interactive-shell-name to "/bin/sh" almost always
; 	sidesteps this problem.  The preferred way is not to set noclobber
; 	(in .cshrc) if the shell is not interactive -- if $prompt is
; 	initially null, then the shell is probably not interactive.  For
; 	example, the following lines in .cshrc will do this, and also avoid
; 	setting the prompt if the shell is not interactive:
; 
;		if ($?prompt) then
;		    set noclobber
;		    set prompt='prompt \!% '
;		endif
;
; 
; The '!' command asks for a shell command and "views" the current file
; through it, without modifying the file itself in any way.  The shell used
; is the one named by non-interactive-shell-name.  Any occurrence of the
; character '#' in the given command string is replaced literally by the
; name of the file; otherwise, the file name is tacked onto the end of the
; given string, set off by a single space.  The command's standard output
; is displayed in a typeout window.  This is useful for such filters as
; 'wc' (which displays number of lines, words, and characters in the file)
; as well as 'fmt', 'nroff', and 'awk'.
;
; Dired listing buffers are initially placed in dired-mode, meaning that
; keys that you type while in that buffer are interpreted as dired commands
; rather than normal Emacs commands.  For example, 'n' and SPACE are bound
; to next-line instead of self-insert.  Invoking ESC-^T in a dired buffer
; temporarily "suspends" dired mode so that keys are interpreted as normal
; Emacs commands.  This is useful if you want to edit the listing as text,
; rather than move around in it and mark files.  Typing ESC-^T again
; restores the buffer to dired-mode so that dired commands work once again.
;
; You can invoke dired-mode in any buffer to turn it into a dired listing
; buffer, in which dired commands work as in a buffer created by dired
; itself.  Instead of having dired create the list of names for you, you
; supply the file names yourself by inserting them into the buffer somehow,
; one name per line.  The string after the last space or tab on the line is
; considered to be the file name, and there must be a space at the
; beginning of each line as a placeholder for the dired "deleted" mark
; ('D').  Note that there can be other information between that first space
; and the file name, just as in the "ls" listing produced by dired; this
; information is ignored by dired.  The file names will be interpreted
; relative to the current working-directory.
; 
;LATER
; - have commands to sort the listing on various fields by filtering the
;   region through sort with the proper field-specifying arguments.
;
;----------------------------------------------------------------------


; Enables fancy commands in dired buffers.
; fancy-dired-buffers is true if dired buffers are to respond to the 
; following commands:
;    n ^N SPACE	next line
;    p ^P ^H	previous line
;    r		remove line from listing; such files are not deleted
;    ?		this message
;    e v	visit the current file in a recursive edit
; 
(setq-option-default fancy-dired-buffers 1)

(setq-option-default dired-visit-recursively 0)

; &dired-list-command is set to the command that produces the list of files
; in the dired listing buffer.  dired will append the name of the directory
; being edited to &dired-list-command, and pass the result to a shell for
; execution.  The default listing command may be different for each system
; (system V, 4.nbsd, etc.).  When defining this variable, keep in mind the
; following:
;
;	- be careful about aliases - try to use an absolute path name for
;	  the listing program
;	- be sure the command string ends with a space to set off the
;	  directory name when it is appended to the command
;	- the name of the file must be the very last thing in its listing
;	  line, with no trailing characters.  In particular, the command
; 	  "ls -F" on some systems loses because it appends a trailing 
; 	  character to the name of the file to indicate its type.
;
(setq-option-default &dired-list-command
    (if sys_4.2bsd	"/bin/ls -lL "
	sys_sysv	"/bin/ls -l "
	; if none of the above
	"ls -l "
    )
)


;----------------------------------------------------------------------
; listing-specific functions that know the format of the listing lines
;----------------------------------------------------------------------

(defun (#dired-get-listing  $list
    (setq $list (arg 1 ": #dired-get-listing (of files) "))
    (erase-buffer)
    (message-for 0 "Getting listing of " $list ", wait...")
    (set-mark)
    (filter-region (concat &dired-list-command $list))
    (beginning-of-file)
    (if (looking-at "total")
	(delete-current-line)
    )
    (error-occurred (re-replace-string "^." " &"))
))

(defun (#dired-update-listing-line $list
    (setq $list (file-leaf-name (#dired-get-fname)))
    (save-excursion
	(beginning-of-line)	    ;  if only mark-line took arguments:
	(forward-character)	    ;  past leading space
	(set-mark)	;  0 for mark this line, 1 mark this line and its nl
	(next-line)
	(beginning-of-line)
	(filter-region (concat "cd " @editor-object-name ";"
				&dired-list-command $list))
    )
))

; #dired-to-resting-place moves dot to the beginning of the file name in the
; current listing line.  This is installed as the key-update-hook in
; dired-mode.
; 
(defun (#dired-to-resting-place
    (error-occurred 
	(end-of-line)
	(re-search-reverse "[ \t]")
	(forward-character)
    )
))

; mark the current line with the given character
;
(defun (#dired-mark-line
    (beginning-of-line)
    (delete-next-character)
    (insert-character (arg 1))
))

(defun (#dired-flush-unmarked-lines
    ; remove all lines beginning with a space
    (beginning-of-file)
    (error-occurred (re-replace-string "^ [^\n]*\n" ""))
))

; return nonzero if curent line is marked for deletion (moves dot)
;
(defun (#dired-is-marked-for-deletion
    (beginning-of-line)
    (= (following-char) 'D')
))

; #dired-get-fname returns the name of the file described by the listing
; line on which dot currently lies.
; 
(defun (#dired-get-fname $s
    (save-excursion
	(end-of-line)
	(re-search-reverse "[ \t]")
	(forward-character)
	(set-mark)
	(end-of-line)
	(setq $s (region-to-string))
	(if (= (string-to-char $s) '/')
	    $s
	    (concat @editor-object-name "/" $s))
    )
))

; #dired-change-fname <name> replaces the name of the file in the current
; listing line with the given name.
; 
(defun (#dired-change-fname
    (end-of-line)
    (set-mark)
    (re-search-reverse "[ \t]")
    (forward-character)
    (erase-region)
    (insert-string (arg 1))
))

; #dired-fix-dirname makes sure @editor-object-name is valid.  If it is null,
; sets it to the current working directory, expands it to an absolute
; pathname, and trims trailing '/' (if the directory itself is not "/")
;
(defun (#dired-fix-dirname
    (if (= "" @editor-object-name)
	(setq @editor-object-name (working-directory))
    )
    (setq @editor-object-name (expand-file-name @editor-object-name))
    (if (! (file-is-directory @editor-object-name))
	(setq @editor-object-name (file-directory-name @editor-object-name))
    )
    (if (&  (= "/" (substr @editor-object-name -1 1)) 
	    (!= "/" @editor-object-name)
	)
	(setq @editor-object-name (substr @editor-object-name 1 -1))
    )
))

;----------------------------------------------------------------------
; main entry points
;----------------------------------------------------------------------

(defun (dired	$dir $buf $on-entry-buf	transient-pop-up-frame
    (setq transient-pop-up-frame 1)
    (setq $dir (file-name-arg 1
		(concat ": dired (on directory) [" (working-directory) "] ")
    ))
    (if (= "" $dir) (setq $dir (working-directory)))
    (setq $buf  (if (> (nargs) 1) (arg 2) $dir))
    (#start-editor-window $buf

	; we turn off the subsystem first in case we are invoked in the same
	; buffer with a different directory.
	(provide-prefix-argument 0 (dired-mode))

	; we set both object name and description here because
	; #dired-fix-dirname might change @editor-object-name
	; 
	(setq @editor-object-name $dir)
	(setq @editor-object-description $dir)

	(#dired-get-listing @editor-object-name)
	(provide-prefix-argument 1 (dired-mode))
	(#dired-to-resting-place)
	(message "Type " 
	    (where-is-bound @editor-exit-action) " to exit, "
	    @point-help-hook " for help"
	)
    )
))

; dired-mode sets up the current buffer as a directory editor.
;
; nonzero prefix arg	-> turn it on
; zero prefix arg	-> turn it off
; no prefix arg		-> toggle it
; 
(defun (dired-mode
    (#enter-subsystem	"dired-mode"
	; turn it on
	(progn
	    ; make sure each line begins with whitespace to leave room for
	    ; the deletion marker 'D'
	    (save-excursion
		(beginning-of-file)
		(if (looking-at "[^ \t][^ \t]")
		    (error-occurred (re-replace-string "^" "  "))
		)
	    )

	    (#dired-fix-dirname)    ; make sure @editor-object-name is valid

	    (set-buffer-icon-image	"folder")

	    (use-syntax-table		"file-name")
	    (use-local-map		"@dired-keymap")

	    (setq @editor-save-action	"#dired-dispose")
	    (setq @editor-save-description "dispose marked files")
	    (setq @editor-exit-description "dispose files & exit")

	    (set-point-select-hook	"#dired-examine")
	    (set-point-delete-hook	"#dired-mark-for-deletion")
	    (setq @key-update-hook	"#dired-to-resting-place")

	    (#do-point-keybindings fancy-dired-buffers)

	    (setq @editor-description (concat
"You are in a dired buffer editing directory " @editor-object-name "\n"
"The following commands are valid in this dired buffer:\n"
(if fancy-dired-buffers
    (concat 
"    n ^N SPACE	next line\n"
"    p ^P ^H	previous line\n"
"    r		remove line from listing; such files are not deleted\n"
"    ?		this message\n"
"    e v		visit the current file in a recursive edit\n"
    )
    ""
)
"    d		mark or unmark a file for deletion (when dired exited by q)\n"
;"    u		un-mark for deletion (file will not be deleted)\n"
;"    DELETE	back up to file on previous line and un-mark it\n"
"    m		rename current file (new leaf name within this directory)\n"
"    !		view file through shell command (file is not modified)\n"
"    |		filter file through shell command (file *is* modified)\n"
"    l L		update current listing line, or all lines if prefix arg\n"
"    c		compress the current file\n"
"    q		delete marked files and exit dired\n"
"    ESC-^T	turn off dired-mode temporarily; type it again to restore\n"
"    ^V		next page\n"
"    ESC-v	previous page\n"
"\n"
"Names are shown relative to " @editor-object-name ".\n"
"Also useful in dired mode are the functions flush-lines and keep-lines,\n"
"which delete all lines that contain or do not contain a given pattern.\n"
"Lines that are deleted from listing buffer are not considered for\n"
"deletion.  For example\n"
"   ESC-x flush-lines *.ml$<cr>\n"
"will keep dired from trying to delete all the .ml files in a directory.\n"
	))
	)
	; turn it off
	(progn
	    (setq @key-update-hook "nothing")
	)
    )
))

; #dired-dispose deletes the files that were marked for deletion by
; #dired-mark-for-deletion.  If not all files were disposed, generates an
; error so that the editor subsystem will not exit but will remain active so
; the user can do something about the undisposed files.  This is installed as
; the @editor-save-action in dired-mode.
;
(defun (#dired-dispose
    (if (buffer-size)
	(progn	    $stop	    $noask
	    (#dired-flush-unmarked-lines)
	    (beginning-of-file)
	    (while (! (eobp))
		(check-for-abort)
		(if (#dired-is-marked-for-deletion)
		    (#dired-ask-about-delete)
		    (next-line)
		)
	    )   ;  while
	)	; dispose
    )   ; if buffer not empty
    (if (buffer-size)
	(error-message "Some files not disposed")
	(make-buffer-unmodified)
    )
))

;----------------------------------------------------------------------
; functions bound to keys in dired mode
;----------------------------------------------------------------------

; #dired-list-group updates the listing line for the current file.
; Use this if you think the file has changed and you want to see its new
; size, write date, etc.  If given a prefix argument, updates the list of
; all the files in the group.
; 
(defun (#dired-list-group
    (if prefix-argument-provided
	(#dired-get-listing @editor-object-name)
	(#dired-update-listing-line)
    )
))

; #dired-mark-for-deletion marks the file on which dot lies so that it will
; be deleted when files are disposed, which usually happens when dired is
; exited.
; 
(defun (#dired-mark-for-deletion
    (if (file-is-directory (#dired-get-fname))
	(error-message "You cannot delete a directory with dired")
    )
    (if (#dired-is-marked-for-deletion)
	(#dired-mark-line ' ')
	(#dired-mark-line 'D')
    )
    (next-line)
    (#dired-to-resting-place)
))

; #dired-unmark-for-deletion undoes the effect of #dired-mark-for-deletion,
; so that this file will not be deleted when files are disposed.
; 
(defun (#dired-unmark-for-deletion
    (#dired-mark-line ' ')
    (next-line)
    (#dired-to-resting-place)
))

(defun (#dired-backup-unmark
    (previous-line)
    (#dired-mark-line ' ')
    (#dired-to-resting-place)
))

; filter current file through given shell command.  We first visit the file
; and write it out to create a backup file.  We could filter it through the
; command in that buffer, but then we would not be able to see the errors
; generated by the command -- they would just get put into the file as
; text.  Instead, we copy the file's contents to a scratch file and execute
; the command in a "filter buffer", passing it the scratch file as standard
; input, and directing its standeard output to the current file.  (It would
; be nice to be able to use the backup file instead of having to copy it,
; but that won't always work, if the backup file is made by linking.)  We
; assume that all valid filter output goes to standard output, and that any
; output from that command that stays in the filter buffer is a report of
; some error that the filter wrote to stderr, so it is displayed in a typeout
; window.
;
(defun (#dired-filter	$cmd $file  $scratchfile
    (setq $file (#dired-get-fname))
    (setq $scratchfile (#scratch-file-name "dired"))
    (setq $cmd (arg 1 (concat
			":_filter " 
			$file " (through shell command) ")))
    (temp-use-file $file	; awful crock to create backup file
	(write-current-file)
    )
    ; then we do this so we can see errors separately
    (setq $cmd (concat "cp " $file " " $scratchfile ";"
		    $cmd "< " $scratchfile ">" $file))
    (#fast-exec-cmd
	(filter-region $cmd)
	(message "Filter succeeded.")
    )
))
(defun (#dired-shell-cmd    $cmd $file
    (setq $file (#dired-get-fname))
    (setq $cmd (arg 1 (concat
			":_view " 
			$file " (through shell command) ")))
    (setq $cmd
	(temp-use-buffer "*scratch*"
	    (erase-buffer)
	    (insert-string $cmd)
	    (beginning-of-file)
	    (set-mark)
	    (if (error-occurred (replace-string "#" $file))
		(progn (end-of-file) (insert-string " " $file)))
	    (region-to-string)
	)
    )
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(filter-region $cmd)
	(beginning-of-file)
	(use-typeout-window "*scratch*")
    )
))

; #dired-rename renames the file on which dot lies.
; This is to be used only within dired buffers.
; 
(defun (#dired-rename	$oldname $newname $cmd
    (setq $oldname (#dired-get-fname))
    (setq $newname (arg 1 (concat ":_rename " $oldname " to: ")))
    (setq $cmd (concat "mv " $oldname " " @editor-object-name "/" $newname))
    (#fast-exec-cmd
	(fast-filter-region $cmd)
	(#dired-change-fname $newname)
    )
))

; #dired-compress compresses the file on which dot lies.
; This is only to be invoked within dired buffers.
; BUG: This executes the compress, but ALWAYS renames the file in the
; listing, even if the compress failed.  Also, the compress program might
; later use a different suffix...
; 
(defun (#dired-compress
    (#dired-shell-cmd "compress #")
    (#dired-change-fname (concat (#dired-get-fname) ".Z"))
))

; execute a shell command.  $cmd is expected to be bound to shell command,
; arg 1 is fast-filter-region or filter-region, arg 2 is what to do if
; it worked, in which case nothing else noticable happens.  If the command
; generates *any* output at all, it is treated as an error and displayed in
; a typeout window.
; 
(defun (#fast-exec-cmd
    (if (temp-use-buffer "*scratch*"
	    (erase-buffer)
	    (set-mark)
	    (arg 1)
	    (buffer-size)
	)
	(use-typeout-window "*scratch*"
	    (beginning-of-file)
	    (insert-string "Error trying to do\n" $cmd "\n")
	    (beginning-of-file)
	)
	(arg 2)
    )
))

; #dired-examine pops up a window editing the file on which dot lies.
; This is the select action in dired buffers.
; 
(defun (#dired-examine $de-file
    (setq $de-file (#dired-get-fname))
    (message-for 0 "Visiting file " $de-file)
    (if (file-is-directory $de-file)
	(visit-file $de-file)
	(if dired-visit-recursively
	    (save-window-excursion
		(visit-file $de-file)
		(do-recursive-edit
		    (progn
			(setq @editor-class-name	"file")
			(setq @editor-object-name	$de-file)
			(setq @editor-description (concat
"You got here by typing the 'e' or 'v' subcommand in the dired\n"
"buffer " (current-buffer-name) ", to which you will be returned\n"
"when you exit the recursive edit by typing %w" @editor-exit-action ".\n"
			))
		    )
		)
	    )
	    (visit-file $de-file)
	)
    )
))


; ask to delete the file on the current line, delete if user says yes.
;
(defun (#dired-ask-about-delete	     $file	$ans
    (setq $file (#dired-get-fname))
    (if (! $noask)
	(setq $ans (get-tty-keys (concat "Delete " $file "? "))))
    (if (|  $noask
	    (setq $noask (= $ans "!"))
	    (= $ans "y"))
	(if (delete-file $file)
	    (progn
		(message "Error deleting " $file)
		(sit-for 5)
		(next-line)
	    )
	    (delete-current-line)
	)
	(= $ans "n")
	    (delete-current-line)
	(| (= $ans "?") (= $ans #help-key))
	(save-excursion
	    (typeout-text
"You are in dired, disposing of files you previously marked for deletion.\n"
"You can choose to go ahead and delete the file, or to leave it intact\n"
"(in case you did not really mean to mark it).  Type one of the following:\n"
"   y	    to delete this file now, and go on to ask about the next one\n"
"   n	    to skip this file without deleting it\n"
"   !	    to delete this and all the rest of the marked files now\n"
"   ^G	    to abort without deleting any more files\n"
	    )
	)
    )
))



;----------------------------------------------------------------------
; following code is executed at load time
;----------------------------------------------------------------------

(with-local-map "@dired-keymap"
    (local-rebind "illegal-operation" "self-insert" "\^G")

    (local-bind-to-key "describe-editor-subsystem"  "?")

    (local-bind-to-key "#dired-rename"		    "m" "M")
    (local-bind-to-key "#dired-compress"	    "c" "C")
    (local-bind-to-key "#dired-list-group"	    "l" "L")
    (local-bind-to-key "#dired-filter"		    "|")
    (local-bind-to-key "#dired-shell-cmd"	    "!")
    (local-bind-to-key "#dired-backup-unmark"	    "\177")
    (local-bind-to-key "#dired-unmark-for-deletion" "u" "U")
    (local-rebind "switch-context" "switch-context" "\e\^t")
)
(novalue)
