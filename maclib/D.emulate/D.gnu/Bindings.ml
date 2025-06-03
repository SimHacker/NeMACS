;   Bindings.ml	-- set up Gnu-style bindings.
; 
;   GnuEmacs bindings. This is expected to be loaded *after* "Names.ml" which
;   has all of the cross-referencing of names (for existing equivelant
;   functions).
;   
;   "Functions.ml" has all of the newly defined functions.
;
;   Load sequence should be Functions, Names, Bindings.
; 

(bind-to-key "set-mark-command"  "\^@")
(bind-to-key "beginning-of-line" "\^a")
(bind-to-key "backward-char"	"\^b")
(bind-to-key "exit-recursive-edit"	"\^c")
(bind-to-key "delete-char"	"\^d")
(bind-to-key "end-of-line"	"\^e")
(bind-to-key "forward-char"	"\^f")
(bind-to-key "illegal-operation" "\^g")


; 
; ^H Keymap
; 
(set-help-key "\^h")
(defun (not-defined
    (error-message "Key not defined")))

(define-keymap "help-command" "not-defined")
(bind-to-key "help-command"	"\^h")
(use-local-map "help-command"
    (local-bind-to-key "describe-variable"	"d")
    (local-bind-to-key "where-is"		"w")
    (local-bind-to-key "help-with-tutorial"	"t")
    (local-bind-to-key "describe-syntax"	"s")
    (local-bind-to-key "view-emacs-news"	"n")
    (local-bind-to-key "view-emacs-news"	"\^n")
    (local-bind-to-key "describe-mode"		"m")
    (local-bind-to-key "view-lossage"		"l")
    (local-bind-to-key "info"			"i")
    (local-bind-to-key "describe-function"	"f")
    (local-bind-to-key "describe-function"	"d")
    (local-bind-to-key "describe-key"		"k")
    (local-bind-to-key "describe-key-briefly"	"c")
    (local-bind-to-key "describe-bindings"	"b")
    (local-bind-to-key "command-apropos"	"a")
    (local-bind-to-key "describe-distribution" "\^d")
    (local-bind-to-key "describe-copying"	"\^c")
    (local-bind-to-key "help-for-help"	"?")
    (local-bind-to-key "help-for-help"	"\^h")
)

(bind-to-key "indent-for-tab-command"    "\^i")
(bind-to-key "newline-and-indent"	"\^j")
(bind-to-key "kill-line" "\^k")
(bind-to-key "recenter"  "\^l")
(bind-to-key "newline"   "\^m")
(bind-to-key "next-line" "\^n")
(bind-to-key "open-line" "\^o")
(bind-to-key "previous-line"	"\^p")
(bind-to-key "quoted-insert"	"\^q")
(bind-to-key "isearch-backward"  "\^r")
(bind-to-key "isearch-forward"   "\^s")
(bind-to-key "transpose-chars"   "\^t")
(bind-to-key "universal-argument"	"\^u")
(bind-to-key "scroll-up" "\^v")
(bind-to-key "copy-region-to-killbuffer"	"\^w")


;
; ^X keymap
; 

