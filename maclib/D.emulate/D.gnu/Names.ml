; Names.ml	Part of the namespace for the Gnu style editing
;
; This file contins the straightforward translation of the
; Unipress commands to the Gnu commands.
;
; Normally, you should use "synonym-function", but it has the
; a effect that when you escape out the function name, it
; uses the real one (actually, the mlisp function itself puts
; it there in most cases).
;
; See Gnu.ml
; 
(defun (delete-horizontal-space
    (pass-mlisp-args 1 -1 (delete-white-space))))
(defun (move-past-close-and-reindent
    (pass-mlisp-args 1 -1 (flash-close-paren))))
(defun (indent-new-comment-line
    (pass-mlisp-args 1 -1 (#newline-and-indent))))
(defun (advertised-undo
    (pass-mlisp-args 1 -1 (undo))))
(defun (kbd-macro-query
    (pass-mlisp-args 1 -1 (get-tty-string))))
(defun (indent-for-tab-command
    (pass-mlisp-args 1 -1 (indent-line))))
(defun (where-is
    (pass-mlisp-args 1 -1 (where-is-bound))))
(defun (help-with-tutorial
    (pass-mlisp-args 1 -1 (#help-t-command))))
(defun (describe-syntax
    (pass-mlisp-args 1 -1 (current-syntax-table))))
(defun (view-emacs-news
    (pass-mlisp-args 1 -1 (#help-n-command))))
(defun (backward-kill-word
    (pass-mlisp-args 1 -1 (delete-previous-word))))
(defun (mark-sexp
    (pass-mlisp-args 1 -1 (mark-defun))))
(defun (narrow-to-region
    (pass-mlisp-args 1 -1 (narrow-region))))
(defun (describe-mode
    (pass-mlisp-args 1 -1 (describe-major-mode))))
(defun (add-global-abbrev
    (pass-mlisp-args 1 -1 (define-global-abbrev))))
(defun (command-apropos
    (pass-mlisp-args 1 -1 (function-apropos))))
(defun (set-mark-command
    (pass-mlisp-args 1 -1 (set-mark))))
(defun (backward-char
    (pass-mlisp-args 1 -1 (backward-character))))
(defun (delete-char
    (pass-mlisp-args 1 -1 (delete-next-character))))
(defun (forward-char
    (pass-mlisp-args 1 -1 (forward-character))))
; (set-help-key "\^h")	; This will look a lot like the Gnu help command
(defun (indent-for-tab-command
    (pass-mlisp-args 1 -1 (tab-to-tab-stop))))
(defun (kill-line
    (pass-mlisp-args 1 -1 (kill-to-end-of-line))))
(defun (recenter
    (pass-mlisp-args 1 -1 (gnu-redraw-screen)))); from GnuEmacs.ml
(defun (open-line
    (pass-mlisp-args 1 -1 (newline-and-backup))))
(defun (quoted-insert
    (pass-mlisp-args 1 -1 (quote-character))))
(defun (transpose-chars
    (pass-mlisp-args 1 -1 (transpose-characters))))
(defun (universal-argument
    (pass-mlisp-args 1 -1 (argument-prefix))))
(defun (scroll-up
    (pass-mlisp-args 1 -1 (next-page))))
(defun (scroll-down
    (pass-mlisp-args 1 -1 (previous-page))))
(defun (kill-region
    (pass-mlisp-args 1 -1 (delete-to-killbuffer))))
;  Almost. ^X-prefix is really a keymap ...
; (defun (Control-x-prefix
;    (pass-mlisp-args 1 -1 (^X-prefix))))
(defun (save-buffers-kill-emacs
    (pass-mlisp-args 1 -1 (exit-emacs))))
(defun (downcase-region
    (pass-mlisp-args 1 -1 (case-region-lower))))
(defun (toggle-read-only
    (pass-mlisp-args 1 -1 (read-only-mode))))
(defun (find-file-read-only
    (pass-mlisp-args 1 -1 (read-file))))
(defun (save-buffer
    (pass-mlisp-args 1 -1 (write-current-file))))
(defun (upcase-region
    (pass-mlisp-args 1 -1 (case-region-upper))))
(defun (find-alternate-file
    (pass-mlisp-args 1 -1 (visit-file))))
(defun (write-file
    (pass-mlisp-args 1 -1 (write-named-file))))
(defun (suspend-emacs
    (pass-mlisp-args 1 -1 (return-to-shell))))
(defun (start-kbd-macro
    (pass-mlisp-args 1 -1 (start-remembering))))
(defun (end-kbd-macro
    (pass-mlisp-args 1 -1 (stop-remembering))))
(defun (split-window-vertically
    (pass-mlisp-args 1 -1 (split-window-nicely))))
(defun (backward-page
    (pass-mlisp-args 1 -1 (previous-page))))
(defun (forward-page
    (pass-mlisp-args 1 -1 (next-page))))
(defun (call-last-kbd-macro
    (pass-mlisp-args 1 -1 (execute-keyboard-macro))))
(defun (kill-buffer
    (pass-mlisp-args 1 -1 (delete-buffer))))
(defun (count-lines-page
    (pass-mlisp-args 1 -1 (get-screen-lines))))
(defun (other-window
    (pass-mlisp-args 1 -1 (next-window))))
(defun (save-some-buffers
    (pass-mlisp-args 1 -1 (write-modified-files))))
(defun (backward-kill-sentence
    (pass-mlisp-args 1 -1 (kill-to-beginning-of-sentence))))
(defun (yank
    (pass-mlisp-args 1 -1 (yank-from-killbuffer))))
(defun (isearch-forward-regexp
    (pass-mlisp-args 1 -1 (re-isearch-forward))))
(defun (scroll-other-window
    (pass-mlisp-args 1 -1 (page-next-window))))
(defun (append-next-kill
    (pass-mlisp-args 1 -1 (delete-region-to-buffer))))
(defun (eva-expression
    (pass-mlisp-args 1 -1 (execute-mlisp-string))))
(defun (shell-command
    (pass-mlisp-args 1 -1 (execute-shell-command))))
(defun (indent-for-comment
    (pass-mlisp-args 1 -1 (move-to-comment-column))))
(defun (beginning-of-buffer
    (pass-mlisp-args 1 -1 (beginning-of-file))))
(defun (end-of-buffer
    (pass-mlisp-args 1 -1 (end-of-file))))
(defun (kill-word
    (pass-mlisp-args 1 -1 (delete-next-word))))
(defun (downcase-word
    (pass-mlisp-args 1 -1 (case-word-lower))))
(defun (transpose-words
    (pass-mlisp-args 1 -1 (transpose-word))))
(defun (upcase-word
    (pass-mlisp-args 1 -1 (case-word-upper))))
(defun (not-modified
    (pass-mlisp-args 1 -1 (buffer-not-modified))))
(defun (just-one-space
    (insert-string " ")))
(novalue)
