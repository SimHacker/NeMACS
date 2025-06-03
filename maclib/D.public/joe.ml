; joe.ml -- NeWS oriented .emacs_pro
;
; Joe Miklojcik				     24-Aug-89
; 
; This is my .emacs_pro.  There are many others like it, but this one is
; mine.  Without my .emacs_pro, I am nothing.  Without me, my .emacs_pro is
; nothing ...
; 
; This works well with NeWS -- especially in color!  But has plenty of other
; stuff too.
; 
; ----------------------------------------------------------------------
; CAVEATS
; 
; Have directories called CKP and info in your ~.  This is for
; #joe's-checkpoint-hook which puts all checkpointed files in said
; directory, and for info, which is made look in your own private info dir
; for it's top database.
;
; Having files called .emacs_abbrev, .emacs_session.NeWS, and 
; .emacs_session.tty is very helpful.  The former is simply an abbrev file,
; the later two merely saved sessions -- one for a saved NeWS session, the
; other for a single frame terminal session.  Note that you can edit all of
; these files for further customization.
; 
; Make sure you have the font Screen.7.

; ----------------------------------------------------------------------
; MISCELANIOUS clock and date, beginning/end of line.
; ----------------------------------------------------------------------

; tell me what time you think it is
(defun (what-time-is-it
    (message-for 60 (current-time))
))

(defun (insert-date
    (insert-string (current-date))
))

; a nifty beginning-of-line.  Useful if you think of buffers as streams.
; Vaguely EDTish.
(defun (beginning-of-line-or-backup
    (if (bolp)
	(previous-line)
	(beginning-of-line)
    )
))

; an equally nifty end-of-line.
(defun (end-of-line-or-forward
    (if (eolp)
	(next-line)
	(end-of-line)
    )
))

; ----------------------------------------------------------------------
; INFO search lists, modificaitons.
; ----------------------------------------------------------------------

