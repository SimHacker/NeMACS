;--------------------------------------------------------------------
;
;		Copyright (c) 1989 UniPress Software, Inc.
; i400.ml	Terminal specific package for i400
;

(#define-special-keys
    (define-key "#key-f1" "\e[L" "KEYPAD 1" "backward-word")
    (define-key "#key-f2" "\e[B" "KEYPAD 2" "next-line")
    (define-key "#key-f3" "\e[M" "KEYPAD 3" "forward-word")
    (define-key "#key-f4" "\010" "KEYPAD 4" "backward-character")
    (define-key "#key-f5" "\e[H" "KEYPAD 5" "argument-prefix")
    (define-key "#key-f6" "\e[C" "KEYPAD 6" "forward-character")
    (define-key "#key-f7" "\e[4h" "KEYPAD 7" "previous-page")
    (define-key "#key-f8" "\e[A" "KEYPAD 8" "previous-line")
    (define-key "#key-f9" "\e[P" "KEYPAD 9" "next-page")
)

(novalue)

; i400.ml ends here --------------------------------------------------
