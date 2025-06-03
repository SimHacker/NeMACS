; Globalpro.ml	    site specific global Emacs profile
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;DESCRIPTION
;
; This file is executed by every Emacs before any other startup file is
; executed (unless all startup files are disabled by the -f command line
; switch).  Things you are likely to want to change are near the beginning
; of this file.
;
; Note that this file does not do any defuns.  Do not add any.  This allows
; the storage it takes up to be reclaimed once it has been executed at session
; startup.  This file consists mostly of auto-loads, setqs, setq-defaults,
; and bind-to-keys.
;
;SEE ALSO
;   common.ml		MLisp-defined functions that are part of Emacs
;   samplepro.ml	an example .emacs_pro
;--------------------------------------------------------------------------

(setq stack-trace-on-error 1)		    ; track down those nasty bugs!!!

(setq-default &startup-no-message 1)	    ; set this nonzero to inhibit
					    ; startup message
;(auto-load "score.ml" "session-exit-hook")  ; comment this line to disable
					    ; statistics-upon-exit entirely
(setq-default stats-on-exit 1)		    ; set this zero to disable
					    ; statistics display
(setq-default score-on-exit 1)		    ; set this zero to remove score
					    ; from statistics display 

(setq-default checkpoint-permissions	0664)

(setq status-message-mask		3)  ; 1 file reading + 2 lib loading 

(setq-default	transpose-direction		1)  ; for transp.ml
(setq-default	transpose-follow		0)
(setq-default	transpose-drag-at-bol/eol	1)

; set variables from environment, if necessary.  emacs-library-directory must
; end with a '/', but it doesn't hurt to have two '/'s in database-directory.
; 
(if (! (error-occurred (getenv "ELIBDIR")))
    (setq database-directory (concat
	(setq emacs-library-directory (getenv "ELIBDIR"))
	"/databases/"))
)

(setq-default ps-library-directory (concat emacs-library-directory "ps/"))

;--------------------------------------------------------------------------
; You probably don't have to change anything below this unless you want to.
;--------------------------------------------------------------------------

;(setq backup-name-template		    "%f.BKP")	;defaults to .BAK
;(setq checkpoint-name-template		    "%f.TRD")	;defaults to .CKP


(setq-default &score-file-name		"/usr/tmp/Emacs.Scores")

(setq-default &eot-process-works	1)  ; 1 if eot-process function
					    ; works properly on your system

(setq-default expert-user		0)  ; users can set this themselves
					    ; if they think they are

(setq-default description-search-list "describe")
					    ; default search list for word
					    ; descriptions in buffers whose
					    ; major mode did not specify it

; confirm-exit controls how readily exit-emacs will exit the session.
; Add the numbers together to get combinations.
;	1	ask about each modified file individually
;	2	confirm if unsaved changes
;	4	confirm before thinking about exiting the session
(setq-default confirm-exit		    7)

(setq-default don't-lock-databases	    1)
(setq-default paren-flash-interval	    5)	; 1/10 secs. to flash match
(setq-default auto-align-close-paren	    1)
;(setq-default auto-write-abbrev-file	    "~/abbrevs")
(setq-default close-paren-deletes-space	    0)
(setq-default align-close-paren-with-open   1)
(setq-default &auto-right-paren		    0)
(setq-default offer-default-shell-command   1)
(setq-default last-shell-command	    "cal")
(setq-default error-message-format	    "%f:%l:")
(setq-default delete-spaces-inside-tabs	    1)
(setq-default displayed-tab-size	    8)
(setq-default fixed-tab-width		    (- displayed-tab-size))
(setq-default tab-stops			    "")
(setq-default avoid-trailing-blanks	    1)
(setq-default track-indent		    1)
(setq-default right-margin		    78)	;(- (window-width) 1))
(setq-default &prefix-column		    0)
(setq-default &use-prefix-string	    0)
(setq-default prefix-string-re		    "")
(setq-default comment-begin		    "; ")
(setq-default comment-end		    "\n")
(setq-default auto-context		    2)
(setq-default process-history-limit	    50)
(setq-default process-tty-editing-chars	    1)
(setq-default use-default-menu-style	    0)
(setq-default backup-by-copying-when-linked 1)
(setq-default compare-white-space	    " \t\n\^l\^m")

; frame management options -- see frame.ml
; 
(setq-default pop-up-frames		    (! (single-frame-terminal)))
(setq-default mouse-track-frame		    pop-up-frames)
(setq-default focus-track-frame		    pop-up-frames)
(setq-default auto-frame-to-top		    pop-up-frames)
(setq-default update-frames-on-timeout	    0)
(setq-default set-frame-label-on-timeout    1)

