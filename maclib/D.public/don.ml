;
; set options
;
(setq use-meta-bit 1)
(setq echo-keystrokes 1)
;(setq display-checkpoint-message 0)
(setq help-on-command-completion-error 0)
(setq unlink-checkpoint-files 1)
;(setq visible-bell 1)
(setq scroll-step 4)
(setq-default ctlchar-with-^ 1)
(setq silently-kill-processes 1)
(setq-default track-eol-on-^N-^P 0)
(setq mark-insertions 1)
;(setq replace-case 1) ; breaks info!
(setq ask-about-buffer-names 0)
(setq process-buffer-size 100000)
;(setq use-csh-option-f 1)
(setq split-height-threshhold 6)
(setq files-should-end-with-newline 0)
(setq confirm-exit 7)
(setq use-memory-file 0)
(setq backup-by-copying-when-linked 1)

; frame options
(if (! (single-frame-terminal))
  (set-default-frame-class "EmacsTabWindow")
  (setq-default pop-up-frame-height 300)
  (setq-default pop-up-frame-x 0)
  (setq-default pop-up-frame-y 600)
  (setq-default pop-up-frame-dx 0)
  (setq-default pop-up-frame-dy -30)
  ;(setq-default pop-up-frame-dy -300)
  (setq-default mouse-track-frame 1)
  (setq-default mouse-track-window 0) ; takes me out of the minibuffer!!!
  (setq-default auto-frame-to-top 1)
  (setq-default update-frames-on-timeout 1)
  (setq-default select-flashes 1)
)

(defun (set-tab-number &stn
  (setq &stn (arg 1 ": set-tab-number "))
  (execute-ps-string (concat " " &stn " /SetTabNumber curDsp send\n"))))

;
; set buffer-dependent variables
;
(setq-default nrings 10)
(setq-default display-line-numbers 0)
(setq-default wrap-long-lines 1)
(setq-default case-fold-search 1)
(setq-default right-margin 80)
;
; set up ^C prefix
;
(define-keymap "^C-prefix")
(bind-to-key "^C-prefix" "\^C")
; 
; load personal packages
;
;(load "newtime.ml")		; time and load (and new-mail)
;(load "load/supertext.ml")	; various text routines
(load "capword.ml")		; winning case stuff
(load "killring.ml")		; kill ring stuff
(load "marks.ml")		; named marks package
(load "shift.ml")		; shift buffer sideways
(load "isearch.ml")		; incremental search
(load "clock.ml")		; time and load (and new-mail)
;(load "zoom.ml")		; zoom window
;
; auto-loadable functions
;
(if (error-occurred (full-emacs-version))
    (progn	    ; Emacs is non-unipress
	(autoload "new-apropos" "apropos.ml")		; apropos with paging
	(autoload "edit-buffer-list" "buffer.ml")		; edit buffer list
	(autoload "case-flip-character" "butcher.ml")	; invert char (^~)
	(autoload "lisp" "process.ml")			; run Franz window
	(autoload "dired" "dired.ml") 			; directory editor
	(autoload "spell" "spell.ml")			; spelling checker
	(autoload "manual-entry" "man.ml")		; run manuals
	(autoload "add-change-log-entry" "add-log.ml")	; maintain change-logs
	(autoload "cd" "dirs.ml")		    ; shell directory commands
	(autoload "pwd" "dirs.ml")		    ; shell directory commands
	(autoload "elec-c-mode" "elec-c.ml")	; C-mode
;	(autoload "incremental-search" "incr-search")
;	(autoload "reverse-incremental-search" "incr-search")
	(autoload "new-compile-it" "newcompile.ml")
	(autoload "undo" "undo.ml")			    ; undo commands
	(autoload "write-region-to-file" "writeregion.ml")
	(autoload "line-to-bottom-of-window" "bottom.ml")
;	(unexpected-process-filter "default-output-filterer")
;	(bind-to-key "nline-indent" "\^J")		; better indenting
;	(bind-to-key "newline-backup-indent" "\^O")	; adds indentation
;	(bind-to-key "new-apropos" "\e?")
	(bind-to-key "unmodify-buffer" "\e~")		; sets buf-is-mod 0
	(bind-to-key "upper-case-word" "\eu")
	(bind-to-key "lower-case-word" "\el")
	(bind-to-key "capitalize-word" "\ec")
	(bind-to-key "justify-paragraph" "\ej")
	(bind-to-key "join" "\^Xj")
	(bind-to-key "undo" "\^X\^U")		; undo changes
	(bind-to-key "ESC-prefix" "\^X\e")		; for minibuf COMMANDS
	(bind-to-key "ESC-prefix" "\^X\^Y")		; for minibuf COMMANDS
	(bind-to-key "compile-it" "\^X\^E")		; replace old one
	(setq mode-line-format
		(setq-default mode-line-format
		    "%[%b%*%] : %f : %<b%M%>(%m) : %p"))
	(load "transp.ml")		; transpose word & line
	(load "save.ml")		; copy and yank package (^Xc , ^Xy)
	(clock)
    )
    (progn	    ; Emacs is unipress
	(setq mode-line-format
		(setq-default mode-line-format
		    "%[%b%*%] : %f%<s :%> %<b%M%>(%m) : %p"))
	(autoload "srccom" "srccom.ml")		    ; compare windows
	(autoload "diff" "diff.ml")		    ; 'diff' current buf & file
	(autoload "pushd" "dirs.ml")		    ; shell directory commands
	(autoload "popd" "dirs.ml")		    ; shell directory commands
	(autoload "dirs" "dirs.ml")		    ; shell directory commands
	
	(load "capword.ml")
	(for-each-minibuffer-keymap 
	    (local-bind-to-key "ESC-prefix" "\^X\e" "\^X\^Y")
	)
	(if (! preparing-to-dump)
		(clock))
    )
)

