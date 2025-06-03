; hp9837		HP9837 terminal support package
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;DESCRIPTION
;   This package, when loaded, sets up special key values for hp9837
;   terminals.
; 
;BUGS
;   Should use #terminal-application-mode, but proper strings unknown.  Will
;   leave terminal in application mode after Emacs exits.
;
;-----------------------------------------------------------------------------

; This should be accomplished through the use of #terminal-application-mode,
; but since I do not know what the string to turn the keypad application
; mode off is, I will leave it this way. 
(send-string-to-terminal "\e&s1A") ; keypad application mode on.

; special keys
(#define-special-keys 
    (define-key "#key-left"	"\eD" "LEFT ARROW"  "backward-character")
    (define-key "#key-up"	"\eA" "UP ARROW"    "previous-line")
    (define-key "#key-down"	"\eB" "DOWN ARROW"  "next-line")
    (define-key "#key-right"	"\eC" "RIGHT ARROW" "forward-character")
    (define-key "#key-remove"	"\eK" "DELETE LINE" "kill-to-end-of-line")
    (define-key "#key-insert"	"\eL" "INSERT LINE" "newline-and-backup")
    (define-key "#key-delete"	"\eP" "DELETE"	    "delete-next-character")
   ;(define-key "#key-delete"	"\eM" "DELETE LINE" "kill-to-end-of-line")
    (define-key "#key-prev"	"\eV" "PREV PAGE"   "previous-page")
    (define-key "#key-next"	"\eU" "NEXT PAGE"   "next-page")
    (define-key "#key-home"	"\eh" "HOME"	    "beginning-of-window")

    ; function keys
    (define-key "#key-pf0" "q" "PF 0")
    (define-key "#key-pf1" "r" "PF 1")
    (define-key "#key-pf2" "s" "PF 2")
    (define-key "#key-pf3" "t" "PF 3")
    (define-key "#key-pf4" "u" "PF 4")
    (define-key "#key-pf5" "v" "PF 5")
    (define-key "#key-pf6" "w" "PF 6")
    (define-key "#key-pf7" "x" "PF 7")
    (define-key "#key-pf8" "y" "PF 8")
    (define-key "#key-pf9" "z" "PF 9")
    (define-key "#key-pf10" "{" "PF 10")
)

(novalue)

; hp9837.ml ends here -----------------------------------------------------