(setq-default last-compile-it-command	    "")
(setq-default default-compile-it-command    "make -k")
(setq-default compile-it-buffer		    "compilation")
(setq-default compile-message-format	    "^\"*%f\"*[,:].* %l:")

; transient editor and browser (typeout) options
; 
(setq-default typeout-max-size (/ (window-height) 2))
					    ; default size of typeout windows
(setq-default typeout-end-prompt "..End..")
(setq-default typeout-more-prompt "--More--")

(setq-default fancy-typeout-windows	expert-user)
(setq-default transient-edit-recursive	0)
(setq-default transient-pop-up-frame	1)
(setq-default typeout-pop-up-frame	0)

; the print facility (view.ml)
; 
(setq-default print-postscript-command	"lpr -Pps")
(setq-default print-postscript-header-file (concat
	ps-library-directory		"laserhdr.ps"
))

(setq-default print-number-of-copies	1)
(setq-default print-text-command	"lpr")
;(setq-default print-text-command	"enscript -")
(setq-default print-text-header-file	"")

; the talk facility -- see eipctalk.ml
; 
(setq-default talk-answer-automatically	    1)
(setq-default talk-split-windows	    0)
(setq-default talk-defer-display	    1)
(setq-default talk-log-conversations	    1)
(setq-default talk-log-directory	    "~/Talk/")

;======================================================================
; Package loading and keybindings
;======================================================================

; Here we install MLisp functions that are considered to be part of Emacs.

(auto-load "compat.ml"			"replace-obsolete-names")

;======================================================================
; session related functions
;----------------------------------------------------------------------

; These are responsible for managing all the active subsystems, such as
; editors and applications, that make up the session.  It provides
; facilities useful for all subsystems, such as buffer, process, and file
; management; window management and buffer presentation; various input
; subsystems, including the keyboard command dispatcher; the extension
; language.  The session also takes care of things that affect all
; subsystems, such as environment variables and the current directory.

; session environment functions
; 
(auto-load "pwd.ml"
    "cd"
    "pwd"
    "pushd"
    "popd"
    "swapd"
)

(auto-load "editvar.ml"
    "edit-variable"
    "edit-environment-variable"
    "list-options"
    "edit-options"
    "#option-list-editor"
)

; extension language functions
; 
(auto-load "generate.ml"
    "gen-on"
    "gen-off"
)

(auto-load "expand.ml"
    "expand-mlisp-word"
    "expand-mlisp-variable"
)

; optional facilities
; 
(auto-load "auto-arg.ml"
    "auto-arg"
    "no-auto-arg"
)
(auto-load "clock.ml"				"clock")
(auto-load "score.ml"				"score")

;======================================================================
; Window management and input mechanisms
;----------------------------------------------------------------------

; font manipulation
; 
(auto-load "font.ml"
    "set-frame-font-name"
    "get-frame-font-name"
    "list-open-fonts"
    "display-font"
    "display-icons"
)

; frame management
; 
(auto-load "frame.ml"
    "save-session"
    "restore-session"
    "edit-frame-list"
    "list-frames"
    "use-pop-up-frame"
    "create-pop-up-frame"
    "set-buffer-frame"
    "use-frame"
    "save-frame-layout"
    "clone-frame"
    "label-frame"
    "set-buffer-icon-image"
    "frame-control-bar"
    "fit-frame-to-region"
    "save-frame-layout"
    "restore-frame-layout"
    "edit-frame-layout"
    "for-each-frame"
    "for-all-other-frames"
    "update-current-frame"
    "update-frame"
    "update-other-frames"
    "update-buffer-frame"
    "update-all-frames"
    "close-other-frames"
    "close-all-frames"
    "delete-current-frame"
    "delete-other-frames"
    "set-window-layout"
    "get-window-layout"
    "push-window-layout"
    "pop-window-layout"
)


; generic window management operations (for all windows)
; 
(auto-load "window.ml"
    "delete-window-nicely"
    "delete-other-windows-nicely"
    "split-window-nicely"
    "split-to-buffer"
    "set-window-height"
    "transpose-windows"
    "or-window-flags"
    "xor-window-flags"
    "and-window-flags"
    "toggle-mode-line"
    "move-mode-line-up"
    "windows-on-all-buffers"
)

