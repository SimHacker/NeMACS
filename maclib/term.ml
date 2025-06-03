; term.ml	ansi terminal emulator prototype
;
;	    Copyright (c) 1988	    UniPress Software, Inc.
;
; rsh		Opens an interactive command listener (shell window) on a
;		remote host by connecting to it via rsh(1).
;		
; tip		Opens an interactive command listener (shell window) on a
;		remote host by connecting to it via tip(1).
;
; The following are not really for use by users.
; 
; ansi-shell	starts a shell with an ansi terminal emulator.
; 
; ansi-mode	when invoked in an interactive process window, arranges that
;		the output of the process be treated as ANSI terminal control
;		sequences.  To turn this off, invoke ansi-mode again.
;
; raw-mode	when invoked in an interactive process window, arranges that
;		keys typed in the window be sent directly to the process
;		(except for ^X), rather than being buffered until the next
;		newline.  To revert to cooked (line-buffered) mode, invoke
;		raw-mode again.
; 
;----------------------------------------------------------------------

(setq-option-default remote-shell-icon	"client")

;----------------------------------------------------------------------
; process output

(declare-buffer-specific @ansi-mode)

(defun (ansi-shell	$as-cmd	$as-buf
    (setq $as-cmd (arg 1 ": ansi-shell (command) "))
    (setq $as-buf (arg 2 ":_buffer: "))
    (start-interactive-process 
	(concat
            (if sys_sysv
                "stty 9600 icanon echo; "
                (concat "stty 9600 -nl echo rows " (window-height) ";")
            )
	    &process-editor-set-command $as-cmd 
	)
	$as-buf               
	(progn                      ; done once at startup
	    (ansi-mode 1)
	    (raw-mode 1)
	    (setq @subsys-start-program (concat
		"(ansi-shell \"" $as-cmd "\" \"" $as-buf "\")"
	    ))
	)                     		     
    )
))  
(defun (rsh                             $rsh-host
    (setq $rsh-host (arg 1 ": rsh (host) "))
    (ansi-shell (concat "rsh " $rsh-host) $rsh-host)
    (label-frame $rsh-host remote-shell-icon)
))
(defun (tip				$tip-host
    (setq $tip-host (arg 1 ": tip (host or number) "))
    (ansi-shell (concat "tip " $tip-host) $tip-host)
    (label-frame $tip-host remote-shell-icon)
))
(defun (ansi-mode
    (#enter-minor-mode "@ansi-mode"
	(progn
	    (setq @process-output-filter "#ansi-output-filter")
	    (message "output ANSI mode")
	    (setq tabs-use-only-spaces 1)
	    (setq fixed-tab-width 8)
            (setq abbrev-mode 0)
            (setq track-eol-on-^N-^P 0)
            (setq line-move-extends-column 1)
	)
	(progn
	    (setq @process-output-filter "remove-^M")
	    (message "output dumb mode")
	)
    )
))
(defun (#ansi-output-filter $ds
    (setq $ds (region-to-string))
    (erase-region)
    (goto-character %process-suspended-dot)
    (use-local-map "@ansi-keymap"
	(execute-string $ds)
    )
    (setq &process-filter-dot (dot))
    (++ %process-no-update)
))

;----------------------------------------------------------------------
; process input

(declare-buffer-specific
    @cooked-mode-keymap
    @process-tty-raw-mode
)
(setq-default @cooked-mode-keymap "nothing")

(define-keymap "@raw-mode-keymap" "#process-self-insert")
(with-local-map "@raw-mode-keymap"
    (local-rebind "^X-prefix" "^X-prefix")
    (local-bind-to-key "ESC-prefix" "\^X\e")
)
(defun (raw-mode
    (#enter-minor-mode "@process-tty-raw-mode"
	(progn
	    (setq @cooked-mode-keymap (use-local-map "@raw-mode-keymap"))
	    (message "input raw mode")
	)
	(progn
	    (use-local-map @cooked-mode-keymap)
	    (message "input cooked mode")
	)
    )
))
(defun (#process-self-insert
    (if @process-tty-raw-mode
	(string-to-process (current-buffer-name)    ; (active-process)
	    (char-to-string (last-key-struck))
	)
	(pass-prefix-argument (self-insert))
    )
))

;----------------------------------------------------------------------

(with-local-map "@ansi-leadin-keymap"
    (set-local-keymap-hook "#ansi-keymap-hook")
)
(define-keymap "@digit-keymap" "%tt-leadin-error")
(with-local-map "@digit-keymap"
    (local-rebind "meta-digit" "digit")
    (local-bind-to-key "%tt-push-arg"	";")
    (local-bind-to-key "%tt-goto"	"H")
    (local-bind-to-key "%tt-eeol"	"K")
    (local-bind-to-key "%tt-eeos"	"J")
    (local-bind-to-key "%tt-inschar"	"@")
    (local-bind-to-key "%tt-delchar"	"P")
    (local-bind-to-key "%tt-insline"	"L")
    (local-bind-to-key "%tt-delline"	"M")
    (local-bind-to-key "%tt-setattr"	"m")
    (local-bind-to-key "%tt-up"		"A")
    (local-bind-to-key "%tt-down"	"B")
    (local-bind-to-key "%tt-right"	"C")
    (local-bind-to-key "%tt-left"	"D")
    (local-bind-to-key "%tt-left"	"\^H")
)
(define-keymap "@ansi-keymap")
(with-local-map "@ansi-keymap"
    (local-rebind "%tt-insert"		"self-insert")
    (local-bind-to-key "@ansi-leadin-keymap"	"\e[")
    (local-bind-to-key "beep"		"\^G")
    (local-bind-to-key "%tt-newline"	"\^J")
;    (local-bind-to-key "%tt-down"	"\^J")
    (local-bind-to-key "%tt-left"	"\^H")
    (local-bind-to-key "%tt-clear"	"\^L")
    (local-bind-to-key "%tt-return"	"\^M")
    (local-bind-to-key "%tt-tab"	"\t")
;    (define-key "#tt-goto" "\e[H" "Home" "%tt-goto")
)
(setq-default &tt-top-arg 1)

