; rehmi.ml	rehmi's current favorite emacs bindings and extensions.
;		derived from samplepro.ml
; 
; last update: |Wed Apr 12 18:18:07 1989 (rehmi@pink)|
;

; uncomment the following to get incremental search from isearch.ml
; 
(bind-to-key "re-isearch-forward"	    	"\^S")	; C-S
(bind-to-key "re-isearch-backward"	    	"\^R")	; C-R
;(bind-to-key "isearch-forward"		    	"\e\^S"); C-M-S
; Note that ESC-^R is already taken, but ESC-^S-^R does isearch-backward.

; uncomment to get raw re-search
;(bind-to-key "re-search-forward"		"\^s")
;(bind-to-key "re-search-reverse"		"\^r")

(bind-to-key "bludgeon-to-font"			"\^XB")
(bind-to-key "delete-previous-word"		"\e\177" "\e\^H")
(bind-to-key "execute-mlisp-buffer"		"\^X\^Q")
;(bind-to-key "exit-emacs-immediately"		"\^X\^C")
(bind-to-key "expand-inline-file-name"		"\^Xf")
(bind-to-key "expand-mlisp-variable"		"\^Xv")
;(bind-to-key "expand-mlisp-word"		"\^Xc")
(bind-to-key "expand-mlisp-word"		"\^Xw")
(bind-to-key "flush-lines"			"\^[F")
(bind-to-key "goto-line"			"\^Xg")
(bind-to-key "goto-tag"				"\^XG")
(bind-to-key "idelete-buffer"			"\^Xk")
(bind-to-key "keep-lines"			"\^[K")
(bind-to-key "list-lines"			"\^[L")
(bind-to-key "isplit-current-window"		"\^X2")
(bind-to-key "narrow-region"			"\^[\^N")
(bind-to-key "overwrite-mode"			"\^[T")
(bind-to-key "pause-emacs"			"\^[/")
(bind-to-key "pop-mark"				"\^X.")
(bind-to-key "pop-to-existing-buffer"		"\^Xo")
(bind-to-key "pushd-complete"			"\^[\^P")
(bind-to-key "push-mark"			"\^X,")
(bind-to-key "re-indent-region"			"\^[\^I")
(bind-to-key "re-query-replace-string"		"\^[q")
(bind-to-key "re-replace-string"		"\^[r")
;(bind-to-key "re-search-forward"		"\^[\^S")
;(bind-to-key "re-search-reverse"		"\^[\^R")
(bind-to-key "return-to-shell"			"\e\^C")
(bind-to-key "revert-file"			"\^X\^R")
(bind-to-key "isplit-to-buffer"			"\^Xs")
(bind-to-key "visit-function"			"\^[\^]")
;(bind-to-key "widen-region"			"\^Xw")
(bind-to-key "widen-region"			"\^[\^W")
(bind-to-key "zoom-window"			"\^X\^[" "\^[\^X")

(setq ask-about-buffer-names			1)
(setq backup-before-writing			1)
(setq backup-by-copying-when-linked		1)
(setq case-fold-search				1)
(setq confirm-exit				7)
(setq ctlchar-with-^				1)
(setq default-mode-line-format			
  (concat "%S%[%b%*:%L  "
	  "(%m%<o,OverWrite%>%<r,ReadOnly%>%<n,Narrowed%>%<d,Defining Macro%>)"
	  "  %p  %t  %M  %<s""%f""%>%]"))
(setq echo-argument				1)
(setq echo-keystrokes				1)
(setq files-should-end-with-newline		-1)
(setq fixed-tab-width				-4)
(setq help-on-command-completion-error		0)
(setq mark-insertions				1)
(setq mode-line-format				default-mode-line-format)
(setq quick-redisplay				1)
(setq replace-case				1)
(setq score-on-exit				1)
(setq scroll-step				1)
(setq show-time-in-mode-line			1)
(setq show-line-number-in-mode-line		1)
(setq silently-kill-processes			1)
(setq split-height-threshold			(/ split-height-threshold 3))
(setq stack-trace-on-error			0)
(setq stats-on-exit				1)
(setq talk-answer-automatically			0)
(setq unlink-checkpoint-files			1)
(setq visible-bell				0)
(setq wrap-long-lines				1)