; buffer presentation style
; 
; typeout window and other transient window support functions
; These implement specific styles of window interaction.
; A buffer's active subsystem determines how the buffer will be presented
; in its window, including whether it will be presented dynamically or
; statically.
;
(auto-load "typeout.ml"
    "do-recursive-edit"
    "abort-recursive-edit"
    "exit-recursive-edit"
    "describe-editor-subsystem"
    "first-line-of"
    "edit-in-transient-window"
    "#start-editor-window"
    "#insert-or-typeout"
    "default-editor-exit"
    "default-editor-abort"
    "use-typeout-window"
    "use-transient-window"
    "overlay-top-window"
    "typeout-text"
    "zoom-current-window"
    "edit-typeout-window-options"
)

(auto-load "shift.ml"
    "scroll-right"
    "scroll-left"
    "dot-to-left-margin"
    "dot-to-right-margin"
    "scroll-text-up"
    "scroll-text-down"
)

; keyboard command dispatcher
; 
(auto-load "kbdmac.ml"
    "edit-keyboard-macro"
    "define-region-as-macro"
    "list-keystroke-history"
    "edit-keystroke-history"
    "#keystroke-editor"
    "name-keyboard-macro"
    "local-name-keyboard-macro"
)

; the point facility	(generalized pointing device, e.g. mouse)
; these are invoked by subsystems that are clients of the point facility
; 
(auto-load "point.ml"
    "#do-point-keybindings"
    "set-point-select-hook"
    "set-point-delete-hook"
    "set-point-help-hook"
    "set-point-menu-hook"

; the point-action dispatchers.  These are invoked by a device's own
; dispatchers, which first move dot to the location indicated by the device.
; 
    "point-select"
    "point-delete"
    "point-help"
    "point-Menu"
    "list-point-actions"
)

; the mouse, a specific pointing device
; 
(auto-load "mouse.ml"				"edit-mouse-options")


;======================================================================
; Buffer, file, and process operations
;----------------------------------------------------------------------

; A buffer may be classified as a scratch buffer or a subsystem buffer.
; Subsystem buffers may be made visible in a window.  Commands typed into a
; subsystem buffer's window will be interpreted by its subsystem, which may
; in turn change the buffer's contents.
; 
; Scratch buffers are never intended to be seen by the user -- they are
; normally not made visible in a window.  Scratch buffers do not have an
; associated subsystem to interpret commands, so there is no way to change
; one directly without first associating an editor subsystem with it.
; 
; Making a buffer visible in a window automatically associates the default
; editor subsystem with it, which will interpret commands typed into the
; window.
; 
; buffers may be further classified as file-less buffers and buffers that have
; an associated file.


; buffer management operations
; 
(auto-load "buffer.ml"
    "#push-recent-buffer"
    "#delete-recent-buffer-name"
    "switch-to-recent-buffer"
    "next-recent-buffer"
    "previous-recent-buffer"
    "list-all-buffers"
    "info-list-buffers"
    "list-modified-buffers"
    "list-all-files"
    "list-modified-files"
    "describe-current-buffer"
    "rename-current-buffer"
    "edit-current-buffer-name"
    "buffer-is-scratch"
    "#scratch-buffer-name"
    "for-each-line-in-buffer"
    "edit-buffer-list"
    "edit-file-list"
    "save-file-info"

; file operations
; 
    "rename-current-file"
    "edit-current-file-name"
    "list-modified-files"
    "write-some-modified-files"
    "switch-to-file"
    "buffer-file-name"
    "describe-current-file"
    "revert-file"
    "confirm-delete-file"
    "delete-current-buffer"
    "delete-current-file"
    "rename-current-file"
    "use-file"
)

(auto-load "find-file.ml"
    "find-file"
    "expand-inline-file-name"
)

(auto-load "writeregion.ml"
    "append-region-to-file"
    "copy-region-to-file"
)


; views
; 
(auto-load "view.ml"
    "draw-current-buffer"
    "print-current-buffer"
    "print-buffer"
    "print-region"
    "edit-printer-options"
    "#enter-view"
    "postscript-view"
)

(auto-load "rtext.ml"				"rtext-view")
(auto-load "graph.ml"				"graph-view")
(auto-load "paint.ml"				"paint-view")
(auto-load "panel.ml"				"panel-view")
(auto-load "c2ps.ml"				"c2ps-view")

; processes
; 
(auto-load "compile.ml"
    "compile-it"
    "pop-to-compilation-buffer"
)

