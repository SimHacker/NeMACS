; sun.ml    Keys, mouse, fonts for Sun Microsystems workstation console
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This package supports the Sun bitmap display in the following
; environments:
; 
;	Terminal emulator (full-screen) mode outside of Suntools
; 
;	Terminal emulator window under Suntools
; 
;	Graphics window (full-screen) outside of Suntools
; 
;	Graphics window under Suntools
; 
; Functions marked as "Sunwindows only" are available only when running
; under a graphics window -- they are not available when running on the
; full-screen terminal emulator or within a SunTools tty emulator
; subwindow.  Functions marked as "Suntools only" are available only when
; running in a graphics window or terminal emulator window under Suntools.
; (In the latter case, the operations are done by sending escape sequences
; that are interpreted by the terminal emulator.)
; 
; Note that mouse buttons do different things when the mouse cursor lies in
; a modeline than when it does not.  The mouse cursor has a different shape
; when it lies in a modeline.  Mouse buttons may be modified by SHIFT,
; CTRL, and META.  Use list-mouse-keys to see what the mouse keys are bound
; to at any time.  (See mouse.ml for more details.)
; 
; select-dot-to-mouse	grabs the text between dot and the position of the
;			mouse cursor into the SunWindows selection buffer.
;			This is used to cut-and-paste between other (possibly
;			non-Emacs) windows.  (Sunwindows only)
; 
; insert-selection-at-mouse inserts the contents of the SunWindows selection
;			    buffer at the current position of the mouse.
;			    (Sunwindows only)
; 
; make-iconic		shrinks to an icon the window in which Emacs is running
;			(Suntools only)
; 
; make-fullsize		restores from icon to fullsize the window in which
;			Emacs is running
;			(Suntools only)
; 
; The following are not defined in this file but are useful on the Sun:
; 
; dot-to-mouse		move dot to position of mouse
; 
; mark-to-mouse		set mark at position of mouse
; 
; drag-dot		forces Emacs cursor to follow the mouse cursor as
;			it moves around on the screen as long as the mouse
;			button that invoked it is held down.
; 
; drag-text		slides the text in the window to follow the
;			mouse cursor as long as the mouse button that
;			invoked it is held down.
; 
; drag-modeline		works only when mouse lies in a modeline.  Resizes
;			the window so the modeline follows the mouse button
;			as long as it is held down.
; 
; describe-mouse-word	invoke describe-word-in-buffer on word under the
;			mouse (see desword.ml)
; 
; list-mouse-keys	displays list of mouse key bindings.  See mouse.ml
;			for more details.
;			(SunWindows only)
; 
; list-open-fonts	displays list of available fonts in a typeout
;			window.  You can recursive-edit the typeout window
;			and hit mouse-left on a font name to change the
;			font used by the Emacs session to that font.  (See
;			font.ml for more details.)
;			(SunWindows only)
; 
; session-font		Changes the font used by the session to the font
;			whose name is given.
; 
; VARIABLES
; 
; confirm-use-menu	if nonzero, confirm uses menus to ask for yes/no.
;			(see menu.ml).
; 
; track-mouse-window	if nonzero, Emacs cursor tries to move into the
;			window in which the mouse cursor lies as the mouse
;			is moved around.  The Emacs cursor will not move
;			around with the mouse; it just sits on the location
;			of dot in the window.  (See drag-dot in mouse.ml
;			for a way to make dot follow the mouse cursor.)
; 
; BUGS
;   SunWindows menus often appear in the wrong place if invoked by confirm
; before any mouse buttons have been pushed.
; 
; SEE ALSO
;   mouse.ml	generic mouse support
;   font.ml	generic font support
;   menu.ml	generic menu support
;----------------------------------------------------------------------

;======================================================================
; Special key definitions
;----------------------------------------------------------------------

