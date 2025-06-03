; info.ml	hypertext subsystem
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This implements a structured documentation browser, which allows perusal of
; documentation that is organized into chunks of text called nodes.  Nodes may
; be ordered with respect to one another, and they may refer to each other.
;
; A node may have text for you to read.  It may have buttons that you can
; press to do things, or to go to other nodes.
; 
; Such a set of nodes, called the info database, is supplied with
; Emacs to document Emacs itself.  This documentation is organized in a
; tree-like structure.  The 'i' subcommand of the help command invokes the
; info documentation reader, as does ^X-i.
; 
; NOTE: This documentation is more up-to-date than the descriptions in the
; info database as of 5-Aug-88.  -mg
; 
;DESCRIPTION
;
; To use the info documentation browser, just type ^X-i and follow
; instructions.  While running info, one node is visible on the screen at a
; time.  By entering single-keystroke commands you can move to the next node
; in the sequence, the previous node, to the node "above" this node in the
; hierarchy, or to some node referred to in the text of the current node.  You
; can also go to any node anywhere in the tree, as long as you know its name.
; For more details on how to use info, type 'h' while running info.
; 
; If you have a favorite node, say, (Velvet)Straps, you can write an MLisp
; function to go to it as follows (this is suitable for putting in your
; .emacs_pro):
; 
;   (defun (favorite	(info-go-node "(Velvet)Straps") ))
;
; info "nodeset" (partition, formerly "file") is analogous to a stack.
; Store stack handlers in some node in the set.
; 
; All nodes begin with a header that gives the name of the node, and a set of
; links to the node''s parent, its next, and its previous.  The headers of all
; nodes collectively define paths.  The header begins with the first
; character in the node and extends up to the first blank line.
;
; The body of the node begins after the blank line that sets it off from the
; header, and extends up to the end of the buffer (unless you have widened
; the buffer to include the resource page at the end).
;
;EDITING A NODE
; 
; To edit a node, type ^C at the browser.  The view will change to present a
; textual view of the "raw" node, fresh from the database.
;
; To change the node and resume browsing, type ^C.  To avoid changing the
; node, type ESC-~ and then type ^C.
; 
; You can update the node at any time while editing by typing ^X-^S.
; 
; To delete a node, use delete-node or delete-this-node.  Alternatively, you
; can edit the node, erase its contents (^X-h ^W or ESC-x erase-buffer), and
; update it.  You will be asked if you are sure before deleting the node.  If
; you say no, the node will not be removed.
;
; To rename a node, change its name in the Node: button in the node header.
; You will be asked for confirmation before renaming the node.  If you say
; no, the node will not be renamed but will be saved under its present name.
; 
; When you update a node, info removes redundant nodeset names from links that
; point at nodes in the same set as the current node.  This is called
; "normalizing" the node.  you can do this by hand by invoking
; normalize-this-node at any time while editing the node.
; 
;EXECUTABLE NODES
; 
; Nodes may contain MLisp programs in their bodies.
; If the body of the node begins with '* execute:<<', the text following it
; up, to the next >>, that text is deleted along with its delimiters, and
; the MLisp program that was in between is executed.  For example
; (the * must be in column 1):
; 
; * execute:<<
;	(message "This was executed")
; >>
; 
; Alternatively, the body may contain a Unix script.  If the body begins
; with '#!' the entire body of the node is given to a Unix shell, which
; executes it and replaces the script with its output.  For example
; (the #! must be in column 1):
;
; #!/bin/sh
; grep $USER /etc/passwd
;
; 
;EVENT HANDLERS
; 
; Nodes may override handler nodes by defining a resource by that name.
;
; info-execute-resource executes the action for the given event by executing
; the resource by that name in the current node.  If the node has no
; resource by that name, executes the resource by that name in the node
; "InfoResources" in the current nodeset.
; 
; info-execute-node executes the action for the given event without ever
; leaving the current node.  The action may be a resource defined in the
; current node; if so, it is executed.  If the node has no such resource,
; the node with that name in the current nodeset is executed.
;
;AUTOMATICALLY GENERATED EVENTS
; 
; OnEntry	executed just after entering a node
; OnExit	executed just before leaving a node
; OnPointMenu	is executed whenever the point-menu (MouseRight) key is
;		pressed
;		
; OnSave	action is executed whenever the node is save in a database.
;		This may alter the search list, or anything else it wants.
;
; OnKeyTimeOut	action is executed one second after the last key is typed
; 
;CHILD NODES
; 
; Some, or all, of the nodes in a parent node''s menu may be designated its
; "child nodes".  To designate nodes as children, place them in the menu
; between lines of several dashes.  If you have no lines of dashes in the
; menu, then all the nodes in the menu are considered to be the node''s
; children.
; 
; 
;STORAGE OF NODES IN DATABASE
; 
; Info databases may be stored in script form in a buffer, in addition to
; being accessed as ndbm databases as usual.  This method is very slow, but
; it is easy to do global replacements and other things to lots of nodes at
; once when they are stored in script form.
; 
; If the variable info-use-script is nonzero, nodes will be sought and placed
; directly in the script.  If info-use-script is zero, nodes will be kept in
; an ndbm database where they may be accessed very quickly.
;	
; The script buffer is named by the variable info-script-buffer, which is
; info.sh by default.
; 
;FUNCTIONS
; info
; info-go-home
; info-go-back
; info-go-here
; info-go-dir
; 
; normalize-this-node
; normalize-all-nodes
; 
; order-child-nodes
; move-child-nodes
; list-info-nodes
; 
;VARIABLES
;
; database-directory	is the directory in which database files are
;			located.  It is normally defined in the site
;			global Emacs profile.  The files that comprise
;			the info database are expected to reside in this
;			directory.
;
; info-root-file	If you set info-root-file to the name of your own
;			nodeset, say, "me", then the info "d" command will
;			go to "(me)Top".  info-root-file gives the file
;			component of the root (top) node.
;			"dir" is aliased to info-root-file -- that is, node
;			specifiers whose file is given as "dir" will use the
;			file given by info-root-file.
; 
; info-use-script	If nonzero, nodes will be kept in script form in the
;			buffer named by info-script-buffer.
; 
; info-search-list	names the database search list in which nodes are to
;			info-use-script is zero.be sought when
; 
; info-script-buffer	names the buffer which holds the database script in
;			which nodes are kept when info-use-script is nonzero.
;
; 
; info-auto-create-nodes    If nonzero, then following a link to a nonexistent
;			    node creates that node without asking.
; 
; info-save-window-layout   If nonzero, then info will offer to save the
;			    window layout when a node is updated while there
;			    is more than one window.
; 
; info-activate-on-entry    If nonzero, nodes will be activated ("filled
;			    in") immediately when they are entered while
;			    browsing.  Otherwise, nodes will be filled in
;			    upon the first key timeout, should the user
;			    linger in that node long enough for that.
;   
;LATER
;   mail header field extraction -- first lines of body may be RFC822 or
;   Unix mail file.
;-------------------------------------------------------------------------

(auto-load "info-doc.ml"
    "flatten-document"
    "flatten-troff-document"
    "table-of-contents"
)
(auto-load "info-index.ml"
    "index-nodes-matching-re"
    "index-nodes-containing-re"
    "index-nodes-of-author"
    "index-nodes-by-time"
    "#create-index-node"
    "quick-index-nodes"
    "list-info-nodes"
    "info-fuzzy-menu"
    "list-node-times"
    "#list-selected-nodes"
    "explode-nodes-to-scripts"
    "normalize-all-nodes"
    "node-list-to-child-menu"
    "node-list-to-menu"
    "child-menu-to-node-list"
    "with-each-node-in-list"
)
(auto-load "info-author.ml"
    "with-all-nodes"
    "#info-time-operation"
    "#info-database-file"
    "with-each-child-node"
    "node-is-leaf"
    "with-each-tree-node"
    "list-tree-nodes"
    "index-tree-nodes"
    "with-each-leaf-node"
    "list-leaf-nodes"
    "index-leaf-nodes"
    "order-child-nodes"
    "move-this-node"
    "move-child-nodes"
    "move-node-and-children"
    "delete-child-node"
    "delete-child-nodes"
    "delete-this-node"
    "delete-node"
    "append-node-to-script"
    "read-node-script"
    "script-child-nodes"
    "mail-node-script"
    "mail-child-nodes"
    "convert-ITS-info-file"
    "this-node-exists"
    "list-missing-nodes"
)

; info search list is initialized in Globalpro.ml.

; The following must NOT be buffer specific, as they are referenced within
; the scratch buffers by #info-parse-node-spec-in-buffer:
; 
;  info-root-file
;  &info-target-file
;  &info-target-node
;  &info-target-dot
;  &info-menu-item

(setq-option-default info-root-file	"dir")
(setq-option-default info-root-node	"Top")

(setq-option-default info-buffer	"INFO")
(setq-option-default info-search-list	"info")
(setq-option-default info-script-buffer	"info.sh")

(setq-option-default info-use-script		0)
(setq-option-default info-auto-create-nodes	0)
(setq-option-default info-save-window-layout	1)
(setq-option-default info-watch-updates		0)
(setq-option-default info-activate-on-entry	1)


; &info-current-xxx holds the address of the current node, which is now being
; viewed.
; 
; &info-target-xxx holds the address of the node that is being considered as
; a candidate for becoming the current node.  Many functions take these as
; their implicit argument.
; 
(setq-default &info-current-file    info-root-file)
(setq-default &info-current-node    "Top")

(setq-default &info-target-file	    info-root-file)
(setq-default &info-target-node	    "Top")
(setq-default &info-target-dot	    0)

(setq-default &info-menu-item "")   ; holds the full name of the most
				    ; recently invoked menu item.  This is
				    ; useful in local handlers for menu items.
(setq-default &info-menu-dot (dot)) ; marker pointing to the text of the
				    ; recently invoked menu item.  This is
				    ; useful in local handlers for menu items.

(setq-default @info-this	"") ; full nodespec of current node
(setq-default @info-up		"") ; node above this one (the current tour)
(setq-default @info-next	"") ; next node in the current tour
(setq-default @info-previous    "") ; previous node in the current tour
(setq-default @info-last	"") ; most recently visited node.  This is
				    ; different from @info-previous in that
				    ; it names the node that the user last
				    ; saw regardless of how they got there,
				    ; whereas @info-previous always names
				    ; the node that lies statically before
				    ; the current node according to the
				    ; current tour.

(setq-default @info-last-how	"") ; holds the relationship of the most
				    ; recent node to the current node.  This
				    ; is set by things that know this
				    ; relationship when they switch to a new
				    ; node.  Its value will be something like
				    ; "Previous", "Next", etc.  It is used to
				    ; construct the default set of buttons in
				    ; newly created nodes, so that the new
				    ; node will be linked to the one from
				    ;  which it was created.

(setq-default @info-authoring 0)    ; If nonzero, script nodes will not be
				    ; executed.
				    ; Also, if a non-existent node is visited,
				    ; info will ask if the user wants to
				    ; create it.

(setq-default @info-was-authoring 0) ; Nonzero if @info-authoring was true
				    ; when this node was last placed in
				    ; editing mode.
(setq-default @info-editing 0)	    ; Nonzero while editing a node, zero
				    ; otherwise.

(setq-default @info-activate-nodes    1)
				    ; if nonzero, OnEntry and Frame events
				    ; will be signaled when the node is
				    ; activated, OnKeyTimeout will be
				    ; signaled upon key timeouts within it,
				    ; and OnExit will be signaled
				    ; when it is exited.
				    ; Also, script nodes will be
				    ; executed when they are entered while
				    ; browsing.

(setq-default @info-frame -1)	    ; The frame id of the frame in which
				    ; this info browser was started.

(setq-default &info-flatten-to-file 0)

(declare-buffer-specific
   &info-current-file
   &info-current-node
   @info-frame
   @info-last-how
   @info-authoring
   @info-editing
   @info-node-activated		; nonzero if #info-activate-node called
   @info-menu-marker		; mark at beginning of node's menu
				; set by #info-fetch-node
   @info-was-authoring
   @info-activate-nodes

   info-search-list
   info-script-buffer
   info-use-script
   info-activate-on-entry
)

;----------------------------------------------------------------------
; User-callable commands
;----------------------------------------------------------------------

(defun (info-describe-function $com
    (if (error-occurred (setq $com (arg 1)))
       (setq $com (get-tty-command ": info-describe-function "))
    )
    (info "function" $com)
))

(synonym-function "info-describe-function" "info-describe-command")

(defun (info-describe-variable $var
    (if (error-occurred (setq $var (arg 1)))
       (setq $var (get-tty-variable ": info-describe-variable "))
    )
    (info "variable" $var)
))

;----------------------------------------------------------------------
; starting browsers
;----------------------------------------------------------------------

; info goes to the most recently used info browser, at the node and place
; where the user left it, when invoked with interactively or with no
; arguments.  If there is no info browser, it creates one.  If info is given a
; prefix argument, info creates a new browser.
;
; When invoked non-interactively, a node to view may be specified by giving
; the set name as the first arg and the node name as the second arg.
; 
(defun (info	    $file $node	$lframe	$lbuf $lwin

    (setq $lbuf	    (current-buffer-name))
    (setq $lframe   (current-frame))
    (setq $lwin	    (get-window-layout))
    (if prefix-argument-provided
	(progn	$i
	    (setq $file (if (>= (nargs) 1) (arg 1) &info-current-file))
	    (setq $node (if (>= (nargs) 2) (arg 2) &info-current-node))

	    (while (buffer-exists 
		       (setq info-buffer (concat "INFO-" (++ $i))))
	    )
	    (#info-to-new-browser)
	)
	(progn
	    (setq $file (if (>= (nargs) 1) (arg 1) ""))
	    (setq $node (if (>= (nargs) 2) (arg 2) ""))
	    (#info-to-existing-browser)
	)
    )

    (if (& (interactive) (!= $lbuf (current-buffer-name)))
	(progn
	    (setq @editor-client-window-layout $lwin)
	    (setq @editor-client-buffer $lbuf)
	    (setq @editor-client-frame $lframe)
	    (message 
		"Type q to return to what you were doing, h or ? for help"
	    )
	)
    )

    (setq &info-target-file (if (length $file) $file &info-current-file))
    (setq &info-target-node (if (length $node) $node &info-current-node))

    (setq @info-last-how "")
    (#info-go-target-node)

    (if (!= (current-frame) $lframe)
	(update-current-frame)
    )
))    

; info-quit-browser tries to restore the user''s context as it was when the
; most recent info browser was entered.  Note the similarity to
; delete-transient-window...
; 
(defun (info-quit-browser   $frame $windows
    (setq $windows @editor-client-window-layout)
    (setq $frame @editor-client-frame)
    (setq @editor-client-window-layout "")

    (error-occurred (#info-exit-hook))

    (switch-to-frame $frame)
    (if (<= (number-of-frames) 1)
	(set-window-layout $windows)
    )
))

; #info-browser sets up the current buffer to act as an info browser.
; 
(defun (#info-browser
    (#enter-subsystem "#info-browser"
	(progn
	    (use-local-map		"@info-browser-keymap")
	    (use-syntax-table		"info-syntax-table")

	    (set-point-select-hook	"#info-select")
	    (set-point-menu-hook	"menu-info-browser")
	    (setq @key-timeout-hook	"#info-key-timeout-hook")

	    (setq mode-string "")
	    (setq needs-checkpointing 0)
	    (setq case-fold-search 1)
	)
    )
))

; #info-editor prepares the current buffer for editing as an info node.
; This is normally invoked only in buffers that are already in #info-browser.
; 
(defun (#info-editor
    (#enter-subsystem "#info-editor"
	(progn
	    (use-local-map		"@info-editor-keymap")
	    (setq @key-timeout-hook	"nothing")
	    (provide-prefix-argument 1 (text-mode))
	    (setq mode-string	"text")
	    (make-emacs-description-buffer)

	    (set-point-select-hook	"#info-select")

	    (setq @editor-save-action   "#info-put-node")
	    (setq @editor-exit-action	"info-toggle-edit")
	    (setq @editor-abort-action	"info-abort-edit")
	    (setq @editor-class-name    "info node")
	    (setq @editor-object-name   (#info-full-target-node))
	    (setq @editor-description (concat 
"Editing info node " @editor-object-name "\n"
"You got here from the %winfo-toggle-edit subcommand of the Info subsystem.\n"
"To save changes and return to authoring, type %w"
    @editor-exit-action " .\n"
"To resume browsing *without* saving changes, type %w"
     @editor-abort-action " .\n"
"To save the changes while remaining in edit mode, type %w"
    @editor-save-action " .\n"
"To remove this node from the database, leave it empty and update it.\n"
"To rename this node, change the name in the Node: field and update it.\n"
	    ))
	)
    )
))

; #info-node-list-editor expects the current buffer to contain a list of node
; names, one per line.  You can select a node name from the list by
; point-selecting it with the mouse or by moving the cursor onto it and
; typing RETURN.
; 
; Buffers created by info-list-recent-nodes are set up by
; #info-node-list-editor.
; 
(defun (#info-node-list-editor
    (#enter-subsystem "#info-node-list-editor"
	(progn
	    (set-point-select-hook "#info-list-select")
	    (#do-point-keybindings 0)	; do not install bindings
					; like "n" and "p"
	    (remove-local-binding "d")
	    (remove-local-binding "r")
	    (setq case-fold-search 1)
	    (use-syntax-table "info-syntax-table")
	)
    )
))

(defun (edit-info-options
    (edit-options "info")
))

(defun (edit-info-search-list
    (edit-search-lists info-search-list)
))

; menu-info-browser executes the PointMenu action associated with the
; current context.  This may be a resource PointMenu in the current node,
; a node PointMenu in the current file, or the default defined here.
; 
(defun (menu-info-browser	
    (if (error-occurred (info-execute-resource "PointMenu"))
	(point-menu "Info"
	    "Next"	    (info-go-next)
	    "Up"	    (info-go-up)
	    "Back"	    (info-go-back)
	    "Previous"	    (info-go-previous)
	    "Home"	    (info-go-dir)
	    "Top"	    (info-go-top)
	    "Edit Recent"	(info-edit-recent-nodes)
	)
    )
))


;----------------------------------------------------------------------
; Creating and associating browser frames and buffers
;----------------------------------------------------------------------

; If you disagree with the way info chooses a browser to use -- if it
; creates new browser frames when you think it should not, for instance --
; this is where you might seek to fix it.
; 

; #info-to-existing-browser makes the currently active browser buffer
; visible in its associated frame and leaves it as the current buffer.
; The first time a browser buffer is made visible, it is given a new frame
; that it will try to stay in ever after.  That frame is called a browser
; frame.
; 
; If the current buffer is an info browser, switch to its associated frame
; and make sure it is visible in that frame.
; 
; Otherwise, if the current frame has an associated browser buffer, switch to
; that buffer and make sure it is visible in this frame.
; 
; Finally, if neither the current buffer nor the current frame are info
; browsers, switch to the most recently used browser buffer and make it
; visible in its frame.  If it has no associated frame yet, this creates one.
;
(defun (#info-to-existing-browser
    ; Try to use an existing browser.  First, if this buffer is a
    ; browser buffer, pop up a window on it in its associated frame.
    ; 
    (if (>= @info-frame 0)
	    (progn  pop-up-frames
		(switch-to-frame @info-frame)
		(pop-to-buffer (get-frame-buffer))
	    )

	; This buffer is not a browser buffer.  See if this frame has an
	; associated browser buffer, and if so, pop up a window on it in
	; this frame.
	; 
	(temp-use-buffer (get-frame-buffer)
	    (= @info-frame (current-frame))
	)
	    (progn  pop-up-frames
		(pop-to-buffer (get-frame-buffer))
	    )

	; this buffer is not a browser buffer, and this frame is not a
	; browser frame.  Switch to the most recently used browser buffer
	; and to its frame, creating a new browser frame for it if
	; necessary.
	; 
	(#info-to-new-browser)
    )
    (setq info-buffer (current-buffer-name))
))


; #info-to-new-browser goes to the info frame associated with the current
; info-buffer.  If the buffer does not yet exist, creates it and sets it up as
; an info browser.  If the buffer is not visible in any frame, creates a new
; frame and associates it with the buffer.
; 
(defun (#info-to-new-browser	$ibb-buf
    (pop-to-buffer info-buffer)			; may create new frame
    (if (< @info-frame 0)			; if it is a brand-new browser
	(provide-prefix-argument 1 (#info-browser))
    )	
    (setq @info-frame (current-frame))		; assoc frame with buffer
    (set-frame-buffer (current-buffer-name))	; assoc buffer with frame
))

;----------------------------------------------------------------------
; Presentation: frame appearance, control placement, etc.
;----------------------------------------------------------------------

; #info-set-mode-line sets up the modeline format for the info browser
; window to reflect the current state of the browser.
; 
(defun (#info-set-mode-line	$ism-node   $ism-mode
    (setq $ism-node (#info-full-target-node))
    (setq $ism-mode
	(if @info-editing
	    "Editing"
	    (if @info-authoring "Authoring" "Browsing")
	)
    )
    (setq mode-line-format (concat 
	" %[%b%*   " $ism-mode " %20m " $ism-node " %15M %4p %<L--More--%>%]"
    ))
    (set-buffer-frame-label (concat $ism-node "    " $ism-mode))
    (set-icon-label $ism-node)
    (save-excursion
	(if @info-editing
	    (widen-region)
	    (narrow-bounds-data)
	)
    )
))


; #info-restore-frame <resource> sets up the current frame according to the
; window layout program in the given resource in the current buffer.
; This resource usually has been created by #info-save-frame.
; If the window layout program contains a call to set-window-layout, we
; replace the token "INFO", which represents the info browser, with the name
; of the browser we are actually using.
; 
(defun (#info-restore-frame	pop-up-frames	$irf-buf
    (setq $irf-buf (current-buffer-name))
    (resource-to-buffer "*frame*" 
	(arg 1 ": #info-restore-frame (from resource) ")
    )
    (execute-mlisp-string
	(temp-use-buffer "*frame*"
	    (mark-whole-buffer)
	    (error-occurred
		(save-search 
		    (replace-string "|INFO\\n" (concat "|" $irf-buf "\\n"))
		)
	    )
	    (region-to-string)
	)
    )
    (temp-use-buffer "*frame*" (erase-buffer))
))

; #info-save-frame <resource> stores the attributes of the current frame in
; the given resource in the current buffer, so that they may be later restored
; by #info-restore-frame.
;  
(defun (#info-save-frame	$isf-buf    $isf-rname
    (setq $isf-rname (arg 1 ": #info-save-frame "))
    (setq $isf-buf (current-buffer-name))
    (temp-use-buffer "*info-scratch*"	    $sbuf
	(setq $sbuf (current-buffer-name))
	(erase-buffer)

	; BUG: This only recalls the file in the window
	; below the info window -- any others may wind up
	; empty when the node is visited if their files are
	; not already visited.  This should really be done
	; by a mechanism that more generally restores the
	; buffer''s subsystem, whether it be a shell, dired,
	; text editor, etc.
	; 
	(save-window-excursion
;	    (while (progn
		      (next-window)
;		      (> (number-of-windows) (current-window))
;		    )
	    (append-string-to-buffer $sbuf (concat
		 @subsys-start-program "\n"
		 (if (length (current-file-name))
		     (concat "(visit-file \""
			 (current-file-name)
			 "\")\n"
		     )
		     ""
		 )
	    ))
;	    )
	)
	(end-of-file)
	(set-mark)
	(insert-string (#windows-description))
	(exchange-dot-and-mark)
	(error-occurred
	    (save-search
		(replace-string (concat "|" $isf-buf "\\n") "|INFO\\n")
	    )
	)
	(mark-whole-buffer)
	(put-resource $isf-rname $isf-buf)
    )
))

;----------------------------------------------------------------------
; editing node contents
;----------------------------------------------------------------------

; #info-browse-edit switches from browsing/authoring to editing.  This is
; called by the user command info-toggle-edit and by #info-make-node when a
; new node is being created.  In the latter case, %creating-node will be bound
; to inform us that we should not try to fetch the node from the database
; (because it isn''t there yet).
; 
(defun (#info-browse-edit

    (setq @info-was-authoring @info-authoring)
    (if (! @info-authoring)
	(info-toggle-author)
    )
	    
    (setq @info-editing	1)
    (setq &info-target-file &info-current-file)
    (setq &info-target-node &info-current-node)
    (if (! (is-bound %creating-node))	; if not creating a new node
	(progn	    $winstart $ndot $nodestart
	    @info-activate-nodes	; defaults to zero.  This causes
					; #info-go-target-node to leave the
					; scripts in the buffer instead of
					; executing them.

	    ; We cannot use markers here because #info-go-target-node will
	    ; empty the buffer and re-read the node, which will cause all
	    ; the markers to collapse to beginning of buffer.  Integer dot
	    ; positions are almost always correct.
	    ; 
	    (setq $nodestart	(save-excursion
				    (beginning-of-node-body)
				    (+ (dot))
				)
	    )
	    (setq $ndot (- (dot) $nodestart))
	    (beginning-of-window)
	    (setq $winstart (- (dot) $nodestart))

	    (#info-go-target-node)

	    (setq $nodestart	(save-excursion
				    (beginning-of-node-body)
				    (+ (dot))
				)
	    )
	    (goto-character (+ $winstart $nodestart))
	    (line-to-top-of-window)
	    (goto-character (+ $ndot $nodestart))
	)
    )
    (if @info-was-authoring
	(widen-region)
    )
    (make-buffer-unmodified)
    (#info-editor)
    (message "Type " (where-is-bound "info-toggle-edit") " to resume "
	(if @info-was-authoring "authoring" "browsing")
    )
    (#info-set-mode-line)
))

; #info-edit-browse switches from editing to browsing/authoring
; 
(defun (#info-edit-browse $ndot	$nodestart
    (setq $nodestart	(save-excursion
			    (beginning-of-node-body)
			    (+ (dot))
			)
    )
    (setq $ndot (-  (dot) $nodestart))
    (setq @info-editing	0)

    (provide-prefix-argument 1 (#info-browser))
    (if @info-was-authoring
	(#info-set-mode-line)	; just update the mode line
	(info-toggle-author)	; else back to browsing
    )
    (goto-character (+ $ndot $nodestart))
    (if (eobp)
	(line-to-bottom-of-window)
    )
))


; info-abort-edit stops editing the current node, without saving any changes
; that may have been made, and returns to authoring or browsing.
; 
(defun (info-abort-edit
    (if @info-editing
	(if (|	(! (buffer-is-modified))
		(confirm (concat
		    "Discard changes to " @editor-object-name "? ")
		)
	    )
	    (progn
		(message "Aborted -- *not* updating node " 
		    @editor-object-name
		)
		(#info-edit-browse)
	    )
	)
    )
))

; info-toggle-edit switches between editing and authoring/browsing.
; Saves changes, if any, upon exiting edit mode.
; 
(defun (info-toggle-edit
    (if @info-editing
	(progn
	    (#info-put-node)
	    (#info-edit-browse)
	)
	(#info-browse-edit)
    )
))

(defun (info-toggle-author
    (setq @info-authoring (! @info-authoring))
    (setq @info-activate-nodes (! @info-authoring))
    (#info-set-mode-line)
    (if (interactive)
	(message (if @info-authoring
	    "Now authoring: node creation enabled, scripts disabled"
	    "Now browsing: node creation disabled, scripts enabled"
	))
    )
))

;----------------------------------------------------------------------
; Recording and retracing trail of nodes visited
;----------------------------------------------------------------------

; The trace buffer holds a history of nodes visited.  Each line in the
; buffer holds the pretty-printed full node name.

; #info-in-stack-buffer evaluates its arguments in the node trace buffer.
; 
(defun (#info-in-stack-buffer
    (temp-use-buffer "*info-stack*"
	(progn-args 1)
    )
))

; #info-push-stack <file> <node> <location>
; 
; records in the node history stack the given node and location within that
; node.  NOTE:  This evaluates its args in the stack buffer, so be sure to
; pass as arguments only non-buffer-specific variables and things that do not
; depend on the current buffer!
; 
(defun (#info-push-stack
        &info-target-node	&info-target-file   &info-target-dot
    (setq &info-target-file &info-current-file)
    (setq &info-target-node &info-current-node)
    (setq &info-target-dot  (-	(dot)
				(save-excursion
				    (beginning-of-node-body)
				    (dot)
				)
			    )
    )
    (setq @info-last	    (#info-full-target-node))
    (#info-in-stack-buffer
	(beginning-of-file)
	(insert-string (#info-full-target-node 1) "\n")
    )
))


; #info-pop-stack reads the locus (node, position) at the top of the node
; stack into &info-target-file, &info-target-node, and &info-target-dot,
; and removes it from the stack.
; 
(defun (#info-pop-stack
    (#info-in-stack-buffer
	(beginning-of-file)
	(error-occurred
	    (#info-parse-node-spec-in-buffer)
	    (next-line)
	    (beginning-of-line)
	    (set-mark)
	    (beginning-of-file)
	    (erase-region)
	)
    )
))

; info-go-back goes back to the previous node in the list of visited nodes.
;
(defun (info-go-back
    (if (! (is-bound %going-back))
	(progn		%going-back
	    (#info-pop-stack)
	    (setq @info-last-how "")
	    (#info-go-target-node)
	    (#info-pop-stack)
	)
    )
))

; info-list-recent-nodes displays a list of the most recently visited nodes
; in a typeout window.
; 
(defun (info-list-recent-nodes
    (#insert-or-typeout (interactive) "*info-stack*"
	(beginning-of-file)
	(#info-node-list-editor)
    )
))

; info-edit-recent-nodes displays a list of the most recently visited nodes
; in a window for editing.
; 
(defun (info-edit-recent-nodes	pop-up-frames pop-up-windows
    (setq pop-up-windows 1)
    (pop-to-buffer "*info-stack*")
    (beginning-of-file)
    (#info-node-list-editor)
))

;----------------------------------------------------------------------
; info resources
;----------------------------------------------------------------------

; This builds a layer on top of the buffer-resource mechanism defined in
; common.ml.

; info-get-resource returns the given resource as a string.  The resource is
; first sought in the current node''s embedded resource page, if there is one.
; If it is not found there, it is sought in the node "InfoResources" in the
; same nodeset as the current node.
; 
(defun (info-get-resource	    $igr-rsrc    $igr-value
	&info-target-node &info-target-file

    (setq $igr-rsrc (arg 1 ": info-get-resource (named) "))

    (setq &info-target-file &info-current-file)
    (setq &info-target-node "InfoResources")
    
    ; resource-to-string returns null string if it failed
    ; 
    (setq $igr-value (resource-to-string $igr-rsrc))
    (if (= "" $igr-value)
	(setq $igr-value
	    (temp-use-buffer "*scratch*"
		(erase-buffer)
		(if (error-occurred
			(#info-fetch-target-node)
		    )
		    ""
		    (resource-to-string $igr-rsrc)
		)
	    )
	)
    )
    (if (length $igr-value)
	$igr-value
	(error-message "No such info resource " $igr-rsrc)
    )
))

;----------------------------------------------------------------------
; executing handlers
;----------------------------------------------------------------------

; These represent two schemes for storing inherited set-wide handlers in
; special nodes.  In either case, the handler is first sought as a resource
; in the current node.  If it is not found there, one scheme
; executes the *data* part of the node in the set with the same name.
; In the other scheme, the handler is sought in a resource in the node
; "InfoResources" in the current nodeset.
;
; To switch to the alternate scheme, replace the calls to
; info-execute-{node,resource} with info-execute-{resource,node} whereever
; they are used to call an event handler (such as OnSave, OnExit, etc.).
; 

(defun (info-execute-node
    &info-target-node &info-target-file &info-target-dot

    (#info-parse-given-node-spec (arg 1 "Execute node named: "))
    (#info-execute-target-node)
))

(defun (info-execute-resource
    (execute-mlisp-string 
	(info-get-resource (arg 1 ": info-execute-resource "))
    )
))

;----------------------------------------------------------------------
; Node structure
;----------------------------------------------------------------------

; This section imposes structure on the data part of the node (as opposed to
; the resource page).  The first lines of the data page up to the first blank
; line comprise the header.  The text of the node is the part between the
; header line and the menu.  Trailing blank lines are not considered to be
; part of the node text.
; 
; data	    header
; 	    body	text
;			menu    menu-marker
;				menu-item
;				...
;				child-menu	child-menu-marker
;						menu-item
;						...
;						child-menu-marker
; resources
;
; The body includes the text and the menu.
; The text excludes the menu.
;
; The following functions are defined here for node-body and node-text.
; Note the parallels between these and the generic text quantity
; manipulation functions in body.ml.
;
; beginning-of-xxx
; end-of-xxx
; mark-xxx
; narrow-bounds-xxx
; xxx-to-string
; append-xxx-to-buffer
;----------------------------------------------------------------------

; #in-node-header returns nonzero if dot lies in the node header.
; 
(defun (#in-node-header
    (save-excursion (beginning-of-line)	(bobp))
))

; end-of-node-header moves dot to the end of the last line in the node header
; 
(defun (end-of-node-header
    (beginning-of-file)
    (save-search
	(if (error-occurred (re-search-forward "^$"))
	    (end-of-file)
	)
	(span-string-reverse "\n")
    )
))

; narrow-bounds-node-header evaluates its arguments with the virtual buffer
; bounds narrowed to enclose only the header page of the current node.  This
; is used internally by string-to-field and field-to-string.
; 
(defun (narrow-bounds-node-header
    (save-excursion
	(beginning-of-file)
	(set-mark)
	(if (error-occurred (re-search-forward "^$"))
	    (end-of-file)
	)
	(exchange-dot-and-mark)
	(if (> (nargs) 0)
	    (save-restriction
		(narrow-region)
		(progn-args 1)
	    )
	    (narrow-region)
	)
    )
))

; beginning-of-node-body moves dot to the beginning of the body of the info
; node in the current buffer.  This will be the first line after the info
; header (the "button line") if there is one.  If there is no info header,
; this just goes to the beginning of the file.
; 
(defun (beginning-of-node-body
    (beginning-of-file)
    (error-occurred (save-search (re-search-forward "^\n")))
))

; end-of-node-body moves dot to the end of the body of the node in the
; current buffer.  This lies before the resource page.
; 
(defun (end-of-node-body
    (end-of-data)
    (span-string-reverse " \t\n")
    (next-line)
    (beginning-of-line)
))


; mark-node-body sets dot at the beginning, mark at the end of the body of
; the current node.
; 
(defun (mark-node-body
    (beginning-of-node-body)
    (set-mark)
    (end-of-node-body)
    (exchange-dot-and-mark)
))

; narrow-bounds-node-body narrows the virtual buffer bounds to enclose the
; body of the info node.  This will exclude the info header ("button line"),
; if there is one.  If given no args, leaves the bounds narrowed.  If given
; args, evaluates them with the bounds narrowed and restores the bounds.
; 
; This corresponds to narrow-bounds-data in the resource mechanism.
; 
(defun (narrow-bounds-node-body
    (save-excursion
	(mark-node-body)
	(if (> (nargs) 0)
	    (save-restriction
		(narrow-region)
		(progn-args 1)
	    )
	    (narrow-region)
	)
    )
))

; node-body-to-string returns the body of the info node in the current buffer
; as a string.
; 
(defun (node-body-to-string
    (save-excursion
	(mark-node-body)
	(region-to-string)
    )
))

; append-node-body-to-buffer appends the body of the current node to the
; given buffer.  The body of the node is taken to be the text from the first
; non-blank line after the header up to the end of the data part of the node.
; Trailing blank lines are not included.
; 
(defun (append-node-body-to-buffer  $anb-buf
    (setq $anb-buf (arg 1 ": append-node-body-to-buffer "))
    (save-excursion
	(mark-node-body)
	(append-region-to-buffer $anb-buf)
    )
))

;----------------------------------------------------------------------
; Node text
;----------------------------------------------------------------------

; The text of the node is the part between the header line and the menu.
; Trailing blank lines are not considered to be part of the node text.

; beginning-of-node-text moves dot to the beginning of the body of the info
; node in the current buffer.
; 
(synonym-function "beginning-of-node-body" "beginning-of-node-text")

; end-of-node-text moves dot to the end of the text part of the info node in
; the current buffer.  This will be the line after the last nonblank line
; before the menu; it does not include trailing blank lines.
; 
(defun (end-of-node-text
    (if (error-occurred (save-search (re-search-forward "*[ \t]*menu")))
	(end-of-node-body)
	(beginning-of-line)
    )
    (span-string-reverse " \t\n")
    (next-line)
    (beginning-of-line)
))

; mark-node-text sets dot at the beginning, mark at the end of the body of
; the info node in the current buffer.  This does not include trailing blank
; lines.
; 
(defun (mark-node-text
    (beginning-of-node-text)
    (set-mark)
    (end-of-node-text)
    (exchange-dot-and-mark)
))

; narrow-bounds-node-text narrows the virtual buffer bounds to enclose the
; text of the info node.  This will exclude the info header ("button line"),
; if there is one, and the menu, if there is one.  If given no args, leaves
; the bounds narrowed.  If given args, evaluates them with the bounds narrowed
; and restores the bounds.
; 
; This corresponds to narrow-bounds-data in the resource mechanism.
; 
(defun (narrow-bounds-node-text
    (save-excursion
	(mark-node-text)
	(if (> (nargs) 0)
	    (save-restriction
		(narrow-region)
		(progn-args 1)
	    )
	    (narrow-region)
	)
    )
))

; node-text-to-string returns the text of the info node in the current buffer
; as a string.  This will exclude the info header ("button line"), if there is
; one, and the menu, if there is one.
; 
(defun (node-body-to-string
    (save-excursion
	(mark-node-body)
	(region-to-string)
    )
))

; append-node-text-to-buffer appends the body of the current node to the
; given buffer.  The body of the node is taken to be the text from the first
; non-blank line after the header up to the end of the data part of the node.
; Trailing blank lines are not included.
; 
(defun (append-node-text-to-buffer  $anb-buf
    (setq $anb-buf (arg 1 ": append-node-text-to-buffer "))
    (save-excursion
	(mark-node-text)
	(append-region-to-buffer $anb-buf)
    )
))

;----------------------------------------------------------------------
; Menu structure
;----------------------------------------------------------------------

; beginning-of-node-menu [<create>] moves dot to the beginning of the child
; menu in the node in the current buffer.  More precisely, it leaves dot at
; the end of the line preceding the first item in the menu.  This is so that
; searches rooted at the beginning of the line will still consider the first
; item.  If the <create> argument is given (its value is ignored), the menu
; will be created if it does not exist -- that is, the "* menu:"  marker is
; inserted at the end of the buffer..  If given no arguments, an error will be
; raised if there is no menu in the current node.
; 
(defun (beginning-of-node-menu
    (beginning-of-file)
    (if (error-occurred (search-forward  "\n* menu:"))
	(if (nargs)
	    (progn (end-of-node-body) (insert-string "\n* menu:\n"))
	    (error-message "This node has no menu.")
	)
    )
))

; mark-node-menu sets dot at the beginning, mark at the end of this node''s
; menu.
; 
(defun (mark-node-menu
    (beginning-of-node-menu)
    (forward-character)
    (set-mark)
    (end-of-node-body)
    (exchange-dot-and-mark)
))

; add-to-node-menu <node-name> adds the given name at the front of the
; menu in the current node, before the child menu, if there is one.
; 
(defun (add-to-node-menu	$am-node
    (setq $am-node (arg 1 ": add-to-node-menu (node spec) "))
    (beginning-of-node-menu 1)	; create menu marker if not there already
    (if (error-occurred (save-search
	    (re-search-forward (concat "^*[ \t]*" $am-node ":"))
	))
	(insert-string "\n* " $am-node "::")
    )
))

; delete-this-node-menu-item removes the menu item around or after dot
; including its associated text
; 
(defun (delete-this-node-menu-item	    body-regexp
    (setq body-regexp "^[-*]")
    (delete-body)
))

; delete-node-menu-item <item> deletes the menu item and its associated text
; (everything up to the next menu item or the end of the buffer).
; 
(defun (delete-node-menu-item    $item
    (setq $item (arg 1 ": delete-node-menu-item "))
    (beginning-of-node-menu)
    (save-search (re-search-forward (concat "^*[ \t]*" $item )))
    (delete-this-node-menu-item)
))

;----------------------------------------------------------------------
;; child menu
;----------------------------------------------------------------------

; The child menu is a subset of the node''s menu.  It consists of
; the menu items that lie between the first two lines of dashes (-----) in the
; node''s menu.  The child menu names the nodes that are to be considered
; this node''s children.  Any buttons that the node may contain should
; appear in the menu before the child menu.

; beginning-of-node-child-menu [<create>] moves dot to the beginning of the
; child menu in the node in the current buffer.  More precisely, it leaves dot
; at the end of the line preceding the first item in the menu.  This is so
; that searches rooted at the beginning of the line will still consider the
; first item.  If the <create> argument is given (its value is ignored), the
; child menu will be created if it does not exist.  If given no arguments, an
; error will be raised if there is no menu in the current node.
; 
(defun (beginning-of-node-child-menu
    ; create menu marker if not there already
    (if (nargs)
	(beginning-of-node-menu 1)
	(beginning-of-node-menu)
    )
    (if (& (error-occurred (save-search (re-search-forward "^-[^\n]*$")))
	    (nargs)
	)
	(progn
	    (end-of-node-body)
	    (insert-string "\n----\n----")
	    (previous-line)
	    (end-of-line)
	)
    )
))

; add-to-node-child-menu <node-name> adds the given name at the front of the
; child menu in the current node.
; 
(defun (add-to-node-child-menu	$am-node
    (setq $am-node (arg 1 ": add-to-node-child-menu (node spec) "))
    (beginning-of-node-child-menu 1)	; create menu marker if none already
    (if (error-occurred (save-search
	    (re-search-forward (concat "^*[ \t]*" $am-node ":"))
	))
	(insert-string "\n* " $am-node "::")
    )
))

; mark-node-child-menu sets dot at the beginning, mark at the end of this
; node''s child menu.  The child menu is a subset of the node''s menu.  It
; consists of the menu items that lie between the first two lines of dashes
; (-----) in the node''s menu.
; 
(defun (mark-node-child-menu
    (if (nargs)
	(beginning-of-node-child-menu 1)
	(beginning-of-node-child-menu)
    )	
    (forward-character)
    (set-mark)
    (if (error-occurred (save-search (re-search-forward "^-")))
	(end-of-node-body)
	(beginning-of-line)
    )
    (exchange-dot-and-mark)
))


;----------------------------------------------------------------------
; Mail header parsing
;----------------------------------------------------------------------

; These functions consider the first block of nonblank lines in the body of
; the node to be a mail message header.  The format is as specified
; by RFC 822, except that the first line may be a Unix mail(1) "From " line,
; which is ignored.
; 
; An alternative to searching for each field as it is needed might be to
; translate the header page into an MLisp program that defines an MLisp
; variable for each header field -- i.e., make the header accessible as a
; dictionary.  The dictionary implementation wherein the values are kept in
; regions in a buffer would work directly for this.
; 
; Info nodes happen to conform to RFC822; the info header fits the format,
; though it is treated differently.


; field-to-string returns the contents of the given field as a string.  It
; raises an error if the field does not exist.  Note that field-to-string does
; not undo the translation of NEWLINE to NEWLINE-TAB that is done by
; string-to-field.  
; 
(defun (field-to-string	    $fname
    (setq $fname (arg 1 ": field-to-string (field name) "))
;    (narrow-bounds-node-header
    (save-excursion
	(beginning-of-file)
	(if (error-occurred 
		(re-search-forward (concat "^" $fname ":[ \t]*")))
	    (end-of-line)	; this will make us return null string
	)
	(set-mark)
	(end-of-line)
	(while (looking-at "\n[\t ]")
	    (next-line)
	    (end-of-line)
	)
	(region-to-string)
    )
;    )
))

; string-to-field sets the contents of the given field to the given string
; It raises an error if the field does not exist.
; NEWLINES in the string are translated to NEWLINE-TAB.  Note that
; field-to-string does not undo this translation -- when you retrieve the
; value with field-to-string, the tabs will still be in the returned string.
; 
(defun (string-to-field	    $fname  $fvalue
    (setq $fname (arg 1 ": string-to-field (field name) "))
    (setq $fvalue (arg 2 ":_new contents: "))
;    (narrow-bounds-node-header
    (save-excursion
	(beginning-of-file)
	(if (error-occurred 
		(re-search-forward (concat "^" $fname ":[ \t]*")))
	    (progn 
		(end-of-file)
		(insert-string (concat $fname ":\t\n"))
		(backward-character)	    ; back up to end of new line
	    )
	)
	(set-mark)
	(while (progn
		   (end-of-line)
		   (forward-character)
		   (looking-at "[\t ]")
	       )
	)
	(erase-region)
	(set-mark)
	(insert-string $fvalue)
	(exchange-dot-and-mark)
	(narrow-bounds-region
	    (error-occurred (re-replace-string "\n\\([^\t ]\\)" "\n\t\\1"))
	    (end-of-file)
	    (insert-string "\n")
	)
    )
;    )
))

; delete-field deletes a field, including the name.
; returns 1 if it removed one, 0 if it did not (i.e., there are no more
; occurrences).  Thus, (while (delete-field "Received")) will remove all the
; Received fields from the header.
; 
(defun (delete-field	$fname
    (setq $fname (arg 1 ": delete-field (field name) "))
    (save-excursion
	(beginning-of-file)
	(if (error-occurred
		(re-search-forward (concat "^" $fname ":[ \t]*")))
	    0
	    (progn
		(region-around-match 0)	; mark at beginning of line
		(while (progn
			   (end-of-line)
			   (forward-character)
			   (looking-at "[\t ]")
		       )
		)
		(erase-region)
		1
	    )
	)
    )
))

;----------------------------------------------------------------------
; Doing something to the current node
;----------------------------------------------------------------------

; with-this-node evaluates its arguments with the current node in edit-mode.
; If it was already in editing mode, it will be left in editing mode and
; will not be updated automatically.
; Otherwise, the node is temporarily placed in editing mode while the args
; are evaluated;  if the args change the node, it will be updated.
; 
(defun (with-this-node
    (if @info-editing
	(save-excursion (progn-args 1))
	(progn
	    info-save-window-layout	; leave 0
	    @info-activate-nodes	; leave 0

	    (info-toggle-edit)

	    (save-excursion (progn-args 1))
	    (if @info-editing
		(info-toggle-edit)		    ; force exit edit
	    )
	)
    )
))

; save-node <args> notes the current node, executes the arguments, and returns
; to the node at the same position.  Returns the value of the last argument
; evaluated.
; 
(defun (save-node   $sn-saved-node  $sn-rv
    (setq $sn-saved-node	(#info-full-current-node 1))
    (setq $sn-rv (save-excursion (progn-args 1)))
    (info-go-node $sn-saved-node)
    $sn-rv
))

; with-node <node> <args> evaluates its args while editing the given node.
; Creates the node if necessary.  Returns the value of the last argument
; evaluated.
; 
(defun (with-node	$rv
    info-save-window-layout	info-auto-create-nodes @info-authoring
    @info-activate-nodes
    
    (setq @info-authoring	    1)
    (setq info-auto-create-nodes    1)
    (save-node
	(info-go-node (arg 1 ": with-node "))
	(setq $rv 
	    (if @info-editing
		(save-excursion (progn-args 2))
		(progn
		    (info-toggle-edit)		    ; enter edit mode
		    (save-excursion (progn-args 2))
		)
	    )
	)
	(if @info-editing
	    (info-toggle-edit)		    ; exit edit mode
	)
	$rv
    )
))


;----------------------------------------------------------------------
; going to a particular node
;----------------------------------------------------------------------

; info-node-exists returns nonzero if the given node exists in any database in
; the info search list.
; 
(defun (info-node-exists	$ine-node
	(setq $ine-node (arg 1 ": info-node-exists (node) "))
	(temp-use-buffer "*info-scratch*"
		(! (error-occurred (info-fetch-node $ine-node)))
	)
))

; info-fetch-node replaces the contents of the current buffer with the given
; node.  Whatever was previously in the buffer is lost.
; 
(defun (info-fetch-node
    (#info-parse-given-node-spec (arg 1 ": info-fetch-node (named) "))
    (#info-fetch-target-node)
))

; info-insert-node inserts the given node into the current buffer at dot.
; The buffer is not otherwise disturbed.
; 
(defun (info-insert-node
    (#info-parse-given-node-spec (arg 1 ": info-insert-node (named) "))
    (#info-insert-target-node)
))

; info-go-node goes to the node whose name is given.  When invoked
; interactively, creates the node if they do not exist.
; 
(defun (info-go-node  $s    $cfile  $lacn
    (#info-parse-given-node-spec (arg 1 ": info-go-node (named) "))
    (setq @info-last-how "")
    (setq $lacn info-auto-create-nodes)
;    (if (interactive)
;	(setq info-auto-create-nodes 1)
;    )
    (#info-go-target-node)
    (setq info-auto-create-nodes $lacn)
))

(defun (info-go-menu-path $path	    $gmp-buf $gmp-item
    (setq $path (arg 1 ": info-go-menu-path "))
    (setq $gmp-buf  (current-buffer-name))
    (temp-use-buffer "*scratch-1*"
	(erase-buffer)
	(insert-string $path " ")
	(beginning-of-file)
	(save-search
	    (while (! (error-occurred
			    (re-search-forward "[ ]*\\([^ ][^ ]*\\)"))
		    )
		(region-around-match 1)
		(setq $gmp-item (region-to-string))
		(if (error-occurred
			(temp-use-buffer $gmp-buf
			    (#info-goto-menu-item $gmp-item)

			    ; Do not save intermediates in trace.
			    ; 
			    (#info-pop-stack)
		    ))
		    (error-message "No such menu item: " $gmp-item))
	    )
	)
    )
    (#info-push-stack)
))

;----------------------------------------------------------------------
; Going to special nodes (top, help)
;----------------------------------------------------------------------

(defun (info-go-dir
    (setq &info-target-file info-root-file)
    (setq &info-target-node info-root-node)

    (setq @info-last-how "")
    (#info-go-target-node)
))

; info-go-top goes to the top node in this nodeset.
; 
(defun (info-go-top
    (setq &info-target-file &info-current-file)
    (setq &info-target-node "Top")

    (setq @info-last-how "")
    (#info-go-target-node)
))

(defun (info-go-home
    (setq &info-target-file (users-login-name))
    (setq &info-target-node "Top")
    (setq @info-last-how "")
    (#info-go-target-node)
))

(defun (info-help
    (setq &info-target-file "info")
    (setq &info-target-node "help")

    (setq @info-last-how "")
    (#info-go-target-node))
)

(defun (info-command-summary
    (setq &info-target-file "cmds")
    (setq &info-target-node "top")

    (setq @info-last-how "")
    (#info-go-target-node)
))

; info-go-here re-visits the current node.  This re-executes its on-entry
; handler, but not its on-exit handler.
; 
(defun (info-go-here
    (setq &info-target-file &info-current-file)
    (setq &info-target-node &info-current-node)
    
    (setq @info-last-how "")
    (#info-go-target-node)
    (if (! @info-node-activated)
	(progn
	    (#info-activate-node)
	    (#info-restore-frame "Frame")
	)
    )
))

;----------------------------------------------------------------------
; Going to this node''s neighbors as specified by its buttons
;----------------------------------------------------------------------

; info-go-previous goes to the node specified by the Previous button in this
; node.
; 
(defun (info-go-previous
    (setq @info-last-how "Next")
    (info-go-named-button "Previous")
))

; info-go-next goes to the node specified by the Next button in this node.
; 
(defun (info-go-next
    (setq @info-last-how "Previous")
    (info-go-named-button "Next")
))

; info-go-up goes to the node specified by the Up button in this node.
; That node is called this node's parent.
; 
(defun (info-go-up
    (info-go-named-button  "Up")
))

;;----------------------------------------------------------------------
;; Low-level node navigation
;;----------------------------------------------------------------------

;----------------------------------------------------------------------
; Going to a given node
;----------------------------------------------------------------------

; #info-go-target-node goes to the target node, exactly as does
; #info-visit-target-node, unless the current node has a resource that
; overrides that node.  If it does, the resource is executed without leaving
; the current node.  This allows nodes to specify aliases for nodes, to
; resolve actual node addresses at runtime, and many other things.
; 
; A node may be thought of as an action handler, and its name as an event.
; Visiting a node is like sending an event of that name, which invokes the
; node as an action handler.  A node may specify its own handler for the event
; simply by storing the handler in a resource within itself whose name is that
; of the node that is to be overridden.  If, in some node in the file
; "(Tests)", you define a resource called "Albumen", then whenever anything in
; that node tries to visit the node "(Tests)Albumen", it will stay in the
; current node and execute the resource "Albumen".  The resource itself may
; choose to visit another node.
; 
; A node''s resource may only override nodes in the same file -- it may not
; override handler nodes in other files.  If a node in the file "(sparn)" has
; a resource "Magic", and a node address specifies "(woods)Magic", the
; resource will not override the node, because it is in a different file, so
; the node "(woods)Magic" will be visited.
; 
; As a rule, a node''s resource will override any node specifiers that does
; not have an explicit filespec in it.  It will override names such as
; "Caruso" and "San Francisco", but not "(Senate)Filibusters".
; 
(defun (#info-go-target-node
    (#info-to-existing-browser)
    (if (|  (&	(!= &info-target-file "")
		(!= &info-target-file &info-current-file)
	    )
	    (! @info-activate-nodes)
	    (is-bound %executing-resource)
	    (progn %executing-resource
		(= "" (execute-resource &info-target-node))
	    )
	)
	(#info-visit-target-node)
    )
))

; #info-execute-target-node executes the action associated with the event
; given by &info-target-file and &info-target-node.  If the current node has a
; resource that overrides the node spec, that resource will be executed.
; Otherwise, the script in the target node will be executed without ever
; leaving the current node.  This is useful for set-wide action handler
; nodes, which are never meant to be seen while browsing, and whose actions
; are intended to be executed within other nodes.  Raises an error if the node
; does not exist.
; 
(defun (#info-execute-target-node		$ien-prog
    (save-excursion
	(#info-to-existing-browser)
	(if (|  (&	(!= &info-target-file "")
		    (!= &info-target-file &info-current-file)
		)
		(& (is-bound %executing-resource)
		    (= %executing-resource &info-target-node)
		)
		(progn %executing-resource
		    (setq %executing-resource &info-target-node)
		    (= "" (execute-resource %executing-resource))
		)
	    )
	    (temp-use-buffer "*scratch*"
		(if (error-occurred (#info-fetch-target-node))
		    (error-message "No such node " (#info-full-target-node))
		)
		(beginning-of-node-body)
		(if (looking-at "\*[ \t]*execute:")
		    (progn
			(end-of-line)
			(set-mark)
			(search-forward ">>")
			(backward-character)
			(backward-character)
			(setq $ien-prog (region-to-string))
		    )
		    (looking-at "^#!")
		    (save-excursion
			(beginning-of-line)
			(set-mark)
			(end-of-file)
			(filter-region "/bin/sh")
			(exchange-dot-and-mark)
		    )
		)
	    )
	)
    )
    ; note this will return zero if there was no script in the buffer
    (execute-mlisp-string $ien-prog)
))

; #info-visit-target-node switches to the node given by &info-target-file and
; &info-target-node.  &info-target-file may be null to specify the same file
; as &info-current-file.  If authoring (i.e., not browsing), offers to create
; the node if it does not exist.  If browsing, then if the node is a script
; (i.e., if it contains a program to execute), it executes it.  If
; @info-last-how is not null, then if the node is created it will be given a
; button with the name given by @info-last-how that will go to the node given
; by &info-current-file and &info-current-node.
; 
(defun (#info-visit-target-node

;    (#info-to-existing-browser)
    (if    (|	(!= &info-current-node &info-target-node)
		(!= &info-current-file &info-target-file)
	   )
	(progn
	    (if @info-editing
		(if (buffer-is-modified) (#info-put-node))
;		(info-toggle-edit)
	    )
	    (if	@info-node-activated
		(error-occurred (info-execute-resource "OnExit"))
	    )
	    (#info-push-stack)
	)
    )
    (if (! @info-editing)
	(delete-other-windows)
    )

    (if (error-occurred (#info-fetch-target-node))
	(if 1 ;@info-authoring
	    (if (| info-auto-create-nodes
		   (confirm (concat (#info-full-target-node)
			 " not found, create it (y/n)? "
		)))
		(#info-make-node)
		(progn
		    (info-go-back)
		    (error-message "Aborted without creating "
			(#info-full-target-node))
		)
	    )
	    (progn $lfn $lm
		(setq $lfn &info-target-file)
		(setq $lm &info-target-node)
		(error-occurred 
		    (if (& (!= &info-current-node &info-target-node)
			    (| (= &info-target-file "")
				(!= &info-current-file &info-target-file)))
			(progn (setq &info-target-file &info-current-file)
			    (setq &info-target-node &info-current-node)
			    (#info-go-target-node))
		    )
		)
		(info-go-back)
		(error-message "No such node ("
		    (if (= $lfn "") &info-current-file $lfn)
		    ") " $lm)
	    )
	)
    )
    (if (!= &info-target-file "")
	(setq &info-current-file &info-target-file))
    (setq &info-current-node &info-target-node)
    (setq @subsys-start-program (concat
	"(info \"" &info-current-file "\" \"" &info-current-node "\")"
    ))

    ; setup default presentation attributes
    ; 
    (#info-set-mode-line)
    (setq displayed-tab-size 8)

    (beginning-of-node-body)
    (setq @info-node-activated 0)
    (if (&  info-activate-on-entry
	    @info-activate-nodes
	)
	(progn
	    (#info-activate-node)
	    (#info-restore-frame "Frame")
	)
    )

    (if &info-target-dot
	(goto-character (+  &info-target-dot
			    (save-excursion
				(beginning-of-node-body)
				(dot)
			    )
			)

	)
    )
    (error-occurred (#info-presentation-hook))
))

; #info-key-timeout-hook is installed as the key timeout hook in info
; browsers so that it is invoked once after the user hasn't typed anything
; for a second or so.
; 
(defun (#info-key-timeout-hook
    (if @info-activate-nodes
	(progn
	    (if (&  (! @info-node-activated)
		    (! info-activate-on-entry)
		)
		(progn
		    (#info-activate-node)
		    (#info-restore-frame "Frame")
		    (sit-for 0)
		)
	    )
;	    (error-occurred (info-execute-resource "OnKeyTimeOut"))
	)
    )
))

; #info-activate-node executes the OnEntry and Frame actions of the current
; node. 
; 
(defun (#info-activate-node		pop-up-frames	$pop-up-windows $ldot
    (setq $pop-up-windows pop-up-windows)
    (setq pop-up-windows 1)

    (setq $ldot (dot))
    (narrow-bounds-data)
    (beginning-of-node-body)
    (if (looking-at "\*[ \t]*execute:")
	(progn	$prog
	    (end-of-line)
	    (set-mark)
	    (search-forward ">>")
	    (backward-character)
	    (backward-character)
	    (setq $prog (region-to-string))
	    (next-line)
	    (beginning-of-line)
	    (exchange-dot-and-mark)
	    (beginning-of-line)
	    (erase-region)
	    (execute-mlisp-string $prog)
	)
	(looking-at "^#!")
	(save-excursion
	    (beginning-of-line)
	    (set-mark)
	    (end-of-file)
	    (filter-region "/bin/sh")
	    (exchange-dot-and-mark)
	)
    )
    (#info-fill-bindings)
    (if (length @info-last)
	(#info-set-named-button "Last" @info-last)
    )
    (++ @info-node-activated)
    (setq pop-up-windows $pop-up-windows)
    (goto-character $ldot)
    (error-occurred (info-execute-resource "OnEntry"))
))

;----------------------------------------------------------------------
; Creating new node
;----------------------------------------------------------------------

; #info-make-node creates the node specified by &info-target-file and
; &info-target-node.
; 
(defun (#info-make-node	    %creating-node
    (erase-buffer)
    (#info-insert-buttons-template)
    (insert-string "\n\n[body]\n")
    (beginning-of-node-menu 1)	    ; create menu marker if not there already
    (search-reverse "[")
    (if (!= &info-target-file "") (setq &info-current-file &info-target-file))
    (setq &info-current-node &info-target-node)
    (#info-browse-edit)
))

;----------------------------------------------------------------------
; Following links in the current node (menu items, footnotes)
;----------------------------------------------------------------------

; A node may contain links to other nodes.  These links may
; be buttons, menu items, or footnotes.  All of these are really a sort of
; button.  They differ in how the user gets at them.  When any of these
; buttons is activated, its link is followed -- that is, info goes to the
; node associated with the button.
; 
; A menu item may appear only in the node''s menu section.  It is activated
; by the info-go-menu-item command, which asks for the user to type the
; name of the menu item.  The entire name need not be typed; the first item
; that matches the given string is followed.
; 
; A footnote is like a menu item, except that it may appear anywhere in the
; node, not just in the menu section.
; 
; This is the only section that knows about the format of footnotes.
; 
;----------------------------------------------------------------------
; Following button links
;----------------------------------------------------------------------

; A node may have buttons in it.  Each button has a node associated with it.
; Hitting a button goes to its node.  The node may be a script node, which
; will be executed, or it may be a data node.  Most nodes have a Next,
; Previous, and Up button.  Some also have a File button.
; 
; This is the only thing that knows the format of the buttons.
; Presently, buttons are specified by the first line of the node.
; Each button specification is of the form
;	name: node-spec

; #info-insert-buttons-template is invoked by #info-make-node when a new node
; is being created.  It inserts some buttons with associated nodes that are
; likely to be valid for the new node into the proper place in the current
; buffer, so that the user may fill them in.  If @info-last-how is non-null, a
; button will be created by that name.  The name should describe the
; relationship that the new node has with respect to the one that was current
; when it was created.  This button links the new node back to that "previous"
; node.
; 
(defun (#info-insert-buttons-template
    (beginning-of-file)
    (insert-string "Node: " &info-target-node)
    (if (length @info-last-how)
	(insert-string
	    ",  " @info-last-how ": "
	    (if (!= &info-target-file "")
		(concat "(" &info-current-file ")")
		""
	    )
	    &info-current-node
	)
    )
))

; info-go-named-button goes to the node associated with the button whose
; name is given.
; 
(defun (info-go-named-button
    (#info-get-named-button (arg 1 ": info-go-named-button "))
    (#info-go-target-node)
))

; #info-get-named-button parses into &info-target-file and &info-target-node
; the node named by the given button in the current node.
; 
(defun (#info-get-named-button	$ign-bname
    (save-excursion
	(setq $ign-bname (arg 1 ": #info-get-named-button "))
	(setq &info-target-node "Top")
	(end-of-node-header)
	(if (error-occurred
		(search-reverse (concat $ign-bname ":"))
	    )
	    (error-message "This node has no button named " $ign-bname ".")
	)
	(search-forward "")
	(#info-parse-node-spec-in-buffer)
    )
))

; #info-set-named-button sets the value of the given button to the literal
; string given as the second argument.  If the button does not already
; exist, it will be added at the end of the button line.
; 
(defun (#info-set-named-button	$isn-bname  $isn-value
    (save-excursion
	(setq $isn-bname (arg 1 ": #info-set-named-button "))
	(setq $isn-value (arg 2 ":_value: "))
	(setq &info-target-node "Top")
	(end-of-node-header)
	(if (error-occurred
		(search-reverse (concat $isn-bname ":"))
	    )
	    (insert-string (if (bolp) "" ", ") $isn-bname ":")
	    (progn
		(region-around-match 0)
		; mark nodespec after dot
	    	(set-mark)
		(if (error-occurred (re-search-forward "[,\n]"))
		    (end-of-file)
		    (backward-character)
		)
		(erase-region)
	    )
	)
	(insert-string  " " $isn-value)
    )
))

;----------------------------------------------------------------------
; Following menu item links
;----------------------------------------------------------------------

; info-go-menu-item <item-abbrev> activates the first menu item in the current
; node''s menu whose initial substring matches the given string.  If the
; menu is not visible in the current window, it will be scrolled to the top
; of the window.
; 
(defun (info-go-menu-item
    (if (interactive)
	(progn
	    (set-mark)
	    (beginning-of-node-menu)
	    (error-occurred (forward-character))
	    (if (& (> (dot) (mark)) (! (dot-is-visible)))
		(line-to-top-of-window)
		(exchange-dot-and-mark)
	    )
	)
    )
    (#info-goto-menu-item (arg 1 "Menu item: "))
))

; #info-goto-menu-item <item-abbrev> activates the first menu item in the
; current buffer whose initial substring matches the given string.
; 
(defun (#info-goto-menu-item
    (beginning-of-node-menu)
    (#info-get-menu-item (arg 1))
    (setq @info-last-how "Up")
    (#info-go-target-node)
))

(defun (info-go-footnote
    (#info-get-footnote (arg 1 "Go to footnote: "))
    (setq @info-last-how "Up")
    (#info-go-target-node)
))

;----------------------------------------------------------------------
; Activating buttons -- execute action or follow link
;----------------------------------------------------------------------

; #info-list-select is installed as select action in node-list buffers set
; up by #info-node-list-editor.
; 
(defun (#info-list-select
    (beginning-of-word)
    (#info-parse-node-spec-in-buffer)
    (setq @info-last-how "")
    (#info-go-target-node)
))

; #info-select activates whatever type of button dot lies in, whether it be
; a button at the top, footnote, or a menu item.
; 
(defun (#info-select
    (if (error-occurred (info-execute-resource "PointSelect"))
	(#info-activate-button)
    )
))


; #info-activate-button activates whatever type of button dot lies in, whether
; it be a button at the top, footnote, or a menu item.
; 
(defun (#info-activate-button
;    (select-word)
    (save-search
	(if (& (! (looking-at "*")) ; so selecting beginning of line works!
	       (error-occurred (search-reverse "*")))
		; we must be in the button line at the top
		; 
		(if (#in-node-header)
		    (progn
			(re-search-forward "[,\t\n]")
			(search-reverse ":")
			(set-mark)
			(break-string-reverse ",\t ")
			(info-go-named-button (region-to-string))
		    )
		    (#info-activate-word); not predefined button; do "On<word>"
		)
	    ; we must be in a footnote or menu item
	    (progn
		(#info-parse-button)
		(setq @info-last-how "Up")
		(#info-go-target-node)
	    )
	)
    )
))

; #info-activate-word is invoked when the user clicks on something that is not
; an info button (i.e., not a menu item, footnote, or header button).  It
; treats the word around dot as the name of a button.  Each of these buttons
; has a script that is stored as a resource of the node, with the word as the
; resource name.  If authoring, selecting the button edits it.  If browsing,
; selecting the button executes its script.
; 
(defun (#info-activate-word	    $button
    (setq $button
	(use-syntax-table "text-mode"
	    (get-word-in-buffer)
	)
    )
    (if @info-editing
	(edit-resource (concat "On" $button))
	(error-occurred (info-execute-resource (concat "On" $button)))
    )
))

;----------------------------------------------------------------------
; Parsing info node address specification
;----------------------------------------------------------------------

; This is the only section that knows how node addresses are represented as
; text.

; #info-button-to-node returns the full name of the node specified by the
; button string after dot in the current buffer.  The button string may be a
; menu item or footnote, e.g., "* Top:(Dir):"  or "* note Top:(Dir):".
; 
(defun (#info-button-to-node	&info-target-file &info-target-node
    (#info-parse-button)
    (#info-full-target-node)
))

; #info-parse-given-node-spec <string> places into &info-target-file and
; &info-target-node the nodeset and node name of the node named by the given
; string.  This is used by things that read node names from the user.
; 
(defun (#info-parse-given-node-spec	$s $cfile
    (setq $s (arg 1 ": #info-parse-given-node-spec "))
    (setq $cfile &info-current-file)
    (temp-use-buffer "*info-scratch*"
	(erase-buffer)
	(use-syntax-table "info-syntax-table")
	(setq case-fold-search 1)
	(insert-string $s)
	(beginning-of-line)
	(#info-parse-node-spec-in-buffer $cfile "Top")
    )
))

; #info-get-footnote [<footnote-abbrev>] parses into &info-target-file and
; &info-target-node the name of the node referenced by the footnote that
; matches the string given by the argument.  If given no argument, or a null
; argument, uses the first footnote found after dot.  The full name of the
; footnote (sometimes called its "key") is returned in &info-menu-item.  The
; position of the end of the menu item is left in &info-menu-dot.  This works
; no matter where dot is initially positioned.
; 
(defun (#info-get-footnote
    (setq &info-target-node (if (nargs) (arg 1) ""))
    (save-excursion
	(beginning-of-file)
	(if (error-occurred
		(re-search-forward
		    (concat "*[ \t]*note[ \t]*\\(" (quote &info-target-node)
			    "\\w*\\):")))
	    (error-message "No such footnote: " &info-target-node)
	)
	(save-excursion
	    (region-around-match 1)
	    (setq &info-menu-item (setq &info-target-node (region-to-string)))
	    (setq &info-menu-dot (mark))
	)
	(#info-parse-node-spec-in-buffer &info-current-file &info-target-node)
    )
))

; #info-get-menu-item [<item-abbrev>] parses into &info-target-file and
; &info-target-node the name of the node referenced by the menu item that
; matches the string given by the argument.  If given no argument, or a null
; argument, uses the first menu item found after dot.  The full name of the
; menu item (sometimes called its "key") is returned in &info-menu-item.  The
; position of the end of the menu item is left in &info-menu-dot.  This
; assumes that dot is already positioned in the node menu.
; 
(defun (#info-get-menu-item
    (save-search
	(setq &info-target-node (if (nargs) (arg 1) ""))
	(if (error-occurred
		(re-search-forward
		    (concat "^\\*[ \t]*\\(" (quote &info-target-node)
			"[^:]*\\):")
		)
	    )
	    (error-message "No such menu item: " &info-target-node)
	)
	(save-excursion
	    (region-around-match 1)
	    (setq &info-menu-item (setq &info-target-node (region-to-string)))
	    (setq &info-menu-dot (mark))
	)
    )
    (#info-parse-node-spec-in-buffer &info-current-file &info-target-node)
))

; #info-parse-button parses the button string that lies after dot in the
; current buffer, leaving the nodeset and node components in &info-target-file
; and &info-target-node, respectively.  This leaves dot at the end of the
; button string.  The button string is of the form
; 
;   [* <item-name>:][(<setname>)][<nodename>]:[<charpos>]
;
;   (set)one:
;   one:(set):
;   one::
;   one:
; 
; This function should be given a more descriptive name...
; The cruft below, notably #info-activate-button, will grow to use this.
; 
(defun (#info-parse-button
    (setq &info-target-node "")
    (if (|  (&	(<= (dot) @info-menu-marker)
		(looking-at "*[ \t]*note[ \t]+\\([^:]*\\):"))
	    (looking-at "^*[ \t]*\\([^:]*\\):")
	)
	(progn
	    (region-around-match 1)
	    (setq &info-menu-item (setq &info-target-node (region-to-string)))
	    (setq &info-menu-dot (mark))
	    (region-around-match 0)
	)
    )
    (#info-parse-node-spec-in-buffer &info-current-file &info-target-node)
))

; #info-parse-node-spec-in-buffer parses the node and file spec that lies
; after dot in the current buffer, leaving dot after the node spec.  The node
; spec is distinct from a button string, in that the button string contains a
; node spec within it.  The file and node are left in &info-target-file and
; &info-target-node, respectively.  The arguments give the defaults for the
; file node name, if either is missing from the node address spec.  The
; position of dot within the node may optionally appear as a decimal number
; after a ':'.
; 
;   (file)node:102
; 
;
; Node and file aliasing are done here:
; 
;   dir	-> info-root-file
; 
(defun (#info-parse-node-spec-in-buffer	    $dfl-file	$dfl-node
    (if (error-occurred (setq $dfl-file (arg 1)))
	(setq $dfl-file &info-current-file))	; if we''re in right buffer
    (if (error-occurred (setq $dfl-node (arg 2)))
	(setq $dfl-node "top"))
    (use-syntax-table "info-syntax-table"
	(save-search
	    (if (looking-at "[\t ]*(\\(\\w*\\))[\t ]*\\(\\w*\\)")
		(progn 
		    (region-around-match 1)
		    (setq &info-target-file (region-to-string))
		    (region-around-match 2)
		    (if (| (= &info-target-file "dir")
			    (= &info-target-file "Dir")
			    (= &info-target-file "DIR"))
			(setq &info-target-file info-root-file))
		)
		(looking-at "[\t ]*\\(\\w*\\)")
		(progn
		    (region-around-match 1)
		    (setq &info-target-file "")
		)
		(error-message "Missing node specification.")
	    )
	    (setq &info-target-node (region-to-string))
	    (if (looking-at ":[0-9]")
		(progn
		    (forward-character)
		    (set-mark)
		    (end-of-word)
		    (setq &info-target-dot (+ (region-to-string)))
		)
		(progn
		    (setq &info-target-dot 0)
		    (error-occurred (re-search-forward ":*"))
		)
	    )
	)
    )
    (if (= &info-target-node "") (setq &info-target-node $dfl-node))
    (if (= &info-target-file "") (setq &info-target-file $dfl-file))
))

; #info-full-target-node returns a "pretty-printed" representation of the
; target file and node.  This specification may be re-read by
; #info-parse-node-spec-in-buffer.  If an argument is given (only its presence
; or absence matters, it is otherwise ignored), the full node representation
; will be returned, which has a dot position after a colon.
; 
(defun (#info-full-target-node
    (concat "(" (if (= &info-target-file "")
		     &info-current-file
		     &info-target-file)
	    ")" &info-target-node
	    (if (>= (nargs) 1)
		(concat ":" (+ &info-target-dot))
		""
	    )
    )
))

; #info-full-current-node returns a "pretty-printed" representation of the
; current file and node.  This specification may be re-read by
; #info-parse-node-spec-in-buffer.  If an argument is given (only its presence
; or absence matters, it is otherwise ignored), the full node representation
; will be returned, which has a dot position after a colon.
; 
(defun (#info-full-current-node
    (concat "(" &info-current-file
	    ")" &info-current-node
	    (if (>= (nargs) 1)
		(concat ":" (+ (dot)))
		""
	    )
    )
))

;----------------------------------------------------------------------
; fetching and putting entries in the database
;----------------------------------------------------------------------

; This section maintains the LastUpdate and LastCompiled timestamps,
; and offers to save window layout.
; 
; This is the only section that knows how to map info file/node specifiers
; into Emacs database keys.

; #info-put-node replaces the stored image of the current node (as given by
; &info-current-file and &info-current-node) with the contents of the
; current buffer, creating a new entry if necessary.  If the current buffer is
; empty, the node will be deleted altogether after asking for confirmation.
; If the node name given by the Node: button is different than the name that
; the node was last retrieved under, the node will be renamed; it will no
; lonager be accessible under the old name.
; 
; 
(defun (#info-put-node	    $ipe-key	    $ipe-buf	$ipe-time
    (setq $ipe-buf  (current-buffer-name))
	
    (setq $ipe-key (case-string-lower (concat
	&info-current-file ":" &info-current-node
    )))

    (if buffer-is-modified
	(if (buffer-size)
	    (save-restriction
		(if (& (> (number-of-windows) 2)
			info-save-window-layout
			(confirm "Save window layout with node? ")
		    )
		    (#info-save-frame "Frame")
		)
		; LATER: here is where to check if modified since visited
		; need to add bufspec variable &info-visit-time.
		; 
		(string-to-resource "LastUpdate" (concat
		    (users-login-name) "@" (system-name) ",\t"
		    (current-time) "\t"
		    (setq $ipe-time (current-numeric-time))
		))
		(if (is-bound %info-compiled-node)
		    (string-to-resource "LastCompiled" $ipe-time)
		)
		(widen-region)
		(if (error-occurred (#info-get-named-button "Node"))
		    (#info-set-named-button "Node" &info-current-node)
		)
		(if (|	(! (s= &info-target-node &info-current-node))
			(! (s= &info-target-file &info-current-file))
		    )
		    (if (| info-auto-create-nodes
			    (confirm (concat
				"Really rename from (" &info-current-file ")"
				&info-current-node "? "
			    ))
			)
			(progn
			    (progn &info-target-file &info-target-node
				(setq &info-target-file &info-current-file)
				(setq &info-target-node &info-current-node)
				(#info-delete-target-node)
			    )
			    (setq &info-current-file &info-target-file)
			    (setq &info-current-node &info-target-node)
			    (setq $ipe-key (case-string-lower (concat
				&info-target-file ":" &info-target-node
			    )))
			    (#info-set-mode-line)
			)
			(progn
			    (setq &info-target-file &info-current-file)
			    (setq &info-target-node &info-current-node)
			)
		    )
		)
		(normalize-this-node)
		(if (|	(!= $ipe-key "dir:top")
			(confirm "Replace top node? ")
		    )
		    (if info-use-script
			(progn	    $buf
			    (setq $buf (current-buffer-name))
			    ; create it if needed
			    (#with-script-node-body $ipe-key 1
				(erase-region)
				(yank-buffer $buf)
			    )
			)
			(progn
			    (error-occurred (info-execute-resource "OnSave"))
			    (if (error-occurred 
				   (put-database-entry
				       info-search-list
				       $ipe-key)
				)
				(save-excursion $msg
				    (setq $msg (last-error-message))
				    (if (& (! (file-exists "~/info"))
					   (confirm 
						"Create your own database? ")
					)
					(progn
					    (create-database "~/info")
					    (put-database-entry
						info-search-list
						$ipe-key
					    )
					)
					(error-message $msg)
				    )
				)
			    )
			)
		    )
		)
		(make-buffer-unmodified)
		(message "Updated node " (#info-full-target-node))
	    )
	    (if (| info-auto-create-nodes
		    (confirm (concat "Really delete node "
				(#info-full-target-node) "? "))
		)
		(progn
		    (#info-delete-target-node)
		    (make-buffer-unmodified)
		    (#info-pop-stack)	; discard this now-deleted one
		    (info-go-back)	; go to the last one
		)
		(message "*Not* deleting node " (#info-full-target-node))
	    )
	)
	(message "Node not modified, so no update needed.")
    )
))

; #info-delete-target-node deletes the node given by &info-target-file and
; &info-target-node from the search list given by info-search-list in the
; current buffer.
; 
(defun (#info-delete-target-node	$ide-key
    (setq $ide-key (case-string-lower (concat
	&info-target-file ":" &info-target-node
    )))
    (if info-use-script
	(progn
	    (#with-script-node-body $ide-key 0
		(previous-line)
		(beginning-of-line)
		(erase-region)
		(next-line)
		(beginning-of-line)
		(erase-region)
	    )
	)
	(progn	$node
	    (setq $node (#info-full-target-node))
	    (if (error-occurred
		    (remove-database-entry info-search-list $ide-key)
		)
		(message "Didn't delete node " $node ", " (last-error-message)
		)
		(message "Deleted node " $node)
	    )
	)
    )
))

; #info-fetch-target-node replaces the contents of the current buffer with the
; contents of the node given by &info-target-file and &info-target-node.
; Tries lowercased key first, then tries case-literal key if that fails.
; Raises error if entry does not exist.
;
(defun (#info-fetch-target-node
    (setq read-only 0)
    (widen-region)
    (erase-buffer)
    (#info-insert-target-node)
    (setq @info-menu-marker (save-excursion
				(if (error-occurred (beginning-of-node-menu))
				    (end-of-file)
				    (dot)
				)
			    )
    )
))

; #info-insert-target-node inserts the node given by &info-target-file and
; &info-target node into the current buffer at dot.
; 
(defun (#info-insert-target-node   $key $keyc
    (set-mark)
    (insert-string
	(if (= "" &info-target-file) &info-current-file &info-target-file)
	":" &info-target-node)
    (setq $keyc (region-to-string))
    (case-region-lower)
    (setq $key (region-to-string))
    (erase-region)
    (if info-use-script
	(insert-string (#with-script-node-body $key 0 (region-to-string)))
	(if (error-occurred (fetch-database-entry info-search-list $key))
	    (fetch-database-entry info-search-list $keyc)
	)
    )
))

; #with-script-node-body <key> <create> <args>
;
; Evaluates args with region set (NOT narrowed) around the body of the <key>
; node in the script buffer, given by info-script-buffer.  If no node has that
; name, a new entry is created if the first arg <create> is nonzero.
; 
(defun (#with-script-node-body	    $delim  $snb-key $snb-sl
    (setq $snb-key (arg 1))
    (setq $snb-sl info-search-list)
    (temp-use-buffer info-script-buffer
	(if (save-search    
		(&  (error-occurred
			(re-search-forward (concat
			    "^dbadd " $snb-sl " \"" $snb-key "\""
			))
		    )
		    (error-occurred (re-search-reverse ""))
		)
	    )
	    (if (arg 2)	    ; if we should create a new one
		(progn
		    (setq $delim "</FoO ThE bAr/>")
		    (beginning-of-file)
		    (insert-string "dbadd " $snb-sl
			" \"" $snb-key "\" <<\"" $delim "\"\n" $delim "\n"
		    )
		    (previous-line)
		    (set-mark)
		    (progn-args 3)
		)
		(error-message "No such key " $snb-key)
	    )
	    (progn
		(save-search
		    (re-search-forward "<<\"*\\([^\"\n]*\\)\"*$")
		    (region-around-match 1)
		    (setq $delim    (region-to-string))
		    (next-line)
		    (beginning-of-line)
		    (set-mark)
		    (re-search-forward (concat "^" $delim "$"))
		    (beginning-of-line)
		    (exchange-dot-and-mark)
		)
		(progn-args 3)
	    )
	)
    )
))

;----------------------------------------------------------------------
; Node compilation; update timestamp
;--------------------------------------------------------------------

(defun (info-compile-node	&info-target-node	&info-target-file
    %info-compiled-node	    ; cause #info-put-node to update compile time

    (if (| (! (interactive))
	   (confirm "Compile current node? ")
	)
	(progn
	    (setq &info-target-file &info-current-file)
	    (setq &info-target-node &info-current-node)
	    (if (interactive)
		(message-for 0 "Compiling...")
	    )
	    (#info-fetch-target-node)
	    (narrow-bounds-data)
	    (info-execute-resource "Compile")
	    (if (& (buffer-is-modified)
		   (confirm "Save compiled node? ")
		)
		(#info-put-node)
	    )
	)
    )
))


; info-check-compile compiles the current node if it has been updated since
; it was last compiled.  This is most often called from a node''s OnEntry
; handler.
; 
(defun (info-check-compile
    (if (>  (#info-node-update-time)
	    (#info-node-compile-time)
	)
	(progn
	    (message-for 0 "Node updated since last compiled, compiling...")
	    (info-compile-node)
	)
    )
))

; #info-node-compile-time returns the last word in the LastCompiled
; resource, which is set by info-compile-node.
; 
(defun (#info-node-compile-time	    $in-buf
    (setq $in-buf (current-buffer-name))
    (temp-use-buffer "*info-scratch*"
	(erase-buffer)
	(fetch-resource "LastCompiled" $in-buf)
	(end-of-file)
	(set-mark)
	(backward-word)
	(region-to-string)
    )
))

; #info-node-update-time returns the last word in the LastUpdate
; resource, which is set by #info-put-node.
; 
(defun (#info-node-update-time	$in-buf
    (setq $in-buf (current-buffer-name))
    (temp-use-buffer "*info-scratch*"
	(erase-buffer)
	(fetch-resource "LastUpdate" $in-buf)
	(end-of-file)
	(set-mark)
	(backward-word)
	(if (region-size)
	    (region-to-string)
	    0
	)
    )
))

;----------------------------------------------------------------------
; filling in templates in nodes
;----------------------------------------------------------------------

; #info-fill-bindings [<client-buffer>] fills in Emacs description templates
; in the current buffer.  It replaces all occurrences after dot of template
; strings %Cxxx with a string generated when it is run.  For instance, it
; replaces %Wxxx that describes the keystrokes that invoke the function xxx.
; If it is given a buffer name argument, it evaluates the values in that
; buffer.  If given no argument, it evaluates them in the current buffer.
;
; The template strings may be one of the following:
; 
;   %Wfunc	key to which func is bound in local or global keymap
;   %wfunc	key to which func is bound in local keymap only
;   %Dfunc	one-line description of function
;   %Vvar	one-line description of variable
;   %Bbuffer	contents of buffer
;   %bbuffer	current line of buffer
;   %rresource	
;   %$var	value of variable
; 
; LATER
; 
;   %Nnode	to include the text of an info node.  Such included nodes
;		should have their own templates filled.
;

(defun (#info-fill-bindings	$client-buffer
    (setq $client-buffer
	(if (nargs)
	    (arg 1 ": #info-fill-bindings (for buffer) ")
	    (current-buffer-name)
	)
    )    
    (save-excursion 
	(while (! (error-occurred
		    (re-search-forward "%\\(.\\)\\([^ \t\n]*\\)")))
	    (progn	$name  $func
		(region-around-match 1)
		(setq $func (region-to-string))
		(region-around-match 2)
		(setq $name (region-to-string))
		(region-around-match 0)
		(erase-region)
		(error-occurred
		    (if (= $func "B")
			(yank-buffer $name)
			(insert-string
			    (temp-use-buffer $client-buffer
				(if (= $func "W")
					(where-is-bound $name)
				    (= $func "w")
					(where-is-locally-bound $name)
				    (= $func "D")
					(#brief-function-description $name)
				    (= $func "V")
					(#brief-variable-description $name)
				    (= $func "$")
					(execute-mlisp-string $name)
;				    (= $func "N")
;					(insert-info-node $name)
				    (concat "%" $func $name)
				)
			    )
			)
		    )
		)
		(if (! (region-size))
		    (progn 
			(insert-string
			    (where-is-bound "execute-extended-command")
			    $name
			)
			(use-local-map "Minibuf-local-NS-map"
			    (insert-string
				(where-is-bound "self-insert-and-exit")
			    )
			)
		    )
		)
	    )
	)
    )
))


;----------------------------------------------------------------------
; Operations on links
;----------------------------------------------------------------------

; normalize-this-node removes redundant nodeset names in links to nodes in the
; same nodeset as this node.  It assumes that the buffer has been narrowed to
; enclose only the target node, and is intended to be invoked within the body
; of with-all-nodes.
; 
; Later: This should really use a #with-all-links.  At the moment it uses a
; quick shortcut that only finds links with nodeset names in them.
; 
(defun (normalize-this-node	$tfile	$re1 $re2
    (save-excursion
	(beginning-of-file)
	(error-occurred (re-replace-string
	    (concat "\\(:[ \t]*\\)\\((" &info-target-file ")\\)")
			    "\\1")
	)
	(error-occurred (re-replace-string
	    (concat "\\(*[ \t]*note[ \t]*\\)\\((" &info-target-file ")\\)")
			     "\\1")
	)
    )
))

; with-each-link progns its args on each link in the current buffer, with
; the region set around the name of the node.
; links are:	menu	    * <menu-item-name>:<ws*>[<nodespec>]:	
;				In menu (body after * menu:)
;		button	    <button-name>:<ws*><nodepec> 
;		footnote    * note <note-name>:
;				Not at beginning of any line after "* menu:" !
; 
; references are:
;   file:line:<text of line>
; THIS IS NOT FINISHED YET! - mg
; 
(defun (with-each-link	    $tfile
    (beginning-of-file)
    (while (! (& (error-occurred (re-search-forward
		    "^*[^:]*:[ \t]*\\([^:]*\\):"))
		  (error-occurred
		      (re-search-forward "* note[ \t]*(\\([^)]*\\))"))
	      )
	   )
	(save-excursion
	    (region-around-match 1)
	    (exchange-dot-and-mark)
	    (if (looking-at "[\t ]*(\\(\\w*\\))[\t ]*\\(\\w*\\)")
		(progn 
		    (region-around-match 1)
		    (setq &info-target-file (region-to-string))
		    (region-around-match 2)
		    (if (| (= &info-target-file "dir")
			    (= &info-target-file "Dir")
			    (= &info-target-file "DIR"))
			(setq &info-target-file info-root-file))
		)
		(looking-at "[\t ]*\\(\\w*\\)")
		(progn
		    (region-around-match 1)
		    (setq &info-target-file "")
		)
		(error-message "Missing node specification.")
	    )
	)
	(progn-args 1)
    )
))

; list-links-in-this-node generates a list of all the nodes that this node
; refers to.
; 
(defun (list-links-in-this-node
    (temp-use-buffer "*links*" (erase-buffer))    
    (with-each-link
	(append-string-to-buffer "*links*" 
	    (concat (#info-full-target-node) "\n"))
    )
    (#insert-or-typeout (interactive) "*links*")
))


;----------------------------------------------------------------------
; Load time initialization
;----------------------------------------------------------------------

(with-local-map "@info-editor-keymap"
    (local-rebind "#info-put-node"	"write-current-file"	"\^X\^S")
    (local-rebind "info-toggle-edit"	"exit-emacs")
    (local-rebind "info-toggle-edit"	"toggle-application-subsystem")
    (local-rebind "info-abort-edit"	"abort-recursive-edit"	"\^]")

    ; we make this binding in case the user has not globally bound
    ; toggle-application-subsystem
    ; 
    (local-bind-to-key 	"info-toggle-edit"	    #toggle-edit-key)
)

(with-local-map "@info-browser-keymap"
    (local-rebind "info"			"info")
    (local-rebind "illegal-operation"		"self-insert")
    (local-rebind "meta-digit"			"digit")

    (local-bind-to-key "execute-extended-command"	":")
    (local-bind-to-key "point-select"			"\r" "\n")

    (local-bind-to-key  "search-forward"		"s")
    (local-bind-to-key  "scroll-one-line-down"		"a")
    (local-bind-to-key  "scroll-one-line-up"		"z" "\^z")
    (local-bind-to-key  "next-window"			"w")
    (local-bind-to-key  "next-page"			" ")
    (local-bind-to-key  "previous-page"			"\^h")
    (local-bind-to-key  "beginning-of-file"		"b")
    (local-bind-to-key  "end-of-file"			"e")

    (local-bind-to-key  "info-quit-browser"		"q")

    (local-bind-to-key  "info-help"			"h")
    (local-bind-to-key  "info-command-summary"		"?")

    (local-bind-to-key  "info-go-footnote"		"f")
    (local-bind-to-key  "info-go-menu-item"		"m")

    (local-bind-to-key  "info-go-up"			"u")
    (local-bind-to-key  "info-go-next"			"n")
    (local-bind-to-key  "info-go-previous"		"p")

    (local-bind-to-key  "info-go-menu-path"		"@")
    (local-bind-to-key  "info-go-back"			"l")
    (local-bind-to-key  "info-go-dir"			"d")
    (local-bind-to-key  "info-go-top"			"t")
    (local-bind-to-key	"info-go-home"			"i")
    (local-bind-to-key	"info-go-here"			".")
    (local-bind-to-key  "info-go-node"			"g")
    (local-bind-to-key  "info-execute-node"		"x")
    (local-bind-to-key  "info-compile-node"		"C")
    (local-bind-to-key  "info-edit-recent-nodes"	"r")

    (local-bind-to-key	"edit-info-search-list"		"\ee")
    (local-bind-to-key  "info-toggle-author"		"\e\^e")

    (local-rebind	"info-toggle-edit"	    "exit-emacs")

    ; we make this binding in case the user has not globally bound
    ; toggle-application-subsystem
    ; 
    (local-bind-to-key 	"info-toggle-edit"	    #toggle-edit-key)
)

(use-syntax-table "info-syntax-table"
    (modify-syntax-entry "w     -~")
    (modify-syntax-entry "     ,:") ; used to have .
)

(#info-in-stack-buffer
    (setq needs-checkpointing 0)
    (#info-node-list-editor)
)

; if this Emacs was invoked as "info", then Globalpro.ml loaded info.ml, and
; here we are.  Go to the users home node.
; 
(if (= (argv 0) "info")
    (progn info-auto-create-nodes
	(setq info-auto-create-nodes 1)	    ; create it if it does not exist
	(info)
	(info-go-home)
    )
)
(novalue)