(auto-load "execute.ml"
    "execute-shell-command"
    "next-command-error"
    "kill-command-execution"
    "set-error-message-format"
)

(auto-load "channel.ml"
    "#channel-list-editor"
    "edit-channels"
    "list-channels"
    "list-processes"
    "edit-processes"
)

(auto-load "process.ml"
    "start-interactive-process"
    "start-interactive-program"
    "start-interactive-shell"
    "listener-mode"
    "edit-process-options"
)

; remote execution
; 
(auto-load "term.ml"
    "rsh"
    "tip"
    "ansi-shell"
)

;======================================================================
; Editor subsystem facilities
;----------------------------------------------------------------------

; An editor subsystem is primarily intended to allow a user to examine and
; change the contents of the buffer.  Text editor subsystems view the
; buffer as text.  Contrast with application subsystems (dired, mail, etc)
; which are primarily intended for tasks other than changing the contents
; of the buffer, although that may also happen as a side effect.
; 

(auto-load "undo.ml"				"undo")

;----------------------------------------------------------------------
; Editor major mode facilities
;----------------------------------------------------------------------
; In general, these may behave differently according to the type of text
; the buffer contains.
; 

; major mode entry functions.  Each puts the current buffer in that mode.
; 
(auto-load "text-mode.ml"			"text-mode")
(auto-load "text-mode.ml"			"fill-with-exdent")
(auto-load "elec-c.ml"				"elec-c-mode")
(auto-load "elec-lisp.ml"
    "elec-lisp-mode"
    "elec-mlisp-mode"
)
(auto-load "elec-lisp.ml"			"eval-mlisp")
(auto-load "troff-mode.ml"
    "troff-mode"
    "nroff-mode"
)
(auto-load "postscript.ml"			"postscript-mode")
(auto-load "pascal.ml"				"pascal-mode")
(auto-load "termcap.ml"
    "termcap-mode"
    "printcap-mode"
)
(auto-load "makefile.ml"			"makefile-mode")

; editing by textual units