(error-occurred
    (extend-database-search-list "describe"
        (concat database-directory "postscript")))

(error-occurred
    (extend-database-search-list "describe"
        (concat database-directory "bsd")))

(error-occurred
    (extend-database-search-list "describe"
        (concat database-directory "postscript")))

(autoload "mlisp-mode" "hvmlisp.ml")		; high-voltage lisp modes
(autoload "hv-mlisp-mode" "hvmlisp.ml")		; high-voltage lisp modes
(autoload "hv-lisp-mode" "hvmlisp.ml")		; high-voltage lisp modes
(autoload "picture-mode" "picture.ml")		; overwrite and rectangles
(autoload "edit-picture" "picture.ml")		; overwrite and rectangles
(autoload "toggle-pairs" "toggle.ml")		; toggle between two windows
(autoload "rnews" "rnews.ml")			; read news
(autoload "goto-tag" "tags.ml")			; tags for finding fns quickly
(autoload "visit-function" "tags.ml")		; tags for finding fns quickly
(autoload "forth-mode" "forth.ml")		; forth mode

;
; Other Initializations
;

(auto-execute "text-mode" "*.nr")		; turn on text mode for nroff
(auto-execute "text-mode" "*.1l")		; turn on text mode for manuals
(auto-execute "text-mode" "*.doc")		; text mode on documentation
(auto-execute "lisp-mode" "*.l")		; lisp mode for lisp functions
(auto-execute "lisp-mode" "*.lisprc")		; lisp mode for lisp functions
(auto-execute "elec-mlisp-mode" "*.ml")		; mlisp mode for emacs programs
(auto-execute "elec-c-mode" "*.c")		; C-mode for C programs
(auto-execute "elec-c-mode" "*.h")		; C-mode for C programs
(auto-execute "elec-mlisp-mode" "*.emacs_pro")	; mlisp mode
(auto-execute "text-mode" "/tmp/Re*")		; text mode for mail
(auto-execute "forth-mode" "*.f")		; Forth mode
(auto-execute "postscript-mode" "*.ps")		; PostScript mode
(auto-execute "postscript-mode" "*.cps")	; PostScript mode
(auto-execute "postscript-mode" "*.tn0")	; PostScript mode
(auto-execute "postscript-mode" "*.pn0")	; PostScript mode
;
; re-bind keys appropriately
;
; single character commands
;(bind-to-key "reverse-incremental-search" "\^R"); replace reg REV-SEARCH
;(bind-to-key "incremental-search" "\^S")	; replace regular search
(bind-to-key "isearch-backward" "\^R"); replace reg REV-SEARCH
(bind-to-key "isearch-forward" "\^S")	; replace regular search
(bind-to-key "case-flip-character" "\^^")	; CTRL-SHIFT ~ flips char
; escape keymap
;(bind-to-key "get-file-name" "\e\^F")		; get and insert file name
(bind-to-key "newline-and-backup" "\e\^O")	; old ^O binding
(bind-to-key "search-reverse" "\e\^R")		; save reg rev-search
(bind-to-key "search-forward" "\e\^S")		; save regular SEARCH
(bind-to-key "line-to-bottom-of-window" "\e@")	; line to bottom of window
(bind-to-key "showmatch" "\e%")			; show matching parenthesis
; ^X keymap
(bind-to-key "write-region-to-file" "\^Xw")	; write the region out
(bind-to-key "current-line-number" "\^X=")	; line numbering
(bind-to-key "goto-line" "\^Xg")
(bind-to-key "delete-line" "\^X\^A")		; save old delete-line binding
(bind-to-key "edit-buffer-list" "\^X\^B")		; edit list of buffers
(bind-to-key "list-processes" "\^X\^P")
(bind-to-key "clone-frame" "\^X\o")
; ^C keymap
(bind-to-key "goto-tag" "\^Cg")			; find function
(bind-to-key "visit-function" "\^Cv")		; visit tagged fn w/ rec-edit
(bind-to-key "exit-emacs" "\^C\^C")		; ^C^C exits
(bind-to-key "pause-emacs" "\^C\^Z")		; ^C^Z pauses
(bind-to-key "delete-current-buffer" "\^C\^D")	; delete the current buffer
(bind-to-key "reformat" "\^C\^F")		; reformat 1 mlisp line
(bind-to-key "describe-key" "\^C\^K")		; describe a key
(bind-to-key "pop-to-buffer" "\^C\^P")		; pop into a buffer
(bind-to-key "save-and-delete" "\^C\^S")	; save cur buff and delete
(bind-to-key "toggle-pairs" "\^C\^T")		; toggle between two windows
;
; variable initializations for process and mail packages
;
(setq track-eol-on-^N-^P 0)
(setq-default shell-prompt (concat "\(# \)\|\(% \)\|\(ok \)"))
(setq-default interactive-shell-prompt shell-prompt)
(setq-default interactive-shell-name "/bin/csh")
(setq-default non-interactive-shell-name "/bin/csh")

(move-to-head-of-search-list "info" "~mg/info")

(quietly-read-abbrev-file "~/.abbrevs")

(switch-to-frame 0
   (set-frame-client-size  80 12)
;   (set-window-layout "12 0 1\n\
;11 80 0 0  1 1 1	|main\n\
;1 80 8 0  1 0 1	|  Minibuf0\n\
;")

   (set-frame-location     580 730)
   (set-icon-location	    1086 818)
   (frame-grab-input-focus)
;   (mouse-to-frame) ; undefined
)

(error-occurred
    (save-excursion (delete-buffer "main") (temp-use-buffer "main"))
)
(novalue)