(defun (%tt-push-arg
    (setq &tt-top-arg prefix-argument)
))
(defun (%tt-leadin-error
    (append-string-to-buffer "log" (concat
	"error ESC-[-" (char-to-string (last-key-struck))
	" " &tt-top-arg " " prefix-argument "\n"
    ))
    (use-local-map "@ansi-keymap")
))
(defun (#ansi-keymap-hook
    (use-local-map "@digit-keymap")
    (setq &tt-top-arg 1)
    (@digit-keymap)
))

;----------------------------------------------------------------------

; delete-line deletes prefix arg lines from the current one, inclusive.
; BUG: Does nothing on last line.
; 
(defun (delete-line
    (save-excursion
	(beginning-of-line)
	(set-mark)
	(pass-prefix-argument (next-line))
	(beginning-of-line)
	(erase-region)
    )
))

; extend-to-line moves dot to the given line within the window, inserting
; blank lines if necessary.
; 
(defun (extend-to-line	$a $l
    (setq $a (arg 1 ": extend-to-line "))
    (beginning-of-window)
    (setq $l (current-line-number))
    (provide-prefix-argument (-- $a) (next-line))

    (if (eobp)
	(provide-prefix-argument
	    (- (+ (-- $l) prefix-argument) (current-line-number))
	    (insert-character '\n'))
    )
))

(defun (%tt-goto    $l
    (beginning-of-window)
    (provide-prefix-argument (-- &tt-top-arg) (next-line))

    (if (eobp)
        (progn  $l
            (beginning-of-window)
            (setq $l (current-line-number))
            (end-of-file)
            (provide-prefix-argument
                (- (+ $l &tt-top-arg) (current-line-number))
                (insert-character '\n')
            )
        )
    )
;    (extend-to-line &tt-top-arg)
    (extend-to-column prefix-argument)
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "goto " (++ &tt-top-arg) " " prefix-argument "\n"))
))
(defun (%tt-eeol
    (if (! (eolp)) (kill-to-end-of-line))
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "eeol " prefix-argument "\n"))
))
(defun (%tt-eeos
    (if (= prefix-argument 2)
        (%tt-clear)
        (save-excursion
            (set-mark)
            (end-of-window)
            (erase-region)
            (use-local-map "@ansi-keymap")
        )       
    )
;    (append-string-to-buffer "log" (concat "eeos " prefix-argument "\n"))
))

(defun (%tt-clear
    (save-excursion
        (beginning-of-window)
	(set-mark)
	(end-of-window)
	(erase-region)
    )
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" "clear\n")
))

(defun (%tt-inschar
    (setq overwrite-mode 0)
    (insert-character ' ') 
    (setq overwrite-mode 1)
    (backward-character)
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "inschar " prefix-argument "\n"))
))
(defun (%tt-delchar
    (delete-next-character)
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "delchar " prefix-argument "\n"))
))
(defun (%tt-insline
    (pass-prefix-argument (newline-and-backup))
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "insline " prefix-argument "\n"))
))
(defun (%tt-delline
    (pass-prefix-argument (delete-line))
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "delline " prefix-argument "\n"))
))
(defun (%tt-setattr
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "setattr " prefix-argument "\n"))
))
(declare-buffer-specific @tt-insert-mode)

(defun (%tt-insert
    (self-insert)
    (if (! @tt-insert-mode)
	(if (! (eolp))
	    (delete-next-character)
	)
    )
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "insert " (keys-to-string (char-to-string (last-key-struck))) "\n"))
))
(defun (%tt-newline
    (end-of-line)
    (if (eobp)
	(progn
;            (setq overwrite-mode 0)
            (insert-character '\n')
;            (setq overwrite-mode 1)
        )
	(forward-character)
    )
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "newline\n"))
))
(defun (%tt-return	$col
    (beginning-of-line)
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "return\n"))
))
(defun (%tt-tab
    (extend-to-tab-stop)
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "tab\n"))
))         
(defun (%tt-up	$col
    (setq $col (current-column))
    (previous-line)                     ; line-move-extends-column is 1
;   (extend-to-column $col)
    (use-local-map "@ansi-keymap")
;    (append-string-to-buffer "log" (concat "up " prefix-argument "\n"))
))                                                                      
(defun (%tt-down    
;    $col                                                
;    (setq $col (current-column))                                        
    (next-line)                         ; line-move-extends-column is 1 
;    (extend-to-column $col)                                            
;    (append-string-to-buffer "log" (concat "down " prefix-argument "\n"))
    (use-local-map "@ansi-keymap")                                      
))                                                                      
(defun (%tt-right                                                       
    (if (eolp)                                                          
	(insert-character ' ')                                          
	(forward-character)                                             
    )                                                                   
;    (append-string-to-buffer "log" (concat "right " prefix-argument "\n"))
    (use-local-map "@ansi-keymap")
))
(defun (%tt-left
    (if (bolp)
	(nothing) ;(extend-to-column (window-width))
	(backward-character)
    )
;    (append-string-to-buffer "log" (concat "left " prefix-argument "\n"))
    (use-local-map "@ansi-keymap")
))