; note that the binding ESC-[ may get replaced by a terminal special-key
; binding because special keys on many terminals send this string
; 
(auto-load "paragraphs.ml"
    "backward-paragraph"
    "forward-paragraph"
    "mark-paragraph"
)

(auto-load "sentences.ml"
    "backward-sentence"
    "forward-sentence"
    "kill-to-end-of-sentence"
    "kill-to-beginning-of-sentence"
)

(auto-load "transp.ml"				"transpose-word")

; filling and justifying, prefix string support
; 
(auto-load "indent.ml"
    "justify-paragraph"
    "fill-paragraph"
    "goto-current-indent"
    "join-lines"
    "indent-line"
    "add-prefix-to-region"
    "strip-prefix-from-region"
    "#newline-and-indent"
    "#set-prefix-column-from-current-line"
)

; tabstops and margins
; 
(auto-load "ruler.ml"
    "edit-ruler"
    "edit-tab-stops"
)

(auto-load "tabstops.ml"
    "slide-to-tab-stop"
    "move-to-tab-stop"
    "extend-to-tab-stop"
    "tab-to-fixed-stop"
    "tab-to-tab-stop"
    "tab"
    "insert-tab"
    "align-right"
    "align-center"
    "align-left"
)

; comment facility
; 
(auto-load "comments.ml"
    "set-comment-column"
    "set-comment-delimiters"
    "set-comment-style"
    "goto-or-create-comment"
    "previous-comment-line"
    "next-comment-line"
    "kill-comment-line"
    "shift-comment-right"
    "shift-comment-left"
)

; functions auxiliary to specific major modes but useful elsewhere
; 
(auto-load "postscript.ml"			"quote-postscript-string")

; used internally by major mode entry functions
; 
(auto-load "indent.ml"
    "set-begin-fill-hook"
    "set-indent-hook"
    "set-prefix-string"
    "#newline-and-indent"
    "#insert-prefix-string"
)

(auto-load "paragraphs.ml"
    "set-paragraph-delimiters"
    "set-paragraph-style"
)

;----------------------------------------------------------------------
; generic comment facility
;----------------------------------------------------------------------

; Any major mode that has comments that can span more than one line and which
; may contain one or more paragraphs can use the generic comment facility
; defined in comments.ml; elec-c-mode uses this facility.  To use it, a client
; major mode must have two context modes, one for comment context, and one for
; non-comment context (it may actually have several non-comment context modes;
; the remarks here apply to all such modes).
; 
;	- both the comment and code modes must set rebind #fill-for-context as 
;	  the fill-paragraph action in the buffer
; 
; 	- the comment mode must do
;		(set-indent-hook	"#comment-indent-hook")
;		(set-begin-fill-hook	"#comment-begin-fill-hook")
; 
;	- the code mode must define its own function that will fill the current
; 	  code object (function definition, etc), and set @fill-code-action to
; 	  the name of that function.
;
;	- this has nothing to do with this comment facility, but does apply to
; 	  most clients:  the code action will probably also define its own
; 	  code-indent function, which returns the indentation that the next
; 	  line of code should have, and install it with set-indent-hook.
;
; Major modes whose comments do not span more than one line can use the prefix
; string support already present in text-mode; their comment modes can just
; "mix in" text mode and set &use-prefix-string to 1.  See elec-mlisp-mode for
; an example.
; 
(declare-buffer-specific 
    @auto-fill-mode
    @fill-comment-action
    @fill-code-action
)
(setq-default @fill-comment-action	"#fill-inside-comment")
(setq-default @fill-code-action		"fill-paragraph")
(setq-default preserve-comment-style	1)

(auto-load "comments.ml"
    "#fill-for-context"
    "#fill-inside-comment"
    "#comment-indent-hook"
    "#comment-begin-fill-hook"
)


;======================================================================
; Generic editor facilities
;----------------------------------------------------------------------
; in general, these are things that do not depend on the type of text the
; buffer contains.

; The "body" facility for partitioning the buffer into sections
; 
(declare-buffer-specific
    @mark-body-hook	; names function that moves dot to start, mark to end

    body-regexp		; used by the default mark-body action, #mark-body-re
    body-regexp-match	; set by #mark-re-body to the string that matched
			; the body-regexp.
)

(setq-default @mark-body-hook	    "#mark-re-body")
(setq-default body-regexp	    "^\nFrom ")
(auto-load "body.ml"
    "with-matching-bodies"
    "with-this-body"
    "with-each-body"
    "mark-body"
    "forward-body"
    "backward-body"
    "delete-body"
    "move-body"
    "copy-body"
    "append-body"
    "narrow-bounds-body"
    "delete-matching-bodies"
    "move-matching-bodies"
    "copy-matching-bodies"
    "append-matching-bodies"
)

; minor modes
; 
(auto-load "indent.ml"				"auto-fill-mode")
(auto-load "indent.ml"				"#auto-fill-hook")
(auto-load "abbrev.ml"
    "abbrev-word-in-buffer"
    "edit-abbrev-list"			
    "list-abbrevs"
)
(auto-load "rectangle.ml"			"rectangle-mode")

; bells and whistles
; 
(auto-load "paren.ml"				"flash-close-paren")

; editing by line and column
; 
(auto-load "ind-region.ml"			"indent-region")
(auto-load "center-line.ml"			"center-line")

(auto-load "lines.ml"
    "keep-lines"
    "flush-lines"
    "list-lines"
    "#find-matching-lines"
)

(auto-load "count.ml"
    "count-lines-region"
    "count-chars-region"
    "count-lines-buffer"
    "count-chars-buffer"
)

(auto-load "compare.ml"
    "compare-windows"
)

; Search subsystem
; 
(auto-load "isearch.ml" 
    "isearch-forward"
    "isearch-backward"
    "re-isearch-forward"
    "re-isearch-backward"
)
; Note that ESC-^R is already taken, but ESC-^S-^R does re-isearch-backward.

(auto-load "token.ml"
    "grep-function-call"
    "grep-token"
    "find-token"
)

(declare-buffer-specific
    tag-regexp		    ; regexp matching lines to be tagged in this buffer
)
(setq-default tag-regexp	    "")
(auto-load "tags.ml"
    "add-tag"
    "goto-tag"
    "goto-tag-in-buffer"
    "visit-tag"
    "recompute-all-tags"
    "tag-files"
    "tag-file"
    "tag-current-file"
)

(auto-load "boxcomments.ml"
    "box-region"
    "debox-region"
    "edit-boxed-comment"
    "create-boxed-comment"
)

(auto-load "collapse.ml"
    "mouse-set-collapse-column"
    "examine-collapsed-buffer"
)

;======================================================================
; application subsystems
;----------------------------------------------------------------------

(auto-load "dired.ml"
    "dired"
    "dired-mode"
)

(auto-load "grep.ml"
    "grep"
    "egrep"
    "fgrep"
)

(auto-load "token.ml"
    "grep-token"
    "find-token"
)

(auto-load "berkmail.ml"
    "mail"
    "send-mail"
)

(auto-load "spell.ml"				"spell")
(auto-load "man.ml"				"manual-entry")
(auto-load "whist.ml"				"whist")

; the MLisp debugger
;
(auto-load "debug.ml"
    "debug"
    "single-step-handler"
    "full-stack-trace"
)

(set-single-step-hook "single-step-handler")

; help functions
; 
; main help entry points
; 
(auto-load "help.ml"
    "help"
    "menu-help"
    "apropos"
    "describe-key"
    "#help-typeout-hook"
    "describe-keymap"
    "edit-key-bindings"
    "edit-local-key-bindings"
    "#key-binding-editor"
    "tutorial"
    "learn"
    "list-buffer-names"
    "list-key-bindings"
    "list-modified-buffers"
    "list-modified-files"
    "list-local-key-bindings"
    "list-buffer-names"
    "list-database-keys"
    "list-autoloaded-functions"
    "list-automode-actions"
    "list-loaded-libraries"
    "list-keymaps"
    "list-syntax-tables"
)

(auto-load "info.ml"
    "info"
    "info-describe-function"
    "info-describe-variable"
    "info-go-node"
    "mark-node-body"
    "#info-fill-bindings"
    "with-node"
)

(auto-load "desword.ml"
    "get-word-in-buffer"
    "#full-word-description"
    "#brief-word-description"
    "describe-word"
    "edit-word-description"
    "describe-word-in-buffer"
    "set-description-search-list"
    "edit-description-search-list"
    "edit-search-lists"
    "list-search-lists"
    "database-mode"
    "set-description-search-list"
)


(auto-load "describe.ml"
    "#brief-function-description"
    "#brief-variable-description"
    "#emacs-entry-creation-hook"
    "#emacs-entry-edit-hook"
    "#emacs-fetch-entry"
    "#emacs-generate-key"
    "#emacs-put-entry"
    "#full-function-description"
    "#full-variable-description"
    "describe-function"
    "describe-major-mode"
    "describe-variable"
    "edit-function-definition"
    "get-function-comment"
    "how-to-invoke"
    "make-emacs-description-buffer"
)

(auto-load "menucom.ml"
    "compile-menu"
    "compile-menu-tree"
    "make-menu-template"
; the rest of these don't necessarily belong where they are.
    "#set-client-menu"
    "#set-main-menu"
    "#set-menu"
    "#set-mode-menu"
    "goto-menu"
    "goto-menu-key"
    "load-main-menu"
    "load-main-menu-bindings"
    "load-menu"
    "load-menu-bindings"
    "load-menu-tree"
    "load-menu-tree-bindings"
    "show-menu"
)

(auto-load "menu-defs.ml"
    "menu|emacs"
)

(auto-load "menu.ml"
    "#define-menu-keys"
    "%menu-key"
    "%point-menu-key"
    "list-menu-keys"
    "menu"
    "point-menu"
    "switch-to-buffer-menu"
)

;======================================================================
; asynchronous process and eipc handlers
;----------------------------------------------------------------------

(if use-async-processes
    (progn
	(auto-load "process.ml"
	    "shell"
	    "lisp"
	)
	; foreign process handlers, for emacsedit et al.
	(auto-load "eipc.ml"
	    "#eipc-filter"
	    "#eipc-sentinel"
	)
	(auto-load "eipcedit.ml" 	    	"#eipc-service-eipcedit")
;	(auto-load "eipcexec.ml"		"#eipc-service-execute")
;	(auto-load "eipcrsh.ml"			"#eipc-service-rsh")
	(auto-load "eipctalk.ml"
	    "#eipc-service-talk"
	    "talk"
	)
	(set-eipc-filter "#eipc-filter")
	(set-eipc-sentinel "#eipc-sentinel")
	(setq enable-eipc 1)
	(setq pop-up-eipc-windows 0)
    )
    ; else this emacs doesn't support async processes, use sync. shell
    (auto-load "sync-shell.ml"
	"shell"
	"lisp"
    )
)


;----------------------------------------------------------------------
; Function and variable synonyms
;----------------------------------------------------------------------

; The next synonyms are alternate names for "wired" objects, which are
; considered equally valid for different purposes.
; 
(synonym-function "get-frame-client-width"	"get-screen-columns")
(synonym-function "get-frame-client-height"	"get-screen-lines")
(synonym-function "list-search-lists"		"list-databases")

; Below are obsolete synonyms that will move to compat.ml next release,
; and will disappear thereafter.
; 
(synonym-variable   "fixed-tab-width"		"elec-c-indent-width")

;----------------------------------------------------------------------
; Automatic major modes for classes of files
;----------------------------------------------------------------------

(auto-major-mode "elec-mlisp-mode"  "*.ml")
(auto-major-mode "elec-lisp-mode"   "*.l")
(auto-major-mode "troff-mode"	    "*.nr")
(auto-major-mode "troff-mode"	    "*.1")
(auto-major-mode "postscript-mode"  "*.ps")
(auto-major-mode "postscript-mode"  "*.cps")
(auto-major-mode "pascal-mode"	    "*.p")
(auto-major-mode "elec-mlisp-mode"  "*.emacs_pro")
(auto-major-mode "termcap-mode"	    "*termcap")
(auto-major-mode "printcap-mode"    "*printcap")
(auto-major-mode "makefile-mode"    "*akefile")

;(setq default-major-mode	    "text-mode")

; use cmacs-mode if we have it, otherwise settle for elec-c-mode
(if (error-occurred (path-of "cmacs.ml"))
    (progn
	(auto-major-mode "elec-c-mode" "*.c")
	(auto-major-mode "elec-c-mode" "*.h")
    )
    (progn
	(auto-load "cmacs.ml"
	    "cmacs-mode"
	    "c++macs-mode"
	)
	(auto-major-mode "cmacs-mode"		"*.c")
	(auto-major-mode "cmacs-mode"		"*.h")
	(auto-major-mode "c++macs-mode"		"*.C")
	(auto-major-mode "c++macs-mode"		"*.H")
	(auto-major-mode "c++macs-mode"		"*.cxx")
	(auto-major-mode "c++macs-mode"		"*.hxx")
    )
)

; use adamacs-mode if we have it
; 
(if (! (error-occurred (path-of "adamacs.ml")))
    (progn
	(auto-load "adamacs.ml" "adamacs-mode")
	(auto-major-mode "adamacs-mode"	"*.a")
	(auto-major-mode "adamacs-mode"	"*.ada")
    )
)

;----------------------------------------------------------------------
; Default key bindings
;----------------------------------------------------------------------

(bind-to-key "apropos"				"\e?")
(bind-to-key "list-all-buffers"			"\^x\^b")
(bind-to-key "switch-to-recent-buffer"		"\^x\^o")
(bind-to-key "next-recent-buffer"		"\en")
(bind-to-key "previous-recent-buffer"		"\ep")

;(bind-to-key "info-list-buffers"		"\^x\^b")
(bind-to-key "gen-on"				"\^x[")
(bind-to-key "gen-off"				"\^x]")
(bind-to-key "eval-mlisp"			"\e\e")
(bind-to-key "justify-paragraph"		"\eJ")
(bind-to-key "fill-paragraph"			"\ej")
(bind-to-key "fill-with-exdent"			"\e\^F")
(bind-to-key "goto-current-indent"		"\e\r")
(bind-to-key "join-lines"			"\^Xj")
(bind-to-key "indent-line"			"\ei")
(bind-to-key "#newline-and-indent"		"\n")
(bind-to-key "edit-ruler"			"\e\^R")
(bind-to-key "tab"				"\t")
(bind-to-key "set-comment-style"		"\^X;")
(bind-to-key "goto-or-create-comment"		"\e;")
(bind-to-key "kill-comment-line"		"\e\^k")
(bind-to-key "shift-comment-right"		"\^X>")
(bind-to-key "shift-comment-left"		"\^X<")
(bind-to-key "indent-region"			"\^x\^i")
(bind-to-key "center-line"			"\es")
(bind-to-key "mail"				"\^xr")
(bind-to-key "send-mail"			"\^xm")
(bind-to-key "describe-word-in-buffer"		"\^x\^d")

(bind-to-key "next-frame"			"\^XN")
(bind-to-key "previous-frame"			"\^XP")
(bind-to-key "close-current-frame"		"\^XD")
(bind-to-key "delete-current-frame"		"\^XK")
(bind-to-key "update-all-frames"		"\eo")

(bind-to-key "backward-paragraph"		"\e[" "\e{")
(bind-to-key "forward-paragraph"		"\e]" "\e}")
(bind-to-key "backward-sentence"		"\ea")
(bind-to-key "forward-sentence"			"\ee")
(bind-to-key "kill-to-end-of-sentence"		"\ek")
(bind-to-key "kill-to-beginning-of-sentence"	"\^X\177")
(bind-to-key "transpose-word"			"\et")

(bind-to-key "undo"				"\^x\^u")
(bind-to-key "make-buffer-unmodified"		"\e~")
(bind-to-key "copy-region-to-killbuffer"	"\ew")
(bind-to-key "find-file"			"\^x\^f")
(bind-to-key "expand-inline-file-name"		"\e\^J")
(bind-to-key "mark-whole-buffer"		"\^xh")
(bind-to-key "indent-region"			"\^x\^I")
(bind-to-key "execute-shell-command"		"\^x!")
(bind-to-key "compile-it"			"\^x\^e")
(bind-to-key "next-command-error"		"\^x\^n")
(bind-to-key "kill-command-execution"		"\^x\^k")
(bind-to-key "delete-white-space"		"\e\\" )
(bind-to-key "backward-paren"			"\e(")
(bind-to-key "set-paragraph-style"		"\^X:")
(bind-to-key "forward-paren"			"\e)")
(bind-to-key "case-word-capitalize"		"\ec")
(bind-to-key "next-command-error"		"\^x\^n")
(bind-to-key "filter-region"			"\^x|")
(bind-to-key "switch-context"			"\e\^T")
(bind-to-key "info"				"\^xi")

; Default point bindings
; 
(bind-to-key "point-Menu"			"\em")

;======================================================================
; This section contains setup code for various MLisp modules that are
; considered part of a fundamental Emacs.
; This is done here in Globalpro to reduce the number of files that must
; be loaded, and hence the initial size of the Emacs image.
;======================================================================

; #toggle-edit-key is the key that will switch between editing and browsing
; while in object editors and browsers.  This is normally defined to be the
; key that is globally bound to toggle-application-subsystem, but
; #toggle-edit-key always works even if the user does not globally bind
; toggle-application-subsystem to anything.
; 
(setq-default #toggle-edit-key			"\^xt")
;(setq-default #toggle-edit-key			"\^c")

(bind-to-key "exit-emacs"			"\^X\^C"    "\^C")
(bind-to-key "toggle-application-subsystem"	#toggle-edit-key)
(global-rebind "abort-recursive-edit" "abort-recursive-edit" "\^]")

;----------------------------------------------------------------------
; setup code for menu.ml
;----------------------------------------------------------------------

; &menu-point-hook is *not* buffer-specific
(setq-default &menu-point-hook "nothing")	; assume mouseless operation

(setq-default &menu-top-level	"menu|emacs")

;----------------------------------------------------------------------
; setup code for desword.ml
;----------------------------------------------------------------------
; Set up the default description search list, which will be used in a given
; buffer if its major-mode has not set up a local one for it.  The major
; mode could do so by using code similar to this.
;
(declare-buffer-specific
    enable-description-editing
    description-search-list
)
(setq-default	enable-description-editing	0)
(setq-default	description-search-list		"describe")


(error-occurred
	(extend-database-search-list "describe"
	    (concat database-directory "quickinfo"))
)

(error-occurred
    (extend-database-search-list description-search-list "~/.describe"))

;----------------------------------------------------------------------
; setup code for describe.ml.
;----------------------------------------------------------------------


; Info nodes (used by the info subsystem) are kept in databases on the search
; list "info".
; 
(error-occurred (extend-database-search-list 
	"info"
	(concat database-directory "info")
))
(error-occurred (move-to-head-of-search-list "info" "~/info"))

; Emacs word descriptions (such as function and variable descriptions)
; are kept in databases on the search list "emacs".
; 
(error-occurred (extend-database-search-list
	"emacs"
	(concat database-directory "info")
))
(error-occurred (move-to-head-of-search-list "emacs" "~/info"))
(error-occurred (move-to-head-of-search-list "emacs" "~/emacs"))

(error-occurred (delete-buffer "main")) ; force main to be recreated so the
					; variable settings above will take
					; effect in it

(load "common.ml")			    ; predefined functions

; Autoconfigurable section follows, do not change these by hand.
; 
; +++ CONFIG +++
; 
;(load "compat.ml")	;uncomment this line to enable old name compatibility.
; 
; --- CONFIG ---

;
; Invoke site-specific profile
;
;(error-occurred (load "site.ml"))
(error-occurred (load (concat (file-leaf-name (invisible-argv 0)) ".ml")))

(argc)	; this makes the command-line arguments invisible to emacs
;(#parse-emacs-args)	; this happens in the session-entry-hook.

(novalue)
