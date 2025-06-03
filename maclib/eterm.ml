; eterm.ml	emacs terminal emulator *prototype*
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; eterm-mode	when invoked in an interactive process window, arranges that
;		the output of the process be treated as eterm terminal control
;		sequences.  To turn this off, invoke eterm-mode again.
;
; raw-mode	when invoked in an interactive process window, arranges that
;		keys typed in the window be sent directly to the process
;		(except for ^X), rather than being buffered until the next
;		newline.  To revert to cooked (line-buffered) mode, invoke
;		raw-mode again.
; 
;----------------------------------------------------------------------
; process output

(declare-buffer-specific @eterm-mode)

(defun (eterm-shell	$as-cmd	$as-buf
    (setq $as-cmd (arg 1 ": eterm-shell (command) "))
    (setq $as-buf (arg 2 ":_buffer: "))
    (start-interactive-process 
	(concat
            (if sys_sysv
                "stty 9600 icanon echo; "
                (concat "stty 9600 -nl echo rows " (window-height) ";")
            )
	    (#setupETERM)
	    &process-editor-set-command $as-cmd 
	)
	$as-buf               
	(progn                      ; done once at startup
	    (eterm-mode)
	    (raw-mode)				       
	)                     		     
    )
))  
(defun (rsh                             $rsh-host
    (setq $rsh-host (arg 1 ": rsh (host) "))
    (eterm-shell (concat "rsh " $rsh-host) $rsh-host)
))

(defun (tip				$tip-host
    (setq $tip-host (arg 1 ": tip (host) "))
    (eterm-shell (concat "tip " $tip-host) $tip-host)
))

(defun (eterm-mode
    (#enter-minor-mode "@eterm-mode"
	(progn
	    (setq @process-output-filter "#eterm-output-filter")
	    (message "output eterm mode")
	    (setq tabs-use-only-spaces 1)
	    (setq fixed-tab-width 8)
            (setq abbrev-mode 0)
            (setq track-eol-on-^N-^P 0)
            (setq line-move-extends-column 1)
	    ; set up the terminal type and
	    ; environment. Give a terminal
	    ; type and the termcap entry
	    (string-to-process "shell" (#setupETERM))
	)
	(progn
	    (setq @process-output-filter "remove-^M")
	    (message "output dumb mode")
	)
    )
))
(defun (#eterm-output-filter $ds
    (setq $ds (region-to-string))
    (erase-region)
    (goto-character %process-suspended-dot)
    (use-local-map "@eterm-keymap"
	(execute-string $ds)
    )
    (setq &process-filter-dot (dot))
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
	(string-to-process (active-process) (char-to-string (last-key-struck)))
	(pass-prefix-argument (self-insert))
    )
))

;----------------------------------------------------------------------
; The "key" bindings -- look here for writing the termcap entry
; or changing them.
; 

(with-local-map "@eterm-leadin-keymap"
    (set-local-keymap-hook "#eterm-keymap-hook")
)

; @digit-keymap -- this keeps track of how many 'digits'
; we have received so far. We want two.
; 
(define-keymap "@digit-keymap" "%tt-accumulate")
(with-local-map "@digit-keymap"
;    (local-rebind "meta-digit" "digit")
)

(defun (%tt-push-arg
    (setq %%ttarg1 prefix-argument)
))

; push the thing I was invoked with onto numberrs
(declare-global %%ttarg1 %%ttarg2)
(defun (%tt-accumulate
    (if (| (= 0 %%ttarg1)
	   (!= 0 %%ttarg2))
	(progn 
	    (setq %%ttarg1 (last-key-struck))
	    (setq %%ttarg2 0)
;	    (append-string-to-buffer "log" (concat "TTarg1 " %%ttarg1 "\n"))
	)
	(progn
	    (setq %%ttarg2 (last-key-struck))
;	    (append-string-to-buffer "log" (concat "TTarg2 " %%ttarg2 "\n"))
	)
    )
    (use-local-map "@eterm-keymap")
))

; @eterm-keymap -- standard text movement.
; 
(define-keymap "@eterm-keymap")
(with-local-map "@eterm-keymap"
    (local-rebind "%tt-insert"		"self-insert")
    (local-bind-to-key "@eterm-leadin-keymap"	"\e")
    (local-bind-to-key "beep"		"\^G")
    (local-bind-to-key "%tt-up"		"\^P")
    (local-bind-to-key "%tt-down"	"\^N")
    (local-bind-to-key "%tt-right"	"\^F")
    (local-bind-to-key "%tt-left"	"\^B")
    (local-bind-to-key "%tt-tab"	"\^I")
    (local-bind-to-key "%tt-insline"	"\^O")
    (local-bind-to-key "%tt-delline"	"\^K")
    (local-bind-to-key "%tt-delchar"	"\^D")
    (local-bind-to-key "%tt-eeos"	"\^E")
    (local-bind-to-key "%tt-clear"	"\^L")
    (local-bind-to-key "%tt-newline"	"\^J")
    (local-bind-to-key "%tt-return"	"\^A")
    (local-bind-to-key "%tt-goto"	"\^H")
    (local-bind-to-key "%tt-raw"	"\^R")
)

; setenv TERM eterm
; set term=$TERM
; setenv TERMCAP eterm:up=^P:do=^N:nd=^F:bc=^B:dl=^K:dc=^D:cd=^E:cl=^L:
;		    :cr=^A:cm=\E%\E%^Hli#38:co#88:
; 
(defun (#setupETERM $string
    (setq $string
	(concat
	    "setenv TERM eterm;set term=$TERM;"
	    "setenv TERMCAP 'eterm:up=^P:do=^N:nd=^F:bc=^B:dl=^K:dc=^D:cd=^E:"
	    "cl=^L:cr=^A:cm=\\\E%\\\E%^H:"
	    "li#" (- (window-height) 1) ":co#" (window-width) ":';"
	)
    )
    (if (interactive)
	(insert-string $string)
	$string
    )
))

(defun (#eterm-keymap-hook
    (use-local-map "@digit-keymap")
;   (setq &tt-top-arg 1)
    (@digit-keymap)
))

;-----------------------------------------------------------------------
; 
; %tt-leadin-error  --	error
; delete-line	    --	delete prefix arg lines
; extend-to-line    --	move to prefix arg line #, insert blank lines if necc.
; %tt-goto	    --	goto position
; %tt-eeol	    --	erase to eol
; %tt-eeos	    --	erase to end of screen (if prefix arg = 2, %tt-clear)
; %tt-clear	    --	erase entire screen 
; %tt-inschar	    --	insert blank
; %tt-delchar	    --	delete character
; %tt-insline	    --	insert prefix arg blank lines
; %tt-delline	    --	delete prefix arg lines
; %tt-setattr	    --	nothing
; %tt-insert	    --	insert character
; %tt-newline	    --	insert newline
; %tt-return	    --	move to bol
; %tt-tab	    --	tab
; %tt-up	    --	previous line at current col
; %tt-down	    --	next line at current col
; %tt-right	    --	forward character (appends to line if necessary)
; %tt-left	    --	backward character (stops at bol)
;
;-----------------------------------------------------------------------

(defun (%tt-leadin-error
;    (append-string-to-buffer "log" (concat
;	"error ESC-[-" (char-to-string (last-key-struck))
;	" " &tt-top-arg " " prefix-argument "\n"
;    ))
    (use-local-map "@eterm-keymap")
))

;----------------------------------------------------------------------

; delete-line deletes prefix arg lines from the current one, inclusive.
; BUG: Does nothing on last line.
; 
(defun (delete-line
;    (append-string-to-buffer "log" "delete-line")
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
	    (insert-string "\n"))
    )
))