(#define-special-keys
    (define-key "#key-L1"   "\e[192z"   "L1")				; stop
    (define-key "#key-L2"   "\e[193z"   "L2")				; again
    (define-key "#key-L3"   "\e[194z"   "L3"	"edit-subsystem-options")
									; props
    (define-key "#key-L4"   "\e[195z"   "L4"	"undo")			; undo
    (define-key "#key-L5"   "\e[196z"   "L5"	"nothing")		; front
    (define-key "#key-L6"   "\e[197z"   "L6"	"copy-region-to-killbuffer")
									; copy
    (define-key "#key-L7"   "\e[198z"   "L7"	"nothing")		; open
    (define-key "#key-L8"   "\e[199z"   "L8"	"yank-from-killbuffer")	; paste
    (define-key "#key-L9"   "\e[200z"   "L9"	"search-forward")	; find
    (define-key "#key-L10"  "\e[201z"   "L10"	"delete-to-killbuffer")	; cut

    (define-key "#key-help" "\e[207z" "HELP"	"help")

    (define-key "#key-R1"   "\e[208z"   "R1"    "expand-mlisp-word")
    (define-key "#key-R2"   "\e[209z"   "R2"    "scroll-one-line-up")
    (define-key "#key-R3"   "\e[210z"   "R3"    "list-open-fonts")
    (define-key "#key-R4"   "\e[211z"   "R4"	"dot-to-left-margin")
    (define-key "#key-R5"   "\e[212z"   "R5"	"scroll-one-line-down")
    (define-key "#key-R6"   "\e[213z"   "R6"	"dot-to-right-margin")
    (define-key "#key-R7"   "\e[214z"   "R7"    "nothing"	"#keypad-7")
    (define-key "#key-R8"   "\e[A"	"R8"    "nothing"	"#keypad-8")
    (define-key "#key-R9"   "\e[216z"   "R9"    "nothing"	"#keypad-9")
    (define-key "#key-R10"  "\e[D"	"R10"   "nothing"	"#keypad-4")
    (define-key "#key-R11"  "\e[218z"   "R11"   "nothing"	"#keypad-5")
    (define-key "#key-R12"  "\e[C"	"R12"   "nothing"	"#keypad-6")
    (define-key "#key-R13"  "\e[220z"   "R13"   "nothing"	"#keypad-1")
    (define-key "#key-R14"  "\e[B"	"R14"   "nothing"	"#keypad-2")
    (define-key "#key-R15"  "\e[222z"   "R15"   "nothing"	"#keypad-3")

    (define-key "#key-F1"   "\e[224z"   "F1")
    (define-key "#key-F2"   "\e[225z"   "F2")
    (define-key "#key-F3"   "\e[226z"   "F3")
    (define-key "#key-F4"   "\e[227z"   "F4")
    (define-key "#key-F5"   "\e[228z"   "F5")
    (define-key "#key-F6"   "\e[229z"   "F6")
    (define-key "#key-F7"   "\e[230z"   "F7")
    (define-key "#key-F8"   "\e[231z"   "F8")
    (define-key "#key-F9"   "\e[232z"   "F9")
    (define-key "#key-F10"  "\e[233z"   "F10")
    (define-key "#key-F11"  "\e[234z"   "F11")
    (define-key "#key-F12"  "\e[235z"   "F12")
)

