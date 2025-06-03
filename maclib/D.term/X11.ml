; X11.ml   initialization file for Emacs running X11 driver
;
;		Copyright (c) 1988 Mike Yang
;
;	Mike Yang
;	Western Research Laboratory
;	Digital Equipment Corporation
;	July 25, 1988

; Set the font directory listed by list-font-files
(setq-default font-dir "/usr/local/X11/lib/fonts/")


;(setq pop-up-frames			0)
;(setq auto-frame-to-top		0)
;(setq-default mouse-track-frame	0)
(setq-default focus-track-frame		0)
(setq-default update-frames-on-timeout	0)

(setq map-meta-to-prefix		1) ; meta-chars (> 127) => ESC-<c&0x7f>

; Set up default positions and increments for pop-up frames.
; These may be overridden by .emacs_pro.  Do this before loading frame.ml.
; The width and height here are client coordinates (character cells).
; 
(setq-option-default pop-up-frame-dx	    6)
(setq-option-default pop-up-frame-dy	   -20)
(setq-option-default pop-up-frame-width     495)
(setq-option-default pop-up-frame-height    589)
(setq-option-default pop-up-frame-x	    80)
(setq-option-default pop-up-frame-y	    200)

(setq-option-default icon-dx		    64)
(setq-option-default icon-dy		   -84)
(setq-option-default icon-x		     0)
(setq-option-default icon-y		   100)


; system-menu is called by the menu MLisp library function.
; It calls the x-show-menu function defined by the TrmX11 driver.
; 
(defun (system-menu   $i $arg $title
    (setq $title (arg 1))
    (temp-use-buffer "*menu*"
	(erase-buffer)
	(insert-string "(x-show-menu \"" $title "\"\n")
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
	(execute-mlisp-buffer)
    )
    (setq menu-selection-string (arg (* 2 (+ x-menu-selection 1))))
    (setq menu-selection-number x-menu-selection)
    (arg (+ (* 2 (+ x-menu-selection 1)) 1))
))

(load "mouse.ml")
(load "font.ml")
(load "frame.ml")


(bind-to-key "x-paste-selection"    #mouse-middle)


; These key definitions really depend on the keyboard, and should be in a
; separate file for each different type of X server.  These are good for the
; Sun 3 keyboard.
; 
(#define-special-keys

    ; Special "keys" that are really UI items in the X driver
    ; 
    (define-key "#key-thumb"	   "\e[g" "ScrollThumb"	"goto-percent")
    (define-key "#key-scroll-up"   "\e[u" "ScrollUp"	"scroll-one-line-up")
    (define-key "#key-scroll-down" "\e[d" "ScrollDown"	"scroll-one-line-down")

    ; Keyboard keys that may be different for each keyboard
    ; 
    (define-key "#key-L1"   "\e[192z"   "L1")				; stop
    (define-key "#key-L2"   "\e[193z"   "L2")				; again
    (define-key "#key-L3"   "\e[194z"   "L3"	"edit-subsystem-options")
									; props
    (define-key "#key-L4"   "\e[195z"   "L4"	"undo")			; undo
    (define-key "#key-L5"   "\e[196z"   "L5"	"nothing")		; front
    (define-key "#key-L6"   "\e[197z"   "L6"	"copy-region-to-killbuffer")
									; copy
    (define-key "#key-L7"   "\e[198z"   "L7"	"nothing")		; open
    (define-key "#key-L8"   "\e[199z"   "L8"	"yank-from-killbuffer")	; paste
    (define-key "#key-L9"   "\e[200z"   "L9"	"search-forward")	; find
    (define-key "#key-L10"  "\e[201z"   "L10"	"delete-to-killbuffer")	; cut

    (define-key "#key-help" "\e[207z" "HELP"	"help")

    (define-key "#key-R1"   "\e[208z"   "R1"    "expand-mlisp-word")
    (define-key "#key-R2"   "\e[209z"   "R2"    "scroll-one-line-up")
    (define-key "#key-R3"   "\e[210z"   "R3"    "list-open-fonts")
    (define-key "#key-R4"   "\e[211z"   "R4"	"dot-to-left-margin")
    (define-key "#key-R5"   "\e[212z"   "R5"	"scroll-one-line-down")
    (define-key "#key-R6"   "\e[213z"   "R6"	"dot-to-right-margin")
    (define-key "#key-R7"   "\e[214z"   "R7"    "nothing"	"#keypad-7")
    (define-key "#key-R8"   "\e[A"	"R8"    "nothing"	"#keypad-8")
    (define-key "#key-R9"   "\e[216z"   "R9"    "nothing"	"#keypad-9")
    (define-key "#key-R10"  "\e[D"	"R10"   "nothing"	"#keypad-4")
    (define-key "#key-R11"  "\e[218z"   "R11"   "nothing"	"#keypad-5")
    (define-key "#key-R12"  "\e[C"	"R12"   "nothing"	"#keypad-6")
    (define-key "#key-R13"  "\e[220z"   "R13"   "nothing"	"#keypad-1")
    (define-key "#key-R14"  "\e[B"	"R14"   "nothing"	"#keypad-2")
    (define-key "#key-R15"  "\e[222z"   "R15"   "nothing"	"#keypad-3")

    (define-key "#key-F1"   "\e[224z"   "F1")
    (define-key "#key-F2"   "\e[225z"   "F2")
    (define-key "#key-F3"   "\e[226z"   "F3")
    (define-key "#key-F4"   "\e[227z"   "F4")
    (define-key "#key-F5"   "\e[228z"   "F5")
    (define-key "#key-F6"   "\e[229z"   "F6")
    (define-key "#key-F7"   "\e[230z"   "F7")
    (define-key "#key-F8"   "\e[231z"   "F8")
    (define-key "#key-F9"   "\e[232z"   "F9")
    (define-key "#key-F10"  "\e[233z"   "F10")
    (define-key "#key-F11"  "\e[234z"   "F11")
    (define-key "#key-F12"  "\e[235z"   "F12")
)

; key names that are synonyms
;
(map-standard-key #key-up	    #key-R8)
(map-standard-key #key-down	    #key-R14)
(map-standard-key #key-right	    #key-R12)
(map-standard-key #key-left	    #key-R10)

(defun (set-frame-defaults
    (set-default-frame-shape
	(concat
	    (x-default-frame-location
		(if (is-bound %frame-x) %frame-x 0)
		(if (is-bound %frame-y) %frame-y 0))
	    (x-default-frame-size
		(if (is-bound %frame-width) %frame-width 0)
		(if (is-bound %frame-height) %frame-height 0))
	    (x-default-frame-client-size
		(if (is-bound %frame-client-width) %frame-client-width 0)
		(if (is-bound %frame-client-height) %frame-client-height 0))
	    (x-default-icon-location
		(if (is-bound %icon-x) %icon-x 0)
		(if (is-bound %icon-y) %icon-y 0))
	    (if (is-bound %frame-label) (x-default-frame-label %frame-label))
	    (if (is-bound %icon-label) (x-default-icon-label %icon-label))
	    (if (is-bound %icon-image) (x-default-icon-image %icon-image))
	    (if (is-bound %iconic?) (x-default-frame-iconic %iconic?))
	    (if (is-bound %frame-mapped)
		(x-default-frame-mapped %frame-mapped))
	)
    )
))

(novalue)
