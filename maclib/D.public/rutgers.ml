; Rutgers customizations
;
(synonym-function "elec-c-mode" "electric-c-mode")
(synonym-function "elec-lisp-mode" "electric-lisp-mode")
(synonym-function "elec-mlisp-mode" "electric-mlisp-mode")

(load "killring.ml")
(load "capword.ml")	; case-changing commands that move dot
(load "window.ml")	; window functions that don't gratuitously
			; move existing text around

(autoload "its-switch-to-buffer"	 "find-file.ml")
(autoload "incremental-search"		 "incr-search.ml")
(autoload "reverse-incremental-search"	 "incr-search.ml")
(autoload "goto-tag"			 "tags")
(autoload "tag-file"			 "tags")
(autoload "spell"			 "spell.ml")
; note these next ones are unsupported
(autoload "scribe-mode"			 "scribe.ml")
(autoload "post"			 "post.ml")
(autoload "bb"				 "bboard.ml")
(autoload "checkbboards"		 "bboard.ml")

(global-rebind "its-switch-to-buffer" "switch-to-buffer"    "\^X\^B")
(global-rebind "incremental-search" "search-forward"	    "\^S")
(global-rebind "reverse-incremental-search" "search-reverse" "\^R")
(bind-to-key "pause-emacs"		"\^X\^C")
(bind-to-key "write-file-exit"		 "\e\^C")
(bind-to-key "execute-mlisp-string"	 "\e\e\e")
(bind-to-key "backward-character"	 "\^H")
(bind-to-key "backward-word"		 "\eh")
(bind-to-key "delete-previous-word"	 "\e\^?")
(bind-to-key "case-region-lower"	 "\^X\^L")
(bind-to-key "case-region-upper"	 "\^X\^U")
(bind-to-key "delete-buffer"		 "\^Xk")
(bind-to-key "next-window"		 "\^Xo")
(bind-to-key "query-replace-string"	 "\e%")
(bind-to-key "justify-paragraph"	 "\eq")	    ; justify-, or fill-?

(setq pop-up-windows	    0)
(setq quick-redisplay	    1)
(setq default-mode-line-format " %[Buffer: %b%*  File: %f  %M (%m)  %p%]")
(setq backup-before-writing 1)
(setq backup-by-copying-when-linked 1)

(auto-execute "elec-c-mode"	    "*.c")
(auto-execute "elec-c-mode"	    "*.h")
(auto-execute "text-mode"	    "/tmp/*")
(auto-execute "scribe-mode"	    "*.mss")
(auto-execute "elec-mlisp-mode"	    "*.ml")
(auto-execute "elec-lisp-mode"	    "*.l")
(auto-execute "elec-mlisp-mode"	    "*.emacs_pro")

;(bind-to-key "undo" "\^_")		; This conflicts with the help charcter...
; The following are not necessary.
;(bind-to-key "visit-file" "\^X\^F")	; find-file bound to ^X-^F by default.
;(bind-to-key "info" "\^Xi")		; default binding
;(bind-to-key "move-to-comment-column" "\e;")	; goto-or-create-comment
;(bind-to-key "case-word-capitalize" "\ec")	; default binding
;(bind-to-key "delete-next-character" "\^D")	; killring doesn't usurp this
;(bind-to-key "delete-previous-character" "\^?") ; ... or this
;(bind-to-key "undo" "\^X\^U")	;default binding
;(bind-to-key "incremental-search" "\^S")
;(bind-to-key "reverse-incremental-search" "\^R")