(setq-default &timestamp-first-n-chars		50000)
(setq-default align-close-paren-with-open	0)
(setq-default auto-frame-to-top			1)
(setq-default c-indent-size			4)
(setq-default case-fold-search			0)
(setq-default comment-column			1)
(setq-default confirm-exit			7)
(setq-default dired-visit-recursively		0)
(setq-default elec-c-indent-style 		1)	; kernel style
(setq-default expert-user			1)
(setq-default fixed-tab-width			-4)
(setq-default interactive-shell-prompt-re
    "^[^%$#_&:]*[%$#_&:] *\\|^[a-z][a-z]* [0-9][0-9]*_ \\|^. ")
(setq-default mode-line-format			default-mode-line-format)
(setq-default nrings				16)
(setq-default pop-up-search-transient		0)
(setq-default process-buffer-size		100000)
(setq-default process-history-limit		500)
(setq-default process-tty-editing-chars		1)
(setq-default search-context-size		(/ (get-screen-lines) 10))
(setq-default shell-cd-follows		    	0)
(setq-default track-mouse-window	        0)
(setq-default use-memory-file		        0)
(setq-default use-meta-bit			1)
(setq-default wrap-long-lines			1)

; cmacs style switches
(setq-default preserve-comment-style		0)
(setq-default &lone-comment-begin		0)
(setq-default &lone-comment-end			0)
(setq-default &use-prefix-string		1)

; MLisp style switches
(setq-default lisp-hanging-indent		0)
(setq-default lisp-funcname-with-defun		1)
(setq-default lisp-double-defun-paren		1)

(error-occurred (delete-buffer "main")) ; force main to be recreated so the
					; variable settings above will take
					; effect

(autoload	"re-isearch-forward"		"isearch.ml"	"\^S")
(autoload	"re-isearch-backward"		"isearch.ml"	"\^R")

(autoload	"set-default-frame-font-name"	"font.ml")

(autoload 	"forth-mode"			"forth.ml")
(autoload 	"forth"				"forth.ml")


; install actions to be executed when files are created
;
(auto-major-mode "postscript-mode"		"*.cps")
(auto-major-mode "cmacs-mode"			"*.cs")
(auto-major-mode "elec-mlisp-mode"		"*.emacs_pro")
(auto-major-mode "forth-mode"	    		"*.f")
(auto-major-mode "cmacs-mode"			"*.g")
(auto-major-mode "cmacs-mode"			"*.hs")
(auto-major-mode "elec-lisp-mode"		"*.scm")
(auto-major-mode "elec-lisp-mode"		"*.oak")

;(auto-minor-mode "auto-fill-mode"		"*")

; wherefore this?
;(for-each-minibuffer-keymap
;    (local-bind-to-key (global-binding-of-key "\e") "\e")
;)

;----------------------------------------------------------------
; mouse bindings
;----------------------------------------------------------------

(defun (mouse-zoom-window
    (save-excursion
	(dot-to-mouse)
	(pass-prefix-argument (zoom-window))
    )
))

(defun (mouse-delete-window
    (save-excursion
	(dot-to-mouse)
	(delete-window)
    )
))

(defun (mouse-goto-tag $$w
    (dot-to-mouse)
    (save-excursion
	(beginning-of-word)
	(push-mark)
	(end-of-word)
	(setq $$w (region-to-string))
	(pop-mark)
    )
    (goto-tag $$w)
))

(if (is-function-bound "mouse")
    (progn 
	   (bind-to-key "drag-text"		(mouse "right"))
	   (bind-to-key "mouse-zoom-window"	(mouse "control-left"))
	   (bind-to-key "mouse-goto-tag"	(mouse "control-middle"))
	   (bind-to-key "mouse-split-window"	(mouse "shift-left"))
	   (bind-to-key "mouse-delete-window"	(mouse "shift-middle"))
	   (bind-to-key "list-mouse-keys"	(mouse "shift-right"))
    )
)

;----------------------------------------------------------------------
; Miscellaneous cruft 
;----------------------------------------------------------------------

(defun (idelete-buffer	$idb
	(setq $idb (arg 1 ": delete-buffer "))
	(delete-buffer (if (length $idb) $idb (current-buffer-name)))))

; reads a command keystroke, kills from dot to wherever that command leaves
; dot, something like vi 'd' command
(defun (kill-to-pos
	(push-mark)
	(pass-prefix-argument
	    (funcall
		(binding-of-key (get-tty-keys ""))))
	(delete-to-killbuffer)
	(pop-mark)
))

; act like the +/ command line switch
; 
(defun (+/	$fn $re
    (setq $fn (if (interactive)
		    (get-tty-file ": +/ (file) ")
		    (expand-file-name (arg 1))))
    (setq $re (arg 2 (concat ": +/ (file) " $fn " (at RE) ")))
    (visit-file $fn)
    (re-search-forward $re)
))

