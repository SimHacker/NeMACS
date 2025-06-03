; xterm.ml	X window xterm emulator window
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This is really only for Suns at the moment...
; For instance, the X implementation for Suns uses the standard Sun
; keyboard mapping, and audible bell does not work.
;
; SEE ALSO
;   mouse.ml	generic mouse support
;   font.ml	generic font support
;   menu.ml	generic menu support

;(setq visible-bell 1)	; feep doesn't work (on older X on suns, at least)

(autoload "dot-to-left-margin" "shift.ml")
(autoload "dot-to-right-margin" "shift.ml")

(declare-global
    ; Rn keys
    #key-R1 #key-R2 #key-R3 #key-R4 #key-R5 #key-R6 #key-R7 #key-R8 #key-R9
    #key-R10 #key-R11 #key-R12 #key-R13 #key-R14 #key-R15
    
    ; Ln keys
    #key-L1 #key-L2 #key-L3 #key-L4 #key-L5 #key-L6  #key-L7  #key-L8
    #key-L9  #key-L10
)

; Special key bindings
(#define-special-keys 
    ; Rn keys
    (define-key "#key-R1"  "\e[208z" "R1"  "expand-mlisp-word")
    (define-key "#key-R2"  "\e[209z" "R2"  "scroll-one-line-up")
    (define-key "#key-R3"  "\e[210z" "R3"  "nothing")
    (define-key "#key-R4"  "\e[211z" "R4"  "dot-to-left-margin")
    (define-key "#key-R5"  "\e[212z" "R5"  "scroll-one-line-down")
    (define-key "#key-R6"  "\e[213z" "R6"  "dot-to-right-margin")
    (define-key "#key-R7"  "\e[214z" "R7"  "previous-page")
    (define-key "#key-R8"  "\e[A"    "R8"  "previous-line")
    (define-key "#key-R9"  "\e[216z" "R9"  "next-page")
    (define-key "#key-R10" "\e[D"    "R10" "backward-character")
    (define-key "#key-R11" "\e[218z" "R11" "argument-prefix")
    (define-key "#key-R12" "\e[C"    "R12" "forward-character")
    (define-key "#key-R13" "\e[220z" "R13" "backward-word")
    (define-key "#key-R14" "\e[B"    "R14" "next-line")
    (define-key "#key-R15" "\e[222z" "R15" "forward-word")
)
    ; Keytop legends

(define-global-abbrev "ESC-[-1-9-4-z" "L2")
(define-global-abbrev "ESC-[-1-9-5-z" "L3")
(define-global-abbrev "ESC-[-1-9-6-z" "L4")
(define-global-abbrev "ESC-[-1-9-8-z" "L5")
(define-global-abbrev "ESC-[-2-0-0-z" "L6")
(define-global-abbrev "ESC-[-2-0-1-z" "L7")
(define-global-abbrev "ESC-[-2-0-2-z" "L8")
(define-global-abbrev "ESC-[-2-0-4-z" "L9")
(define-global-abbrev "ESC-[-2-0-6-z" "L10")
(define-global-abbrev "ESC-[-2-2-4-z" "F1")
(define-global-abbrev "ESC-[-2-2-5-z" "F2")
(define-global-abbrev "ESC-[-2-2-7-z" "F3")
(define-global-abbrev "ESC-[-2-2-9-z" "F4")
(define-global-abbrev "ESC-[-2-3-1-z" "F5")
(define-global-abbrev "ESC-[-2-3-3-z" "F6")
(define-global-abbrev "ESC-[-2-3-5-z" "F7")
(define-global-abbrev "ESC-[-2-3-6-z" "F8")
(define-global-abbrev "ESC-[-2-3-7-z" "F9")
(define-global-abbrev "ESC-[-2-0-8-z" "R1")
(define-global-abbrev "ESC-[-2-0-9-z" "R2")
(define-global-abbrev "ESC-[-2-1-0-z" "R3")
(define-global-abbrev "ESC-[-2-1-1-z" "R4")
(define-global-abbrev "ESC-[-2-1-2-z" "R5")
(define-global-abbrev "ESC-[-2-1-3-z" "R6")
(define-global-abbrev "ESC-[-2-1-4-z" "R7")
(define-global-abbrev "ESC-[-A"       "R8  - Up Arrow")
(define-global-abbrev "ESC-[-2-1-6-z" "R9")
(define-global-abbrev "ESC-[-D"       "R10 - Left Arrow")
(define-global-abbrev "ESC-[-2-1-8-z" "R11")
(define-global-abbrev "ESC-[-C"       "R12 - Right Arrow")
(define-global-abbrev "ESC-[-2-2-0-z" "R13")
(define-global-abbrev "ESC-[-B"       "R14 - Down Arrow")
(define-global-abbrev "ESC-[-2-2-2-z" "R15")

(if (is-bound mouse-prefix-string)	    ; defined in src/mouse.c

    (progn
	; generic font support -- see font.ml
	(setq-default font-dir "/usr/local/lib/X/font/")
	; keep '.' from being part of font file name
	(use-syntax-table "font-name"
	    (modify-syntax-entry "     .")
	)

	; generic mouse support
	(load "mouse.ml")

	(if (is-bound x-menu-selection-number)
	    (progn
		(defun (system-menu   $i $arg $title
		    (setq $title (arg 1))
		    (temp-use-buffer "*menu*"
			(erase-buffer)
			(insert-string "(x-menu \"" $title
			    "\" mouse-x mouse-y mouse-button-number\n")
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
		    (setq menu-selection-number sun-menu-selection-number)
		    (arg (+ (* 2 sun-menu-selection-number) 1))
		))
		(setq mouse-button-number 3)
		(mouse-to-dot)
		(load "menu.ml")
		(setq confirm-use-menu 1)   ; probably annoying, but try it...
	    )
	)
    )
)

(novalue)
