;-----------------------------------------------------------------------------
;
;		Copyright (c) 1988 UniPress Software, Inc.
; s4.ml 		s4 AT&T 7300 terminal support package
;
;DESCRIPTION
;   This package, when loaded, sets up nice global bindings for the special
; keys on a s4 terminal. It also provides numerous special keys for your
; pleasure.
;
;HISTORY
;
;  {1}	29-Jul-85 Fred Pack & David Medinets at UniPress Created.
;  {2}  16-Sep-86 Eric S. Raymond
;	Re-inserted sanity changes after the great head crash.
;  {3}  28-Jul-89 Joe Miklojcik removed function-key, replaced with
;	#define-special-keys.  Removed kill-line and toggle-overwrite-mode,
;	since both were fairly useless.
;-----------------------------------------------------------------------------

(#define-special-keys 
    (define-key "#key-f0" "Ob" "FUNCTION 0" "redraw-display")
    (define-key "#key-f1" "Oc" "FUNCTION 1")
    (define-key "#key-f2" "Od" "FUNCTION 2")
    (define-key "#key-f3" "Oe" "FUNCTION 3")
    (define-key "#key-f4" "Of" "FUNCTION 4")
    (define-key "#key-f5" "Og" "FUNCTION 5")
    (define-key "#key-f6" "Oh" "FUNCTION 6")
    (define-key "#key-f7" "Oi" "FUNCTION 7")
    (define-key "#key-f8" "Oj" "FUNCTION 8")
    (define-key "#key-f9" "Ok" "FUNCTION 9" "write-file-exit")
    (define-key "#key-f10" "Ol" "FUNCTION 10")
    (define-key "#key-f11" "Om" "FUNCTION 11" "apropos")
    (define-key "#key-f12" "On" "FUNCTION 12" "write-named-file")
    (define-key "#key-f13" "Oo" "FUNCTION 13" "write-current-file")
    (define-key "#key-f14" "Op" "FUNCTION 14")
    (define-key "#key-f15" "Oq" "FUNCTION 15")
    (define-key "#key-f16" "Or" "FUNCTION 16" "nothing")
    (define-key "#key-f17" "Os" "FUNCTION 17" "undo")
    (define-key "#key-f18" "Ot" "FUNCTION 18" "nothing")
    (define-key "#key-f19" "Ou" "FUNCTION 19" "describe-command")
    (define-key "#key-f20" "Ov" "FUNCTION 20" "split-current-window")
)

; This section I don't know what to do with.  There seem to be too many to
; make special key variables for.
; 
;     (bind-to-key "kill-to-end-of-line" "Oa")
;     (bind-to-key "shell" "OB")
;     (bind-to-key "search-forward" "Ox")
;     (bind-to-key "query-replace-string" "Oy")
;     (bind-to-key "delete-to-killbuffer" "Nc")
;     (bind-to-key "yank-from-killbuffer" "Nd")
;     (bind-to-key "kill-line" "Ne")
;     (bind-to-key "delete-next-character" "Nf")
;     (bind-to-key "nothing" "NI")
;     (bind-to-key "set-mark" "Ni")
;     (bind-to-key "overwrite" "Nj")
;     (bind-to-key "exit-emacs" "OK")
;     (bind-to-key "info" "OM")
;     (bind-to-key "delete-other-windows" "OV")
;     (bind-to-key "illegal-operation" "Ow")
;     (bind-to-key "print" "Oz")
;     (bind-to-key "redraw-display" "Na")
;     (bind-to-key "nothing" "[J")
;     (bind-to-key "next-page" "[U")
;     (bind-to-key "previous-page" "[V")
;     (bind-to-key "beginning-of-window" "[H")
;     (bind-to-key "backward-word" "Ng")
;     (bind-to-key "forward-word" "Nh")
;     (bind-to-key "line-to-top-of-window" "[T")
;     (bind-to-key "nothing" "[S")

(novalue)