; like pushd, but help with the directory name
; 
(defun (pushd-complete
    (pushd (get-tty-file ": pushd "))
))

;----------------------------------------------------------------------
; window-related functions
;----------------------------------------------------------------------

; window commands that don't gratuitously move text
; Bind these to the keys that had had the "normal" window functions on them,
; or to the given keys if none had those bindings.
; 
;(global-rebind "split-window-nicely"	    "split-current-window"  "\^X2")
(global-rebind "split-window-nicely"	    "split-current-window")
(global-rebind "delete-window-nicely"	    "delete-window"	    "\^Xd")
(global-rebind "delete-other-windows-nicely" "delete-other-windows"  "\^X1")

(defun (zoom-window $$h $$d $$w current-dir
    (save-window-excursion
	(setq $$h (window-height))
	(if prefix-argument-provided
	    (delete-other-windows)

	    (progn
		  (while (| (! (error-occurred (enlarge-window)))
			    (< 0 (/= $$h 2))
		  ))
		  (setq $$h (number-of-windows))
		  (setq $$w (current-window))
		  (while (> $$h 0)
			 (goto-window $$h)
			 (-- $$h)
			 (line-to-top-of-window)
			 (provide-prefix-argument
			     (/ (window-height) 2)
			     (scroll-one-line-down)
			 )
			 
		  )
		  (goto-window $$w)
	    )
	)
	(setq current-dir (working-directory))
	(sit-for 0)
	(recursive-edit)
	(cd current-dir)
	(if (! recursive-edit-aborted)
	    (setq $$d (dot))
	)
    )
    
    (if $$d
	(progn
	      ;(use-old-buffer "  Minibuf")
	      (sit-for 0)
	      (pop-to-buffer $$d)
	      (goto-character $$d)
	)
    )
    
    (novalue) 
))

(defun (line-to-middle-of-window
    (previous-window)
    (line-to-top-of-window)
    (provide-prefix-argument (/ (window-height) 2)
	(scroll-one-line-down)
    )
))

(defun (split-window-at-dot
    (split-window-nicely (- (current-line-number)
			     (save-excursion
				 (beginning-of-window)
				 (current-line-number))))
))

(defun (isplit-current-window
    (if prefix-argument-provided
	(split-window-at-dot)
	(split-window-nicely)
    )
))

(defun (isplit-to-buffer
    $stob-b
    (setq $stob-b (if (interactive)
		      (get-tty-buffer ": isplit-to-buffer ")
		      (arg 1)))
    (pass-prefix-argument (isplit-current-window))
    (use-old-buffer $stob-b)
))

(defun (re-indent-region
    (save-excursion
	(if (> (dot) (mark))
	    (exchange-dot-and-mark))
	(while (! (>= (dot) (mark)))
	       (indent-lisp-line)
	       (next-line)
	)
    )
))

(defun (region-to-terminal
    (send-string-to-terminal (region-to-string))
))

;----------------------------------------------------------------
; change font, preserving display size in character cells
;----------------------------------------------------------------

; this is horribly non-reentrant;
; then again, how much mlisp code *is* re-entrant?
; 
(declare-buffer-specific
    %change-font-height
    %change-font-just-did
    %change-font-name
    %change-font-width
)

(declare-global
    %change-font-old-hook
)

(setq-default %change-font-name "Courier.7")

(defun (change-font $cf-font
    (setq %change-font-width (get-frame-client-width))
    (setq %change-font-height (get-frame-client-height))
    (setq $cf-font (arg 1 ": change-font (Font.Size) "))

    (if (| (= 0 $cf-font) (= "" $cf-font))
	(setq $cf-font %change-font-name)
	(setq %change-font-name $cf-font))
		
    (if (| (= 0 $cf-font) (= "" $cf-font))
	(error-message "No default font has been set"))

    (set-frame-font-name $cf-font)

    (if (= %change-font-old-hook 0)
	(setq @key-update-hook "#change-font-key-update-hook")
    )

    (setq %change-font-just-did (+ %change-font-just-did 2))
))

(defun (#change-font-key-update-hook
    (if (> %change-font-just-did 0)
	(progn (set-frame-client-size %change-font-width %change-font-height)
	       (-- %change-font-just-did)))
))

(defun (change-font-all-frames
    $font
    (setq $font (arg 1 ": change-font-all-frames "))
    (for-each-frame (change-font $font))
))

(defun (bludgeon-to-font
    (change-font %change-font-name)
))

