; menucom.ml	general MLisp menu compiler
;
;		Copyright (c) 1988,1989 UniPress Software, Inc.
; 
; This package implements a menu compiler which generates MLisp (menu ...)
; calls and custom PS code from an info tree describing a menu hierarchy.

; Menu compiler

(load "menu.ml")

(defun (make-menu-template
  (beginning-of-file)
  (error-occurred (replace-string "\n[body]\n" ""))
  (if (error-occurred (search-forward "* menu:"))
      (progn (end-of-file)
	     (insert-string "\n* menu:")
      )
  )
  (set-mark)
  (end-of-file)
  (erase-region)
  (insert-string "\n\n* CompileMenu::\n* LoadMenu::\n* ShowMenu::\n\n")
  (insert-string
"------------------------------------------------------------------------\n")
  (set-mark)
  (insert-string "* Beep:     bind:       beep\n")
  (insert-string "* Mark:     bindpoint:  set-mark\n")
  (insert-string "* NeWS:     type:       NeWS\n")
  (insert-string "* Pop:      popmsg:     Pop!\n")
  (insert-string "* Time:     call:       (roundclock)forkunix\n")
  (insert-string "* Root:     literal:    rootmenu\n")
  (insert-string "* Emacs:    emacs:\n")
  (insert-string
"------------------------------------------------------------------------\n")
  (previous-line)
  (exchange-dot-and-mark)
))

