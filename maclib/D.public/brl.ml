; BRL-tailored GEMACS profile.
; Users who wish to deviate from this are expected to create their
; own ~/.emacs_pro file which would look like this (without the ";"s):
;	(load BRL)
; 	(setq funky-stuff 42)
; 
; References to the following files have been commented out as they are not
; in the Unipress distribution:
;
;   diff.ml
;   ctags.ml
;   brl-c.ml
;   newtext.ml
;   utah-rlisp.ml

(defun (to-buffer
    (pop-to-buffer (get-tty-buffer ": to-buffer "))
))
(defun (visit-file-in-new-window    $file
	(setq $file (get-existing-file ":_visit existing file: "))
	(split-current-window)
	(previous-window)
	(visit-existing-file $file)
))

; this automatically binds ^S and ^R.
(load "incr-search.ml")

(autoload "add-change-log-entry" "add-log.ml")
(autoload "goto-percent" "goto.ml")
(autoload "set-named-mark" "marks.ml")
(autoload "goto-named-mark" "marks.ml")
(autoload "list-marks" "marks.ml")
(autoload "scribe-mode" "scribe.ml")


(autoload "new-electric" "new-el-mode.ml")
(autoload "picture-mode" "picture.ml")
(autoload "set-picture-mode" "picture.ml")
(autoload "edit-picture" "picture.ml")

;----------------------------------------------------------------------
; These are files that aren't in the Unipress distribution (yet).
;----------------------------------------------------------------------
;(autoload "diff" "diff.ml")
;(autoload "cmp" "diff.ml")
;(autoload "goto-tag" "ctags.ml")
;(autoload "visit-function" "ctags.ml")
;(autoload "visit-tag-table" "ctags.ml")
;(autoload "elec-c-mode" "brl-c.ml")

;(autoload "text-mode" "newtext.ml")		; within GEMACS formatting
;(autoload "justify-paragraph" "newtext.ml")
;(autoload "fix-paragraph-spaces" "newtext.ml")
;(autoload "format-paragraph" "newtext.ml")
;(autoload "electric-rlisp-mode" "utah-rlisp.ml")
;----------------------------------------------------------------------

(setq silently-kill-processes 1)
(setq scroll-step 0)
(setq ask-about-buffer-names 1)
(setq visible-bell 0)
(setq quick-redisplay 1)
(setq unlink-checkpoint-files 1)
(setq track-eol-on-^N-^P 0)
(setq ctlchar-with-^ 1)
(setq help-on-command-completion-error 0)
(setq wrap-long-lines 1)
(setq backup-before-writing 1)
(setq use-memory-file 0)
(setq backup-by-copying-when-linked 1)
(setq default-mode-line-format
	"--------GEMACS (%m) %b %M---------%[%3p%] %* ")
(setq case-fold-search 1)
(setq displayed-tab-size 8)
(setq checkpoint-frequency 300)
(setq echo-keystrokes 1)		; -1 for nothing
(setq wrap-long-lines 1)

