; channel.ml	    communication channel management
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; 
; 

(defun (list-channels
    (#insert-or-typeout (interactive)	"*process-list*"
	(setq @subsys-start-program	"(list-channels)")
	(#channel-list-editor)
	(&list-channels)
	(setq @editor-object-name	"channels")
	(setq @editor-class-name	"list")
    )
))

(defun (list-processes
    (#insert-or-typeout (interactive)	"*process-list*"
	(setq @subsys-start-program	"(list-processes)")
	(#channel-list-editor)
	(&list-processes)
	(setq @editor-object-name	"processes")
	(setq @editor-class-name	"list")
    )
))

; edit-channels presents a list of the communication channels that are active
; in this Emacs session.  Channels include processes, terminals, and EIPC
; connections from external programs.  You can type a command key to do
; something to the process on which dot lies, or you may select an operation
; from the buffer's menu.
; 
(defun (edit-channels
    (#start-editor-window "*process-list*"
	(erase-buffer)
	(list-channels)
	(beginning-of-file)
	(setq @subsys-start-program "(edit-channels)")
    )
))

; edit-processes is added so to be consistent with edit-channels
; ajb
(defun (edit-processes
    (#start-editor-window "*process-list*"
	(erase-buffer)
	(list-processes)
	(beginning-of-file)
	(setq @subsys-start-program "(edit-processes)")
    )
))

; #channel-list-editor sets up the current buffer as an interactive Emacs
; channel manager.  The buffer is assumed to contain a list of channels in the
; format produced by list-channels.  This function is invoked by
; edit-channels, but is not often invoked directly by users.
; 
(defun (#channel-list-editor
    (#enter-subsystem	"#channel-list-editor"
	; turn it on
	(progn
	    (use-syntax-table "buffer-name")
	    (use-local-map "@channel-keymap")

	    (set-point-select-hook	"#channel-examine")
	    (set-point-delete-hook	"#channel-kill")
	    (set-point-menu-hook	"#channel-menu")
	    (set-point-help-hook	"describe-editor-subsystem")

	    (#do-point-keybindings 1)

	    (setq @editor-description (concat
"Editing channels (processes) in this Emacs session.\n"
"You are editing the list of communication channels, which\n"
"include processes, terminals, and EIPC connections from external.\n"
"programs.  You can type a command key to do something to the process\n"
"on which dot lies, or you may select an operation from the menu.\n"
	    ))

	    (setq @subsys-start-program (concat
		"(list-channels)"
	    ))

	    (setq needs-checkpointing 0)
	    (setq wrap-long-lines 0)
	)
    )
))

(defun (menu-channel-operations
    (point-menu	(concat "Channel operation ["
		    (#currently-selected-channel) "]")
	"Interrupt"	(int-process (#currently-selected-channel))
	(concat "Abort (kill)     " (where-is-bound "#channel-kill"))
			(kill-process (#currently-selected-channel))
	"Pause"		(stop-process (#currently-selected-channel))
	"Continue"	(continue-process (#currently-selected-channel))
	"Close"		(eot-process (#currently-selected-channel))
	"Examine transcript"	(#channel-examine)
    )
))

; #currently-selected-channel returns the name of the channel buffer on the
; current line in the channel list.  It is used internally by the point
; actions set up in the channel list editor.
; 
(defun (#currently-selected-channel
    (save-excursion
	(beginning-of-line)
	(push-mark)
	(re-search-forward "[ \t]")
	(backward-character)
	(region-to-string)
    )
))

(defun (#channel-examine
    (pop-to-buffer (#currently-selected-channel))
))

(defun (#channel-kill
    (if (|  (!=  (#currently-selected-channel)
		(concat "_TERM" (current-terminal) "_")
	    )
	    (confirm "Really delete current terminal? ")
	)
	(progn
	    (kill-process (#currently-selected-channel))
	    (#channel-refresh)
	    (message-for 0 "Killed process " (#currently-selected-channel))
	)
    )
))

(defun (#channel-menu
    (save-excursion (menu-channel-operations))
    (#channel-refresh)
))

(defun (#channel-refresh    $ch
    (setq $ch (#currently-selected-channel))
    (beginning-of-file)
    (erase-buffer)
    (list-channels)
    (beginning-of-file)
    (error-occurred (re-search-forward (concat "^" (quote $ch))))
))



(with-local-map "@channel-keymap"
    (local-bind-to-key "#channel-refresh" "l" "L")
)
