; vt200.ml 		vt200 terminal support package
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;
; WARNING:  This may not be accurate.  I am doing this without the aid of a
; vt200 terminal.  I am instead relying upon the keys listed by the original
; edtvt200.ml.  This has not been tested.  ESC-x load at your own risk.

(#define-special-keys
    (define-key "#key-up"	"\e[A"	"UpArrow")
    (define-key "#key-down"	"\e[B"	"DownArrow")
    (define-key "#key-right"    "\e[C"	"RightArrow")
    (define-key "#key-left"	"\e[D"	"LeftArrow")
    (define-key "#key-find"	"\e[1~" "Find")
    (define-key "#key-insert"	"\e[2~" "InsertHere")
    (define-key "#key-remove"	"\e[3~" "Remove")
    (define-key "#key-select"	"\e[4~" "Select")
    (define-key "#key-prev"	"\e[5~" "PrevScreen")
    (define-key "#key-next"	"\e[6~" "NextScreen")

; The following commented sections are based purely on speculation, and are
; thus commented out.  If you are using a vt200 terminal and find that these
; keybindings are appropriate, uncomment them.

;   (define-key "#key-f0"	"\e[16~" "F0")    
;   (define-key "#key-f1"	"\e[12~" "F1")    
;   (define-key "#key-f2"	"\e[13~" "F2")    
;   (define-key "#key-f3"	"\e[14~" "F3")    
;   (define-key "#key-f4"	"\e[15~" "F4")
;   (define-key "#key-f5"	"\e[16~" "F5")    

    (define-key "#key-f6"	"\e[17~" "F6")
    (define-key "#key-f7"	"\e[18~" "F7")
    (define-key "#key-f8"	"\e[19~" "F8")
    (define-key "#key-f9"	"\e[20~" "F9")
    (define-key "#key-f10"	"\e[21~" "F10")
    (define-key "#key-f11"	"\e[23~" "F11")
    (define-key "#key-f12"	"\e[24~" "F12")
    (define-key "#key-f13"	"\e[25~" "F13")
    (define-key "#key-f14"	"\e[26~" "F14")

;   (define-key "#key-f15"	"\e[27~" "F15")

    (define-key "#key-help"	"\e[28~" "Help")
    (define-key "#key-do"	"\e[29~" "Do")

;   (define-key "#key-f16"	"\e[30~" "F16")

    (define-key "#key-f17"	"\e[31~" "F17")
    (define-key "#key-f18"	"\e[32~" "F18")
    (define-key "#key-f19"	"\e[33~" "F19")
    (define-key "#key-f20"	"\e[34~" "F20")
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

(declare-global &term-graphics-mode)

; #term-graphics-mode is a minor mode that is defined by each termial-specific
; MLisp file.  It switches that terminal's graphics state on and off.
;
; NOTE: Is this *really* true either?
;
(defun (#term-graphics-mode
    (#enter-minor-mode "&term-graphics-mode"
	(progn
	      (send-string-to-terminal "(B")
	      (message-for 0 "Terminal graphics mode now off.")
	)
	(progn
	      (send-string-to-terminal "(0")
	      (message-for 0 "Terminal graphics mode now on.")
	)
    )
))

(setq xon/xoff-flow-control 1)