;----------------------------------------------------------------
; stuff to manage timestamps. this may eventually be another mlisp module.
; also this should eventually use the resource mechanism.
; 
; current-timestamp	    returns a standardized timestamp string.
; 
; insert-timestamp	    inserts the (current-timestamp) at dot.
;
; with-timestamp	    attempts to find a standardized timestamp, by
;			    first looking backwards for an enclosing or prior
;			    timestamp, then forwards. if no timestamp
;			    is found an error occurs. if a timestamp is
;			    found, the variables "login", "system", and "date"
;			    are bound to the corresponding fields of the stamp
;			    and then the arguments are (progn-arg)ed.
; 
; region-around-timestamp   uses find-timestamp to find a timestamp and sets
;			    the region around the timestamp if one was found.
;			    otherwise an error occurs. also passes args to
;			    (with-timestamp).
; 
; get-timestamp		    uses (region-around-timestamp). returns timestamp
;			    if there is one, otherwise an error occurs.
;
; update-timestamp	    uses (region-around-timestamp). updates timestamp
;			    if it exists, otherwise an error occurs.
;
; #timestamp-on-write	    this is a funky write-file-hook which will attempt
;			    to find and update a file's timestamp with the
;			    user's assent. it is installed by the code
;			    immediately surrounding its definition.
;			    

(setq-default update-timestamp-automatically 1)

; the timestamp format is
; 
;	"|<ctime() date string> (<login name>@<system name>)|"
; 
; e.g., "|Thu Sep 29 01:22:02 1988 (rehmi@dot)|"

(defun (current-timestamp
    (concat "|" (current-time) " (" (users-login-name) "@" (system-name) ")|")
))

(defun (insert-timestamp $t
    (setq $t (current-timestamp))
    (insert-string $t)
    $t
))

(defun (match-to-string
    (region-around-match (arg 1 ": match-to-string "))
    (region-to-string)
))

(setq-default &timestamp-re (concat
    "\\|\\("
	    "[MTWFS][ouehra][neduit] "
	    "[JFMASOND][aepuco][nbrynlgptvc] "
	    "[ 0123][0-9] "
	    "[012][0-9]:[0-5][0-9]:[0-5][0-9] "
	    "[0-9][0-9][0-9][0-9]"
    "\\)"
    "[ \t]+("
	"\\("
		"[a-zA-Z0-9_]+"
	"\\)"
	"@"
	"\\("
		"[a-zA-Z0-9_]+"
	"\\)"
    ")\\|"
))

(defun (with-timestamp
    login system date
    (save-restriction
	(save-excursion
	    (beginning-of-file)
	    (goto-character &timestamp-first-n-chars)
	    (narrow-region)
	)
	(if (! (error-occurred (re-search-reverse &timestamp-re)))
	    (progn
		(setq date (match-to-string 1))
		(setq login (match-to-string 2))
		(setq system (match-to-string 3))
		(progn-args 1)
	    )

	    (! (error-occurred (re-search-forward "")))
	    (progn
		(setq date (match-to-string 1))
		(setq login (match-to-string 2))
		(setq system (match-to-string 3))
		(progn-args 1)
	    )

	    (error-message "can't find timestamp!")
	)
    )
))

(defun (region-around-timestamp
    (with-timestamp
	(region-around-match 0)
	(progn-args 1)
    )
))

(defun (get-timestamp
    (save-excursion
	(region-around-timestamp
	    (region-to-string)
	)
    )
))

(defun (update-timestamp
    (save-excursion
	(region-around-timestamp
	    (delete-to-killbuffer)
	    (insert-timestamp)
	)
    )
))

; stuff to install the #timestamp-on-write write-file-hook.
; 

