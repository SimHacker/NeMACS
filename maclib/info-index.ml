; info-index.ml	generating node indices in the info hypertext system
;
;		Copyright (c) 1988 UniPress Software, Inc.
;

;----------------------------------------------------------------------
; creating index nodes
;----------------------------------------------------------------------

; index-nodes-matching-re <regexp> [<index-node>] generates an index of nodes
; whose names match the given regular expression.  The nodes are listed in the
; menu of the given index node.  If the <index-node> argument is not given,
; the index is placed in the menu of the current node.
; 
(defun (index-nodes-matching-re	    $in-re
    (setq $in-re (arg 1 ": index-nodes-matching-re (RE) "))
    (#create-index-node	
	(concat "(index-nodes-matching-re \"" (quote $in-re) "\" \"\")")
	(concat "Nodes whose names match " $in-re)
	(arg 2 ":_new index node [RETURN to re-use this one]:")
	(list-info-nodes $in-re)
    )
))

; index-nodes-containing-re <regexp> [<index-node>]
; 
; generates an index of nodes whose bodies contain a string that matches the
; given regular expression.  The nodes are listed in the menu of the given
; index node, which must not exist already.
; 
(defun (index-nodes-containing-re   $in-re
    (setq $in-re (arg 1 ": index-nodes-containing-re (RE) "))
    (#create-index-node	
	(concat "(index-nodes-containing-re \"" (quote $in-re) "\" \"\")")
	(concat "All nodes whose bodies contain " $in-re)
	(arg 2 ":_new index node [RETURN to re-use this one]:")
	(#list-selected-nodes
	    (! (error-occurred (re-search-forward $in-re)))
	)
    )
))

; index-nodes-of-author <author> [<index-node>]
; 
; generates an index of nodes whose bodies contain a string that matches the
; given regular expression.  The nodes are listed in the menu of the given
; index node.  If the <index-node> argument is not given, the index is placed
; in the menu of the current node.
; 
(defun (index-nodes-of-author   $in-re
    (setq $in-re (arg 1 ": index-nodes-of-author (login name) "))
    (#create-index-node	
	(concat "(index-nodes-of-author \"" (quote $in-re) "\" \"\")")
	(concat "All nodes written by " $in-re)
	(arg 2 ":_new index node [RETURN to re-use this one]:")
	(#list-selected-nodes
	    (string-contains-re (resource-to-string "LastUpdate") $in-re)
	)
    )
))

; index-nodes-by-time [<index-node>] generates an index of nodes whose names
; match the given regular expression.  The nodes are listed in the menu of the
; given index node.  If the <index-node> argument is not given, the index is
; placed in the menu of the current node.
; 
(defun (index-nodes-by-time
    (#create-index-node
	"(index-nodes-by-time \"\")"
	(concat "All nodes, sorted reverse by time")
	(arg 1 ": index-nodes-by-time (index node, RETURN re-uses this one) ")
	(list-node-times)
    )
))

; #create-index-node <rebuild-prog> <description> <index-node> <statements>
; 
; generates an index of nodes that pass a test.
; This is intended to be called only from other MLisp functions, such as
; index-nodes-matching-re.  The nodes are listed in the child menu of the
; given <index-node>.  If the <index-node> exists already, its existing child
; menu will be cleared first.  The string given by <description> will be
; placed at the top of the node.
; 
; A program that will rebuild the index will be placed in the "Rebuild"
; resource of the new index node; this program calls on the program given by
; <rebuild-prog>.  A "Rebuild" button will be created (if not already there),
; so that someone need only push that button to regenerate the index.  THis
; will work even if the node is copied; the rebuild button will then rebuild
; the new copy, not the original node.
; 
(defun (#create-index-node
        $cin-name
    
    (setq $cin-name (arg 3))

    (if (length $cin-name)
	(info-go-node $cin-name)
    )
    (with-this-node
	(mark-node-body)
	(erase-region)
	(insert-string (arg 2) "    as of " (current-time) "\n")
	(mark-node-child-menu 1)
	(erase-region)

	(beginning-of-node-menu 1)
	(newline)
    )
    (message-for 0 "Generating menu...")
    (temp-use-buffer	"*database-key-list*"
	(erase-buffer)
	(save-excursion (progn-args 4))	    ; insert list of node specifiers
    )
    (with-this-node
	(node-list-to-child-menu "*database-key-list*")
	(add-to-node-menu "Rebuild")
	(string-to-resource "Rebuild" (arg 1))
    )
    (novalue)
))

