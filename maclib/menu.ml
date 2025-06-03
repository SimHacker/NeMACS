; menu.ml	general MLisp menu interface
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This package implements general menu operations for all systems.  Window
; system support packages can define their own menu interface and install it
; as the default.  For example, on the Sun, menus are implemented using
; standard SunWindows menus.
; 
; On systems without special menu support, the menu function uses a default
; method which works on all terminals.  You must explicitly load menu.ml
; yourself on such systems; it is not automatically loaded.  This default
; method displays the menu choices in a transient window, with the menu
; title in the modeline.  You can use whatever method you normally would
; (including arrow keys) to move the cursor to the line you want, and type
; RETURN to choose that item.  Type ^G to abort the menu without choosing
; anything.
;
; Loading this package sets up a #confirm-hook so that the confirm function
; will use menus to ask for yes/no answers (see common.ml$confirm).  If you
; don't want this, set confirm-use-menu to 0 to make confirm use its
; default action, which is to ask the question and read the answer from the
; minibuffer.
; 
; The system-specific file is expected to define the function "system-menu"
; in terms of whatever primitives its driver provides.  If it does not, the
; default method will be used.  To use the default method even if
; system-menu is defined, set use-default-menu-style nonzero.
; 
; FUNCTIONS
; 
;   menu	displays a menu and reads a choice from the user.  It
; 		executes the corresponding action with dot positioned where
; 		it was when menu was called.  If the system package (eg
; 		sun.ml) didn't define its own system-menu, then use the
; 		default one.  This invokes the function "system-menu", if
; 		the system-specific package defined it, or default-menu,
; 		which uses a transient window and works on all terminals.
; 
;   point-menu	moves dot to the position of the pointing device, as given
; 		by menu-point-hook, and invokes menu.  The menu-point-hook
; 		moves dot to the place where the menu action should be
; 		executed.  When the mouse is active, this will be the point
; 		where the mouse was.
;
;   menu-window-operations  performs on the current window an operation
;			    selected from a menu
;
;   menu-buffer-operations  performs on the current buffer an operation
;			    selected from a menu
; 
; VARIABLES
; 
;   confirm-use-menu	if nonzero, confirm uses menus to ask for yes/no.
;			(see common.ml$confirm).
; 
;   use-default-menu-style  if nonzero, forces the use of the default 
;			    style of generic menus, even if the system has
;			    its own specialized menu interface.
; 
; SEE ALSO
;   sun.ml
;   point.ml
; 
; LATER
;   Define a subsystem "menu", in which the point-select-hook is some function
;   that performs the menu-choice.  A static menu is simply a buffer left in a
;   window somewhere that may be moused, or typed into.  (A menubar is a
;   special case of this.)  A dynamic menu is just a menu buffer displayed in
;   a typeout window, or some similar breed of transient window.
; 
;   Extend the generic menu mechanism to accept typed abbreviations to
;   make selections and to allow for accepting such a selection without
;   actually popping up a menu.  This would be good for what "help" now
;   does.  Perhaps this should be done by wrapping "menu" inside a
;   higher-level "get-tty-choice".
;   
;----------------------------------------------------------------------

;----------------------------------------------------------------------
; These are the main entry points called by clients of the menu package.
;----------------------------------------------------------------------

(defun (menu
    (if (|  (! (is-function-bound "system-menu"))
	     use-default-menu-style)
	    (pass-mlisp-args 1 -1 (default-menu))
	(pass-mlisp-args 1 -1 (system-menu))
    )
))

; point-menu invokes menu with dot where &menu-point-hook leaves it
; 
(defun (point-menu
    (save-command-context)
    ; We have to save the command context on entry to the minibuffer,
    ; or dot will move out of it in between commands.
;    (set-minibuf-entry-hook "save-command-context"
;    (save-excursion
	(funcall &menu-point-hook)
	(pass-mlisp-args 1 -1 (menu))
;    )
;    )
))


;----------------------------------------------------------------------
; hooks to make confirm use a menu (see common.ml$confirm)
;----------------------------------------------------------------------

; return 1 if "yes" chosen, 0 if "no" or menu aborted or other error
(defun (menu-confirm	$is-y
    (error-occurred
	(setq $is-y
	    (= 1 (menu (arg 1)
		     "Yes... go ahead and do it"	1
		     "No... don't do it"		0
		)
	    )
	)
    )
    $is-y
))

; common.ml$confirm calls #confirm-hook if it is defined.  If it returns 1
; or 0, that value will in turn be returned by confirm.  If #confirm-hook
; returns -1, confirm will use the default confirmation method (asking in
; the minibuffer).
; 
(defun (#confirm-hook
    (if confirm-use-menu
	(menu-confirm (arg 1))
	-1			    ; tell confirm to use default method
    )
))
    
;----------------------------------------------------------------------
; Default menu function for systems that do not have special menu support.
; This displays the menu in a transient editor window.
;----------------------------------------------------------------------

(defun (default-menu
    (if (bit& 2 use-default-menu-style)
	(pass-mlisp-args 1 -1 (default-tty-menu))
	(pass-mlisp-args 1 -1 (default-editor-menu))
    )
))