; key names that are synonyms
;
(map-standard-key #key-up	    #key-R8)
(map-standard-key #key-down	    #key-R14)
(map-standard-key #key-right	    #key-R12)
(map-standard-key #key-left	    #key-R10)

;======================================================================
; Setup Sun-specific mouse, font, menu support
;----------------------------------------------------------------------

; See if we are running under Sunwindows.  If we are, define some
; Sunwindows-specific functions, and, in turn, define Suntools functions if
; we are under Suntools as well.  (We can only be in Suntools if we are in
; SunWindows but not vice-versa; Suntools is really just an application
; that uses SunWindows.)  If we are not under SunWindows, we must be either
; using the display in full-screen terminal emulator mode, or be running in
; a SunTools tty emulator window.  NOTE:  This code relies on the TrmSun
; driver defining certain variables or not depending on whether we are in
; SunWindows or SunTools.  This is a crock; the driver should define
; separate variables intended only for that purpose.
;
(if (> display-is-bitmap 0)

    ; Sunwindows interface functions
    ;
    (progn
	; generic font support -- see font.ml
	(setq-default font-dir "/usr/lib/fonts/fixedwidthfonts/")
	; allow '.' to be part of font file name
	(use-syntax-table "font-name"
	    (modify-syntax-entry "w    .")
	)

	; generic mouse support
	(load "mouse.ml")

	(if (is-bound sun-menu-selection-number)
	    (progn
		(defun (system-menu   $i $arg $title
		    (setq $title (arg 1))
		    (temp-use-buffer "*menu*"
			(erase-buffer)
			(insert-string "(sun-menu \"" $title
			    "\" mouse-x mouse-y mouse-button-number\n")
		    )
		    (setq $i 2)
		    (while (< $i (nargs))
			(setq $arg (arg $i))
			(temp-use-buffer "*menu*"
			    (end-of-file)
			    (insert-string "\"" $arg "\"\n")
			)
			(+= $i 2)
		    )
		    (temp-use-buffer "*menu*"
			(end-of-file)
			(insert-string ")\n")
			(setq menu-selection-string (execute-mlisp-buffer))
		    )
		    (setq menu-selection-number sun-menu-selection-number)
		    (arg (+ (* 2 sun-menu-selection-number) 1))
		))
		(setq-default mouse-button-number 3)
;		(mouse-to-dot)
		; Synonyms for compatibility with Sun''s names for these functions
		(synonym-function "sun-menu" "suntools-menu")
		(synonym-variable "sun-menu-selection-number"
						"suntools-menu-selection-number")
	    )
	)
	; Sun-specific mouse keybindings
;	(bind-to-key "insert-selection-at-mouse"    #mouse-shift-right)
;	(bind-to-key "select-dot-to-mouse"	    #mouse-right)

	(if (is-function-bound "sun-get-selection")
	    (progn
		(defun (insert-selection-at-mouse
		    (dot-to-mouse
			(sun-get-selection))
		))

		(defun (select-dot-to-mouse
		    (mark-to-mouse)
		    (sun-set-selection)
		    (message "Selected text between dot and mouse.")
		))
		; Synonyms for compatibility with Sun''s names for these functions
		(synonym-function "sun-get-selection" "get-suntools-selection")
		(synonym-function "sun-set-selection" "set-suntools-selection")
	    )
	)
    )

    ; If we''re not in Sunwindows, we must either be in a Sun tty emulator
    ; window or using the console in full-screen mode.  Normally in this
    ; case we''ll be using the "full-screen" part of the TrmSun terminal
    ; driver (see D.term/Trm.c).  If the driver wasn''t compiled in or it
    ; decided it couldn't run for some reason (there's no reason why it
    ; shouldn't), then we'll be using the termcap driver (TrmTERM.c).  That
    ; driver doesn''t know how to do multi-line inserts/deletes, so
    ; we force use-ins/del-line/char to zero.  (If we didn''t, text on the
    ; screen would slowly float up and down as lines were inserted and
    ; deleted...)
    ;
    (if in-window-manager
	; in suntools
	(progn
	    (if (! (is-bound &icon-file))
		(setq-default &icon-file 
				"/usr/include/images/chesstool.icon"))
	    (declare-global terminal-init-string terminal-deinit-string)
	    (defun (#sun-read-tty-report $c $lc $a
		(setq $a "")	; coerce to string so concat will work
		(while (! (& (= (setq $c (get-tty-character)) 0x5c) ; backwhack
			     (= $lc '\e')
			  )
			)
		    (if (= $c '\^G')
			(error-message 
			    "Aborted reading report from tty window."))
		    (setq $a (concat $a (char-to-string $c)))
		    (setq $lc $c)
		)
		; tack on the last character read (the backwhack)
		(setq $a (concat $a (char-to-string $c)))
		$a
	    ))

	    ; build init string to set tool and icon headers
	    (defun (#terminal-setup-hook
		(send-string-to-terminal "\e[20t")
		(setq terminal-deinit-string (#sun-read-tty-report))
		(send-string-to-terminal "\e[21t")
		(setq terminal-deinit-string
		    (concat terminal-deinit-string
			 (#sun-read-tty-report)))
		(setq terminal-init-string
		    (concat
			"\e]l" (full-emacs-version) "\e\\"  ; "
			"\e]LEmacs\e\\"			    ; "
			"\e]I" &icon-file "\e\\"	    ; "
		    )
		)
		(send-string-to-terminal terminal-init-string)
	    ))
	    (defun (#terminal-reset-hook
		; store old tool and icon headers to be reset on exit
		(send-string-to-terminal terminal-deinit-string)
	    ))
	    (defun (make-iconic
		(send-string-to-terminal "\e[2t")
	    ))
	    (defun (make-fullsize
		(send-string-to-terminal "\e[1t")
	    ))
	)
	; else not in suntools -- using full-screen terminal emulator
;	(setq-default use-ins/del-line/char 0)
    )
)

(novalue)
