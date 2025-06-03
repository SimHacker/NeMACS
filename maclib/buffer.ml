; buffer.ml	functions to return and display information on buffers
;
;		Copyright (c) 1988	UniPress Software, Inc.
;
; This package provides commands to display information about existing
; buffers, and primitives to do things to each buffer in a set.
;
;SYNOPSIS
;
; list-all-buffers		displays the list of buffers in a typeout
;				window.  You can edit the list, as with
;				edit-buffer-list, by entering a recursive edit
;				on the typeout window (^R).  If given a prefix
;				argument, shows scratch buffers as well.
;
; list-modified-buffers		displays info on all modified non-scratch
; 				buffers.  If given a prefix argument, shows
; 				scratch buffers as well.
; 				
; list-all-files 		displays info on all buffers that are
; 				visiting a file.
;
; list-modified-files 		displays info on all file buffers that have
; 				been modified but have not yet been written
; 				to their associated file
;
; edit-buffer-list		pops up a window on the list of existing
;				buffers so that the user may type commands to
;				delete, open, close, hide, show, bring to top,
;				or bring to bottom any of the buffers.
;
; edit-file-list		pops up a window on the list of file buffers
;				so that the user may type commands to delete,
;				open, close, hide, show, bring to top, or
;				bring to bottom any of the buffers.
; 
; #buffer-list-editor		places the current buffer in a mode suitable
;				for editing the list of buffers as produced by
;				list-buffers.
; 	
; write-some-modified-files	For each modified file buffer, asks if you
; 				want to write the changes to the file.  If
; 				you say yes, it writes the changes out
; 				immediately and goes on to ask about the
; 				next modified file.
;
; describe-current-buffer	displays in the minibuffer one line of
; 				information about the current buffer,
; 				including its size and its associated file.
;				This can be useful if you are in a window
; 				whose mode-line does not show the buffer
; 				name.
; 
; delete-some-buffers		offers to delete each buffer, asking for
;				confirmation before deleting a modified
; 				buffer.
;
; revert-file		deletes the current buffer without writing the
; 			file, reads the file fresh from disk.  Tries to
; 			leave dot where it had been.
;
; delete-current-buffer	deletes the current buffer.  If the buffer is
;			modified, asks for confirmation when invoked
;			interactively.
; 
; delete-current-file	deletes the file associated with the current buffer.
;
; rename-current-file	Renames the file associated with the current
; 			buffer.  The buffer still looks at the same file
; 			under its new name (so that ^X^S will write it to
; 			the new name).  When invoked interactively, if there
;			is already a file with the new name, asks if you want
;			to overwrite it.  If non-interactive, overwrites
;			existing files without confirmation.
;
; The following are primitives intended for use by MLisp programs.
;
; buffer-file-name 		returns the name of the file associated
; 				with the given buffer, or the null string
; 				if it has no file.
;
; buffer-is-scratch		returns non-zero if given buffer is a
; 				scratch buffer.
;
; #scratch-buffer-name		returns a unique scratch buffer name based
; 				on the given key.
;
;
;DESCRIPTION
;
; The "list" commands in this package display, in a typeout window, the
; names of buffers along with their size and associated file.  If a buffer
; is modified, a '*' appears on its line in the display.
;
; The list-xxx-buffers commands do not show scratch buffers unless given a
; prefix argument.  Scratch buffers are usually created by MLisp packages
; to store information they use internally.  By convention, the names of
; such buffers begin with a punctuation character to distinguish them from
; non-scratch buffers.  (This definition of "scratch buffer" is different
; from the older one used by the internals of Emacs, where it means
; "non-file buffer".  This is what the "Scr" means in the output produced
; by list-buffers [list-buffers is now obsolete, having been replaced by
; list-all-buffers]).
;
; A "file buffer" is one that has an associated file.  (File buffers may be
; scratch buffers but are usually not.)  The list-xxx-files commands show
; information on such buffers.
;
; The primitives buffer-file-name and buffer-is-scratch return information
; about a buffer, given its name.
;
;NOTE
; This package (buffer.ml) is intended to replace the list-buffers command,
; which displays a prettified listing of all buffer names, their type,
; associated file, size, and mode.  This display is suitable for users to
; look at, but MLisp packages have difficulty extracting useful information
; from it.
;----------------------------------------------------------------------

