; 4410.ml 		4410 terminal support package
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;DESCRIPTION
;   This package, when loaded, sets up nice global bindings for the special
;keys on a 4410 terminal or lookalike. It also provides an easy way to
;generate the values of the remaining (numbered) function keys for use in the
;remainder of the user's profile.
;
;NOTE
; In case your site lacks one here's the 4410 termcap description we
; use.  It sets the following strings:
; 
;	is	sent to initialize the terminal (usually at login)
;		    set line scrolling region to cover entire screen
; 		    goto beginning of last line
;	rs	sent upon each screen refresh
;		    enter ansi mode
;		    set 80-column mode
;		    turn off inverse video
; 		    turn off insert mode
; 		    
;		    
; 
; It does *not* set the following that would be used by Emacs:
; 
;	ti	sent before using cursor motion (cm)
;	vs	start "visual" mode (suitable for screen editor)
;	ve	end "visual" mode
;	te	sent when through with cursor motion (cm)
;
;  d1|4410:\
;	:co#80:li#24:am:cl=\E[;H\E[2J:bs:cm=\E[%i%2;%2H:nd=\E[C:up=2\E[A:\
;	:ce=\E[K:cd=\E[J:so=\E[7m:se=\E[m:us=\E[4m:ue=\E[m:\
;	:is=\E[1;24r\E[24;1H:\
;	:rs=\E<\E[?3l\E[?4l\E[?5l\E[?7h\E[?8h:\
;	:ks=\E[?1h\E=:ke=\E[?1l\E>:\
;	:if=/usr/lib/tabset/vt100:ku=\EOA:kd=\EOB:kr=\EOC:kl=\EOD:\
;	:kh=\E[H:k1=^A@^M:k2=^AA^M:k3=^AB^M:k4=^AC^M:\
;	:k5=^AD^M:k6=^AE^M:k7=^AF^M:k8=^AG^M:k9=^AH^M:k10=^AI^M:\
;	:pt:sr=\EM:xn:\
;	:AL=\E[%dL:DL=\E[%dM:al=\E[L:dl=\E[M:im=:ei=:ic=\E[@:dc=\E[P:\
;	:cs=\E[%i%d;%dr:
; 
;-----------------------------------------------------------------------------


; This should really be done in the "vs" sequence.
; 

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

    ; nonstandard keys -- not all terminals have these.
    ; If you bind these in your profile you'll have
    ; to make sure they exist first
    ; 
;    (define-key "#key-F1"	"\e[224z" "F1")
;    (define-key "#key-F2"	"\e[225z" "F2")

    (define-key "#key-F1"	"\e[17~"    "F6")
    (define-key "#key-F2"	"\e[17~"    "F6")
    (define-key "#key-F3"	"\e[17~"    "F6")
    (define-key "#key-F4"	"\e[17~"    "F6")
    (define-key "#key-F5"	"\e[17~"    "F6")
    (define-key "#key-F6"	"\e[17~"    "F6")
    (define-key "#key-F7"	"\e[18~"    "F7")
    (define-key "#key-F8"	"\e[19~"    "F8")
    (define-key "#key-F9"	"\e[20~"    "F9")
    (define-key "#key-F10"	"\e[21~"    "F10")
    (define-key "#key-F11"	"\e[23~"    "F11")
    (define-key "#key-F12"	"\e[24~"    "F12")
    (define-key "#key-F13"	"\e[25~"    "F13")
    (define-key "#key-F14"	"\e[26~"    "F14")
    (define-key "#key-F15"	"\e[28~"    "F15")
    (define-key "#key-F16"	"\e[29~"    "F16")
    (define-key "#key-F17"	"\e[31~"    "F17")
    (define-key "#key-F18"	"\e[32~"    "F18")
    (define-key "#key-F19"	"\e[33~"    "F19")
    (define-key "#key-F20"	"\e[34~"    "F20")
    (define-key "#key-F21"	"\e[35~"    "F21")
    (define-key "#key-delete"   "\e[P"	   "Del Char" "delete-next-character")
    (define-key "#key-Find"	"\e[1~"	    "Find"	"search-forward")
    (define-key "#key-insert"	"\e[2~"	    "InsertHere")
    (define-key "#key-remove"	"\e[3~"	    "Remove")
    (define-key "#key-select"	"\e[4~"	    "Select")
    (define-key "#key-prev-page" "\e[5~"    "Prev Page" "previous-page")
    (define-key "#key-next-page" "\e[6~"    "Next Page" "next-page")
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

(novalue)
; 4410.ml ends here -----------------------------------------------------
