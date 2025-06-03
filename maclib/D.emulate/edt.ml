; edt.ml	    EDT emulator
; 
;
;			VT200 EDT function simulator
;
;	Originally by Gordon Howell at Hughes SCG PWB/Eng.  His program
;	supplied both the basic idea and much of the format for this one.
;	A few modifications are by Jeff Robbins at CMCLIB (on 4ccvax).
;	Greatly modified for VT200 and other enchancements to match true
;	VMS EDT by Brian Zill at muddcs.  (Harvey Mudd Computer Science)
;
;	To install:
;		Put all .ml files into the emacs/maclib directory.
;
;	To use:
;	 	One should perform a (load "edt") in one's .emacs_pro.  Then, 
;		type ESC-x EDT-emulator in the appropriate buffer.
;
;	Notes:
;		Since I had all the vt200 keys to play with, I decided to
;		bind as few functions to control keys as possible, leaving
;		for the most part only the ones that real EDT has.
;		Many of the functions, notably the EOL and the Next/Find Nxt
;		fuctions, have been modified from Gordon's Version to move
;		the cursor around the way the real EDT does it.  Other minor
;		changes of this nature have been effected on other keypad
;		commands as well.  A search and replace along the lines of
;		the one in real EDT's line editing mode has been added.
;		Temporary buffers are prevented from being checkpointed, so
;		"emacs droppings" no longer clutter directories.
;		Also, when a file is visited, it is checked to see if it is
;		writable by the user, and displays a warning message if it
;		isn't.
;			Mild pains have been taken to match real EDT in
;		this version.  Only two keypad functions are not supported,
;		the Gold . for unselecting ranges (one doesn't need to
;		unselect ranges in emacs as the range isn't highlighted),
;		and the Gold 8 fill command (which nobody I know uses, but
;		I may actually write this one some day).  You exit the
;		editor just like in real EDT, with a Ctrl-z and "exit" or
;		"ex".  I think I have made this version fairly complete.
;
;						Brian Zill
;						Harvey Mudd College
;						muddcs!brian
;
; 18-Jul-89	mg joe
;
; Fixed up code so it is up to par with the rest of V2.2.  Changed keybindings
; to use special keys that Emacs already knows about, and collected special
; vt200 keys that Emacs *dosen't* know about; they are now in vt200.ml.  Fixed
; all of the terminal toggles; they are now minor modes.  Changed all
; occurances of (set "xxx" n) to (setq xxx n).
; 
; I have also commented out all of the help facilities, save for the
; function quick-help.  These will be re-melded in at a later date.

(auto-load "locate.ml"		"locate")

(declare-global
    &sequence-being-remembered
    &oldw-keymap
    
    ; incase you aren't using a vt200;
    #key-do
    
    oldmode
    buffname
)

(defun (edt
    (edt-editor)
    (setq-default editor-subsystem "edt-editor")
))

(defun (edt-editor
    (#enter-subsystem
	(progn ; turn it on
	       (edt-initialize)
	       (setq &oldw-keymap (current-local-keymap))
	       (use-local-map "edt")
	       (message-for 0 "EDT is now on.")
	)
	(progn ; turn it off
	       (use-local-map &oldw-keymap)
	       (message-for 0 "EDT is now off.")
	)
    )
))

(defun (edt-initialize

    (setq &sequence-being-remembered 0)

    (#term-keypad-application-mode 1)
    (edt-advance)

    (setq global-mode-string "EDT Advance")

    (setq-default case-fold-search	1)
    (setq pop-up-windows		1)
    (setq quick-redisplay		1)
    (setq silently-kill-processes	1)

    ; Buffer-specific things
    ; 
    (setq case-fold-search		1)
    (setq ctlchar-with-^		1)
    (setq track-eol-on-^N-^P		0)

    (novalue)
))

; (defun (edt-help-initialize
;     (message-for 0 "Help will take a few seconds to initialize...")
;     (use-global-map "edt")
;     (bind-to-key "vt200-help" (last-keys-struck))
;     (extend-database-search-list "vt200help" 
; 	(concat database-directory "vt200help")
;     )
;     (vt200-help)
; ))


;----------------------------------------------------------------------
; Getting Out From Command Line
;----------------------------------------------------------------------


(defun (ex
    (message "Writing all modified files...")
    (write-modified-files)
    (exit-emacs)
))

;----------------------------------------------------------------------
; General Manipulation Stuff
;----------------------------------------------------------------------

(defun (beginning-of-next-line
    (next-line)
    (beginning-of-line)
))

(defun (beginning-of-previous-line
    (previous-line)
    (beginning-of-line)
))

(defun (next-form-feed
    (search-forward "\^L")
))

(defun (previous-form-feed
    (search-reverse "\^L")
))

(defun (edt-beginning-of-line
    (if (bolp)
	(previous-line)
    )
    (beginning-of-line)
))

(defun (end-of-line-forward
    (if (eolp)
	(next-line)
    )
    (end-of-line)
))

(defun (end-of-line-backward
    (previous-line)
    (end-of-line)
))

;----------------------------------------------------------------------
; Search Command Definitions
;----------------------------------------------------------------------
(defun (search-forward-query
    (call-interactively (search-forward))
    (search-reverse "")
))

(defun (search-forward-next
    (forward-character)
    (search-forward "")
    (search-reverse "")
))

(defun (search-reverse-next
    (search-reverse "")
))

(defun (srch-and-rep-string-reverse
    (if (! (looking-at ""))
	(search-reverse "")
    )
    (save-excursion
	(set-mark)
	(search-forward "")
	(delete-region-to-buffer "garbage")
	(yank-from-cutbuffer)
    )
    (search-reverse-next)
    (novalue)
))

(defun (srch-and-rep-string-forward
    (if (! (looking-at ""))
	(search-forward-next)
    )
    (save-excursion
	(set-mark)
	(search-forward "")
	(delete-region-to-buffer "garbage")
	(yank-from-cutbuffer)
    )
    (search-forward-next)
    (novalue)
))

;----------------------------------------------------------------------
; Delete Line, Word, and Character Definitions
;----------------------------------------------------------------------

(defun (kill-to-end-of-line-save
    (save-excursion
	(set-mark)
	(end-of-line)
	(delete-region-to-buffer "line")
	(clean-up-cut-buffers)
    )
))

(defun (delete-line-save
    (save-excursion
	(set-mark)
	(next-line)
	(if (! (eobp))
	    (beginning-of-line))
	(delete-region-to-buffer "line")
	(clean-up-cut-buffers)
    )
))

(defun (undelete-line
    (save-excursion
	(yank-buffer "line")
	(clean-up-cut-buffers)
    )
))

(defun (delete-next-word-save
    (save-excursion
	(set-mark)
	(forward-word)
	(delete-region-to-buffer "word")
	(clean-up-cut-buffers)
    )
))

(defun (delete-previous-word-save
    (save-excursion
	(set-mark)
	(backward-word)
	(delete-region-to-buffer "word")
	(clean-up-cut-buffers)
    )
))

(defun (undelete-word
    (save-excursion
	(yank-buffer "word")
	(clean-up-cut-buffers)
    )
))

(defun (delete-next-character-save
    (save-excursion
	(set-mark)
	(forward-character)
	(delete-region-to-buffer "character")
	(clean-up-cut-buffers)
    )
))

(defun (delete-previous-character-save
    (save-excursion
	(set-mark)
	(backward-character)
	(delete-region-to-buffer "character")
	(clean-up-cut-buffers)
    )
))

(defun (undelete-character
    (save-excursion
	(yank-buffer "character")
	(clean-up-cut-buffers)
    )
))

;----------------------------------------------------------------------
; Cut and Paste Definitions
;----------------------------------------------------------------------

(defun (delete-to-cutbuffer
    (setq buffname "paste")
    (save-excursion
	(delete-region-to-buffer buffname)
	(message "Region CUT to paste")
	(clean-up-cut-buffers)
    )
))
 
(defun (append-to-cutbuffer
    (setq buffname "paste")
    (save-excursion
	(append-region-to-buffer buffname)
	(message "Region APPENDED to paste")
	(clean-up-cut-buffers)
    )
))

(defun (yank-from-cutbuffer
    (setq buffname "paste")
    (yank-buffer buffname)
    (clean-up-cut-buffers)
))

(defun (swap-region-to-cutbuffer
    (delete-region-to-buffer "garbage")
    (yank-from-cutbuffer)
    (save-window-excursion
	(temp-use-buffer "garbage")
	(beginning-of-file)
	(set-mark)
	(end-of-file)
	(delete-to-cutbuffer)
	(clean-up-cut-buffers)
    )
))

;----------------------------------------------------------------------
; Stop EMACS from writing temp buffer .CKP files everywhere
;----------------------------------------------------------------------

(defun (clean-up-cut-buffers
    (temp-use-buffer "garbage"
	(setq needs-checkpointing 0)
	(setq buffer-is-modified 0)
    )
    (temp-use-buffer "paste"
	(setq needs-checkpointing 0)
	(setq buffer-is-modified 0)
    )
    (temp-use-buffer "line"
	(setq needs-checkpointing 0)
	(setq buffer-is-modified 0)
    )
    (temp-use-buffer "word"
	(setq needs-checkpointing 0)
	(setq buffer-is-modified 0)
    )
    (temp-use-buffer "character"
	(setq needs-checkpointing 0)
	(setq buffer-is-modified 0)
    )
    (novalue)
))

;----------------------------------------------------------------------
; Specins Function
;----------------------------------------------------------------------

(defun (specins	    $i
    (setq $i (arg 1 "Decimal Value of ASCII Character: "))
    (insert-character (- $i ))
))

;----------------------------------------------------------------------
; Special definitions for added features
;----------------------------------------------------------------------

(defun (ctlchar-with-^
    (#enter-minor-mode "ctlchar-with-^"
	(message "Control characters are now displayed with ^." )
	(message "Control characters are now displayed in octal." )
    )
))

(defun (edt-set-tab-size
    (setq displayed-tab-size
	(arg 1 
	    (concat
		"Current tab size = " displayed-tab-size 
		"\tNew tab-size: ")
	)
    )
    (message "Tab size is now set to " displayed-tab-size ".")
))

(defun (set-left-margin
    (setq left-margin 
	  (arg 1 "Current left margin is " left-margin
	         "     New left margin: ")
    )
    (message "Left margin is now set to " left-margin ".")
))

(defun (set-right-margin
    (setq right-margin 
	  (arg 1 "Current right margin is " right-margin
	         "     New right margin: ")
    )
    (message "Right margin is now set to " right-margin ".")
))

(defun (set-scroll-step
    (setq scroll-step 
	  (arg 1 "Current scroll step is " scroll-step
	         "     New scroll step: ")
    )
    (message "Scroll step is now set to " scroll-step ".")
))

(defun (repeat-sequence-mode ; new minor mode!
    (#enter-minor-mode "&sequence-being-remembered" 0)
	(progn 
	       (message 
	   "Enter key sequence to be repeated, press this key again to quit."
	       )
	       (start-remembering)
	)
	(progn
	      (stop-remembering)
	      (setq $i (arg 1 "Number of times to repeat sequence: "))
	      (provide-prefix-argument $i (execute-keyboard-macro))
	)
))

(synonym-function "replace-string" "global-substitute")

(defun (set-srch-and-rep-variables	$outstr $instr
    (setq $outstr "off")
    (if (= 1 case-fold-search)
	(setq $outstr "on")
    )
    (setq $instr
	  (arg 1 
	       (concat "Ignore case in search currently is " $outstr
		       ".     Set it to: ")
	  )
    )
    (if (| (s= $instr "on") (s= $instr "1"))
	(setq case-fold-search 1)
	(setq case-fold-search 0)
    )
    (setq $outstr "off")
    (if (= 1 replace-case)
	(setq $outstr "on")
    )
    (setq replace-case
	(arg 1
	     (concat "Preserve case in replace currently is " $outstr 
		     ".     Set it to: ")
	)
    )
))
 
(defun (shift-screen-left
    (set-left-offset (+ displayed-tab-size left-offset))
))

(defun (shift-screen-right
    (set-left-offset (- left-offset displayed-tab-size))
))


(defun (not-supported
    (message "This command is not currently supported")
))

;----------------------------------------------------------------------
; Keypad Definitions for Advance/Backup Modes:
;----------------------------------------------------------------------

(defun (edt-advance
    (message "default direction: FORWARD")
    (bind-to-key "search-forward-next" "OR")	    ; PF3
    (bind-to-key "search-forward-query" "OPOR")	    ; Gold PF3
    (bind-to-key "beginning-of-next-line" #keypad-0)	    ; Keypad 0
    (bind-to-key "forward-word" #keypad-1)		    ; Keypad 1
    (bind-to-key "end-of-line-forward" #keypad-2)	    ; Keypad 2
    (bind-to-key "forward-character" #keypad-3)		    ; Keypad 3
    (bind-to-key "next-form-feed" #keypad-7)		    ; Keypad 7
    (bind-to-key "next-page" #keypad-8)			    ; Keypad 8
    (bind-to-key "srch-and-rep-string-forward" "OPOM")	; Gold Enter
    (setq global-mode-string "EDT Advance")
))

(defun (edt-backup
    (message "default direction: BACKWARDS")
    (bind-to-key "search-reverse-next" "OR")	    ; PF3
    (bind-to-key "search-reverse" "OPOR")           ; Gold PF3
    (bind-to-key "beginning-of-previous-line" #keypad-0)    ; Keypad 0
    (bind-to-key "backward-word" #keypad-1)		    ; Keypad 1
    (bind-to-key "end-of-line-backward" #keypad-2)	    ; Keypad 2
    (bind-to-key "backward-character" #keypad-3)	    ; Keypad 3
    (bind-to-key "previous-form-feed" #keypad-7)	    ; Keypad 7
    (bind-to-key "previous-page" #keypad-8)		    ; Keypad 8
    (bind-to-key "srch-and-rep-string-reverse" "OPOM")	; Gold Enter
    (setq global-mode-string "EDT Reverse")
))

;----------------------------------------------------------------------
; Terminal-specific things
;----------------------------------------------------------------------

    
(defun (quick-help
    (send-string-to-terminal "<[?25l[?3h[2J")
    (sit-for 6)
    (send-string-to-terminal "[1;1H(0lqqqqqwqqqqqwqqqqqwqqqqqwqqqqqk  lqqqqqqwqqqqqqwqqqqqqwqqqqqqk  lqqqqqqqqwqqqqqqqqqqqqqqqqqk  lqqqqqqqqwqqqqqqqqwqqqqqqqqwqqqqqqqqk(B")
    (send-string-to-terminal "[2;1H(0x(BW Cur(0x(BW Nam(0x(BW Mod(0x(BAppnd(0x(BVisit(0x  x(BSuspnd(0x(B Bol  (0x(BDel PW(0x(BTop  L(0x  x(B  Help  (0x(B     Compile     (0x(B  (0x(B Repeat (0x(B Line # (0x(BSrch&Rep(0x(B   ")
    (send-string-to-terminal "\n\n\n\n     ")
    (send-string-to-terminal "(0x(B")
    (send-string-to-terminal "[3;1H(0x(B[7mS Ctl[0m(0x(B[7mS Wrp[0m(0x(B[7mS Tab[0m(0x(B[7mS LM [0m(0x(B[7mS RM [0m(0x  (0x(B[7mShell [0m(0x(B[7mSpell [0m(0x(B[7mLocate[0m(0x(B[7mS Scrl[0m(0x(B  ")
    (send-string-to-terminal "(0x(B[7m  Help  [0m(0x(B[7m   Next  Error   [0m(0x(B  (0x(B[7m  Once  [0m(0x(B[7mColumn #[0m(0x(B[7mSet Srch[0m(0x(B[7m Graphx [0m(0x(B")
    (send-string-to-terminal "[4;1H(0mqqqqqvqqqqqvqqqqqvqqqqqvqqqqqj  mqqqqqqvqqqqqqvqqqqqqvqqqqqqj  mqqqqqqqqvqqqqqqqqqqqqqqqqqj  mqqqqqqqqvqqqqqqqqvqqqqqqqqvqqqqqqqqj(B")
    (send-string-to-terminal "[5;65H(0lqqqqqqqqwqqqqqqqqwqqqqqqqqk  lqqqqqqqqwqqqqqqqqwqqqqqqqqwqqqqqqqqk(B")
    (send-string-to-terminal "[6;65H(0x(BBuf List(0x(BIn File (0x(BRem Buf (0x(B  (0x(B[7m  Gold  [0m(0x(B  Help  (0x(BFind Nxt(0x(B Del L  (0x(B")
    (send-string-to-terminal "[7;65H(0x(B[7m DirEd  [0m(0x(B[7m In Buf [0m(0x(B[7mDel Buf [0m(0x(B  (0x(B[7m        [0m(0x(B[7m  Help  [0m(0x(B[7m  Find  [0m(0x(B[7m Und L  [0m(0x(B")
    (send-string-to-terminal "[8;65H(0tqqqqqqqqnqqqqqqqqnqqqqqqqqu  tqqqqqqqqnqqqqqqqqnqqqqqqqqnqqqqqqqqu(B")
    (send-string-to-terminal "[9;65H(0x(B Select (0x(BPrev Wnd(0x(BNext Wnd(0x(B  (0x(B  Page  (0x(B  Sect  (0x(B Append (0x(B Del W  (0x(B")
    (send-string-to-terminal "[10;65H(0x(B[7m BufEd  [0m(0x(B[7m  1Wnd  [0m(0x(B[7mSplt Wnd[0m(0x(B  (0x(B[7m Command[0m(0x(B        (0x(B[7m Replace[0m(0x(B[7m Und W  [0m(0x(B")
    (send-string-to-terminal "[11;65H(0mqqqqqqqqnqqqqqqqqnqqqqqqqqj  tqqqqqqqqnqqqqqqqqnqqqqqqqqnqqqqqqqqu(B")
    (send-string-to-terminal "[12;74H(0x(B   Up   (0x(B           (0x(B Advance(0x(B Backup (0x(B  Cut   (0x(B Del C  (0x(B")
    (send-string-to-terminal "[13;74H(0x(B[7m Enlarg [0m(0x(B           (0x(B[7m Bottom [0m(0x(B[7m  Top   [0m(0x(B[7m Paste  [0m(0x(B[7m Und C  [0m(0x(B")
    (send-string-to-terminal "[14;65H(0lqqqqqqqqnqqqqqqqqnqqqqqqqqk  tqqqqqqqqnqqqqqqqqnqqqqqqqqnqqqqqqqqu(B")
    (send-string-to-terminal "[15;65H(0x(B  Left  (0x(B  Down  (0x(B Right  (0x(B  (0x(B  Word  (0x(B  Eol   (0x(B  Char  (0x(B        (0x(B")
    (send-string-to-terminal "[16;65H(0x(B[7m < Shft [0m(0x(B[7m Shrink [0m(0x(B[7m Shft > [0m(0x(B  (0x(B[7mChngcase[0m(0x(B[7m Del Eol[0m(0x(B[7m Specins[0m(0x(B Enter  (0x(B")
    (send-string-to-terminal "[17;65H(0mqqqqqqqqvqqqqqqqqvqqqqqqqqj  tqqqqqqqqvqqqqqqqqnqqqqqqqqu        x(0")
    (send-string-to-terminal "[18;95H(0x(B      Line       (0x(B  Mark  (0x(B[7m  Subs  [0m(0x(B")
    (send-string-to-terminal "[19;95H(0x(B[7m    Open Line    [0m(0x(B[7mExchange[0m(0x(B        (0x(B")
    (send-string-to-terminal "[20;95H(0mqqqqqqqqqqqqqqqqqvqqqqqqqqvqqqqqqqqj(B")
    (send-string-to-terminal "[22;8HPress the space bar to go back to the edit mode.")

;    (message
;	"For more complete help, return to edit mode and press the PF2 key."
;    )
    (while (!= 32 (get-tty-character))
	(sit-for 0)
    )
    (send-string-to-terminal "[2J[?3l[?25h")
    (sit-for 6)
    (redraw-display)
))

;----------------------------------------------------------------------
; Key Definitions for the VT100 Keypad
;----------------------------------------------------------------------

(synonym-function "local-bind-to-key"	"#lb")

(define-keymap "edt")
(with-local-map "edt"
;    (#lb "edt-help-initialize"		"\eOQ")		; PF2
    (#lb "delete-line-save"		"\eOS")		; PF4
    (#lb "edt-advance"			#keypad-4)
    (#lb "edt-backup"			#keypad-5)
    (#lb "delete-to-cutbuffer"		#keypad-6)
    (#lb "append-to-cutbuffer"		#keypad-9)
    (#lb "set-mark"			#keypad-period)
    (#lb "delete-next-character-save"	#keypad-comma)
    (#lb "delete-next-word-save"	#keypad-minus)
    (#lb "not-supported"		"\eOM")		; Enter
    (#lb "@edt-gold-keymap"		"\eOP")
)

(define-keymap "@edt-gold-keymap")
(with-local-map "@edt-gold-keymap"
;    (#lb "edt-help-initialize"		"\eOQ")		; Gold PF2
    (#lb "undelete-line"		"\eOS")		; Gold PF4

    (#lb "newline-and-backup"		#keypad-0)
    (#lb "case-region-invert"		#keypad-1)
    (#lb "kill-to-end-of-line-save"	#keypad-2)
    (#lb "specins"			#keypad-3)
    (#lb "end-of-file"			#keypad-4)
    (#lb "beginning-of-file"		#keypad-5)
    (#lb "yank-from-cutbuffer"		#keypad-6)
    (#lb "execute-extended-command"	#keypad-7)
    (#lb "not-supported"		#keypad-8)
    (#lb "swap-region-to-cutbuffer"	#keypad-9)
    (#lb "exchange-dot-and-mark"	#keypad-period)
    (#lb "undelete-character"		#keypad-comma)
    (#lb "undelete-word"		#keypad-minus)
)

;----------------------------------------------------------------------
; Key definitions for the vt200 keypad
;----------------------------------------------------------------------

(with-local-map "edt"
    (#lb "previous-line"			#key-up)
    (#lb "next-line"				#key-down)
    (#lb "forward-character"			#key-right)
    (#lb "backward-character"			#key-left)
    (#lb "list-buffers"				#key-find)
    (#lb "insert-file"				#key-insert)
    (#lb "delete-window"			#key-remove)
    (#lb "switch-to-buffer"			#key-select)
    (#lb "previous-window"			#key-prev)
    (#lb "next-window"				#key-next)
    (#lb "write-current-file"			#key-f6)
    (#lb "write-named-file"			#key-f7)
    (#lb "write-modified-files"			#key-f8)
    (#lb "append-to-file"			#key-f9)
    (#lb "visit-file"				#key-f10)
    (#lb "pause-emacs"				#key-f11)
    (#lb "edt-beginning-of-line"		#key-f12)
    (#lb "delete-previous-word-save"		#key-f13)
    (#lb "line-to-top-of-window"		#key-f14)
    (#lb "quick-help"				#key-help)
    (#lb "compile-it"				#key-do)
    (#lb "toggle-repeat-sequence"		#key-f17)
    (#lb "goto-line"				#key-f18)
    (#lb "global-substitute"			#key-f19)
    (#lb "not-supported"			#key-f20)
)

; Now for the high-level commands
; 
(with-local-map "@edt-gold-keymap"
    (#lb "enlarge-window"		#key-up)
    (#lb "shrink-window"		#key-down)
    (#lb "shift-screen-right"		#key-right)
    (#lb "shift-screen-left"		#key-left)
    (#lb "dired"			#key-find)
    (#lb "yank-buffer"			#key-insert)
    (#lb "delete-current-buffer"	#key-remove)
    (#lb "edit-buffer-list"		#key-select)
    (#lb "delete-other-windows"		#key-prev)
    (#lb "split-current-window"		#key-next)
    (#lb "ctlchar-with-^"		#key-f6)
    (#lb "wrap-long-lines"		#key-f7)
    (#lb "displayed-set-tab-size"	#key-f8)
    (#lb "set-left-margin"		#key-f9)
    (#lb "set-right-margin"		#key-f10)
    (#lb "shell"			#key-f11)
    (#lb "spell"			#key-f12)
    (#lb "locate"			#key-f13)
    (#lb "set-scroll-step"		#key-f14)
    (#lb "quick-help"			#key-help)
    (#lb "next-error"			#key-do)
    (#lb "execute-keyboard-macro"	#key-f17)
    (#lb "move-to-column"		#key-f18)
    (#lb "set-srch-and-rep-variables"	#key-f19)
    (#lb "#term-graphics-mode"		#key-f20)
)

;----------------------------------------------------------------------
; General Key Definitions
; (Include ^H and ^J for those poor souls on vt100's)
;----------------------------------------------------------------------

(with-local-map "edt"

    ; Define all keys that insert themselves.
    ; 
    (local-rebind "self-insert"	    "self-insert")
    (local-rebind "digit"	    "digit")
    (#lb "self-insert"			"\t")		; TAB

    (#lb "exit-emacs"			"\^C")
    (#lb "vt100-edt-kp-mode"		"\^E")
    (#lb "edt-beginning-of-line"	"\^H")
    (#lb "delete-previous-word"		"\^J")
    (#lb "#lb"				"\^K")
    (#lb "newline"			"\^M")
    (#lb "describe-bindings"		"\^P")
    (#lb "redraw-display"		"\^R")
    (#lb "redraw-display"		"\^W")
    (#lb "exit-emacs"			"\^Y")
    (#lb "execute-extended-command"	"\^Z")
    (#lb "delete-previous-character-save" "\^?")	; delete
)

;----------------------------------------------------------------------
; Initialize VT200 EDT and get cracking...
;----------------------------------------------------------------------

(message-for 30 "Welcome to the muddcs/Unipress Emacs EDT emulator V2.0")
(message-for 0 "Use ESC-x edt to turn the edt emulator on.")