(defun (#timestamp-on-write
    $#tow-dot $#tow-cp $#tow-err $#tow-timestamp
    (save-excursion
	(if (& buffer-is-modified
	       (! (error-occurred (save-excursion
		      (beginning-of-file)
		      (region-around-timestamp)
		      (setq $#tow-timestamp (region-to-string))
		      (setq $#tow-dot (dot))
	       )))
	    )
	    (save-window-excursion
		(split-window-nicely (- (window-height) 1))
;		(split-window-nicely 0)
;		(previous-window)
		(goto-character $#tow-dot)
		(set-window-flags 12)
		(set-window-height 1)
		(line-to-top-of-window)
		
		(if (& (! (error-occurred
			   (setq $#tow-cp
				 (if update-timestamp-automatically
				    (progn (message
					"Updating timestamp of "
					(current-file-name)
					"..."
				    ) 1)
				    (confirm (concat
					"Update timestamp of "
					(current-file-name)
					"? "
				    ))
			   ))
		       ))
		       $#tow-cp
		    )
		    (progn
			  (update-timestamp)
			  (sit-for 10)
		    )
		)
	    )
	)
    )
    (if $#tow-err
	(illegal-operation)
	(funcall #timestamp-old-write-file-hook))
))

; this is moderately bogus, but how many things install write-file-hooks?
; 
(if (! (is-bound #timestamp-old-write-file-hook))
    (progn
	  (declare-global #timestamp-old-write-file-hook)
	  (setq #timestamp-old-write-file-hook
		(set-write-file-hook "#timestamp-on-write"))
    )
)

;----------------------------------------------------------------
; set up frame stuff to my whims
;----------------------------------------------------------------

(if (& (! (single-frame-terminal))
       (is-function-bound "framebuffer-height"))
    (switch-to-frame 0
;	(set-frame-client-size  80 12)
;	(foreground-color 0)
;	(background-color 0)
;	(highlight-foreground-color 0)
;	(highlight-background-color 0)

	(setq-default mouse-track-frame 1)
	(setq-default update-frames-on-timeout 0)

	(error-occurred (set-default-frame-class "EmacsTabWindow"))
	(error-occurred (set-default-frame-font-name "Screen.7"))

;	(setq-default pop-up-frame-height 600)
;	(setq-default pop-up-frame-width 572)
	(setq-default pop-up-frame-height 420)
	(setq-default pop-up-frame-width 494)
	(setq-default pop-up-frame-x 0)
	(setq-default pop-up-frame-y (- (framebuffer-height)
					pop-up-frame-height))
	(setq-default pop-up-frame-dx 0)
	(setq-default pop-up-frame-dy -21)

	(setq-default icon-height 64)
	(setq-default icon-width 64)
	(setq-default icon-x pop-up-frame-width)
	(setq-default icon-y (- (framebuffer-height) icon-height))
	(setq-default icon-dx 0)
	(setq-default icon-dy pop-up-frame-dy)

;	(send-string-to-terminal " {{/Edge 0 def} curDsp send } stopped pop ")
;	(set-frame-font-name "Courier.7")
;	(set-frame-client-size 64 10)
;	(set-frame-location 756 794)
	(frame-grab-input-focus)
	(update-current-frame)
	(flush-terminal-output)
    )
)

; ----------------------------------------------------------------
; display an instrument panel in a window's mode line.
;

(defun (&instrument-window (- (number-of-windows) 1)))
(declare-global @instrument-mode)
; Thu Oct  1 00:00:00 1987 was at 560059200 seconds past the epoch
(setq-default #debt-start 560059200)
(setq-default #debt-hi-base 2350)	; base of $2.35 trillion
(setq-default #debt-lo-incr 8000)	; increment of $8k/second

; display the instrument buffer in its window
; 
(defun (instrument-line
    (pass-prefix-argument (#enter-minor-mode "@instrument-mode"
	(save-excursion
	    (goto-window (&instrument-window))
	    (error-occurred (split-current-window))
	    (switch-to-buffer "instruments")
	    (beginning-of-file)
	    (toggle-cursor)
;	    (toggle-mode-line)
	    (setq displayed-tab-size	    18)
	    (set-window-flags		    0)
	    (set-window-height		    0)
	    (guard-window)
	    (freeze-window)
	)
    ))
))

;(setq-default @key-timeout-hook "display-instrument-line")
(if (is-function-bound "memory-in-use")
    (setq-default @key-timeout-hook "build-instrument-string"))

(setq-option-default #last-displayed-memory-in-use 0)

(defun (display-instrument-line
    $dif
    (save-excursion
	(temp-use-buffer "instruments"
	    (setq mode-line-format (concat
		  "Emacs memory in use: "
		  "growth "
		  (- (memory-in-use) #last-displayed-memory-in-use)
		  "\tsize "
		  (setq #last-displayed-memory-in-use (memory-in-use))
	    ))
	)
    )
))

(defun (build-instrument-string
    $dif
    (setq $dif (- (memory-in-use) #last-displayed-memory-in-use))
    (setq global-mode-string (concat
	  (/ #last-displayed-memory-in-use 1024)
	  "k"
	  (if (> $dif 0)
	      (concat "+" $dif)
	      (< $dif 0)
	      $dif
	      ""
	  )
    ))
    (setq #last-displayed-memory-in-use (memory-in-use))
    (update-current-frame)
    (novalue)
))

;(error-occurred (build-instrument-string))