; %tt-raw -- enter raw mode
; 
(defun (%tt-raw
    (raw-mode)
))

(defun (%tt-goto    $l
    (beginning-of-window)
    (if (!= %%ttarg1 0)
	(-- %%ttarg1)
    )
    (provide-prefix-argument %%ttarg1 (next-line))

    (if (eobp)
        (progn  $l $n
            (beginning-of-window)
            (setq $l (current-line-number))
            (end-of-file)
	    (provide-prefix-argument 
		(-  (+ $l %%ttarg1) (current-line-number))
		(insert-character '\n'))
        )
    )
    (extend-to-column %%ttarg2)
    (use-local-map "@eterm-keymap")
;   (append-string-to-buffer "log" (concat "goto " %%ttarg1 " " %%ttarg2 "\n"))
    (setq %%ttarg1 0)
    (setq %%ttarg2 0)
))

(defun (%tt-eeol
    (if (! (eolp)) (kill-to-end-of-line))
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" (concat "eeol " prefix-argument "\n"))
))
(defun (%tt-eeos
    (if (= prefix-argument 2)
        (%tt-clear)
        (save-excursion
            (set-mark)
            (end-of-window)
            (erase-region)
            (use-local-map "@eterm-keymap")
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
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" "clear\n")
))

(defun (%tt-inschar
    (setq overwrite-mode 0)
    (insert-character ' ') 
    (setq overwrite-mode 1)
    (backward-character)
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" (concat "inschar " prefix-argument "\n"))
))

(defun (%tt-delchar
    (delete-next-character)
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" (concat "delchar " prefix-argument "\n"))
))
(defun (%tt-insline
    (pass-prefix-argument (newline-and-backup))
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" (concat "insline " prefix-argument "\n"))
))
(defun (%tt-delline
    (pass-prefix-argument (delete-line))
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" (concat "delline " prefix-argument "\n"))
))
(defun (%tt-setattr
    (use-local-map "@eterm-keymap")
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
    (use-local-map "@eterm-keymap")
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
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" (concat "newline\n"))
))
(defun (%tt-return	$col
    (beginning-of-line)
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" (concat "return\n"))
))
(defun (%tt-tab
    (extend-to-tab-stop)
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" (concat "tab\n"))
))         
(defun (%tt-up	$col
    (setq $col (current-column))
    (previous-line)                     ; line-move-extends-column is 1
;   (extend-to-column $col)
    (use-local-map "@eterm-keymap")
;    (append-string-to-buffer "log" (concat "up " prefix-argument "\n"))
))                                                                      
(defun (%tt-down    
;    $col                                                
;    (setq $col (current-column))                                        
    (next-line)                         ; line-move-extends-column is 1 
;    (extend-to-column $col)                                            
;    (append-string-to-buffer "log" (concat "down " prefix-argument "\n"))
    (use-local-map "@eterm-keymap")                                      
))                                                                      
(defun (%tt-right                                                       
    (if (eolp)                                                          
	(insert-character ' ')                                          
	(forward-character)                                             
    )                                                                   
;    (append-string-to-buffer "log" (concat "right " prefix-argument "\n"))
    (use-local-map "@eterm-keymap")
))

(defun (%tt-left
    (if (bolp)
	(nothing) ;(extend-to-column (window-width))
	(backward-character)
    )
;    (append-string-to-buffer "log" (concat "left " prefix-argument "\n"))
    (use-local-map "@eterm-keymap")
))
	

; erase the log bufer
(defun (Ilog
    (temp-use-buffer "log"
	(erase-buffer)
    )
))

(defun (place $line $col $cl
    (save-excursion
	(beginning-of-window)
	(setq $cl (current-line-number))
    )
    (setq $line (- (current-line-number) $cl))
    (setq $col  (current-column))
    (message "line:" $line " col:" $col)
))

; -----------------------------------------------------------------------
; Kludge over process.ml stuff.
; -----------------------------------------------------------------------

(defun (#process-output-filter	&process-filter-dot %process-suspended-dot
    (setq %process-suspended-dot (dot))
    (temp-use-buffer (sending-process)
	(setq &process-filter-dot (dot))
	(goto-character @process-output-marker)
	(insert-string (process-output))
	(if (= &process-filter-dot @process-output-marker)
	    ; dot was at the end of the previous output
	    (progn
		(setq &process-filter-dot (dot))    ; move dot after new text
		; (line-to-bottom-of-window)	    ; scroll like a terminal
	    )
	)
	(save-excursion
	    (set-mark)
	    (goto-character @process-output-marker)
	    (funcall @process-output-filter)
	)
	(setq @process-output-marker (dot))   ; move our mark after new text
	(goto-character &process-filter-dot)  ; and goto where users dot was
    )
    ; update the screen only if the buffer is visible in a window
;    (if (buffer-is-visible (sending-process))
;	(sit-for 0))
))