(define-keymap "Control-x-prefix" "not-defined")
(bind-to-key "Control-x-prefix"  "\^x")
(use-local-map "Control-x-prefix"
    (local-bind-to-key "add-mode-abbrev"	    "\^a")
    (local-bind-to-key "list-buffers"		    "\^b")
    (local-bind-to-key "save-buffers-kill-emacs"    "\^c")
    (local-bind-to-key "list-directory"		    "\^d")  ; Error
    (local-bind-to-key "eval-last-sexp"		    "\^e")  ; Error
    (local-bind-to-key "find-file"		    "\^f")
    (local-bind-to-key "inverse-add-mode-abbrev"    "\^h")  ; Error
    (local-bind-to-key "indent-rigidly"		    "\^i")  ; Error
    (local-bind-to-key "downcase-region"	    "\^l")  ; ?not executing
    (local-bind-to-key "write-modified-files"	    "\^m")
    (local-bind-to-key "set-goal-column"	    "\^n")  ; Error
    (local-bind-to-key "delete-blank-linkes"	    "\^o")  ; Error
    (local-bind-to-key "mark-page"		    "\^p")  ; Error
    (local-bind-to-key "toggle-read-only"	    "\^q")
    (local-bind-to-key "find-file-read-only"	    "\^r")  ; defun error
    (local-bind-to-key "save-buffer"		    "\^s")
    (local-bind-to-key "transpose-lines"	    "\^t")  ; Error
    (local-bind-to-key "upcase-region"		    "\^u")  ; works too well
    (local-bind-to-key "find-alternate-file"	    "\^v")  ; Error
    (local-bind-to-key "write-file"		    "\^w")  ; Error
    (local-bind-to-key "exchange-dot-and-mark"	    "\^x")
    (local-bind-to-key "suspend-emacs"		    "\^z")  ; ok?
    (local-bind-to-key "repeat-complex-command"	    "\e")   ; Error
    (local-bind-to-key "execute-monitor-command"    "!")    ; Error
    (local-bind-to-key "set-selective-display"	    "$")    ; Error
    (local-bind-to-key "start-kbd-macro"	    "(")
    (local-bind-to-key "end-kbd-macro"		    ")")
    (local-bind-to-key "add-global-abbrev"	    "+")    ; Error
    (local-bind-to-key "inverse-add-global-abbrev"  "-")    ; Error
    (local-bind-to-key "set-fill-prefix"	    ".")    ; Error
    (local-bind-to-key "dot-to-register"	    "/")    ; Error
    (local-bind-to-key "delete-window"		    "0")
    (local-bind-to-key "delete-other-windows"	    "1")
    (local-bind-to-key "split-window-vertically"    "2")
;   (local-bind-to-key "ctl-x-4-prefix"		    "4")    ; Error Error
    (local-bind-to-key "find-file-other-window"	    "4\^f") ; "
    (local-bind-to-key "find-tag-other-window"	    "4.")   ; "
    (local-bind-to-key "pop-to-buffer"		    "4b")   ; " - ok!
    (local-bind-to-key "dired-other-window"	    "4d")   ; Error
    (local-bind-to-key "find-file-other-window"	    "4f")   ; "
    (local-bind-to-key "mail-other-window"	    "4m")   ; "
    (local-bind-to-key "split-window-horizontally"  "5")    ; Maybe in 2.20
    (local-bind-to-key "set-comment-column"	    ";")    
    (local-bind-to-key "scroll-left"		    "<")    ; Error
    (local-bind-to-key "what-cursor-position"	    "=")    ; Error
    (local-bind-to-key "scroll-right"		    ">")    ; Error
    (local-bind-to-key "backward-page"		    "[")
    (local-bind-to-key "forward-page"		    "]")
    (local-bind-to-key "enlarge-window"		    "^")
    (local-bind-to-key "next-error"		    "`")    ; Error
    (local-bind-to-key "append-to-buffer"	    "a")    ; Error
    (local-bind-to-key "switch-to-buffer"	    "b")    ; show be its-
    (local-bind-to-key "dired"			    "d")
    (local-bind-to-key "call-last-kbd-macro"	    "e")    ; Error
    (local-bind-to-key "set-fill-column"	    "f")    ; Error
    (local-bind-to-key "insert-register"	    "g")    ; Error
    (local-bind-to-key "mark-whole-buffer"	    "h")
    (local-bind-to-key "insert-file"		    "i")
    (local-bind-to-key "register-to-dot"	    "j")
    (local-bind-to-key "kill-buffer"		    "k")    ; Error
    (local-bind-to-key "count-lines-page"	    "l")    ; Error?
    (local-bind-to-key "mail"			    "m")
    (local-bind-to-key "narrow-to-region"	    "n")    ; Error
    (local-bind-to-key "other-window"		    "o")
    (local-bind-to-key "narrow-to-page"		    "p")
    (local-bind-to-key "kbd-macro-query"	    "q")
    ; For rectangles, see $mac/rectangle.ml
    (local-bind-to-key "copy-rectangle-to-register" "r")
    (local-bind-to-key "save-some-buffers"	    "s")
    (local-bind-to-key "advertised-undo"	    "u")    ; Error
    (local-bind-to-key "widen"			    "w")    ; Error
    (local-bind-to-key "copy-to-register"	    "x")
    (local-bind-to-key "enlarge-window"		    "z")
    (local-bind-to-key "shrink-window-horizontally"  "{")   ; Error
    (local-bind-to-key "enlarge-window-horizontally" "}")   ; Error
    (local-bind-to-key "backward-kill-sentence"    "\^h")   ; Error
)

(bind-to-key "yank"	"\^y")
(bind-to-key "suspend-emacs"	"\^z")


