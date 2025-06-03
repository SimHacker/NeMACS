;------------------------------------------------------------------------
;
;		Copyright (c) 1988 UniPress Software, Inc.
; vterm.ml		support for the VTERM terminal emulator
;
;DESCRIPTION
;   This package loads the vt100.ml vt100 support package and does a few
;extra bindings to support the VTERM terminal emulator running on the
;IBM PC.
;
;BUGS
;   The shifted- and alt- function keys can only be programmed from the
;VTERM setup screen. You'll have to make sure they match the ones
;generated here.
;
;------------------------------------------------------------------------

(load "vt100.ml")

(bind-to-key "beginning-of-file" "\^^")

; common.ml dosen't know about shifted function keys, much less metaed ones,
; so we declare them here.
(declare-global 
    ; shifted function keys
    #key-shift-f0 #key-shift-f1 #key-shift-f2 #key-shift-f3 #key-shift-f4
    #key-shift-f5 #key-shift-f6 #key-shift-f7 #key-shift-f8 #key-shift-f9
    #key-shift-f10 #key-shift-f11 #key-shift-f12 #key-shift-f13
    #key-shift-f14 #key-shift-f15 #key-shift-f16 #key-shift-f17
    #key-shift-f18 #key-shift-f19 #key-shift-f20

    ; metaed function keys
    #key-meta-f0 #key-meta-f1 #key-meta-f2 #key-meta-f3 #key-meta-f4
    #key-meta-f5 #key-meta-f6 #key-meta-f7 #key-meta-f8 #key-meta-f9
    #key-meta-f10 #key-meta-f11 #key-meta-f12 #key-meta-f13 #key-meta-f14
    #key-meta-f15 #key-meta-f16 #key-meta-f17 #key-meta-f18
    #key-meta-f19 #key-meta-f20
)

(#define-special-keys

    ; shifted function keys
    (define-key "#key-shift-f0" "O`" "SHIFT FUNCTION 0")
    (define-key "#key-shift-f1" "Oa" "SHIFT FUNCTION 1")
    (define-key "#key-shift-f2" "Ob" "SHIFT FUNCTION 2")
    (define-key "#key-shift-f3" "Oc" "SHIFT FUNCTION 3")
    (define-key "#key-shift-f4" "Od" "SHIFT FUNCTION 4")
    (define-key "#key-shift-f5" "Oe" "SHIFT FUNCTION 5")
    (define-key "#key-shift-f6" "Of" "SHIFT FUNCTION 6")
    (define-key "#key-shift-f7" "Og" "SHIFT FUNCTION 7")
    (define-key "#key-shift-f8" "Oh" "SHIFT FUNCTION 8")
    (define-key "#key-shift-f9" "Oi" "SHIFT FUNCTION 9")
    (define-key "#key-shift-f10" "Oj" "SHIFT FUNCTION 10")
    (define-key "#key-shift-f11" "Ok" "SHIFT FUNCTION 11")
    (define-key "#key-shift-f12" "Ol" "SHIFT FUNCTION 12")
    (define-key "#key-shift-f13" "Om" "SHIFT FUNCTION 13")
    (define-key "#key-shift-f14" "On" "SHIFT FUNCTION 14")
    (define-key "#key-shift-f15" "Oo" "SHIFT FUNCTION 15")
    (define-key "#key-shift-f16" "Op" "SHIFT FUNCTION 16")
    (define-key "#key-shift-f17" "Oq" "SHIFT FUNCTION 17")
    (define-key "#key-shift-f18" "Or" "SHIFT FUNCTION 18")
    (define-key "#key-shift-f19" "Os" "SHIFT FUNCTION 19")
    (define-key "#key-shift-f20" "Ot" "SHIFT FUNCTION 20")

    ; metaed function keys
    (define-key "#key-meta-f0" "OD" "META FUNCTION 0")
    (define-key "#key-meta-f1" "OE" "META FUNCTION 1")
    (define-key "#key-meta-f2" "OF" "META FUNCTION 2")
    (define-key "#key-meta-f3" "OG" "META FUNCTION 3")
    (define-key "#key-meta-f4" "OH" "META FUNCTION 4")
    (define-key "#key-meta-f5" "OI" "META FUNCTION 5")
    (define-key "#key-meta-f6" "OJ" "META FUNCTION 6")
    (define-key "#key-meta-f7" "OK" "META FUNCTION 7")
    (define-key "#key-meta-f8" "OL" "META FUNCTION 8")
    (define-key "#key-meta-f9" "OM" "META FUNCTION 9")
    (define-key "#key-meta-f10" "ON" "META FUNCTION 10")
    (define-key "#key-meta-f11" "OO" "META FUNCTION 11")
    (define-key "#key-meta-f12" "OP" "META FUNCTION 12")
    (define-key "#key-meta-f13" "OQ" "META FUNCTION 13")
    (define-key "#key-meta-f14" "OR" "META FUNCTION 14")
    (define-key "#key-meta-f15" "OS" "META FUNCTION 15")
    (define-key "#key-meta-f16" "OT" "META FUNCTION 16")
    (define-key "#key-meta-f17" "OU" "META FUNCTION 17")
    (define-key "#key-meta-f18" "OV" "META FUNCTION 18")
    (define-key "#key-meta-f19" "OW" "META FUNCTION 19")
    (define-key "#key-meta-f20" "OX" "META FUNCTION 20")
)

(novalue)

; vterm.ml ends here ----------------------------------------------------