;
; Searching and replacing commands.
;
(bind-to-key "incremental-search" "\034")	; VT100 ^\ (really, FS).
(bind-to-key "quote-character" "\036")		; VT100 ^^ (really, RS).
(bind-to-key "write-current-file" "\^Xs")	; VT100 can't do ^X^S
(bind-to-key "write-current-file" "\^X\034")	; VT100 ^X^\
(bind-to-key "re-search-forward" "\^C\^S")
(bind-to-key "re-search-reverse" "\^C\^R")
(bind-to-key "re-search-forward" "\e\^S")
(bind-to-key "re-search-reverse" "\e\^R")
(bind-to-key "search-forward" "\es")
(bind-to-key "search-reverse" "\er")
(bind-to-key "query-replace-string" "\eq")
(bind-to-key "replace-string" "\e\^E")		; BRL "Edit"
;
(bind-to-key "delete-white-space" "\e\\")
(bind-to-key "case-word-capitalize" "\ec")
; look at abbrev-word-in-buffer, it's much nicer
(bind-to-key "define-global-abbrev" "\^X")
(bind-to-key "goto-tag" "\^X\^T")	; BRL
(bind-to-key "visit-function" "\^C\^F")	; BRL
(bind-to-key "goto-line" "\eg")		; MEMACS
(bind-to-key "goto-line" "\^Xg")	; BRL
(bind-to-key "goto-percent" "\^Cg")
(bind-to-key "exit-emacs" "\^C\^C")
(bind-to-key "undo" "\^C\^U")
(bind-to-key "undo" "\^X\^U")
(bind-to-key "undo" "\^Xu")
(bind-to-key "delete-to-killbuffer" "\^X\^K")	; BRL special
(bind-to-key "delete-to-killbuffer" "\^C\^W")	; BRL special
(bind-to-key "delete-previous-word" "\^W")	; BRL special
(bind-to-key "delete-previous-word" "\e\^H")
(bind-to-key "delete-previous-word" "\e\0177")
(bind-to-key "pause" "\ep")			; BRL special
(bind-to-key "pause" "\^C\^Z")			; ZEMACS
(bind-to-key "describe-key" "\e?")
;(bind-to-key "visit-existing-file" "\^X\^V")	; With completion
;(bind-to-key "visit-existing-file" "\^X\^F")
(bind-to-key "visit-file-in-new-window" "\^X4")
(bind-to-key "next-window" "\^X\^O")
(bind-to-key "next-window" "\^Xo")
(bind-to-key "to-buffer" "\^X\^N")
(bind-to-key "line-to-top-of-window" "\e\^L")
(bind-to-key "shell" "\e!")
(bind-to-key "execute-shell-command" "\e%")
(bind-to-key "execute-shell-command" "\e$")
; ^_ is the help character in Unipress Emacs, type ^_-i for info
;(bind-to-key "info" "\^_")			; ZEMACS
(bind-to-key "copy-region-to-killbuffer" "\ew")
(bind-to-key "apropos" "\eh")			; BRL
(bind-to-key "illegal-operation" "\^Xr")	; BRL, was rmail
(bind-to-key "illegal-operation" "\^Xm")	; BRL, was smail
(bind-to-key "make-buffer-unmodified" "\e~")	; JOVE
; ANSI 3.64 cursor buttons
; These should really be in a <termtype>.ml file in D.term/
(bind-to-key "previous-line" "\e[A")
(bind-to-key "next-line" "\e[B")
(bind-to-key "forward-character" "\e[C")
(bind-to-key "backward-character" "\e[D")
(bind-to-key "beginning-of-window" "\e[H")
(bind-to-key "end-of-window" "\e[70;1H")
;
(auto-execute "text-mode" "*draft_work")
(auto-execute "elec-c-mode" "*.c")
(auto-execute "elec-c-mode" "*.h")
(auto-execute "elec-c-mode" "*.y")
(auto-execute "nroff-mode" "*.nr")
(auto-execute "elec-mlisp-mode" "*.ml")
(auto-execute "elec-lisp-mode" "*.l")
(auto-execute "elec-mlisp-mode" "*.emacs_pro")
(auto-execute "new-electric" "*.nwl")
(auto-execute "electric-rlisp-mode" "*.sl")
(auto-execute "electric-rlisp-mode" "*.lap")
(auto-execute "electric-rlisp-mode" "*.build")
(auto-execute "electric-rlisp-mode" "*.r")
(auto-execute "electric-rlisp-mode" "*.red")

(quietly-read-abbrev-file "~/.abbrevs")

; Minibuffer customizations.

(define-keymap "Minibuf-esc-map")
(define-keymap "Minibuf-^X-map")
(define-keymap "Minibuf-^Z-map")

(use-local-map "Minibuf-local-NS-map"
    (local-bind-to-key "Minibuf-esc-map" "\e")
    (local-bind-to-key "Minibuf-^X-map" "\^X")
    (local-bind-to-key "Minibuf-^Z-map" "\^Z")
    (local-bind-to-key "exit-emacs" "\e\e"); double escape exits minibuf
    (local-bind-to-key "expand-mlisp-word" "\e$")
    (local-bind-to-key "expand-mlisp-variable" "\^X$")
    (local-bind-to-key "backward-paren" "\e(")
    (local-bind-to-key "forward-paren" "\e)")
)
(use-local-map "Minibuf-local-map"
    (local-bind-to-key "Minibuf-esc-map" "\e")
    (local-bind-to-key "Minibuf-^X-map" "\^X")
    (local-bind-to-key "Minibuf-^Z-map" "\^Z")
)
(temp-use-buffer "  Minibuf"
    (use-syntax-table "Minibuf")
    (modify-syntax-entry "w    -_~")
    (modify-syntax-entry "()   (")
    (modify-syntax-entry ")(   )")
)
(novalue)


