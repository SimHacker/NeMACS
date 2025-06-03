; vt100.ml 		vt100 terminal support package
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;   function-key    returns key-sequence value of nth function key
;
;DESCRIPTION
; 
; This package, when loaded, sets up nice global bindings for the special
; keys on a VT100 terminal or lookalike.  It also provides an easy way to
; generate the values of the remaining (numbered) function keys for use in
; the remainder of the user's profile.
;
;NOTE
;   The vt100 keyboard sends ^_ when ^/ is pressed.
;   In case your site lacks one here's the VT100 termcap description we use:
;
;d1|vt100|vt-100|pt100|pt-100|dec vt100:\
;	:co#80:li#24:am:cl=50\E[;H\E[2J:bs:cm=5\E[%i%2;%2H:nd=2\E[C:up=2\E[A:\
;	:ce=3\E[K:cd=50\E[J:so=2\E[7m:se=2\E[m:us=2\E[4m:ue=2\E[m:\
;	:is=\E>\E[?3l\E[?4l\E[?5l\E[?7h\E[?8h:ks=\E[?1h\E=:ke=\E[?1l\E>:\
;	:if=/usr/lib/tabset/vt100:ku=\EOA:kd=\EOB:kr=\EOC:kl=\EOD:\
;	:kh=\E[H:k1=\EOP:k2=\EOQ:k3=\EOR:k4=\EOS:pt:sr=5\EM:xn:
;
;-----------------------------------------------------------------------------


; This should really be done in the "vs" sequence.
; 
(send-string-to-terminal 	  "\e=")	; set keypad application mode

(#define-special-keys

    ; standard keys defined for all terminals
    ; 
    (define-key "#key-up"	"\e[A"	"UpArrow")
    (define-key "#key-down"	"\e[B"	"DownArrow")
    (define-key "#key-right"    "\e[C"	"RightArrow")
    (define-key "#key-left"	"\e[D"	"LeftArrow")
    (define-key "#key-home"	"\e[f"	"Home")
    (define-key "#keypad-0"	"\eOp"	"Keypad-0")
    (define-key "#keypad-1"	"\eOq"	"Keypad-1")
    (define-key "#keypad-2"	"\eOr"	"Keypad-2")
    (define-key "#keypad-3"	"\eOs"	"Keypad-3")
    (define-key "#keypad-4"	"\eOt"	"Keypad-4")
    (define-key "#keypad-5"	"\eOu"	"Keypad-5")
    (define-key "#keypad-6"	"\eOv"	"Keypad-6")
    (define-key "#keypad-7"	"\eOw"	"Keypad-7")
    (define-key "#keypad-8"	"\eOx"	"Keypad-8")
    (define-key "#keypad-9"	"\eOy"	"Keypad-9")
    (define-key "#keypad-comma"	"\eOl"	"Keypad-Comma")
    (define-key "#keypad-minus"	"\eOm"	"Keypad-Minus")
    (define-key "#keypad-period" "\eOn" "Keypad-Period")
    (define-key "#key-F1"	"\e[224z" "F1")
    (define-key "#key-F2"	"\e[225z" "F2")
    (define-key "#key-F3"	"\e[226z" "F3")
    (define-key "#key-F4"	"\e[227z" "F4")

    ; nonstandard keys -- if you bind these in your profile you'll have
    ; to make sure they exist first
    ; 
    (define-key "#key-delete"   "\e[P"	"Del Char" "delete-next-character")
)

(novalue)
; vt100.ml ends here -----------------------------------------------------