; make sure info behaves like it used to...
(setq-default #toggle-edit-key "\^C")

;set up info search list
(error-occurred (move-to-head-of-search-list "info" "~/info/info"))

; take me to my home node
(defun (home 
    (info)
    (info-go-home)
    (error-occurred (info-color))
    (message-for 0 "Welcome home.")
))

; ----------------------------------------------------------------------
; PACKAGES
; ----------------------------------------------------------------------

(load "isearch.ml")		; incremental search
(load "marks.ml")		; named marks package

; ----------------------------------------------------------------------
; ABBREVS
; ----------------------------------------------------------------------

(quietly-read-abbrev-file "~/.emacs_abbrev")

; ----------------------------------------------------------------------
; OPTIONS
; ----------------------------------------------------------------------

; typeout-window alterations
(setq typeout-more-prompt "... ")
(setq typeout-end-prompt "... that's it!")
(setq-default fancy-typeout-windows 1)

; joe's own modeline format!
(setq show-line-number-in-mode-line 1)
(setq-default default-mode-line-format
"%[%<m(*)%|( )%> (%S) (%L) (%b) %<s(%f)%> (%m%<a,abbrev%>%<o,overwrite%>%<r,read-only%>%<d,macro%>)%]")

; set other miscellanious options
(setq ask-about-buffer-names 0)
(setq checkpoint-frequency 500)
(setq confirm-exit 5)
(setq echo-keystrokes 1)
(setq expert-user 1)
(setq help-on-command-completion-error 0)
(setq mark-insertions 1)
(setq process-buffer-size 50000)
(setq scroll-overlap 10)
(setq scroll-step 4)
(setq unlink-checkpoint-files 1)

(setq-default ctlchar-with-^ 1)
(setq-default default-tab-size 4)
(setq-default fast-confirm 1)

; ----------------------------------------------------------------------
; AUTO LOADED PACKAGES
; ----------------------------------------------------------------------

; (these will be undone by color-terminal, if it's used.)
(auto-load "text-mode" "*.nr")
(auto-load "text-mode" "*.doc")
(auto-load "text-mode" "*.txt")
(auto-load "elec-mlisp-mode" ".emacs*")

; ----------------------------------------------------------------------
; FRAMES tab windows, tidy frames and icons, fontage, icons, color NeWS.
; ----------------------------------------------------------------------

; this gives me nice looking windows.
(error-occurred (Tab-class))

; set icons -- someday I will figure out exactly how to do this, so I can
; use the icons I want.  I am really sick and tired of that goddamed clown
; icon.

; organize my windows and icons in my favorite fashion
(setq-default pop-up-frame-dx 0)
(setq-default pop-up-frame-dy -29)

(setq-default icon-x 0)
(setq-default icon-y -2)
(setq-default icon-dx 72)
(setq-default icon-dy 0)

; tidy-almost-everything is essentially a concatination of the code for
; tidy-frames and tidy-icons, slightly modified so that the icons will line up
; along the bottom of the screen.  dbox frames, the main frame, and the first
; info browser's frame won't be touched.  All other frames will be lined up
; along the left side of the screen.  This only looks nice when used with
; Tab-class windows
; 
(defun (tidy-almost-everything	$x $y
    (setq pop-up-frame-x 0)
    (setq pop-up-frame-y (framebuffer-height)) ; top
    (for-each-frame
	(if (&
		(! (s= (get-icon-label) ""))	 ; this is a crock,
		(! (s= (get-icon-label) "main")) ; but it works.
		(! (s= (get-icon-label) "INFO")) ; 
		(frame-is-open)
	    )
	    (progn 
		(set-frame-location pop-up-frame-x
		    (- pop-up-frame-y (get-frame-height)))
		(+= pop-up-frame-x pop-up-frame-dx)
		(if (< (+= pop-up-frame-y pop-up-frame-dy) 0)
		    (setq pop-up-frame-y (framebuffer-height))
		)
		(update-current-frame)
	    )
	)
    )
    (setq $x icon-x)
    (setq $y icon-y)
    (for-each-frame
	(set-icon-location $x $y)
	(if (< (+= $x icon-dx) 0)
	    (progn
		(+= $y icon-dy)
		(setq $x (- (framebuffer-height) icon-dy))
	    )
	)
	(update-current-frame)
    )
    (message-for 0 "Finished tidying."
    )
))

(error-occurred (bind-to-key "tidy-almost-everything" #key-F7))


; FONT STUFF
;
; small-screen-font switches the current frame between the small (7 pt)
; version of the screen font, and the normal (12 pt) size.  It is done here
; as a minor mode so that the switching function can be bound to one key.
;
(declare-buffer-specific small-screen-font)

(defun (small-screen-font
    (#enter-minor-mode "small-screen-font"
	(set-frame-font-name "Screen.7")
	(set-frame-font-name "Screen.12")
    )
))

(error-occurred (bind-to-key "small-screen-font" #key-F3))

; BEGINNING OF color-NeWS MESS

; What this mess does, essentially, is auto-loads a color changing funciton
; along with the major mode.  It is a mess because it has defuns within
; defuns, which is not a good idea.  It does this because I didn't want to
; turn the color-NeWS function into a loadable .ml file -- there is only a
; few small, similar functions.  Someday...
;
; It is also a mess because It has lots of little stubs.  This is because
; auto-load can only swallow one function.
; 
; To change these colors or invent your own, load color.ml, and play with
; the settings until you find something that you like (or hate), then copy
; that typeout window into the string after the set-color-scheme.  The
; style/color menu is useful for this.
;
; And NEVER remove those sit-for 0's.  They solve a timing problem.
; 

(defun (color-NeWS
    
    (defun (frame-painter #fp-color
	       (setq (arg 1 ": frame-painter (color) [plain]"))
	       (if (confirm 
		       (concat "Change current window to " #pf-color
			       " color? ")
		   )
		   (execute-mlisp-string 
		       (concat #fp-color "-color")
		   )
		   (if (confirm "Change current window to plain color? ")
		       (plain-color)
		   )
	       )
    ))
    
    (defun (plain-color
	       (set-color-scheme "/FgColor 0 0 0 rgbcolor store /BgColor 1 1 1 rgbcolor store /HlFgColor 1 1 1 rgbcolor store /HlBgColor 0 0 0 rgbcolor store")
	       (sit-for 0)
	       (redraw-display)
    )) 
    
    (defun (obnoxious-color
	       (set-color-scheme "/FgColor 0 0.275 0.682 rgbcolor store /BgColor 0.969 0.153 0.788 rgbcolor store /HlFgColor 0.043 1 0.925 rgbcolor store /HlBgColor 0 0.275 0.682 rgbcolor store")
	       (sit-for 0)
	       (redraw-display)
	       (message "Use the function plain-color to get rid of this curse.")
    ))
    
    (defun (mlisp-color
	       (set-color-scheme "/FgColor 1 1 1 rgbcolor store /BgColor 0.118 0.224 0.843 rgbcolor store /HlFgColor 1 1 1 rgbcolor store /HlBgColor 0 0 0 rgbcolor store")
	       (sit-for 0)
	       (redraw-display)
    ))
    
    (defun (c-color
		   (set-color-scheme "/FgColor 1 1 1 rgbcolor store /BgColor 0.906 0.047 0.22 rgbcolor store /HlFgColor 1 1 1 rgbcolor store /HlBgColor 0 0 0 rgbcolor store")
		   (sit-for 0)
		   (redraw-display)
    ))
    
    (defun (lisp-color
	       (set-color-scheme "/FgColor 1 1 1 rgbcolor store /BgColor 0.984 0.082 1 rgbcolor store /HlFgColor 1 1 1 rgbcolor store /HlBgColor 0 0 0 rgbcolor store")
	       (sit-for 0)
	       (redraw-display)
    ))
    
    (defun (text-color ; white Fg, black Bg & HlFg, yellow HlBg
	       (set-color-scheme "/FgColor 1 1 1 rgbcolor store /BgColor 0 0 0 rgbcolor store /HlFgColor 0 0 0 rgbcolor store /HlBgColor 1 0.906 0.129 rgbcolor store")
	       (sit-for 0)
	       (redraw-display)
    ))
    
    (defun (info-color
	       (set-color-scheme "/FgColor 0 0 0 rgbcolor store /BgColor 0.149 0.906 0.655 rgbcolor store /HlFgColor 1 1 1 rgbcolor store /HlBgColor 0 0 0 rgbcolor store")
	       (sit-for 0)
	       (redraw-display)
    ))
    
    (defun (forth-color 
	       (text-color)
    ))
    
    (defun (postscript-color
	       (text-color)
    ))
    
    (defun (shell-color
	       (text-color)
    )) 
    
    (defun (text-thingies
	       (text-color)
	       (text-mode)
    ))
    
    (defun (lisp-thingies
	       (lisp-color)
	       (elec-lisp-mode)
    ))
    
    (defun (elec-mlisp-thingies
	       (mlisp-color)
	       (elec-mlisp-mode)
    ))
    
    (defun (elec-c-thingies
	       (c-color)
	       (if (error-occurred (cmacs-mode))
		   (elec-c-mode)
	       )
    ))
    
    (defun (forth-thingies
	       (forth-color)
	       (forth-mode)
    ))
    
    (defun (postscript-thingies
	       (postscript-color)
	       (postscript-mode)
    ))
    
    (auto-load "text-thingies" "*.nr")
    (auto-load "text-thingies" "*.1l")
    (auto-load "text-thingies" "*.doc")
    (auto-load "lisp-thingies" "*.l")
    (auto-load "lisp-thingies" "*.lisprc")
    (auto-load "elec-mlisp-thingies" "*.ml")
    (auto-load "elec-c-thingies" "*.c")
    (auto-load "elec-c-thingies" "*.h")
    (auto-load "elec-mlisp-thingies" ".emacs*")
    (auto-load "text-thingies" "/tmp/Re*")
    (auto-load "text-thingies" "mbox*")
    (auto-load "forth-thingies" "*.f")
    (auto-load "postscript-thingies" "*.ps")
    (auto-load "postscript-thingies" "*.cps")
    (auto-load "postscript-thingies" "*.tn0")
    (auto-load "postscript-thingies" "*.pn0")
    
    (message "Color thingies loaded.")
    
)); end of color-NeWS

(error-occurred (bind-to-key "color-NeWS" #key-F5))

; END OF THE COLOR NeWS MESS

; ----------------------------------------------------------------------
; CHECKPOINT hook
; ----------------------------------------------------------------------

; #joe's-checkpoint-hook will checkpoint things by buffer name, in ~/CKP.
; If a system sigal causes emacs to checkpoint, files will be checkpointed
; in the directories from which they came, just like they usually are.
; 
(defun (#joe's-checkpoint-hook #jch-file-name
    (if prefix-argument
	(progn ; system signal -- do checkpointing the old way.
	       (save-excursion
		   (save-session)
		   (temp-use-buffer "*scratch*"
		       (erase-buffer)
		       (set-mark)
		       (insert-string	"Signal " prefix-argument
			   " at "	  (current-time) "\n")
		       (error-occurred (append-region-to-file "/tmp/ckplog"))
		   )
	       )
	       1    ; return one so session will %f.CKP at wherever the file
		    ; came from.
	)
	(progn ; lots o keystrokes -- do it my way.
	       (setq #jch-file-name (concat "~/CKP/" (current-buffer-name)))
	       
	       ; do it this way.  Using write-named-file causes bad side
	       ; effects.
	       (delete-file #jch-file-name)
	       (append-to-file	#jch-file-name)
	       (message (concat "checkpointed buffer "
				(current-buffer-name) "."))
	       0    ; return zero so session will not force one of those
		    ;  %f.CKP things in me.
	)
    )
))

(set-checkpoint-hook "#joe's-checkpoint-hook")

; ----------------------------------------------------------------------
; KEY BINDINGS
; ----------------------------------------------------------------------

; single character commands
(bind-to-key "isearch-backward" "\^R")		; replace reg REV-SEARCH
(bind-to-key "isearch-forward" "\^S")		; replace regular Search
(bind-to-key "beginning-of-line-or-backup" "\^A")   ; neat, huh?
(bind-to-key "end-of-line-or-forward" "\^E")	    ; equally neat, huh?

; escape keymap
(bind-to-key "get-file-name" "\e\^F")		; get and insert file name
(bind-to-key "newline-and-backup" "\e\^O")	; old ^O binding
(bind-to-key "search-reverse" "\e\^R")		; save reg rev-search
(bind-to-key "search-forward" "\e\^S")		; save regular SEARCH

; ^X keymap
(bind-to-key "goto-line" "\^Xg")		; goto given line in cur. buf.
(bind-to-key "pop-to-buffer" "\^Xb")		; visit buffer in new window
(bind-to-key "switch-to-buffer" "\^X\^B")	; visit buffer w/o new win.
(bind-to-key "describe-function" "\^Xf")	; describe a function
(bind-to-key "describe-variable" "\^Xv")	; describe a variable
(bind-to-key "describe-word" "\^Xw")		; describe a word
(bind-to-key "describe-key" "\^Xk")		; describe a key
(bind-to-key "home" "\^Xi")			; defined earlier
(bind-to-key "info" "\^X\^I")			; old info bind (for ^U^X^I)

; ^C keymap
(bind-to-key "exit-emacs" "\^C\^C")		; ^C^C exits
(bind-to-key "pause-emacs" "\^C\^Z")		; ^C^Z pauses
(bind-to-key "delete-current-buffer" "\^C\^D")	; delete the current buffer
(bind-to-key "save-and-delete" "\^C\^S")	; save cur buff and delete
(bind-to-key "what-time-is-it" "\^Ct")		; defined earlier

; What to do with that old ^o
(bind-to-key "undo" "\^O")			;  oops

; ----------------------------------------------------------------------
; STARTUP restore-session customizations, prompts
; ----------------------------------------------------------------------

(if (confirm "Restore NeWS Session? ")
    (progn 
	(setq memory-file-name ".emacs_session.NeWS")
	(restore-session)
    )
    (if (confirm "Restore Single Frame Session? ")
	(restore-session ".emacs_session.tty")
    )
)

(novalue)