;----------------------------------------------------------------------
; generally useful functions
;----------------------------------------------------------------------

(defun (#scratch-buffer-name	   $i $key $sbn-buf
    (setq $key (arg 1))
    (while (buffer-exists (setq $sbn-buf (concat "*" $key "-" (++ $i) "*"))))
    $sbn-buf
))

;----------------------------------------------------------------------
; recent buffer list
;----------------------------------------------------------------------

; The recent buffer list contains the buffers that have been visited
; recently, with the most recent at the top.  Each time a buffer is made
; current with switch-to-recent-buffer, its name is moved to the top of the
; list.  The least-used buffers tend to be at the end of the list.
; 

; #next-recent-buffer rotates the list of recent buffers forward one slot, so
; the top entry moves to the bottom, and returns the name that is then on top
; of the list.
; 
(defun (#next-recent-buffer $buf
    (temp-use-buffer "*recent-buffers*"
	(beginning-of-file)
	(mark-line)
	(setq $buf (region-to-string))
	(delete-current-line)
	(end-of-file)
	(if (length $buf)
	    (insert-string $buf "\n")
	)
	(#most-recent-buffer)
    )
))

; #previous-recent-buffer rotates the list of recent buffers back one slot, so
; the bottom entry moves to the top, and returns the name that is then on top
; of the list.
; 
(defun (#previous-recent-buffer $buf
    (temp-use-buffer "*recent-buffers*"
	(end-of-file)
	(previous-line)
	(mark-line)
	(setq $buf (region-to-string))
	(delete-current-line)
	(beginning-of-file)
	(if (length $buf)
	    (insert-string $buf "\n")
	)
	(#most-recent-buffer)
    )
))

; #most-recent-buffer returns the name of the buffer on top of the recent
; buffer stack.
; 
(defun (#most-recent-buffer
    (temp-use-buffer "*recent-buffers*"
	(if (! (buffer-size))
	    (progn
		(list-buffer-names)
		(#buffer-list-editor)
	    )
	)
	(beginning-of-file)
	(mark-line)
	(region-to-string)
    )
))

; #push-recent-buffer moves the given buffer to the top of the recent buffer
; list.  If the buffer is already in the list, it is removed from its
; current position first.
; 
(defun (#push-recent-buffer	$buf
    (setq $buf (arg 1 ": #push-recent-buffer "))
    (temp-use-buffer "*recent-buffers*"
	(beginning-of-file)
	(error-occurred
	    (save-search
		(re-replace-string (concat "^" (quote $buf) "\n") "")
	    )
	)
	(provide-prefix-argument (arg 2) (next-line))
	(beginning-of-line)
	(insert-string $buf "\n")
    )
))

; #delete-recent-buffer-name <buffer> deletes the given name from the list
; of recent buffers.
; 
(defun (#delete-recent-buffer-name  $buf
    (setq $buf (arg 1))
    (temp-use-buffer "*recent-buffers*"
	(beginning-of-file)
	(error-occurred
	    (save-search
		(re-replace-string (concat "^" (quote $buf) "\n") "")
	    )
	)
    )
))

; switch-to-recent-buffer switches to the given buffer, offering the list of
; recent buffers as possible choices.
; 
(defun (switch-to-recent-buffer	    $rbuf   $cbuf
    (setq $cbuf (current-buffer-name))
    (setq $rbuf (#most-recent-buffer))
    (setq $rbuf 
	(if (interactive)
	    (get-tty-word
		(concat ": switch-to-recent-buffer ")
		"*recent-buffers*"
		$rbuf
		1
	    )
	    (arg 1)
	)
    )
    (switch-to-buffer $rbuf)
    (#push-recent-buffer $cbuf 0)
))

; next-recent-buffer switches to the next buffer in the recent buffer list.
; 
(defun (next-recent-buffer
    (switch-to-buffer (#next-recent-buffer))
))

; previous-recent-buffer switches to the previous buffer in the recent
; buffer list.
; 
(defun (previous-recent-buffer
    (switch-to-buffer (#previous-recent-buffer))
))


;----------------------------------------------------------------------
; Buffer list editor
;----------------------------------------------------------------------

(defun (list-buffer-names
    (#insert-or-typeout (interactive)	"*buffer-names*"
	(setq @subsys-start-program	"(list-buffer-names)")
	(#buffer-list-editor)
	(&list-buffer-names)
	(setq @editor-object-name	"buffer names")
    )
))

(defun (list-all-buffers
    (#insert-or-typeout (interactive) "*buffer-list*"
	(setq @subsys-start-program	"(list-all-buffers)")
	(#buffer-list-editor)
	(setq @editor-object-name	"list of all buffers")
	(setq @editor-class-name	"list")
	(for-each-selected-buffer
	    (|	;&buffer-info-mlisp
		prefix-argument-provided
		(! (buffer-is-scratch %buffer-to-test))
	    )
	    (#insert-buffer-info)
	)
    )
))

(defun (list-modified-buffers
    (#insert-or-typeout (interactive) "*buffer-list*"
	(setq @editor-object-name	"list of modified buffers")
	(setq @subsys-start-program	"(list-modified-buffers)")
	(#buffer-list-editor)
	(for-each-selected-buffer
	    (& (buffer-is-modified %buffer-to-test)
	       (| prefix-argument-provided
	          (! (buffer-is-scratch %buffer-to-test))
	       )
	    )
	    (#insert-buffer-info)
	)
    )
))

(defun (list-all-files
    (#insert-or-typeout (interactive)	"*buffer-list*"
	(setq @subsys-start-program	"(list-all-files)")
	(#buffer-list-editor)
	(setq @editor-object-name	"list of all files")
	(setq @editor-class-name	"list")
	(for-each-selected-buffer
	    (length (buffer-file-name %buffer-to-test))
	    (#insert-buffer-info)
	)
    )
))


(defun (list-modified-files
    (if (mod-exist)
	(#insert-or-typeout (interactive) "*buffer-list*"
	    (setq @editor-object-name	"list of modified files")
	    (setq @subsys-start-program	"(list-modified-files)")
	    (#buffer-list-editor)
	    (for-each-selected-buffer
		(& (buffer-is-modified %buffer-to-test)
		   (length (buffer-file-name %buffer-to-test)))
		(#insert-buffer-info)
	    )
	)
	(message "No modified files exist")
    )
    (novalue)
))

(defun (edit-file-list
    (#start-editor-window "*buffer-list*"
	(erase-buffer)
	(list-all-files)
	(beginning-of-file)
	(setq @subsys-start-program "(edit-file-list)")
    )
))

(defun (edit-buffer-list
    (#start-editor-window "*buffer-list*"
	(erase-buffer)
	(list-all-buffers)
	(beginning-of-file)
	(setq @subsys-start-program "(edit-buffer-list)")
    )
))

; #buffer-list-editor sets up the current buffer as a buffer list editor.
; 
(defun (#buffer-list-editor
    (#enter-subsystem "#buffer-list-editor"
	(progn
	    (use-syntax-table "buffer-name")
	    (use-local-map "@buffer-list-keymap")

	    ; Choose either #buffer-list-pop-to-buffer or
	    ; #buffer-list-recursive-edit-buffer
	    ; as the point-select-hook.  Both have their merits.
	    ; 
	    (set-point-select-hook "#buffer-list-pop-to-buffer")
;	    (set-point-select-hook "#buffer-list-recursive-edit-buffer")
	    (set-point-delete-hook "#buffer-list-delete-buffer")
	    (setq @editor-exit-description "exit")
	    (#do-point-keybindings 1)		; enable e, ?, n, p

	    (setq @editor-description (concat
"You are editing a list of buffers.  You can move around in the\n"
"listing buffer, and do things to the buffer on whose name dot lies by\n"
"typing one of the following commands:\n"
"    RETURN, e	Examine indicated buffer\n"
"    d		Delete indicated buffer\n"
"    r		Remove this listing line without harming the buffer itself\n"
"    ^H, p	move to Previous line\n"
"    SPACE, n	move to Next line\n"
"    q		quit (exit) this buffer-list editor\n"
"    s		save the changes to the buffer's file\n"
"    ?		help (this message)\n"
	    ))
            (setq tabs-use-only-spaces 0)   ; so buffer name will end by tab
	)
    )
))

; info-list-buffers visits an info node that presents the buffer list for
; editing.
; LATER: Build this into the #start-editor-window/#insert-or-typeout
; object editor subsystem manager, so that an option variable controls
; whether to use the traditional editor or the info-based one.  This might
; work by going to the node (Control)<class-name>, where class name is the
; value of @editor-class-name.
; 
(defun (info-list-buffers   $buf
    (setq $buf (current-buffer-name))
    (info "control" "buffers")
    (next-window)
    (error-occurred (re-search-forward (concat "^" $buf)))
    (beginning-of-line)
))

; pop to the buffer named by the word surrounding dot
(defun (#buffer-list-pop-to-buffer
    (pop-to-buffer 
	(save-excursion (beginning-of-line)
	    (get-word-in-buffer)
	)
    )
))

; recursive edit the buffer named by the word surrounding dot.
(defun (#buffer-list-recursive-edit-buffer
    (save-window-excursion
	(#buffer-list-pop-to-buffer)
	(recursive-edit)
    )
))


; #buffer-list-save saves the changes to the buffer whose name lies
; at the beginning of the current line.  This is installed as the editor-save
; action in #buffer-list-editor buffers.
;
(defun (#buffer-list-save
    (beginning-of-line)
    (save-window-excursion
	(pop-to-buffer (get-word-in-buffer))
	(call-interactively (write-current-file))
    )
))

; #buffer-list-delete-buffer deletes the buffer whose name appears
; at the beginning of the current line.  This is only to be installed as the
; point-delete action in a buffer-list buffer.
;
(defun (#buffer-list-delete-buffer  $buf
    (beginning-of-line)
    (setq $buf (get-word-in-buffer))
    (if (=  $buf (current-buffer-name))
	(error-message "Can't delete this buffer editor buffer!")
    )
    (if (string-contains-re $buf "^  Minibuf")
	(error-message "Can't delete minibuffer")
    )
    (if (& (buffer-is-unsaved $buf)
	   (confirm (concat ":_save changes to " $buf "? "))
	)
	(#buffer-list-save)
    )
    (if (|  (! (buffer-is-unsaved $buf))
	    (confirm (concat ":_really delete " $buf "? "))
	)
	(progn
	    (save-excursion
		; if we're deleting the current frame's associated buffer,
		; then have this editor buffer take over the frame
		(if (= $buf (get-frame-buffer))
		    (set-buffer-frame)
		)
		(delete-buffer $buf)
	    )
	    (if (buffer-exists $buf)
		(message "Can't delete buffer \"" $buf "\"")
		(progn
		    (kill-current-line)
		    (message "Deleted buffer " $buf)
		)
	    )
	)
    )
))

;----------------------------------------------------------------------
; 
;----------------------------------------------------------------------

; save-file-info <buffer-name> generates an MLisp program which, when
; executed, will re-create the buffers that now exist, so that they will be
; viewing the same files that they are now, and will be running the same
; subsystems.  This is used internally by save-session.
; 
(defun (save-file-info	    &buffer-info-mlisp
    (temp-use-buffer (arg 1 ": save-file-info (in buffer) ")
	(erase-buffer)
	(setq &buffer-info-mlisp 1)	; tell list-all-files to gen mlisp
	(list-all-buffers)		; insert rebuilder program
    )
))

(defun (delete-some-buffers
    (for-each-selected-buffer
	(| prefix-argument-provided
	   (! (buffer-is-scratch %buffer-to-test))
	)
	(progn	$c  $nuke
	    (setq $c (get-tty-string (concat %buffer-to-test
					   (buffer-info %buffer-to-test)
					    " - kill? ")))
	    (if (= $c "y")	(setq $nuke 1)
		(= $c "?")	(#delete-some-buffers-help)
		(= $c "\^_")	(#delete-some-buffers-help)
	    )
	    (if $nuke
		(if (| (! (buffer-is-modified %buffer-to-test))
		       (confirm (concat %buffer-to-test
					" is modified, delete anyway? "))
		    )
		    (delete-buffer %buffer-to-test)
		    (progn (message %buffer-to-test " not deleted.")
			   (sit-for 30)
		    )
		)
	    )
	)
    )
    (novalue)
))

(defun (#delete-some-buffers-help
    (use-typeout-window "*help*"
	(erase-buffer)
	(insert-string
"Type one of the following:\n"
"	y	delete the indicated buffer\n"
"	n	don't delete it, go on to ask about the next one\n"
"	?	display this message\n"
	)
	(beginning-of-file)
    )
))

(defun (write-some-modified-files   $file
    (for-each-selected-buffer
	(& (buffer-is-modified %buffer-to-test)
 	   (length (setq $file (buffer-file-name %buffer-to-test)))
	   (! (file-is-directory $file))
	)
	(progn $c $aborted
	    (setq $aborted (error-occurred
		(setq $c (get-tty-string (concat "write " %buffer-to-test
					   " to " $file "? ")))
			   )
	    )
	    (if (| $aborted (= $c "q"))
			    (error-message "Aborted.  " %buffer-to-test
				" not written out, but previous ones were.")
		(= $c "y") (temp-use-buffer (concat %buffer-to-test)
				(write-current-file)
			    )
		(= $c "n")
	    )
	)
    )
    (novalue)
))

(defun (delete-current-buffer
    (if (|  (! (interactive))
	    (confirm (concat "really delete buffer " (current-buffer-name) "? "))
	)
	(delete-buffer (current-buffer-name)))
))


(defun (rename-current-buffer
    (rename-buffer (current-buffer-name)
	(arg 1 (concat ": rename-current-buffer ("
			    (current-buffer-name) ") to: "))
    )
))

;----------------------------------------------------------------------
; file operations
;----------------------------------------------------------------------

(defun (describe-current-file
    (message (file-info (current-file-name)))
))

(defun (revert-file $cursor		;copy file into buffer
    (if (| expert-user
	    (confirm (concat "Restore " (current-file-name) " from disk? "))
	)
	(progn
	    (setq $cursor (+ 0 (dot)))	;want number not marker, because...
	    (read-file "")		;reread file (wiping out markers)
	    (goto-character $cursor)	;try to return to same place
	    (message "Restored " (current-file-name) " from disk")
	)
	(message "File not restored.")
    )
    (novalue)
))

(defun (rename-current-file   $src $dst
    (setq $src (current-file-name))
    (setq $dst 
	(file-name-arg 1 (concat ": rename-current-file " $src " (to) "))
    )
    (if (file-is-directory $dst)
	(setq $dst
	      (expand-file-name (concat $dst "/" (file-leaf-name $src))))
    )
    (if (| (! (file-exists $dst))
	   (! (interactive))
	   (confirm (concat ":_overwrite " $dst "? "))
	)
	(progn
	    (write-named-file $dst)
	    (delete-file $src)
	    (message "Renamed to " $dst)
	)
	(message "Aborted. Neither " $src " nor " $dst " changed.")
    )
    (novalue)
))

; use-file makes sure that the current buffer is associated with the given file.
; #buffer-record generates code that calls use-file.
; 
(defun (use-file    $uf-file
    (setq $uf-file (arg 1 ": use-file "))
    (if (!= (current-file-name) $uf-file)
	(error-occurred
	    (change-current-filename $uf-file)
	    (if (file-is-directory $uf-file)
		(dired $uf-file (current-buffer-name))
		(read-file $uf-file)
	    )
	)
    )
))

(defun (delete-current-file
    (if (confirm (concat
		     ": delete-current-file (" (current-file-name) ")? "
	))
	(if (delete-file (current-file-name))
	    (error-message "Couldn't delete " (current-file-name))
	    (message (current-file-name) " successfully deleted")
	)
	(message (current-file-name) " untouched")
    )
))


(defun (edit-current-file-name		$ecfn-file
    (setq $ecfn-file (current-file-name))
    (#start-editor-window "*file-name*"
	(setq @editor-save-action	"#update-buf-filename")
	(setq @editor-class-name	"filename")
	(setq @editor-object-name	(concat
	    "filename of buffer " @editor-client-buffer
	))
	(setq @editor-description (concat
"Editing filename for buffer " @editor-client-buffer "\n"
"You got here by invoking the function edit-current-file-name.\n"
"When you exit the edit via %w" @editor-exit-action
" , that buffer's associated\n"
"file name will be set to the string that you leave in the buffer.\n"
	))
	(erase-buffer)
	(error-occurred (insert-string $ecfn-file))
	(beginning-of-file)
    )
))

; #update-buf-filename is installed as the @editor-save-action by
; edit-current-file-name.  It changes the filename of the buffer named by
; @editor-client-buffer to be the string in the current buffer.
; 
(defun (#update-buf-filename	$ecfn-file
    (save-excursion 
        (mark-whole-buffer)
        (setq $ecfn-file (region-to-string))
        (temp-use-buffer @editor-client-buffer
	    (change-current-filename $ecfn-file)
        )
    )
    (make-buffer-unmodified)
    (message "Changed filename for " @editor-client-buffer
	    " to " $ecfn-file
    )
))

(defun (edit-current-buffer-name	$ecbn-file
    (#start-editor-window "*buffer-name*"
	(setq @editor-save-action	"#update-buf-name")
	(setq @editor-object-name (concat
		"name of buffer " @editor-client-buffer
	))
	(setq @editor-description (concat
"Editing name of buffer hitherto named " @editor-client-buffer "\n"
"You got here by invoking the function edit-current-buffer-name.\n"
"When you exit the edit via %w" @editor-exit-action
" , that buffer's name\n"
"will be set to the string that you leave in this transient buffer.\n"
	))
	(erase-buffer)
	(error-occurred (insert-string @editor-client-buffer))
	(beginning-of-file)
    )
))

; #update-buf-name is installed as the editor-save-action in
; edit-current-buffer-name.  It renames the buffer named by
; @editor-client-buffer to be the string in the current buffer.
; 
(defun (#update-buf-name
    (mark-whole-buffer)
    (rename-buffer @editor-client-buffer (region-to-string))
    (message "Renamed buffer " @editor-client-buffer 
	    " to " (region-to-string)
    )
))

;----------------------------------------------------------------------
; primitives, not generally user-callable
;----------------------------------------------------------------------

(setq-default &buffer-info-mlisp 0)	; If nonzero, buffer info is
					; expressed as MLisp code

; #insert-buffer-info is a helper used by list-all-buffers et al.
; as the action passed to for-selected-buffers.
; it assumes %buffer-to-test is bound to the name of the buffer.
;
(defun (#insert-buffer-info
    (if &buffer-info-mlisp
	(progn
	    (insert-string "\"")
	    (beginning-of-line)
	    (insert-string "(temp-use-buffer \"")
	    (end-of-line)
	    (insert-string "\n" (#buffer-record %buffer-to-test)
			    "\n)"
	    )
	)
	(insert-string "\t" (slide-to-column 20) (buffer-info %buffer-to-test))
    )
))

; print one line of info about current buffer in minibuffer
(defun (describe-current-buffer
    (message (current-buffer-name) (buffer-info (current-buffer-name)))
))

; buffer-info returns a string that gives information on the given buffer.
; The format of this information may be changed without warning, so don't
; depend on it.
;
(defun (buffer-info
    (temp-use-buffer (arg 1 ": buffer-info (on buffer) ")
	(concat
		    (if (buffer-is-modified) " * "  "   ")
		    (buffer-size) " chars  "
		    (if (length (current-file-name)) (current-file-name) "")
	)
    )
))

; #buffer-record returns an MLisp program that can build the buffer later.
; 
(defun (#buffer-record
    (temp-use-buffer (arg 1 ": #buffer-record (of buffer) ")
	(concat
	    (if (length (current-file-name))
		(concat
		    "   (use-file \"" (current-file-name) "\")\n"
		    "  ;(check-modified " (file-modtime (current-file-name)) ")\n"
		    "  ;(check-size     " (buffer-size)	")\n"
		)
		""
	    )
	    "   " @subsys-start-program
		
	)
    )
))

; buffer-file-name returns the name of the file associated with the given
; buffer.
;
(defun (buffer-file-name
    (temp-use-buffer (arg 1 ": buffer-file-name ")
	(current-file-name)
    )
))

; buffer-is-scratch returns non-zero if the buffer is a scratch buffer.
;
(defun (buffer-is-scratch
    (index " %*@_&" (substr (arg 1 ": buffer-is-scratch ") 1 1))
))

; buffer-is-unsaved is true if the given buffer has changes that have not
; been saved to its associated file.
; 
(defun (buffer-is-unsaved
    (temp-use-buffer (arg 1 ": #buffer-is-unsaved ")
	(&  (length (current-file-name))
	    (buffer-size) 
	    (buffer-is-modified)
	)
    )
))

; (for-each-selected-buffer test action)
; 
; Performs action for each buffer that passes the test.  This functions
; first lists the names of all the buffers, then deletes the ones that
; don't pass the test.  The args are evaluated with the listing buffer as
; the current buffer, and %buffer-to-test will be bound to the name of the
; buffer under consideration.  The first arg is evaluated to see if the
; buffer should be shown.  If the first arg returns zero, the buffer will
; be removed from the list.  If it returns nonzero, the buffer will remain
; in the list and the second arg will be evaluated with dot at the end of
; the line containing the name of that buffer.
; 
; Note that this function always uses the buffer "*buffer-list*", so it is
; not re-entrant.  We assume that the buffer generated by list-buffer-names
; ends with a blank line.
;
(defun (for-each-selected-buffer    %buffer-to-test %buffer-scan-continue
    (setq %buffer-scan-continue 1)
    (temp-use-buffer "*buffer-list*"
	(erase-buffer)
	(list-buffer-names)
	; make this buffer into a list editor
	(#buffer-list-editor)
	(beginning-of-file)
	(while (& (! (eobp)) %buffer-scan-continue)
	    (beginning-of-line)
	    (set-mark)
	    (end-of-line)
	    (setq %buffer-to-test (region-to-string))
	    (if (arg 1)
		(progn
		    ; temp-use-buffer in case arg 2 switches buffer, which
		    ; it will do if it gets input interactively (reading
		    ; from the keyboard undoes the temp-use-buffer).
		    (arg 2)
		    (temp-use-buffer "*buffer-list*")
		    (forward-character)
		)
		(progn
		    (forward-character)
		    (erase-region)
		)
	    )
	)
    )
))

; for-each-line-in-buffer executes its argument once for each line in the
; buffer, with %word set to the first whitespace-bounded word on the line.
; 
(defun (for-each-line-in-buffer  %word
      (beginning-of-file)
      (while (! (eobp))
	     (beginning-of-line)
	     (set-mark)
	     (re-search-forward "[ \t\n]") (backward-character)
	     (setq %word (region-to-string))
	     (progn-args 1)
	     (next-line)    ; hope buffer ends in newline or this hangs
      )
))

(with-local-map "@buffer-list-keymap"
    (local-bind-to-key "describe-editor-subsystem" "?")
    (local-bind-to-key "#buffer-list-save" "s")
    (local-bind-to-key "restart-subsystem" "l")
)
