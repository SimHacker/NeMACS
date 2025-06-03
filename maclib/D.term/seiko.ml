;----------------------------------------------------------------------------
;
;		Copyright (c) 1988 UniPress Software, Inc.
; seiko.ml -- seiko 8620 terminal support package
;
;DESCRIPTION
;   This package, when loaded, sets up special keys for the seiko 8620
;   terminal.
;
;NOTE
;   In case your site lacks one, here's the Seiko termcap description we use:
;
;s1|seiko:\
;	:co#80:li#24:am:cl=\E[;H\E[2J:bs:cm=\E[%i%2;%2H:nd=\E[C:up=\E[A:\
;	:ce=\E[K:cd=\E[J:so=\E[7m:se=\E[m:us=\E[4m:ue=\E[m:\
;	:is=\E>\E[3l\E[4l\E[5l\E[7h\E[8h:ks=\E[1h\E=:ke=\E[1l\E>:\
;	:if=/usr/lib/tabset/vt100:ku=\E[A:kd=\E[B:kr=\E[C:kl=\E[D:\
;	:kh=\E[H:k1=\E[P:k2=\E[Q:k3=\E[R:k4=\E[S:pt:sr=\EM:xn:\
;	:dl=\E[M:al=\E[L:
;
;HISTORY
;   28-Jul-89  Joe Miklojcik at Unipress
;	Made special keys for everything, therby removing function-key and
;	shifted-function-key.
;   05-Jul-84  Eric S. Raymond and Tom Donohue at Rabbit Software
;	Created.
;----------------------------------------------------------------------------

; Named motion and editing keys
(bind-to-key "delete-previous-character"	"\^h")	; BACKSPACE

(declare-global
    #key-erase

    ; common.ml hasn't got shifted function-keys, so we declare them here.
    #key-shift-f0 #key-shift-f1 #key-shift-f2 #key-shift-f3 #key-shift-f4
    #key-shift-f5 #key-shift-f6 #key-shift-f7 #key-shift-f8 #key-shift-f9
    #key-shift-f10 #key-shift-f11 #key-shift-f12 #key-shift-f13
    #key-shift-f14 #key-shift-f15 #key-shift-f16 #key-shift-f17
    #key-shift-f18 #key-shift-f19 #key-shift-f20
)

(#define-special-keys 
    (define-key "#key-insert" "\e[L" "INSERT LINE" "newline-and-backup")
    (define-key "#key-erase" "\e[0K" "LINE ERASE" "delete-to-killbuffer")
    (define-key "#key-delete" "\e[P" "DELETE CHAR" "delete-next-character")
    (define-key "#key-left" "\e[D" "LEFT ARROW" "backward-character")
    (define-key "#key-up" "\e[A" "UP ARROW" "previous-line")
    (define-key "#key-down" "\e[B" "DOWN ARROW" "next-line")
    (define-key "#key-right" "\e[C" "RIGHT ARROW" "forward-character")
    (define-key "#key-home" "\^^" "HOME" "beginning-of-file")

    ; unshifted function keys
    (define-key "#key-f0" "@" "FUNCTION 0")
    (define-key "#key-f1" "A" "FUNCTION 1")
    (define-key "#key-f2" "B" "FUNCTION 2")
    (define-key "#key-f3" "C" "FUNCTION 3")
    (define-key "#key-f4" "D" "FUNCTION 4")
    (define-key "#key-f5" "E" "FUNCTION 5")
    (define-key "#key-f6" "F" "FUNCTION 6")
    (define-key "#key-f7" "G" "FUNCTION 7")
    (define-key "#key-f8" "H" "FUNCTION 8")
    (define-key "#key-f9" "I" "FUNCTION 9")
    (define-key "#key-f10" "J" "FUNCTION 10")
    (define-key "#key-f11" "K" "FUNCTION 11")
    (define-key "#key-f12" "L" "FUNCTION 12")
    (define-key "#key-f13" "M" "FUNCTION 13")
    (define-key "#key-f14" "N" "FUNCTION 14")
    (define-key "#key-f15" "O" "FUNCTION 15")
    (define-key "#key-f16" "P" "FUNCTION 16")
    (define-key "#key-f17" "Q" "FUNCTION 17")
    (define-key "#key-f18" "R" "FUNCTION 18")
    (define-key "#key-f19" "S" "FUNCTION 19")
    (define-key "#key-f20" "T" "FUNCTION 20")

    ; shifted function keys
    (define-key "#key-shift-f0" "`" "SHIFT FUNCTION 0")
    (define-key "#key-shift-f1" "a" "SHIFT FUNCTION 1")
    (define-key "#key-shift-f2" "b" "SHIFT FUNCTION 2")
    (define-key "#key-shift-f3" "c" "SHIFT FUNCTION 3")
    (define-key "#key-shift-f4" "d" "SHIFT FUNCTION 4")
    (define-key "#key-shift-f5" "e" "SHIFT FUNCTION 5")
    (define-key "#key-shift-f6" "f" "SHIFT FUNCTION 6")
    (define-key "#key-shift-f7" "g" "SHIFT FUNCTION 7")
    (define-key "#key-shift-f8" "h" "SHIFT FUNCTION 8")
    (define-key "#key-shift-f9" "i" "SHIFT FUNCTION 9")
    (define-key "#key-shift-f10" "j" "SHIFT FUNCTION 10")
    (define-key "#key-shift-f11" "k" "SHIFT FUNCTION 11")
    (define-key "#key-shift-f12" "l" "SHIFT FUNCTION 12")
    (define-key "#key-shift-f13" "m" "SHIFT FUNCTION 13")
    (define-key "#key-shift-f14" "n" "SHIFT FUNCTION 14")
    (define-key "#key-shift-f15" "o" "SHIFT FUNCTION 15")
    (define-key "#key-shift-f16" "p" "SHIFT FUNCTION 16")
    (define-key "#key-shift-f17" "q" "SHIFT FUNCTION 17")
    (define-key "#key-shift-f18" "r" "SHIFT FUNCTION 18")
    (define-key "#key-shift-f19" "s" "SHIFT FUNCTION 19")
    (define-key "#key-shift-f20" "t" "SHIFT FUNCTION 20")
)

(novalue)
; seiko.ml ends here --------------------------------------------------------
