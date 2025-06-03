; wsiris.ml	Emacs customization file for IRIS workstation keyboard
;		Copyright (c) 1989 Unipress Software

(if display-is-bitmap
    (progn 
	(load "mouse.ml")
	(load "font.ml")
	(load "color.ml")
	(background-color 4)	; blue
	(foreground-color 7)	; white
    )
)

(if (& in-window-manager (is-bound iris-menu-selection-number))
    (progn
	(defun (system-menu   $i $arg $title
	    (setq $title (arg 1))
	    (temp-use-buffer "*menu*"
		(erase-buffer)
		(insert-string "(iris-menu \"" $title "\"\n")
	    )
	    (setq $i 2)
	    (while (< $i (nargs))
		(setq $arg (arg $i))
		(temp-use-buffer "*menu*"
		    (end-of-file)
		    (insert-string "\"" $arg "\"\n")
		)
		(+= $i 2)
	    )
	    (temp-use-buffer "*menu*"
		(end-of-file)
		(insert-string ")\n")
		(setq menu-selection-string (execute-mlisp-buffer))
	    )
	    (setq menu-selection-number iris-menu-selection-number)
	    (arg (+ (* 2 iris-menu-selection-number) 1))
	))
;		(mouse-to-dot)
    )
)

; common.ml dosen't know about some of these special keys, so we declare
; them here.  They are candidates for common.ml, however.
; 
(declare-global
    #key-PF1 #key-PF2 #key-PF3 #key-PF4

    #key-print-screen #key-scroll-lock #key-pause #key-end 
)

(#define-special-keys

    (define-key "#keypad-0"	    "\e?p"  "Keypad 0")
    (define-key "#keypad-1"	    "\e?q"  "Keypad 1")
    (define-key "#keypad-2"	    "\e?r"  "Keypad 2")
    (define-key "#keypad-3"	    "\e?s"  "Keypad 3")
    (define-key "#keypad-4"	    "\e?t"  "Keypad 4")
    (define-key "#keypad-5"	    "\e?u"  "Keypad 5")
    (define-key "#keypad-6"	    "\e?v"  "Keypad 6")
    (define-key "#keypad-7"	    "\e?w"  "Keypad 7")
    (define-key "#keypad-8"	    "\e?x"  "Keypad 8")
    (define-key "#keypad-9"	    "\e?y"  "Keypad 9")

    (define-key "#keypad-minus"	    "\e?m"  "Keypad minus")
    (define-key "#keypad-comma"	    "\e?l"  "Keypad comma")
    (define-key "#keypad-period"    "\e?n"  "Keypad period")
    (define-key "#keypad-enter"	    "\e?M"  "Keypad enter")

    (define-key "#key-up"	    "\eA"   "Up Arrow")
    (define-key "#key-down"	    "\eB"   "Down Arrow")
    (define-key "#key-right"	    "\eC"   "Right Arrow")
    (define-key "#key-left"	    "\eD"   "Left Arrow")

    (define-key "#key-PF1"	    "\eP"   "PF1")
    (define-key "#key-PF2"	    "\eQ"   "PF2")
    (define-key "#key-PF3"	    "\eR"   "PF3")
    (define-key "#key-PF4"	    "\eS"   "PF4")

    ; extended keyboard (yecch) definitions
    ; 
    (define-key "#key-F1"  "\e[001q"	"F1"	"step-foreground-color")
    (define-key "#key-F2"  "\e[002q"	"F2"	"step-background-color")
    (define-key "#key-F3"  "\e[003q"	"F3"
	"step-highlight-foreground-color")
    (define-key "#key-F4"	    "\e[004q"	"F4"
	"step-highlight-background-color")
    (define-key "#key-F5"	    "\e[005q"	"F5")
    (define-key "#key-F6"	    "\e[006q"	"F6")
    (define-key "#key-F7"	    "\e[007q"	"F7")
    (define-key "#key-F8"	    "\e[008q"	"F8")
    (define-key "#key-F9"	    "\e[009q"	"F9")
    (define-key "#key-F10"	    "\e[010q"	"F10")
    (define-key "#key-F11"	    "\e[011q"	"F11")
    (define-key "#key-F12"	    "\e[012q"	"F12")

    (define-key "#key-print-screen" "\e[209q"	"Print Scrn")
    (define-key "#key-scroll-lock"  "\e[213q"	"Scroll Lock")
    (define-key "#key-pause"	    "\e[217q"	"Pause")
    (define-key "#key-insert"	    "\e[139q"	"Insert")
    (define-key "#key-home"	    "\e[H"	"Home")
    (define-key "#key-prev"	    "\e[150q"	"Page Up" "previous-page")
    (define-key "#key-end"	    "\e[146q"	"End")
    (define-key "#key-next"	    "\e[154q"	"Page Down" "next-page")
)

(declare-global &term-keypad-application-mode)

; #term-keypad-application-mode is a minor mode that is defined by each
; terminal-specific MLisp file.  It switches the terminal keypad between
; application mode, in which each keypad key sends an escape sequence, and
; keypad numeric mode, in which each key sends the number on its keytop.
; 
; NOTE: Is this *really* true?
; 
(defun (#term-keypad-application-mode
    (#enter-minor-mode "&term-keypad-application-mode"
	(progn 
	       (send-string-to-terminal ">")
	       (message-for 0 "Terminal keypad is now off.")
	)
	(progn 
	       (send-string-to-terminal "=")
	       (message-for 0 "Terminal keypad is now on.")
	)
    )
))

(defun (#terminal-reset-hook
    (#term-keypad-application-mode 0)
))

(defun (#terminal-setup-hook
    (#term-keypad-application-mode 1)
))

(setq-default pop-up-frame-width	720)

(novalue)