; compile-menu-tree <menu-name>
;
; Compiles the menu tree in the node tree rooted at "(Menu)<menu-name>".
; 
; Input resources:
;   MenuPS		    \
;   MenuMLisp		     >	(taken from each node of menu tree)
;   MenuBindings	    /
;   MenuTreeBindingsTrailer	(taken from root node of menu tree)
;
; Output resources (left in root node of menu tree):
;   MenuTreePS
;   MenuTreeMLisp
;   MenuTreeBindings
; 
(defun (compile-menu-tree
    $cmt-root-node
    (setq $cmt-root-node
	(if (nargs)
	    (arg 1 ": compile-menu-tree (menu) ")
	    ""
	)
    )
    (if (length $cmt-root-node)
	(setq $cmt-root-node (concat "(menu)" $cmt-root-node))
	(setq $cmt-root-node (#info-full-current-node))
    )
    (temp-use-buffer #menu-ps-scratch-buf	(erase-buffer))
    (temp-use-buffer #menu-mlisp-scratch-buf    (erase-buffer))
    (temp-use-buffer #menu-bindings-scratch-buf (erase-buffer))
    (with-node $cmt-root-node
	%cmt-key-number %cmt-global-condition $cmt-gc-at 
	(setq %cmt-key-number (info-get-resource "MenuKeyBase"))
	(setq %cmt-global-condition "")
	(setq $cmt-gc-at "")
	(with-each-tree-node
	    (progn $tmp
		(if (& (= $cmt-gc-at "")
		       (is-bound @info-node-comment)
		       (setq $tmp (index @info-node-comment #menu-cond-tag)))
		    (progn
			(setq %cmt-global-condition
			    (substr @info-node-comment
				    (+ $tmp (length #menu-cond-tag)) 2))
			(setq $cmt-gc-at &info-current-node)))
		(if (&  (!= &info-current-node "literal")
			(!= &info-current-node "bind")
			(!= &info-current-node "bindpoint")
			(!= &info-current-node "call")
			(!= &info-current-node "indirect")
			(!= &info-current-node "type")
			(!= &info-current-node "popmsg")
		    )
		    (progn
			(compile-menu)
			(append-string-to-buffer #menu-ps-scratch-buf
			    (resource-to-string "MenuPS"))
			(append-string-to-buffer #menu-ps-scratch-buf "\n")
			(append-string-to-buffer #menu-mlisp-scratch-buf
			    (resource-to-string "MenuMLisp"))
			(append-string-to-buffer #menu-mlisp-scratch-buf "\n")
			(append-string-to-buffer #menu-bindings-scratch-buf
			    (resource-to-string "MenuBindings"))
			(append-string-to-buffer #menu-bindings-scratch-buf
			    (resource-to-string "MenuTreeBindingsTrailer")
			)
		    )
		)
	    )
	    (if (= $cmt-gc-at &info-current-node)
		(setq %cmt-global-condition (setq $cmt-gc-at "")))
	)
    )
    (message-for 0 "Compiled menus.")
    (#menu-save-tree $cmt-root-node)
))

(defun (#menu-save-tree
    (with-node (arg 1)
	(buffer-to-resource "MenuTreePS"	#menu-ps-scratch-buf)
	(buffer-to-resource "MenuTreeMLisp"	#menu-mlisp-scratch-buf)
	(buffer-to-resource "MenuTreeBindings"	#menu-bindings-scratch-buf)
    )
    (#menu-file-tree #menu-ps-scratch-buf	#menu-ps-file		"\n% ")
    (#menu-file-tree #menu-mlisp-scratch-buf	#menu-mlisp-file	"\n; ")
    (#menu-file-tree #menu-bindings-scratch-buf	#menu-bindings-file	"\n; ")
    (message-for 0 "Saved menu tree files.")
))
	       
(defun (#menu-file-tree	; <buffer> <filename> <comment-char>
    (temp-use-buffer (arg 1)
	(beginning-of-file)
	(insert-string
	    (arg 3)
	    (arg 3) "This file was generated on "
	    (current-time) " by the menu compiler."
	    (arg 3) "Any changes you make will be lost when the menu compiler"
	    (arg 3) "is next used to compile a menu tree."
	    (arg 3)
	)
	(if (error-occurred
		(write-named-file (concat emacs-library-directory (arg 2))))
	    (message-for 15 "Couldn't save " (arg 1) " to " (arg 2) "."))
    )
))

; compile-menu compiles the menu in this node.  This is invoked from
; compile-menu-tree.
;
; Input resources (may be set-wide, in inforesources):
;   MenuKeyBase
;   MenuBindingsHeader
;   MenuBindingsTemplate
;   MenuBindingsTrailer
;   MenuPSHeader
;   MenuPSTemplate
;   MenuPSTrailer
;   MenuMLispHeader
;   MenuMLispTemplate
;   MenuMLispTrailer
;
; Output resources:
;   MenuPS
;   MenuMlisp
;   MenuBindings
; 
(defun (compile-menu
    %cm-key-base
    %cm-info-menu
    %cm-key-number	; these are passed to the #cm-xx-xxx functions
    %cm-label
    %cm-action
    %cm-condition
    %cm-arg
    
    (message-for 1 (concat "Compiling " &info-current-node "..."))
    (if (& (! (node-is-leaf))
	    (progn (beginning-of-node-child-menu)
		(beginning-of-line)
		(looking-at "-")))
	(with-this-node %cm-keybase
	    (save-excursion 
		(mark-node-child-menu)
		(setq %cm-info-menu (region-to-string))
	    )
	    (if (is-bound %cmt-key-number)
		(#with-raw-resource "MenuKeyBase" 1
		    (erase-buffer)
		    (insert-string
			(setq %cm-key-number %cmt-key-number))
		)
		(setq %cm-key-number (info-get-resource "MenuKeyBase"))
	    )
	    (setq %cm-keybase %cm-key-number)
	    (#with-raw-resource "MenuBindings" 1
		(erase-buffer)
		(insert-string
		    (info-get-resource "MenuBindingsHeader") "\n"
		    (info-get-resource "MenuBindingsTemplate") "\n"
		    (info-get-resource "MenuBindingsTrailer") "\n"
		)
	    )
	    (#parse-menu-items "MenuPS"
		(#cm-ps-emit %cm-body-prefix "(" %cm-label ")\t")
		(if (= %cm-action "literal")		(#cm-ps-literal)
		    (= %cm-action "bind")		(#cm-ps-binding 0)
		    (= %cm-action "bindpoint")		(#cm-ps-binding 1)
		    (= %cm-action "call")		(#cm-ps-call)
		    (= %cm-action "indirect")		(#cm-ps-indirect)
		    (= %cm-action "type")		(#cm-ps-type)
		    (= %cm-action "popmsg")		(#cm-ps-popmsg)
		    (#compile-ps-submenu)
		)
		; generate key bindings on first pass
		(if (= %cm-action "bind")		(#cm-key-binding 0)
		    (= %cm-action "bindpoint")		(#cm-key-binding 1))
	    )
	    (setq %cm-key-number %cm-keybase)
	    (#parse-menu-items "MenuMLisp"
		(#cm-dumb-emit %cm-body-prefix """" %cm-label """\t")
		(if (= %cm-action "literal")		(#cm-dumb-literal)
		    (= %cm-action "bind")		(#cm-dumb-binding 0)
		    (= %cm-action "bindpoint")		(#cm-dumb-binding 1)
		    (= %cm-action "call")		(#cm-dumb-call)
		    (= %cm-action "indirect")		(#cm-dumb-indirect)
		    (= %cm-action "type")		(#cm-dumb-type)
		    (= %cm-action "popmsg")		(#cm-dumb-popmsg)
		    (#compile-mlisp-submenu)
		)
	    )
	    (++ %cm-key-number)
	    (#with-raw-resource "MenuBindings" 1
		(beginning-of-file)
		(search-forward "<bindings>")
		(mark-line)
		(if (! (bobp))
		    (backward-character))
		(erase-region)
		(if (is-bound %cmt-key-number)
		    (setq %cmt-key-number %cm-key-number))
	    )
	)
    )
))
	
(defun (#parse-menu-items
    %cm-body-prefix $pmi-res
    (setq $pmi-res (arg 1))
    (#with-raw-resource $pmi-res 1
	(erase-buffer)
	(insert-string 
	    (info-get-resource (concat $pmi-res "Header")) "\n"
	    (info-get-resource (concat $pmi-res "Template")) "\n"
	    (info-get-resource (concat $pmi-res "Trailer")) "\n"
	)
	(beginning-of-file)
	(replace-string "<name>"
	    (concat (if (= $pmi-res "MenuPS") "menu:" #menu-mlisp-prefix)
		    &info-current-node))
	(re-search-forward "^\\([\t ]*\\)<body>.*\n")
	(region-around-match 1)
	(setq %cm-body-prefix (region-to-string))
	(region-around-match 0)
	(erase-region)
	(insert-string %cm-info-menu)
	(beginning-of-file)
	(while (! (error-occurred (re-search-forward
;			    label	      action		arg
;			  1	  1	    2	    2	      3	   3
	"^[\t ]*\*[\t ]*\\([^:]*\\):[\t ]*\\([^:]*\\):[\t ]*\\(.*\\)$"
	    )))
	    
	    (region-around-match 1)
	    (setq %cm-label (region-to-string))
	    (region-around-match 2)
	    (setq %cm-action (if (region-size) (region-to-string) %cm-label))
	    (region-around-match 0)
	    (save-excursion
		(region-around-match 3)
		(save-search (narrow-bounds-region
		    (end-of-file)
		    (set-mark)
		    (error-occurred (search-reverse #menu-cond-tag))
		    (setq %cm-condition (substr (region-to-string) 3 2))
		    (erase-region)
		    (delete-white-space)
		    (set-mark)
		    (beginning-of-file)
		    (setq %cm-arg (region-to-string)))))
	    (erase-region)
	    (++ %cm-key-number)
	    (progn-args 2)
	)
    )
))

;----------------------------------------------------------------------
; 
; Menu compiler "code-generation" functions.
; 
; These are called by compile-menu with dot at the point where compiled code
; is being collected, so they may insert PS or MLisp code at that point.  When
; these are called, the following bindings are in effect:
; 
;   %cm-action		name of the action being compiled (bind, popmsg, etc.)
;			or item name (same as %cm-label) if action is a submenu
;   %cm-arg		argument given to the action
;   %cm-label		the label of the menu item being compiled
;   %cm-key-number	number of the next available menu "key"

(defun (#cm-key-binding
    $cmb-prefix $cmb-point
    (setq $cmb-point (arg 1))
    (save-excursion 
	(#with-raw-resource "MenuBindings" 1
	    (beginning-of-file)
	    (re-search-forward "^\\([\t ]*\\)<bindings>.*")
	    (region-around-match 1)
	    (setq $cmb-prefix (region-to-string))
	    (beginning-of-line)
	    (insert-string
		$cmb-prefix
		"(define-key \"#menu-"
		(if $cmb-point "point-" "")
		%cm-key-number
		"\"\t\"\\e["
		(if $cmb-point "p" "m")
		%cm-key-number
		"\\n\"\t\""
		#menu-mlisp-prefix &info-current-node
		":" %cm-label "\"\n"
		$cmb-prefix "    \"" %cm-arg "\")\n")))
))

(defun (#cm-check-condition
    $ccc-arg
    (setq $ccc-arg (arg 1))
    (& (| (= (length %cm-condition) 0)
	  (= %cm-condition $ccc-arg))
       (| (! (is-bound %cmt-global-condition))
	  (= (length %cmt-global-condition) 0)
	  (= %cmt-global-condition $ccc-arg)))
))

(defun (#cm-ps-emit
    (if (#cm-check-condition "ps")
	(pass-mlisp-args 1 -1 (insert-string)))
))

(defun (#cm-ps-literal
    (#cm-ps-emit %cm-arg)
))
	
(defun (#cm-ps-call
    (#cm-ps-emit "{ " %cm-arg " }")
))
	       
(defun (#cm-ps-indirect
    (#cm-ps-emit "/" %cm-arg " cvx")
))
	       
(defun (#cm-ps-type
    (#cm-ps-emit "{ (" %cm-arg ") menustring }")
))
	       
(defun (#cm-ps-popmsg
    (#cm-ps-emit "{ gsave framebuffer setcanvas"
		   "    currentcursorlocation [(" %cm-arg ")] popmsg pop"
		   "  grestore }")
))
	       
; #cm-ps-binding <point>
;
; If point is true, compiles code to call point-menu instead of menu.
; 
(defun (#cm-ps-binding
    $cmb-point
    (setq $cmb-point (arg 1))
    ; make the mlisp binding!
    (#cm-ps-emit "{ " %cm-key-number 
		      (if $cmb-point " pointmenukey" " menukey")
	         " }\t% " %cm-arg)
))

(defun (#compile-ps-submenu
    (#cm-ps-emit "/menu:" %cm-action " cvx")
    (if (!= (length %cm-arg) 0)
	(#cm-ps-emit "\t% " %cm-arg)
    )
))

(defun (#cm-dumb-emit
    (if (#cm-check-condition "ml")
	(pass-mlisp-args 1 -1 (insert-string)))
))

(defun (#cm-dumb-literal
    (#cm-dumb-emit %cm-arg)
))
	
(defun (#cm-dumb-call
    (#cm-dumb-emit "(" %cm-arg ")")
))
	       
(defun (#cm-dumb-indirect
    (#cm-dumb-emit "(" %cm-arg ")")
))

(defun (#cm-dumb-type
    (#cm-dumb-emit "(pop-up-message \"type: \" " %cm-arg ")\n")
))
	       
(defun (#cm-dumb-popmsg
    (#cm-dumb-emit "(pop-up-message \"" %cm-arg "\")\n")
))
	       
; #cm-dumb-binding <point>
;
; If point is true, compiles code to call point-menu instead of menu.
; 

(defun (#cm-dumb-binding
    $cmb-point
    (setq $cmb-point (arg 1))
    ; make the mlisp binding!
    (#cm-dumb-emit "(" (if $cmb-point "%point-menu-key " "%menu-key ")
		       %cm-key-number
		   ")\t; " %cm-arg)
))

(defun (#compile-mlisp-submenu
    (#cm-dumb-emit "(" #menu-mlisp-prefix %cm-action ")")
    (if (!= (length %cm-arg) 0)
	(#cm-dumb-emit "\t; " %cm-arg)
    )
))


;
; these really shouldn't be here, but there's no place better to put them.
; 
;----------------------------------------------------------------
; loading compiled menus
;----------------------------------------------------------------

(setq-option-default use-fancy-ps-menus
    (& (is-function-bound "ps-engine-type")
       (>= (ps-engine-type) 0)))

(defun (#with-menu-node $wmn-m $wmn-f
    (setq $wmn-m (arg 1))
    (setq $wmn-f (concat emacs-library-directory #emacs-main-menu-file))
;     (if (& (= #emacs-main-menu $wmn-m)
; 	    (file-exists $wmn-f))
; 	(temp-use-file $wmn-f
; 	    (progn-args 2)
; 	)
	(temp-use-buffer "*menu*"
	    (erase-buffer)
	    (fetch-database-entry menu-search-list (concat "menu:" $wmn-m))
	    (progn-args 2)
;	    (delete-buffer)
	)
;     )
))

; Menu loading functions

; load-menu <menu-name> <load-it>
; 
; The first arg names the menu resource to load.
; If the second arg is true, either loads
;   1) the PS code defining the menu into NeWS, or
;   2) the MLisp code defining the menu into Emacs.
; Also loads the menu key bindings into Emacs.
; 
(defun (#do-load-menu
    $dlm-load $dlm-code $dlm-bindings
    (save-excursion
	(save-window-excursion
	    (setq $dlm-load (arg 2))
	    (#with-menu-node (arg 1)
		(if $dlm-load
		    (if use-fancy-ps-menus
			(#with-raw-resource "MenuPS" 0
			    (execute-ps-buffer))
			(#with-raw-resource "MenuMLisp" 0
			    (execute-mlisp-buffer))))
		(#with-raw-resource "MenuBindings" 0
		    (execute-mlisp-buffer)))))
))

; load-menu [<menu-name>] loads the definition of the given menu into the
; display server, and loads the menu's key bindings into Emacs.  If the menu
; name is not given, the menu defined by the current info node is used.
; 
(defun (load-menu
    (#do-load-menu
	(if (nargs) (arg 1 ": load-menu (menu) ") &info-current-node)
	1
    )
))

; load-menu-bindings [<menu-name>] loads the key bindings of the given menu
; into Emacs.  If the menu name is not given, the menu defined by the current
; info node is used.
; 
(defun (load-menu-bindings
    (#do-load-menu
	(if (nargs) (arg 1 ": load-menu-bindings (menu) ") &info-current-node)
	0
    )
))

; show-menu <menu-name> pops up the given menu so the user can choose
; something from it.  If the menu name is not given, or is null, shows the
; menu defined by the current info node.
; 
(defun (show-menu $sm-name
    (setq $sm-name (if (nargs) (arg 1 ": show-menu (menu) ") ""))
    (if (! (length $sm-name))
	(setq $sm-name &info-current-node)
    )
    (if use-fancy-ps-menus
	(ps-show-menu $sm-name)
	(funcall (concat "menu:" $sm-name))
    )
))



; load-menu-tree <menu-name> [<show>]
; loads the tree of menus whose root is given by <menu-name>.
; If the <show> argument is given (its value is ignored), displays
; the menu.
;
(defun (load-menu-tree
    $lmt-menu $lmt-popup
    
    (save-excursion 
	(save-window-excursion
	    (setq $lmt-menu (if (nargs)
				(arg 1 ": load-menu-tree (menu) ")
				""
	    ))
	    (setq $lmt-popup (= (nargs) 2))
	    (if (! (length $lmt-menu))
		(setq $lmt-menu &info-current-node)
	    )
	    (#with-menu-node $lmt-menu
; This was quite inefficient...
;	  (execute-ps-string (resource-to-string "MenuTreePS"))
; Faster:
		(if use-fancy-ps-menus
		    (#with-raw-resource "MenuTreePS" 0
			(execute-ps-buffer)
		    )
		    (#with-raw-resource "MenuTreeMLisp" 0
			(execute-mlisp-buffer)
		    )
		)
		
		(if $lmt-popup
		    (show-menu $lmt-menu)
		)
; This was quite inefficient...
;	  (execute-mlisp-line (resource-to-string "MenuTreeBindings"))
; Faster:
		(#with-raw-resource "MenuTreeBindings" 0
		    (execute-mlisp-buffer)
		)
; ARRGH! This was why I kept getting "execute-extended-command: missing"
; "argument 2" error messages: the point-save hook was "write-current-file",
; and the buffer did not have a current file, so it tried to use the 
; nonexistent argument 2!! Here's a kludge...
;	  (set-point-save-hook "#info-put-node")
; An info frame still comes up whenever I load the main menu. Kinda annoying
; and slows things down.  
      )
    )
  )
))  

; load-menu-tree-bindings <menu-name> loads the key bindings into Emacs for
; the menu tree whose root menu is given, so that Emacs will know how to
; respond to the keystrokes that the menu sends.  The PS code defining the
; menu is *not* sent to the display server.  This is suitable when the display
; server has already loaded the menu definitions, but the Emacs has not, as
; when starting a second Emacs session on the same display server.
; 
(defun (load-menu-tree-bindings &bindings
    (save-excursion
	(save-window-excursion
	    (#with-menu-node (arg 1 ": load-menu-tree-bindings (menu) ")
; This was quite inefficient...
;	  (setq &bindings (resource-to-string  "MenuTreeBindings"))
; Faster:
		(#with-raw-resource "MenuTreeBindings" 0
		    (execute-mlisp-buffer)
		)
	    )
	)
    )
))

; load-main-menu-bindings loads the key bindings into Emacs 
; for the main Emacs menu, so that Emacs will know how to respond
; to the keystrokes that the menu sends.  The PS code defining the menu is
; *not* sent to the display server.  This is suitable when the display
; server has already loaded the menu definitions, but the Emacs has not, as
; when starting a second Emacs session on the same display server.
; 
(defun (load-main-menu-bindings
    (show-menu #emacs-main-menu)
    (message-for 0 "Loading menu bindings...")
    (load-menu-tree-bindings #emacs-main-menu 1)
    (message-for 0 "Menu bindings loaded.")
    (novalue)
))

(defun (show-main-menu
    (show-menu #emacs-main-menu)
))

; load-main-menu loads the main Emacs menu tree and pops it up so the user
; can choose something from it.  This is called the first time the user
; tries to pop up a menu; the next time they do so, the menu will appear
; immediately.
;
(defun (load-main-menu
    (message-for 0 "Loading menus...")
    (if use-fancy-ps-menus
	(ps-load-main-menu)
    )
    (load-menu-tree #emacs-main-menu 1)
    ;				     ^-- show the menu after loading it
    (load-main-menu-bindings)
    (use-local-map (current-global-keymap)
	(local-rebind "show-main-menu" "load-main-menu")
    )
    (message-for 0 "Menus loaded.")
    (novalue)
))