; quick-index-nodes <regexp> <index-node> generates a node whose menu lists
; the nodes whose names match the regular expression.  The nodes themselves
; are not scanned; only their names are used.  This is much faster than
; index-nodes-by-time, which must read each node to evaluate the tests and get
; the update timestamp.
; 
(defun (quick-index-nodes   $qin-re $qin-node
    (setq $qin-re (arg 1 ": quick-index-nodes (named) [RETURN for all]"))
    (setq $qin-node
	(arg 2 ":_create index in node [RETURN to re-use this node]: ")
    )
    (if (= $qin-node "")
	(setq $qin-node (#info-full-current-node))
    )
    (with-node	$qin-node
	(beginning-of-node-child-menu 1)
	(insert-string
	    "\nAll nodes matching " $qin-re ", unsorted, as of "
	    (current-time) "\n"
	)
	(message-for 0 "Generating node list, wait...")
	(temp-use-buffer "*database-key-list*"
	    (list-info-nodes $qin-re)
	)
	(node-list-to-child-menu "*database-key-list*")
    )
))

; quick-index-nodesets <regexp> <index-node> generates a node whose menu lists
; the nodesets in the current info database whose names match the regular
; expression.
; 
(defun (quick-index-nodesets   $qin-re $qin-node
    (setq $qin-re (arg 1 ": quick-index-nodesets (named) [RETURN for all] "))
    (setq $qin-node
	(arg 2 ":_create index in node [RETURN to re-use this node]: ")
    )
    (if (= $qin-node "")
	(setq $qin-node (#info-full-current-node))
    )
    (with-node	$qin-node
	(beginning-of-node-child-menu 1)
	(insert-string
	    "\nAll nodesets matching " $qin-re ", unsorted, as of "
	    (current-time) "\n"
	)
	(message-for 0 "Generating nodeset list, wait...")
	(temp-use-buffer "*database-key-list*"
	    (list-info-nodesets $qin-re)
	)
	(node-list-to-child-menu "*database-key-list*")
    )
))

; list-info-nodes <RE pattern> displays a list of the Info nodes in the
; current info database whose names match the regular expression.  Right now,
; the "current info database" is as given by (#info-database-file) or
; info-script-buffer, but may change to mean something else later).
; The nodes will be represented by their full node specifiers.
; 
(defun (list-info-nodes	    $pattern
    (setq $pattern
	(if (nargs)
	    (arg 1 ": list-info-nodes (matching pattern) [RETURN for all] ")
	    ".*"
	)
    )
    (if info-use-script
	(progn
	    (temp-use-buffer "*database-key-list*" (erase-buffer))
	    ; LATER: just list-lines "^dbadd ".
	    (with-all-nodes
		(if (|	(! (length $pattern))
			(string-contains-re @info-this $pattern)
		    )
		    (temp-use-buffer "*database-key-list*"
			(insert-string @info-this "\n")
		    )
		)
	    )
	)
	; we do not use with-all-nodes here; this is faster.
	(temp-use-buffer "*database-key-list*"
	    (erase-buffer)
	    (list-database-keys (#info-database-file))
	    (beginning-of-file)
	    (re-replace-string "^\\([^:]*\\):" "(\\1)")
	    (keep-lines $pattern)
	    (#info-node-list-editor)
	)
    )
    (#insert-or-typeout (interactive) "*database-key-list*")
))

; list-info-nodesets <RE pattern> displays a list of the nodesets in the
; current info database whose names match the regular expression.  Right now,
; the "current info database" is as given by (#info-database-file) or
; info-script-buffer, but may change to mean something else later).
; 
; NOTE: This doesn't work for scripts (when info-use-script is 1) yet!!
; 
(defun (list-info-nodesets	    $pattern
    (setq $pattern
	(if (nargs)
	   (arg 1 ": list-info-nodesets (matching pattern) [RETURN for all] ")
	    ".*"
	)
    )
    (if info-use-script
	; NOTE: This doesn't work for scripts yet!!
	(progn
	    (temp-use-buffer "*database-key-list*" (erase-buffer))
	    ; LATER: just list-lines "^dbadd ".
	    (with-all-nodes
		(if (|	(! (length $pattern))
			(string-contains-re @info-this $pattern)
		    )
		    (temp-use-buffer "*database-key-list*"
			(insert-string @info-this "\n")
		    )
		)
	    )
	)
	; we do not use with-all-nodes here; this is faster.
	(temp-use-buffer "*database-key-list*"
	    (erase-buffer)
	    (list-database-keys (#info-database-file))
	    (beginning-of-file)
	    (re-replace-string ":.*$" "")
	    (mark-whole-buffer)
	    (filter-region "sort -u")
	    (beginning-of-file)
	    (re-replace-string "^\\(.*\\)$" "(\\1)Top")
	    (#info-node-list-editor)
	)
    )
    (#insert-or-typeout (interactive) "*database-key-list*")
))

;----------------------------------------------------------------------
; fuzzy searches
;----------------------------------------------------------------------

; This section defines functions that are useful in locating nodes in indices.

; fuzzy-search-threshold gives the percent similarity (as returned by simil)
; that a string must be for info-fuzzy-menu to consider it a match.
; 
(setq-option-default fuzzy-search-threshold	50)
(setq-default &last-fuzzy-string	"")

; info-fuzzy-menu finds the first menu item that matches the given string
; by more that fuzzy-search-threshold.  It leaves dot on the menu item; to
; choose that item, type RETURN.  To search again
; 
(defun (info-fuzzy-menu	    $keepgoing	$string	 $simil	$ldot
    (if (=  (setq $string
	       (arg 1 (concat ": info-fuzzy-menu [" &last-fuzzy-string "] ")))
	    ""
	)
	(setq $string &last-fuzzy-string)
	(setq &last-fuzzy-string $string)
    )
    (setq $ldot (dot))
    (setq $keepgoing 1)
    (while (&	$keepgoing
		(! (error-occurred (re-search-forward "^\*[ \t]*")))
	   )
	(set-mark)
	(break-string-forward ":")
	(setq $simil (simil (region-to-string) $string))
	(if (> $simil fuzzy-search-threshold)
	    (setq $keepgoing 0)
	)
    )
    (if $keepgoing	; if we stopped for an error
	(progn
	    (goto-character $ldot)
	    (message "No menu item is more than "
		fuzzy-search-threshold
		"% similar to " $string
	    )
	)
	(message $simil "% similarity")
    )
))

; info-go-simil finds menu item most similar to the target-string and offers
; to take you there.
; 
; info-go-simil <target string> to tests each node in the current node.  It
; then displays how close of a match it found as a percentage (a la simil)
; and offers to info-go-node to the closest match it found.  It is not meat
; for use in MLisp programs. 
; 
(defun (info-go-simil $target-string %current-guess-value %best-guess-value
    $best-guess-string
    (setq $target-string (get-tty-string
			     "Go to node whose name best matches: "))
    (save-excursion 
	; if the user is going to make many guesses, we might as well keep
	; the cropped child node menu around. 
	(if (! (buffer-exists "*similsearchlist*"))
	    (progn 
		   (child-menu-to-node-list "*similsearchlist*")
		   (temp-use-buffer "*similsearchlist*")
		   (beginning-of-file)
		   ; crop away the nodeset and menu notes
		   (re-replace-string "^(.*)" "")
		   (re-replace-string ":.*$" "")
	    )
	)
	(temp-use-buffer "*similsearchlist*")
	(beginning-of-file)
	; This is one of those ugly post-test loops.  It finds the best
	; match to $target-string.
	(while (progn 
		      (mark-line)
		      ; HERE IS WHERE THE MEATY BITS ARE
		      ; region-to-string is not set to a variable because
		      ; $best-guess-string is not updated much after the
		      ; first few guesses.
		      (setq %current-guess-value (simil $target-string
							(region-to-string)))
		      (if (>= %current-guess-value %best-guess-value)
			  (progn
				(setq %best-guess-value
				      %current-guess-value)
				(setq $best-guess-string (region-to-string))
			  )
		      )
		      (next-line)
		      (! (is-last-line))		; the loop condidtion
	       )
	)
    )
    ; display the results and ask what to do about them.
    (if (confirm (concat
			"My best guess, " $best-guess-string ", is "
			%best-guess-value "% accurate.  Go there? (y/n) ")
	)
	(info-go-node $best-guess-string)
	(if (confirm "Try again? (y/n) ")
	    (call-interactively (info-go-simil))
	    (delete-buffer "*similsearchlist*") ; nix the child menu and exit
	)
    )
))


;----------------------------------------------------------------------
; Operations on all nodes
;----------------------------------------------------------------------

(defun (list-node-times
    (pass-interactiveness (#list-selected-nodes 1))
))

; #list-selected-nodes <test>
;
; generates a list in the current buffer of all the nodes that pass the test
; given as the first arg.  If invoked interactively, or with no arguments,
; generates a list of all nodes.  The list will be sorted in reverse order
; by write date.
; 
(defun (#list-selected-nodes
    	    $lnt-buf	$lnt-time

    (temp-use-buffer "*node-time-list*"
	(erase-buffer)
	(#info-node-list-editor)
    )
    (message-for 0 "Generating node time list, wait...")
    (with-all-nodes
	(check-for-abort (concat "list-node-times "
			     %percent "%, working on "
			     @info-this
	))
	(setq $lnt-buf (current-buffer-name))
	(if (| (< (nargs) 1 ) (arg 1))
	    (temp-use-buffer "*node-time-list*"
		(end-of-file)
		(set-mark)
		(fetch-resource "LastUpdate" $lnt-buf)
		(delete-white-space)
		(if (region-size)
		    (progn
			(newline)
			(previous-line)
			(end-of-line)
			(set-mark)
			(backward-word)
			(setq $lnt-time (region-to-string))
			(erase-region)
			(delete-white-space)
			(beginning-of-line)
			(insert-string $lnt-time "\t" @info-this ":\t")
		    )
		)
	    )
	)
    )
    (temp-use-buffer "*node-time-list*" 
	(mark-whole-buffer)
	(fast-filter-region "sort -rn")
	(beginning-of-file)
	(re-replace-string "^[0-9]+\t" "")
    )
    (#insert-or-typeout (interactive) "*node-time-list*")
))



; explode-nodes-to-scripts distributes all the nodes in the current info
; database into separate buffers, one for each info nodeset.  Each nodeset is
; kept in a buffer with the same name but with a .sh extension.
; 
; Presently, the database is either the Emacs database given by
; (#info-database-file) if info-use-script is zero, or the dbbuild script in
; info-script-buffer if info-use-script is nonzero.
; 
(defun (explode-nodes-to-scripts    $sfile  $sbuf   $realscript
    (message-for 0 "Distributing nodes into scripts...")
    (setq $realscript info-script-buffer)

    (with-all-nodes	    info-script-buffer
	(setq $sfile (concat &info-target-file ".sh"))
	(setq info-script-buffer (if (= $sfile $realscript)
			(concat $sfile "<2>")
			$sfile
		    )
	)
	(check-for-abort (concat "doing ("
				    &info-target-file ")" &info-target-node))
	(if (! (buffer-exists info-script-buffer))
	    (temp-use-buffer info-script-buffer
		(change-current-filename (concat "~/dbs/" $sfile))
	    )
	)
	(append-node-to-script)
	(make-buffer-unmodified)
    )
    (novalue)
))

; normalize-all-nodes removes redundant file specs from links to nodes
; in the same file as this node.
; 
(defun (normalize-all-nodes
    (with-all-nodes
	(normalize-this-node)
    )
    (novalue)
))

;----------------------------------------------------------------------
; Node lists
;----------------------------------------------------------------------

; A node list is simply a buffer that contains the names of lists of nodes,
; one per line.  Each node name is terminated by a colon.  Everything on the
; line after that is ignored.
; 

(defun (node-list-to-child-menu
    (mark-node-child-menu 1)
    (erase-region)
    (node-list-to-menu (arg 1 ": node-list-to-child-menu (list buffer) "))
))

; node-list-to-menu <list-buffer>
; 
;  inserts menu items into the current buffer at dot.  Each menu item
;  corresponds to the nodes in the list in the given buffer.
; 
(defun (node-list-to-menu   $lbuf
    (setq $lbuf (arg 1 ": node-list-to-menu (list buffer) "))
    (set-mark)
    (yank-buffer $lbuf)
    (use-syntax-table "text-mode"
	(narrow-bounds-region
	    (for-each-line-in-buffer	$nodeset
		(beginning-of-line)
		(insert-string "* ")
		(if (looking-at "(")
		    (progn
			(set-mark)
			(forward-paren)
			(setq $nodeset (region-to-string))
			(erase-region)
		    )
		    (setq $nodeset "")
		)
		(re-search-forward ":\\|$")
		(if (eolp)
		    (insert-string ":")
		)
		(insert-string $nodeset ":")
	    )
	)
    )
))

; child-menu-to-node-list creates a list, in the given buffer, of the nodes
; named by this node''s child menu.
;    
(defun (child-menu-to-node-list	    $nl-buf	$nl-comment
	&info-target-node    &info-target-file
    
    (setq $nl-buf (arg 1 ": child-menu-to-node-list (in buffer) "))
    (temp-use-buffer $nl-buf
	(erase-buffer)
	(#info-node-list-editor)
    )

    (save-excursion
	(mark-node-child-menu)
	(narrow-bounds-region
	    (while (! (error-occurred (re-search-forward "^*[ \t]*")))
		
		(beginning-of-line)
		(#info-get-menu-item "")    ; get whatever item lies after dot
		(set-mark)
		(end-of-line)
		(setq $nl-comment (region-to-string))
		(temp-use-buffer $nl-buf
		    (end-of-file)
		    (insert-string (#info-full-target-node) ":\t" $nl-comment "\n")
		)
	    )
	)
    )
))


; with-each-node-in-list <list-buffer> <args> executes the body args in each
; node in the list in the given buffer.  Each line in the node list begins
; with a node name, which may be a button string (e.g.  "* top:(dir):"), or a
; simple node spec (e.g.  "(dir)top").  Each line may have an optional comment
; after the node spec.
; 
(defun (with-each-node-in-list	    $wcn-dot $wcn-buf	%percent
	info-auto-create-nodes info-save-window-layout
	@info-authoring @info-activate-nodes $info-first
	@info-node-comment

    (setq $wcn-buf (arg 1 ": with-each-node-in-list "))

    (#info-time-operation
	(setq info-auto-create-nodes 1)
	(setq @info-authoring 1)
	(if @info-editing (info-toggle-edit))		; force exit edit

	(setq @info-up (#info-full-current-node))
	(temp-use-buffer $wcn-buf
	    (setq @info-previous
		(save-excursion
		    (end-of-file) 
		    (backward-word)
		    (beginning-of-line)
		    (#info-button-to-node)
		)
	    )
	    (setq $info-first
		(save-excursion
		    (beginning-of-file)
		    (#info-button-to-node)
		)
	    )

	    (#info-node-list-editor)
	    (for-each-line-in-buffer
		(save-excursion
		    (setq %percent (dot-percent))
		    (setq @info-next 
			(save-excursion
			    (next-line)
			    (beginning-of-line)
			    (if (eobp)
				$info-first
				(#info-button-to-node)
			    )
			)
		    )
		    (beginning-of-line)
		    (setq @info-this (#info-button-to-node))
		    (set-mark)
		    (end-of-line)
		    (setq @info-node-comment (region-to-string))
		    (info-go-node @info-this)

		    (++ %node-count)
		    (make-buffer-unmodified)
		    (progn-args 1)

		    (if buffer-is-modified
			(#info-put-node)
		    )
		    (if @info-editing (info-toggle-edit))   ; force exit edit
		    (if info-watch-updates
			(sit-for 0)
		    )
		    (setq @info-previous @info-this)
		)
	    )
	)
	(info-go-node @info-up)
    )
))