(defun (default-editor-menu $i $arg $title
	transient-edit-recursive    transient-pop-up-frame

    (setq $title (arg 1))
    (temp-use-buffer "*menu*"
	(erase-buffer)
    )
    ; insert even-numbered args starting with arg 2
    (while (< (+= $i 2) (nargs))
	(setq $arg (arg $i))
	(temp-use-buffer "*menu*"
	    (end-of-file)
	    (insert-string $arg "\n")
	)
    )
    (setq transient-edit-recursive 1)
    (setq menu-selection-number -1)
    (#start-editor-window "*menu*"
	(#kbd-menu-editor)
	(setq @editor-object-description (concat
	    " -- " $title " -- "
	))
	(setq-default &menu-selection-dot 0)
	(beginning-of-file)
    )
    (if (> menu-selection-number 0)
	(arg (+ (* 2 menu-selection-number) 1))
    )
))

(defun (default-tty-menu
    $cm-i $cm-selection $cm-buf
    (save-window-excursion
	(top-window)
	(previous-window)
	(if (= (current-window) (mini-window)) (previous-window)) ; yuk
	(split-window-nicely)
	(use-scratch-buffer
	    (use-old-buffer (setq $cm-buf (current-buffer-name)))
	    (while (< (+= $cm-i 2) (nargs)) (insert-string (arg $cm-i) "\n"))
	    (use-scratch-buffer
		(erase-buffer)
		(yank-buffer $cm-buf)
		(mark-whole-buffer)
		(case-region-lower)
		(if (error-occurred $cm-lbuf
			(setq $cm-lbuf (current-buffer-name))
			(temp-use-buffer $cm-buf
			    (setq mode-line-format
				(concat (arg 1)
				    " -- enter selection or ^G to abort."))
			    (or-window-flags 16)
			    (provide-prefix-argument
				(- (current-line-number) (window-height) 1)
				(enlarge-window))
			    (beginning-of-file)
			    (line-to-top-of-window)
			    (guard-window)
			    (goto-window (mini-window))
			    (or-window-flags 4)
			    (setq $cm-selection
				(get-tty-word "--> " $cm-lbuf))))
		    0
		    (progn
			(beginning-of-file)
			(search-forward $cm-selection)
			(setq $cm-i (+ 1 (* 2 (current-line-number)))))))))
    (arg $cm-i)
))

(defun (#kbd-menu-editor
    (#enter-subsystem "#kbd-menu-editor"
	(progn
	    (use-local-map "@kbd-menu-keymap")
	    
	    (set-point-select-hook		"#menu-end")
	    
	    (setq @editor-exit-action		"#menu-end")
	    (setq @editor-abort-action		"#menu-abort")
	    (setq @editor-exit-description	"choose")
	    ;    (setq @editor-abort-description	"avoid all choices")
	    
	    (#do-point-keybindings)
	    
	    (setq @editor-description (concat
"You are being asked to choose one of the items displayed in this menu.\n"
"Use whatever keys you normally would (including arrow keys) to move\n"
"the cursor from line to line.\n"
"Type %w" @editor-exit-action
" to choose the item on which the cursor now lies.\n"
"Type %w" @editor-abort-action
" to abort the menu without choosing anything.\n"
	    ))
	)
    )
))

(defun (#menu-abort
    (message-for 0 "Menu selection aborted.")
    (#editor-abort)
))

(defun (#menu-end
    (setq-default &menu-selection-dot (dot))
    (if &menu-selection-dot
	(goto-character &menu-selection-dot)
    )
    (setq menu-selection-number (current-line-number))
    (mark-line)
    (setq menu-selection-string (region-to-string))
    (#editor-exit)
))



;======================================================================
; Load-time initialization
;----------------------------------------------------------------------

(with-local-map	    "@kbd-menu-keymap"
(local-rebind "point-select"	"#menu-end")
(local-bind-to-key "#menu-end"	"\r")
(local-bind-to-key "describe-editor-subsystem" "?")
)

(setq-option-default	confirm-use-menu		0)
(setq-option-default	use-default-menu-style		0)

(setq-default menu-selection-number 0)
(setq-default menu-selection-string "")

;================================================================
; support for code generated by the menu compiler.
;----------------------------------------------------------------
(setq-option-default menu-search-list		"info")
(setq-option-default #emacs-main-menu		"emacs")
(setq-option-default #emacs-main-menu-file	"main-menu")

(setq-option-default #menu-mlisp-prefix		"menu|")
(setq-option-default #menu-cond-tag		"@#")
(setq-option-default #menu-ps-file		"ps/menu-defs.ps")
(setq-option-default #menu-mlisp-file		"maclib/menu-defs.ml")
(setq-option-default #menu-bindings-file	"maclib/menu-keys.ml")
(setq-option-default #menu-ps-scratch-buf	"*menu-tree-ps*")
(setq-option-default #menu-mlisp-scratch-buf	"*menu-tree-mlisp*")
(setq-option-default #menu-bindings-scratch-buf	"*menu-tree-bindings*")

; Menu "keys" are sequences sent when the user selects a menu choice.
; They are treated the same way special keyboard keys are, so you can
; ask for help on them, rebind them, etc.  
; 
(define-keymap "@menu-keymap")
(define-keymap "@menu-point-keymap")

(use-local-map "@menu-point-keymap"
    (set-local-keymap-hook "#to-mouse-context")
)

(bind-to-key "@menu-keymap"	    "\e[m")
(bind-to-key "@menu-point-keymap"   "\e[p")

(defun (list-menu-keys
    (#list-keys "*menu-keys*" (interactive))
))

; #define-menu-keys is just like #define-special-keys, except that it stores
; the key definitions in *menu-keys* instead of *special-keys*.
; 
(defun (#define-menu-keys  %special-key-buffer
    (setq %special-key-buffer "*menu-keys*")
    (temp-use-buffer %special-key-buffer
	(erase-buffer))
    (progn-args 1)
))

; define the key label variables, whose values are the raw strings

(#define-menu-keys
    (define-key "#menu"			    "\e[m"	"Menu")
    (define-key "#menu-point"		    "\e[p"	"MenuPoint")
)

;----------------------------------------------------------------
; The following allow things in display server to go to a menu and to a
; particular key in that menu by sending keystrokes.
; 

; goto-menu <menu-name> visits the info node that stores the given menu.
; 
(defun (goto-menu &gm-index &gm-prefix &gm-name
    (setq &gm-name (arg 1 ": goto-menu "))
    (setq &gm-index (index &gm-name ":"))
    (setq &gm-prefix (substr &gm-name 0 (- &gm-index 1)))
    (setq &gm-name (substr &gm-name (+ &gm-index 1) -1))
    (info-go-node (concat "(" &gm-prefix ")" &gm-name))
))
	       
; goto-menu-key <item> moves dot to the given menu item in the info node in
; the current buffer.
; 
(defun (goto-menu-key &gmk-name
    (setq &gmk-name (arg 1 ": goto-menu-key "))
    (beginning-of-file)
    (search-forward (concat "* " &gmk-name ":"))
    (beginning-of-line)
))
	       
(defun (%menu-key
    (push-back-string (concat "\e[m" (arg 1) "\n"))
))

(defun (%point-menu-key
    (push-back-string (concat "\e[p" (arg 1) "\n"))
))

(define-key "#menu-go"		"\e[ms"		"MenuGo"    "goto-menu")
(define-key "#menu-key"		"\e[mk"		"MenuKey"   "goto-menu-key")


;======================================================================
; Cheap panel stuff
;----------------------------------------------------------------------

; A cheap panel is a text file formatted as follows:
;
;   <label>	| <action>
;   <label>	| <action>
;
;
; <label> is a label string that will be shown to the user
; 
; <action> is one of the following:
; 
;   string constant	interpreted as input keystrokes
;   MLisp expr		executed
; 

(if (! (is-bound #wf-nomodeline))
    (load "window.ml")
)

(defun (cheap-panel-mode
    (save-excursion
	(mark-whole-buffer)
	(fit-frame-to-region)
    )
    (set-frame-client-size 32 0)
    (setq displayed-tab-size 31)
    (setq wrap-long-lines 0)
    (set-point-select-hook "#cheap-panel-select")
    (set-window-flags (bit| (set-window-flags) #wf-nomodeline))
))

(defun (#cheap-panel-select $s	$c
    (save-excursion
	(beginning-of-line)
	(re-search-forward "|[ \t]*")
	(set-mark)
	(setq $c (following-char))
	(end-of-line)
	(setq $s (region-to-string))
    )
    (restore-command-context)
    (if (= $c '\"')
	    (execute-string (execute-mlisp-string $s))
	(= $c '(')
	    (execute-mlisp-string $s)
	(= $c '{')
	    (send-string-to-terminal " " $s " exec ")
    )
))

; 
; 
; 

(defun (switch-to-buffer-menu
    (temp-use-buffer "*buffer-menu*"
	(erase-buffer)
	(list-buffer-names)
	(for-each-line-in-buffer
	    (beginning-of-line)
	    (set-mark)
	    (end-of-line)
	    (if (& (! prefix-argument-provided)
		   (buffer-is-scratch (region-to-string)))
		(erase-region)))
	(beginning-of-file)
	(error-occurred (re-replace-string "^\n" ""))
	(beginning-of-file)
	(error-occurred (re-replace-string "^.+$" "\t\"&\"\t\"&\""))
	(beginning-of-file)
	(insert-string
	    "(switch-to-buffer (menu \"Buffer Menu\"\n")
	(end-of-file)
	(insert-string "))")
	(execute-mlisp-buffer)
    )
))


;----------------------------------------------------------------------
; test stuff below this line may be deleted with no ill effects
;----------------------------------------------------------------------

; (defun (test-menu $rv
;    (setq $rv (menu "what do you perceive?"
; 		    "spam"	(current-date)
; 		    "brains"	(users-full-name)
; 	      )
;    )
;    (message "  " menu-selection-number   ":  " menu-selection-string 
; 	     "     --yields-->\t" $rv
;    )
; ))
