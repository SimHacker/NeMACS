;-----------------------------------------------------------------------------
; fortune.ml -- useful functions for setting up a Fortune terminal
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
;
;SYNOPSIS
;   function-key	-- returns key-sequence value of nth function key
;
;KEY BINDINGS
;   See below.
;
;DESCRIPTION
;   This package, when loaded, sets up nice global bindings for the special
; keys on a Fortune Systems terminal. It also provides an easy way of
; generating the values of the remaining (numbered) function keys for use
; in the remainder of the user's profile.
;
;NOTE
;   In case your site lacks one, here's the Fortune termcap description we
; use:
;
;FT|fos|fortune|Fortune 32-16 asynch:\
;	:is=^_..:\
;	:li#25:co#80:\
;	:am:bs:bw:\
;	:cl=20^L:cd=3*^\Y:\
;	:ic=5^\Q:dc=5^\W:\
;	:dl=15^\R:al=15^\E:\
;	:cm=^\C%+ %+ :\
;	:ta=^Z:\
;	:ho=10^^:do=3^J:up=3^K:bs=^H:\
;	:kb=^H:kd=^Ay\r:kh=^A?\r:kl=^Aw\r:kr=^Az\r:ku=^Ax\r:\
;	:nl=5^J:\
;	:so=^\H`:se=^\I`:sg=0:\
;	:us=^\HP:ue=^\IP:ug=0:\
;	:ce=^\Z:
;
;HISTORY
;   27-Jul-89  Joe Miklojcik at Unipress
;	Deleted.
;	Changed EVERYTHING to use V2.20 special keys.
;	Eradicated function-key.
; 
;   04-May-84  Eric S. Raymond at Rabbit Software
;	Created.
;	
;-----------------------------------------------------------------------------

; special key declarations;
(declare-global
    ; common.ml dosen't do functions keys past 20, so we declare them here.
    #key-f21 #key-f22 #key-f23 #key-f24 #key-f25 #key-f26

    ; common.ml also dosen't do shift-function keys, so we declare them here
    ; too.
    #key-shift-f0 #key-shift-f1 #key-shift-f2 #key-shift-f3 #key-shift-f4
    #key-shift-f5 #key-shift-f6 #key-shift-f7 #key-shift-f8 #key-shift-f9
    #key-shift-f10 #key-shift-f11 #key-shift-f12 #key-shift-f13
    #key-shift-f14 #key-shift-f15 #key-shift-f16 #key-shift-f17
    #key-shift-f18 #key-shift-f19 #key-shift-f20 #key-shift-f21
    #key-shift-f22 #key-shift-f23 #key-shift-f24 #key-shift-f25
    #key-shift-f26
)

; unshifted function keys
(#define-special-keys 
    (define-key "#key-f0" "`" "HELP" "info")
    (define-key "#key-f1" "a" "F1")
    (define-key "#key-f2" "b" "F2")
    (define-key "#key-f3" "c" "F3")
    (define-key "#key-f4" "d" "F4")
    (define-key "#key-f5" "e" "F5")
    (define-key "#key-f6" "f" "F6")
    (define-key "#key-f7" "g" "F7")
    (define-key "#key-f8" "h" "F8")
    (define-key "#key-f9" "i" "F9")
    (define-key "#key-f10" "j" "F10")
    (define-key "#key-f11" "k" "F11")
    (define-key "#key-f12" "l" "F12")
    (define-key "#key-f13" "m" "F13")
    (define-key "#key-f14" "n" "F14")
    (define-key "#key-f15" "o" "F15")
    (define-key "#key-f16" "p" "F16")
    (define-key "#key-f17" "q" "EXECUTE" "execute-extended-command")
    (define-key "#key-f18" "r" "INSERT" "newline-and-backup")
    (define-key "#key-f19" "s" "PREV SCRN" "previous-page")
    (define-key "#key-f20" "t" "DELETE" "delete-next-character")
    (define-key "#key-f21" "u" "NEXT SCRN" "next-page")
    (define-key "#key-f22" "v" "RETURN")
    (define-key "#key-f23" "w" "LEFT ARROW" "backward-character")
    (define-key "#key-f24" "x" "UP ARROW" "previous-line")
    (define-key "#key-f25" "y" "DOWN ARROW" "next-line")
    (define-key "#key-f26" "z" "RIGHT ARROW" "forward-character")
)

; shifted function keys
(#define-special-keys 
    (define-key "#key-f0" "@" "ShiftF0")
    (define-key "#key-f1" "A" "ShiftF1")
    (define-key "#key-f2" "B" "ShiftF2")
    (define-key "#key-f3" "C" "ShiftF3")
    (define-key "#key-f4" "D" "ShiftF4")
    (define-key "#key-f5" "E" "ShiftF5")
    (define-key "#key-f6" "F" "ShiftF6")
    (define-key "#key-f7" "G" "ShiftF7")
    (define-key "#key-f8" "H" "ShiftF8")
    (define-key "#key-f9" "I" "ShiftF9")
    (define-key "#key-f10" "J" "ShiftF10")
    (define-key "#key-f11" "K" "ShiftF11")
    (define-key "#key-f12" "L" "ShiftF12")
    (define-key "#key-f13" "M" "ShiftF13")
    (define-key "#key-f14" "N" "ShiftF14")
    (define-key "#key-f15" "O" "ShiftF15")
    (define-key "#key-f16" "P" "ShiftF16")
    (define-key "#key-f17" "Q" "ShiftF17")
    (define-key "#key-f18" "R" "ShiftF18")
    (define-key "#key-f19" "S" "ShiftF19")
    (define-key "#key-f20" "T" "ShiftF20")
    (define-key "#key-f21" "U" "ShiftF21")
    (define-key "#key-f22" "V" "ShiftF22")
    (define-key "#key-f23" "W" "ShiftF23")
    (define-key "#key-f24" "X" "ShiftF24")
    (define-key "#key-f25" "Y" "ShiftF25")
    (define-key "#key-f26" "Z" "ShiftF26")
)

(novalue)

; fortune.ml ends here -------------------------------------------------------
