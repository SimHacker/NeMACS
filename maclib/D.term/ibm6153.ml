; ibmxxx.ml 		ibmxxx terminal support package
;
;		Copyright (c) 1989 UniPress Software, Inc.
;
; This package, when loaded, sets up nice global bindings for the special
; keys on an IBM-RT terminal.
;
;-----------------------------------------------------------------------------
(setq use-ins/del-line/char 0) 
(setq use-meta-bit 1)

(#define-special-keys

    ; delete and arrow keys
    (define-key "#key-remove" "\e[P" "DELETE" "delete-next-character")
    (define-key "#key-left" "\e[D" "LEFT ARROW" "backward-character")
    (define-key "#key-up" "\e[A" "UP ARROW" "previous-line")
    (define-key "#key-down" "\e[B" "DOWN ARROW" "next-line")
    (define-key "#key-right" "\e[C" "RIGHT ARROW" "forward-character")
    
    (define-key "#keypad-7" "\eZ" "KEYPAD 7" "previous-page")
    (define-key "#keypad-8" "\eB" "KEYPAD 8" "previous-line")
    (define-key "#keypad-9" "\e?" "KEYPAD 9" "next-page")
    (define-key "#keypad-4" "\eC" "KEYPAD 4" "backward-character")
    (define-key "#keypad-5" "\eE" "KEYPAD 5" "argument-prefix")
    (define-key "#keypad-6" "\e4" "KEYPAD 6" "forward-character")
    (define-key "#keypad-1" "\e@" "KEYPAD 1" "backward-word")
    (define-key "#keypad-2" "\eA" "KEYPAD 2" "next-line")
    (define-key "#keypad-3" "\eY" "KEYPAD 3" "forward-word")
    (define-key "#keypad-0" "\e3" "KEYPAD 0" "expand-mlisp-word")
    (define-key "#keypad-period" "\eD" "KEYPAD ." "nothing")
)

(novalue)

; ibmxxx.ml ends here -----------------------------------------------------
