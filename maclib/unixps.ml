; unixps.ml	    Unix process editor
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; edit-unix-processes	presents a list of the unix processes in a transient
;			text editor window.  You can do things to the
;			processes by pointing at them and typing keys or menu
;			items.
; 
; list-unix-processes	generates a ps listing.  If invoked interactively, it
;			displays it in a typeout window.  If you edit the
;			typeout window, you can send signals to the processes
;			with the keys or menu.  If invoked non-interactively,
;			inserts the process list into the current buffer.
; 
; #process-list-editor	sets up the current buffer for editing a ps listing.
; 
;----------------------------------------------------------------------


;----------------------------------------------------------------------
; user-callable functions
;----------------------------------------------------------------------

(defun (edit-unix-processes
    (#start-editor-window "*process-list*"
	(list-unix-processes)
    )
))

(defun (list-unix-processes
    (if (interactive)
	(message-for 0 "Generating process list, wait...")
    )
    (#insert-or-typeout (interactive) "*process-list*"
	(erase-buffer)
	(set-mark)
	(filter-region "ps -lx")
	(beginning-of-file)
	(#process-list-editor)
    )
))


(defun (#process-list-editor
    (#enter-subsystem	"#process-list-editor"
	; turn it on
	(progn
	    (setq @editor-class-name "Unix processes")
	    (setq @editor-object-name "Unix processes")

	    (use-syntax-table "text-mode")
	    (use-local-map "@process-keymap")

	    (set-point-select-hook	"#process-int")
	    (set-point-delete-hook	"#process-kill")
	    (set-point-menu-hook	"#process-menu")
	    (#do-point-keybindings)

	    (setq @editor-description (concat
"Editing Unix processes\n"
"You are editing the list of unix processes\n"
"You can type a command key to do something to the process\n"
"on which dot lies, or you may select an operation from the menu.\n"
	    ))

	    (setq needs-checkpointing 0)
	    (setq wrap-long-lines 0)
	)
    )
))

(defun (menu-process-operations
    (point-menu	(concat "Process operation ["
		    (#currently-selected-process) "]")
	"Interrupt"	(#process-int)
	(concat "Abort (kill)     " (where-is-bound "point-delete"))
			(#process-kill)
;	"Pause"		(stop-process (#currently-selected-process))
;	"Continue"	(continue-process (#currently-selected-process))
;	"Close"		(eot-process (#currently-selected-process))
;	"Examine transcript"	(#process-examine)
    )
))

;----------------------------------------------------------------------
; internally called functions
;----------------------------------------------------------------------

; #currently-selected-process returns the pid of the channel buffer on the
; current line in the process list.  This is invoked by things bound to keys
; in #process-list-editor buffers.
; 
(defun (#currently-selected-process
    (save-excursion
	(beginning-of-line)
	(forward-word)
	(forward-word)
	(skip-blanks-forward)
	(push-mark)
	(forward-word)
	(region-to-string)
    )
))

; generate the summary line for the currently selected process
; 
(defun (#process-refresh    $ch
    (setq $ch (#currently-selected-process))
    (beginning-of-line)
    (set-mark)
    (end-of-line)
    (forward-character)
    (erase-region)
    (filter-region (concat "ps -lx" $ch " |sed 1d"))
    (mark-whole-buffer)
    (setq wrap-long-lines 0)
))


(defun (#process-examine
    (pop-to-buffer (#currently-selected-process))
))

; does a kill on the currently selected process with the given argument.
; Returns the string result returned by unix kill(1).
; 
(defun (#process-signal	$psig $result
    (setq $psig (arg 1))
    (setq $result (kill-sysproc $psig (#currently-selected-process)))
    (#process-refresh)
    (message-for 0 $result)
))

(defun (#process-int
    (#process-signal "-INT")
))
(defun (#process-kill
    (#process-signal "-9")
))

(defun (#process-menu
    (menu-process-operations)
    (#process-refresh)
))


;----------------------------------------------------------------------
; system-dependent process operations
;----------------------------------------------------------------------

(defun (kill-sysproc	$sig $pid
    (setq $sig (arg 1 ": kill-sysproc (signal) "))
    (setq $pid (arg 2 ":_pid: "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(filter-region (concat "kill " $sig " " $pid))
	(mark-whole-buffer)
	(region-to-string)
    )
))


;----------------------------------------------------------------------
; load-time initialization
;----------------------------------------------------------------------

(with-local-map "@process-keymap"
    (local-bind-to-key "#process-refresh" "l")
    (local-bind-to-key "list-unix-processes" "L")
)

(nothing)