;
; \E Keymap
; 
(define-keymap "esc-prefix" "not-defined")
(bind-to-key "esc-prefix"	    "\e")
(use-local-map "esc-prefix"
    (local-bind-to-key "mark-sexp"			"\^@")	; Error
    (local-bind-to-key "beginning-of-defun"		"\^a")	; Error
    (local-bind-to-key "backward-sexp"			"\^b")	; Error
    (local-bind-to-key "exit-recursive-edit"		"\^c")	; Error
    (local-bind-to-key "down-list"			"\^d")	; ??
    (local-bind-to-key "end-of-defun"			"\^e")	; Error
    (local-bind-to-key "forward-sexp"			"\^f")	; Error
    (local-bind-to-key "mark-defun"			"\^h")	; ok
    (local-bind-to-key "indent-new-comment-line"	"\^j")	; Error
    (local-bind-to-key "kill-sexp"			"\^k")	; Error
    (local-bind-to-key "forward-list"			"\^n")	; Error
    (local-bind-to-key "split-line"			"\^o")	; Error
    (local-bind-to-key "backward-list"			"\^p")	; Error
    (local-bind-to-key "isearch-forward-regexp"		"\^s")	; ok
    (local-bind-to-key "transpose-sexps"		"\^t")	; Error
    (local-bind-to-key "backward-up-list"		"\^u")	; Error
    (local-bind-to-key "scroll-other-window"		"\^v")	; ok
    (local-bind-to-key "append-next-kill"		"\^w")	; Error
    (local-bind-to-key "yank-buffer"			"\^y")	; ok
    (local-bind-to-key "eval-expression"		"\e")	; Error
    (local-bind-to-key "case-region-invert"		"\^^")	; ok
    (local-bind-to-key "indent-region"			"\^\")	; ok
    (local-bind-to-key "just-one-space"			" ")	; ok
    (local-bind-to-key "shell-command"			"!")	; Error
    (local-bind-to-key "spell-word"			"$")	; Error
    (local-bind-to-key "query-replace"			"%")	; Error
    (local-bind-to-key "abbrev-prefix-mark"		"'")	; Error
    (local-bind-to-key "insert-parentheses"		"(")	; ok
    (local-bind-to-key "move-past-close-and-reindent"	")")	; ok
    (local-bind-to-key "tags-loop-continue"		",")	; Error
    (local-bind-to-key "negative-argument"		"-")	; Error
    (local-bind-to-key "find-tag"			".")	; Error
    (local-bind-to-key "indent-for-comment"		";")	; Error
    (local-bind-to-key "beginning-of-buffer"		"<")	; ok
    (local-bind-to-key "count-lines-region"		"=")	; ok
    (local-bind-to-key "end-of-buffer"			">")	; ok
    (local-bind-to-key "mark-word"			"@")	; ok
    (local-bind-to-key "backward-paragraph"		"[")	; ok
    (local-bind-to-key "delete-horizontal-space"	"\\")	; ok
    (local-bind-to-key "forward-paragraph"		"]")	; ok
    (local-bind-to-key "apropos"			"?")	; ok
    (local-bind-to-key "delete-indentation"		"^")	; ??
    (local-bind-to-key "backward-sentence"		"a")	; ok
    (local-bind-to-key "backward-word"			"b")	; ok
    (local-bind-to-key "kill-word"			"d")	; ok
    (local-bind-to-key "forward-sentence"		"e")	; ok
    (local-bind-to-key "forward-word"			"f")	; ok
    (local-bind-to-key "fill-region"			"g")	; ok
    (local-bind-to-key "mark-paragraph"			"h")	; ok
    (local-bind-to-key "indent-new-comment-line"	"j")	; ok
    (local-bind-to-key "kill-sentence"			"k")	; ok
    (local-bind-to-key "downcase-word"			"l")	; ok
    (local-bind-to-key "fill-paragraph"			"q")	; ok
    (local-bind-to-key "move-to-window-line"		"r")	; Error
    (local-bind-to-key "transpose-words"		"t")	; ok
    (local-bind-to-key "upcase-word"			"u")	; ok
    (local-bind-to-key "scroll-down"			"v")	; ok
    (local-bind-to-key "copy-region-as-kill"		"w")	; ok
    (local-bind-to-key "execute-extended-command"	"x")	; ok
    (local-bind-to-key "yank-pop"			"y")	; ok
    (local-bind-to-key "zap-to-char"			"z")	; Error
    (local-bind-to-key "shell-command-on-region"	"|")	; Error
    (local-bind-to-key "not-modified"			"~")	; ok
    (local-bind-to-key "backward-kill-word"		"\^?")	; ok?
    (local-bind-to-key "return-to-monitor"		"\^_")	; Error
)

(novalue)
