; info-author.ml    authoring nodes in the info hypertext system
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This file defines functions that
;	do things to sets of nodes
;	do things to node scripts

;----------------------------------------------------------------------
; Doing something to all nodes
;----------------------------------------------------------------------

; with-all-nodes   <statements>
;
; Does something to each node defined in a dbbuild script.
; For each node in the dbbuild script in the current buffer,
; narrows the buffer to enclose only that node and progns its args.

; When the args are executed, &info-target-file and &info-target-node
; hold the file and node components of the name, and @info-this
; holds the "pretty-printed" full nodespec.
; 
(defun (with-all-nodes	
    @info-this   &info-target-node &info-target-file

    (#info-time-operation
    (if info-use-script
	(temp-use-buffer info-script-buffer
	    (setq body-regexp "^dbadd ")
	    (with-each-body	    ; binds %percent for us
		; assume this script was produced by dblist -p
		(provide-prefix-argument 12 (forward-character))
		(set-mark)
		(end-of-line)
		(provide-prefix-argument 21 (backward-character))
		(setq @info-this (region-to-string))
		(temp-use-buffer "*scratch*"
		    (use-syntax-table "info-syntax-table"
			(erase-buffer)
			(insert-string "(" @info-this)
			(beginning-of-file)
			(replace-string ":" ")")
			(#info-parse-node-spec-in-buffer)
			(mark-whole-buffer)
			(setq @info-this (region-to-string))
		    )
		)
		(++ %node-count)
		(progn-args 1)
	    )
	)
	(temp-use-buffer "*info-keys*"	    %percent
	    (erase-buffer)
	    (list-database-keys (#info-database-file))
	    (beginning-of-file)
	    (for-each-line-in-buffer
		(setq %percent (dot-percent))
		(end-of-line)
		(setq %word (region-to-string))
		(temp-use-buffer "*info-scratch*"
		    (erase-buffer)
		    (fetch-database-entry info-search-list %word)
		    (mark-whole-buffer)
		    (setq buffer-is-modified 0)
		    (temp-use-buffer "*scratch*"
			(use-syntax-table "info-syntax-table"
			    (erase-buffer)
			    (insert-string "(" %word)
			    (set-mark)
			    (beginning-of-file)
			    (replace-string ":" ")")
			    (#info-parse-node-spec-in-buffer)
			    (mark-whole-buffer)
			    (setq @info-this (region-to-string))
			)
		    )
		    (++ %node-count)
		    (save-excursion (progn-args 1))
		    (if buffer-is-modified
			(put-database-entry info-search-list %word)
		    )
		)
	    )
	)
    )
    )
))

; #info-time-operation evaluates its arguments and reports, via message, how
; long the operation took, how many nodes were affected, and the rate in
; nodes per second.  The arguments should increment %node-count for each
; node affected.
; 
(defun (#info-time-operation
    %node-count %time

    (setq %time (current-numeric-time))
    (progn-args 1)
    (setq %time (+ (- (current-numeric-time) %time) 1))
    (message "Did " %node-count " nodes in " %time
	" secs -> "	(/ %node-count %time) " nodes/sec"
    )
))   

; #info-database-file returns the name of the database file at the head of
; the info-search-list of the current info browser (the current buffer).
; 
(defun (#info-database-file
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(&list-databases)
	(beginning-of-file)
	(re-search-forward (concat "^" 
			       (temp-use-buffer info-buffer
				   (concat info-search-list)
			       )
			       ":$"
	))
	(next-line)
	(beginning-of-line)
	(set-mark)
	(delete-white-space)
	(use-syntax-table "file-name" (forward-word))
	(region-to-string)
    )
))

;----------------------------------------------------------------------
; Doing things to this node''s children
;----------------------------------------------------------------------

; with-each-child-node evaluates its arguments with the contents of each child
; node in turn in the current buffer.  This node''s child nodes are those
; in the menu between lines of dashes (-----).  If the args leave the buffer
; modified, the node will be updated with its contents.
; 
; The nodes are only read into the buffer.  They are *not* "fully visited" --
; their OnEntry actions are not taken.  When the body args are evaluated, the
; following variables are set to the names of neighboring nodes relative to
; the current node.
; 
;	@info-previous	    node previous in sequence
;	@info-next	    node next in sequence
;	@info-up	    node above this one
;	@info-this	    the name of this node
;
; Unpredictable things will happen if the arguments set these variables.
; 
(defun (with-each-child-node
    (child-menu-to-node-list "*child-node-list*")
    (with-each-node-in-list "*child-node-list*"
	(progn-args 1)
    )
))

;----------------------------------------------------------------------
; Doing things to the all nodes in this tree
;----------------------------------------------------------------------

; node-is-leaf returns nonzero if the current node has no children.
; It returns zero if the node has one or more menu items.
; 
(defun (node-is-leaf
    (save-excursion 
	(error-occurred 
	    (beginning-of-node-menu)
	    (re-search-forward "^*")
	)
    )
))

(setq-default &tree-level 0)

; with-each-tree-node <enter> <exit> recursively descends, depth-first, the
; tree rooted at the current node.  The <enter> action is taken before
; descending to the child nodes, the <exit> action is taken after descending
; them.
; 
; For each node, starting with the current node, with-each-tree evaluates its
; first argument.  If the node has children, it then invokes itself, with the
; same arguments, on each of the child nodes.  Finally, it evaluates the
; second argument, if one is given.
;
(defun (with-each-tree-node
    (arg 1)
    (++ &tree-level)
    (if (! (node-is-leaf))	    ; if we have children
	(save-node		    $n-list  %node-count
	    (setq $n-list (concat "*node-list-" &tree-level "*"))
	    (child-menu-to-node-list $n-list)
	    (with-each-node-in-list	$n-list
		(with-each-tree-node
		    (arg 1)
		    (if (>= (nargs) 2) (arg 2) (nothing))
		)
		(check-for-abort (concat
		    %percent "% done with subtree; level " &tree-level
		    "  node " %node-count

		))
	    )
	)
    )
    (-- &tree-level)
    (if (>= (nargs) 2) (arg 2))
    (make-buffer-unmodified)
))



; list-tree-nodes generates a list of the nodes in the tree under the
; current node.
; 
(defun (list-tree-nodes
    (temp-use-buffer "*database-key-list*" (erase-buffer))
    (with-each-tree-node
	(append-string-to-buffer "*database-key-list*" 
	    (concat (#info-full-current-node) "\n")
	)
    )
    (setq @editor-object-name   "tree nodes")
    (#insert-or-typeout (interactive) "*database-key-list*")
))

; index-tree-nodes <index-node> generates an index of all the nodes in the
; tree whose root is the current node.  The nodes are listed in the menu of
; the given index node, which must not exist already.
; 
(defun (index-tree-nodes
    (temp-use-buffer "*tree-nodes*"
	(list-tree-nodes)
    )
    (#create-index-node
	"(index-tree-nodes \"\")"
	(concat "All tree nodes under " (#info-full-current-node)
		", sorted by time")
	(arg 1 ": index-tree-nodes (index node, RETURN to re-use this one) ")
	(yank-buffer "*tree-nodes*")
    )
))

;----------------------------------------------------------------------
; Doing things to each leaf node below this node
;----------------------------------------------------------------------

; with-each-leaf-node evaluates its arguments in each leaf node in the
; tree below the current node.
; 
(defun (with-each-leaf-node
    (with-each-tree-node
	(if (node-is-leaf)
	    (progn-args 1)
	)
    )
))

; list-leaf-nodes generates a list of the nodes in the tree under the
; current node.
; 
(defun (list-leaf-nodes
    (temp-use-buffer "*database-key-list*" (erase-buffer))
    (with-each-leaf-node
	(append-string-to-buffer "*database-key-list*" 
	    (concat (#info-full-current-node) "\n")
	)
    )
    (#insert-or-typeout (interactive) "*database-key-list*")
))

; index-leaf-nodes <index-node> generates an index of nodes that are leaf
; nodes in the tree below the current node.  The nodes are listed in the menu
; of the given index node, which must not exist already.
; 
(defun (index-leaf-nodes
    (#create-index-node
	"(index-leaf-nodes \"\")"
	(concat "All leaf nodes under " (#info-full-current-node)
		", sorted by time")
	(arg 1 ": index-leaf-nodes (index node, RETURN to re-use this one) ")
	(list-leaf-nodes)
    )
))


;----------------------------------------------------------------------
; Operations on child nodes
;----------------------------------------------------------------------
; LATER:
;   copy-child-nodes
;   copy-nodeset
;   copy-tree
;   script-tree
;   move-tree

; order-child-nodes sets the next and previous links in the nodes in this
; node''s menu so as to form a tour in the order given by the menu.
; It sets the next, previous, and up links in all the nodes in the tour.
; 
(defun (order-child-nodes
    (message-for 0 "Ordering child nodes...")
    (with-each-child-node
	(check-for-abort (concat "order-child-nodes "
				%percent
				"%, doing " @info-this
	))
	(if (length @info-next)
	    (#info-set-named-button "Next"	@info-next)
	)
	(if (length @info-previous)
	    (#info-set-named-button "Previous"	@info-previous)
	)
	(if (length @info-up)
	    (#info-set-named-button "Up"	@info-up)
	)
	(if (length @info-this)
	    (#info-set-named-button "Node"	@info-this)
	)
    )
    (novalue)
))

;----------------------------------------------------------------------
; Moving nodes to a different nodeset
;----------------------------------------------------------------------

; move-this-node moves the current node to the given nodeset.
; It tries to make sure that links in the node still point to the right
; place if they had been implicitly using the former nodeset.
; 
(defun (move-this-node	$mtn-set   $lset
    (setq $mtn-set (arg 1 ": move-this-node (to set) "))
    (setq $lset &info-current-file)
    (with-this-node			    &info-target-file
	(setq &info-target-file $mtn-set)
	(#info-set-named-button "Node" (#info-full-target-node))
	; try to ensure that links that point at nodes that had been in the
	; same set now still point at those nodes.
;	(error-occurred (replace-string "::" (concat ":(" $lset "):")))
    )
))

; move-child-nodes moves the current node''s child nodes to the given nodeset.
; 
(defun (move-child-nodes    $mcn-set

    (setq $mcn-set (arg 1 ": move-child-nodes (to set) "))
    (message-for 0 "Moving child nodes to set " $mcn-set "...")
    (with-each-child-node
	(check-for-abort (concat "move-child-nodes "
				%percent
				"%, doing " @info-this
	))
	(move-this-node $mcn-set)
    )
    (with-this-node
	(mark-node-child-menu)
	(narrow-bounds-region
	    (error-occurred (re-replace-string
		    "::\\|:([^)]+):"
		    (concat ":(" $mcn-set "):")
	    ))
	)
    )
))

; move-node-and-children moves this node and all its children to the given
; nodeset.
; 
(defun (move-node-and-children	$mf-set
    (setq $mf-set (arg 1 ": move-node-and-children (to set) "))
    (move-child-nodes $mf-set)
    (move-this-node $mf-set)
))

(defun (delete-child-node	$dcn-node
    (setq $dcn-node (arg 1 ": delete-child-node "))
    (with-this-node
	(delete-node-menu-item $dcn-node)
    )
    (message-for 0 "Deleting node " $dcn-node "...")
    (delete-node $dcn-node)
    (message-for 0 "Deleted node " $dcn-node)
))

(defun (delete-child-nodes
    (if (& (interactive) (! (confirm "Really delete all child nodes? ")))
	(error-message "Aborted, no nodes deleted")
    )
    (message-for 0 "Deleting child nodes...")

    (with-each-child-node   &info-target-node	&info-target-file
	(setq &info-target-node &info-current-node)
	(setq &info-target-file &info-current-file)
	(#info-delete-target-node)
    )

    (if (confirm "Delete child menu from this node? ")
	(with-this-node
	    (mark-node-child-menu)
	    (erase-region)
	)
    )
))

(defun (delete-this-node
    (with-this-node
	(erase-buffer)
	(++ buffer-is-modified)
    )
    (info-go-back)
))

(defun (delete-node &info-target-file &info-target-node
    (#info-parse-given-node-spec (arg 1 ": delete-node (named) "))
    (#info-delete-target-node)
    (if (&  (= &info-target-node &info-current-node)
	    (= &info-target-file &info-current-file)
	)
	(progn
	    (make-buffer-unmodified)
	    (#info-pop-stack)	; discard this now-deleted one
	    (info-go-back)	; go to the last one
	)
    )
    (novalue)
))

;----------------------------------------------------------------------
; Doing things to node scripts
;----------------------------------------------------------------------

; append-node-to-script [<script-buffer>] appends the current node to the
; script in the buffer given by <script-buffer>.  If given no argument,
; appends the node to the buffer named by info-script-buffer.
;
(defun (append-node-to-script	$ibuf	$sbuf
    (setq $ibuf (current-buffer-name))
    (setq $sbuf (if (nargs)
		    (arg 1 ": append-node-to-script (buffer) ")
		    info-script-buffer
		)
    )
    (if (! (length $sbuf)) (setq $sbuf info-script-buffer))
    (if (& info-use-script (= info-script-buffer $sbuf))
	(error-message "Cannot add to script while accessing it!")
    )
    (save-restriction
	(widen-region)

	(temp-use-buffer $sbuf
	    (end-of-file)
	    (set-mark)
	    (insert-string "dbadd info \""
		(quote-mlisp-string (concat 
		    &info-target-file ":"
		    &info-target-node
		))
	    )
	    (case-region-lower)
	    (insert-string "\" <<\"</FoO ThE bAr/>\"\n")
	    (yank-buffer $ibuf)
	    (if (!= (preceding-char) '\n')
		(insert-character '\n')
	    )
	    (insert-string "</FoO ThE bAr/>\n")
	)
    )
))


; read-node-script reads the node script in the current buffer into the info
; database.  It skips any mail headers at the beginning of the buffer.
; 
(defun (read-node-script
    (message-for 0 "Reading node script...")
    (save-excursion
	(beginning-of-file)
	(if (! (looking-at "^dbadd"))
	    (re-search-forward "^dbadd")
	)
	(beginning-of-line)
	(set-mark)
	(end-of-file)
	(filter-region (concat
	    "cd " (expand-file-name (file-directory-name
					(#info-database-file)))
	    ";dbbuild"
	))
    )    
    (message "Done!")
))

; script-child-nodes [<script-buffer>] appends the child nodes to the dbbuild
; script in the buffer named by <script-buffer>.  If given no argument,
; appends the node to the buffer named by info-script-buffer.
; 
(defun (script-child-nodes  $scn-buf
    (setq $scn-buf (if (nargs)
		       (arg 1 ": script-child-nodes (buffer) ")
		       info-script-buffer
		    )
    )
    (if (! (length $scn-buf)) (setq $scn-buf info-script-buffer))
    (message-for 0 "Building script of child nodes...")
    (with-each-child-node
	(check-for-abort (concat "script-child-nodes "
				%percent
				"%, doing " @info-this
	))
	(append-node-to-script $scn-buf)
	(make-buffer-unmodified)
    )
))

;----------------------------------------------------------------------
; Mailing node scripts
;----------------------------------------------------------------------

; mail-node-script sends a mail message containing the nodescript in
; info-script-buffer to the address given.
; 
(defun (mail-node-script	$sbuf	$addr
    (setq $sbuf info-script-buffer)
    (setq $addr (arg 1 ": mail-node-script (to address) "))
    (message-for 0 "Sending node script in " $sbuf " to " $addr "...")
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(insert-string
	    "# The script below generates info nodes.  To do so:\n"
	    "# Outside emacs:  dbbuild on the body of this message\n"
	    "# In emacs:  ESC-x read-node-script (ignores mail headers)\n\n"
	)
	(yank-buffer $sbuf)
	(mark-whole-buffer)
	(filter-region (concat "mail " $addr))
    )
    (message "Sent node script in " $sbuf " to " $addr)
))

(defun (mail-child-nodes       $mca-addr
    (setq $mca-addr (arg 1 ": mail-child-nodes (to address) "))
    (save-excursion	    info-script-buffer
	(setq info-script-buffer "*nodescript*")
	(temp-use-buffer info-script-buffer (erase-buffer))
	(script-child-nodes)
	(mail-node-script $mca-addr)
    )
))

; check-info-database-script checks the script in the current buffer
; for nodes embedded inside of other nodes, improper node brackets,
; etc.
; 
(defun (check-info-database-script	$node-terminator
    (setq $node-terminator "^</FoO ThE bAr/>$")
    (setq body-regexp "^dbadd ")
    (beginning-of-file)
    (message-for 0 "Looking for embedded nodes...")
    (while (! (error-occurred
		  (re-search-forward "^Node: ")
	))
	(save-excursion
	    (previous-line)
	    (beginning-of-line)
	    (if (! (looking-at body-regexp))
		(error-message "Bad embedded node!")
	    )
	)
    )
    (message-for 20 "No embedded nodes found")
    (beginning-of-file)
    (message-for 0 "Checking node framing...")
    (while (! (error-occurred (forward-body)))
	(save-excursion
	    (previous-line)
	    (beginning-of-line)
	    (if (! (looking-at $node-terminator))
		(error-message "Incorrectly framed node!")
	    )
	    (check-for-abort)
	)
    )
))

;----------------------------------------------------------------------
; ITS info node conversion utilities
;----------------------------------------------------------------------

; It would be better to generalize things so we could use ITS and GNU info
; files directly without having to convert them.

(defun (convert-ITS-info-file
    (setq &info-target-file (current-buffer-name))
    (beginning-of-file)
    (setq case-fold-search 1)
    (error-occurred 
	(while 1
	    (progn $hascode
		(re-search-forward "\^_\^_*\\|\^L")
		(setq $hascode (= (preceding-char) '^L'))
		(re-search-forward "[\^_\^L\n\t ]*")
		(set-mark)
		(if $hascode (re-search-forward "\^_[\^_\^L\n\t ]*"))
		(save-excursion
		    (if (! (looking-at ".*node: *\\([^,\n\t]*\\)"))
			(error-message "bad format")
		    )
		    (region-around-match 1)
		    (case-region-lower)
		    (setq &info-target-node (region-to-string))
		    (beginning-of-line)
		    (if (looking-at ".*file:[ \t]*\\([^, \t\n]*\\)")
			(progn
			    (region-around-match 1)
			    (case-region-lower)
			    (setq &info-target-file (region-to-string))))
		)
		(re-search-forward "\^L\\|\^_\\|\\'")
		(if (! (eobp)) (backward-character))
		(copy-region-to-buffer info-buffer)
		(temp-use-buffer info-buffer
		    (setq &info-current-file &info-target-file)
		    (setq &info-current-node &info-target-node)
		    (#info-put-node)
		)
		(message "Wrote " (#info-full-target-node))
		(if info-watch-updates (update-current-frame))
	    )
	)
    )
))

;----------------------------------------------------------------------
; hacks
;----------------------------------------------------------------------

; this-node-exists returns true if the current node already exists in the
; database, or false if it exists only as a template currently being edited.
; 
(defun (this-node-exists
	; this is obviously not the right way to do it, but it works for what we
	; need right now
	(+ @info-editing)
;	(beginning-of-node-body) (looking-at "\[body\]")
))

; list-missing-nodes generates a list of the current nodes children that do
; not really exist.  The list is left in the buffer "missing".
; 
(defun (list-missing-nodes
	(with-each-child-node
		(if (this-node-exists)
			(append-string-to-buffer "missing" (concat
				(#info-full-current-node) "\n"
			))
		)
	)
))

