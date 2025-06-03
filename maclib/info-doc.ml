; info-doc.ml	preparing documents with the info hypertext system
;
;		Copyright (c) 1988 UniPress Software, Inc.
;

;----------------------------------------------------------------------
; Flattening a tree
;----------------------------------------------------------------------

; These functions generate a linear document from the nodes in a tree.

(setq-default &tree-level 0)

; flatten-document <buffer> [<enter action>] [<exit action>]
; 
; places into the given buffer the document stream built by following a
; depth-first walk through the tree of nodes under the current node
; (inclusive).  When invoked interactively, the the node bodies are
; concatenated in depth-first order.
; 
; When invoked from MLisp, arguments may be given to specify what is to be
; done in each node.  If no arguments are given, the node bodies are
; concatenated in depth-first order, as when invoked interactively.
; 
; If the <enter action> argument is given, it is taken in each node before
; that node''s children are traversed; the <exit action>, if given, is taken
; after the children are traversed.  The actions may refer to &tree-level,
; which gives the level at which the current node lies in the tree; it is zero
; in the top (initial) node.  Otherwise, the actions are executed as is done
; by with-node.
; 
(defun (flatten-document	$doc-buffer
    (setq $doc-buffer (arg 1 ": flatten-document (into buffer) "))
    (message-for 0
	"Generating linear document from this tree into " $doc-buffer
	", wait..."
    )
    (temp-use-buffer $doc-buffer (erase-buffer))
    (setq &tree-level 0)
    (with-each-tree-node
	(if (>= (nargs) 2)
	    (arg 2)
	    (progn
		(append-string-to-buffer $doc-buffer (concat 
		   "\n" &info-current-node "\n"
		))
		(append-node-text-to-buffer $doc-buffer)
	    )
	)
	(if (>= (nargs) 3)
	    (arg 3)
	    (nothing)
	)
    )
    (message-for 0
	"Generated linear document into " $doc-buffer
    )
))

; flatten-plain-document creates a linear version of the document in
; the current tree, with no embellishements other than the section titles
; enclosed in lines of '====' and '----'.
; The titles and structure of the flattened text document will come
; from the titles and order of the menu entries in the nodeset.  The title for
; a section is taken to be the name of the node.
; 
; The top-level sections will look like
; 
;   =======
;   ## title
;   ------
;   body
;   ------

; The second-level sections of the document will look like
; 
;   # title
;   ---------
;   body
;   ---------
; 
(defun (flatten-plain-document	$title
    (flatten-document (arg 1 ": flatten-plain-document (into buffer) ")
	(progn
	    (setq $title &info-current-node)
	    (if (= &tree-level 2)
		(progn 
		    (append-string-to-buffer $doc-buffer 
		  "=====================================================\n## ")
		    (append-string-to-buffer $doc-buffer $title)
		    (append-string-to-buffer $doc-buffer 
		  "\n-----------------------------------------------------\n")
		)
		(if (>= &tree-level 3)
		    (progn 
			(append-string-to-buffer $doc-buffer "# ")
			(append-string-to-buffer $doc-buffer $title)
			(append-string-to-buffer $doc-buffer 
		  "\n-----------------------------------------------------\n")
		    )
		)
	    )
	    (append-node-text-to-buffer $doc-buffer)
	)
	(progn
	    (append-string-to-buffer $doc-buffer 
	    "------------------------------------------------------\n")
	)
    )
))


(setq-default &info-flatten-to-file 0)

; flatten-troff-document creates a linear troff source of the document in
; the current tree.
; The titles and structure of the flattened troff document will come
; from the titles and order of the menu entries in the nodeset.  The title for
; a section is normally taken to be the name of the node.  A node may
; override this default title by defining a Title resource whose body is the
; title to be given to the section.
; If the Title resource has a title of "NoTitle" then that section will
; have a null title.  This is for nodes of the manual that are not to be
; considered to be separate sections.
;
(defun (flatten-troff-document		$title
	$lvlcntr2    $lvlcntr3    $lvlcntr4    $lvlcntr5
	$toc-buffer-name	$troff-buffer

    (setq $troff-buffer
	  (if &info-flatten-to-file
	      (arg 1 ": flatten-troff-document (into file) ")
	      (arg 1 ": flatten-troff-document (info buffer) ")
	  )
    )
    (setq $toc-buffer-name (concat $troff-buffer "-toc"))
    (temp-use-buffer $toc-buffer-name (erase-buffer))

    (flatten-document
	$troff-buffer
	(progn
	      (if (>= &tree-level 2)
		  (progn
			(setq $title (resource-to-string "Title"))
			(if (= $title "")
			    (setq $title &info-current-node)
			)
			(if (!= $title "NoTitle")
			    (progn
				  (append-string-to-buffer $doc-buffer 
				      (concat
					     ".SC "
					     (- &tree-level 1)
					     " \"" 
					     $title
					     "\"\n"
				      )
				  )
				  (#info-update-section-toc $toc-buffer-name)
			    )
			)
		  )
	      )
	      (if &tree-level
		  (append-node-text-to-buffer $doc-buffer)
	      )
	      (if &info-flatten-to-file
		  (temp-use-buffer $doc-buffer
		      (#normalize-section-references)
		      (append-to-file $doc-buffer)
		      (erase-buffer)
		  )
	      )
	)
	(if (>= &tree-level 2)
	    (progn
		  (setq $title (resource-to-string "Title"))
		  (if (= $title "")
		      (setq $title &info-current-node)
		  )
		  (if (!= $title "NoTitle")
		      (progn 
			     (append-string-to-buffer $doc-buffer
				 (concat
					".SE "    
					(- &tree-level 1)
					" \\\" "
					$title
					"\n" )
			     )
		      )
		  )
		  (if &info-flatten-to-file
		      (temp-use-buffer $doc-buffer
			  (#normalize-section-references)
			  (append-to-file $doc-buffer)
			  (erase-buffer)
		      )
		  )
	    )
	)
    )
    (#resolve-section-references $toc-buffer-name)
;   (delete-buffer $toc-buffer-name)
))

; #normalize-section-references is called on sections of the document being
; flattened, with that section in the current buffer.
; It places each section reference on its own line, and ensures that the
; references contains no newlines.
; This is used internally by flatten-troff-document.
; 
; BUG: Currently this does nothing at all!  The document had better have
; no newlines in any of its section references to begin with!
; 
(defun (#normalize-section-references
;    (beginning-of-file)
;    (error-occurred
;	(re-replace-string "\\(@s{[^}]*}\\)" "\n\\1\n")
;    )
))

; #resolve-section-references <toc-buffer-name>
; replaces the section references in the document
; in the buffer $troff-buffer with the troff code that will display the
; section number and name instead.  It uses the "table of contents" in the
; buffer <toc-buffer-name>.
; 
; The section references must have been "normalized" by
; #normalize-section-references before this is called.
; This is used internally by flatten-troff-document.
; 
(defun (#resolve-section-references	
	$sect-title $sect-number
	$sed-buffer-name

    (setq $sed-buffer-name (concat $troff-buffer ".sed"))

    (temp-use-buffer (arg 1)
	(beginning-of-file)
	(error-occurred (re-replace-string "'" "'\"'\"'"))
;	(error-occurred (re-replace-string ":" "\\\\:"))
	(temp-use-buffer $sed-buffer-name
	    (erase-buffer)
	)
	(for-each-line-in-buffer
	    (progn
		(beginning-of-line)
		(set-mark)
		(break-string-forward " ")
		(setq $sect-number (region-to-string))
		(skip-blanks-forward)
		(set-mark)
		(end-of-line)
		(setq $sect-title (region-to-string))
		(mark-line)
		(append-string-to-buffer
		    $sed-buffer-name
		    (concat
			"  s:@s{"
			(quote $sect-title)
			"}:"
			(concat
			    (if (index $sect-number ".")
				"Section "
				"Chapter "
			    )
			    $sect-number
			    ", "
			    "\\\\fB"
			    $sect-title
			    "\\\\fP"
			)
			":g\n"
		    )
		)
	    )
	)
	(temp-use-buffer $sed-buffer-name
	    (beginning-of-file)
	    (while (! (eobp))
		(beginning-of-line)
		(insert-string "sed '")
		(provide-prefix-argument 35 (next-line))
		(end-of-line)
		(insert-string "' |")
		(next-line)
	    )
	    (insert-string "cat\n")
	)
    )
    (temp-use-buffer $sed-buffer-name
	(write-named-file $sed-buffer-name)
    )

    (message-for 0 "Resolving section references...")
    (if &info-flatten-to-file
	(temp-use-buffer "*scratch*"
	    ; NYI: filter the file through the shell script
	    (set-mark)
	    (filter-region (concat
		"sh " $sed-buffer-name " < " $troff-buffer
		" > " $troff-buffer "+ && mv " $troff-buffer "+ " 
		$troff-buffer
	    ))
	)
	(temp-use-buffer $troff-buffer
	    (#normalize-section-references)
	    (mark-whole-buffer)
	    (filter-region (concat "sh " $sed-buffer-name))
	)
    )
;   (delete-buffer $sed-buffer-name)
;   (delete-file $sed-buffer-name)
    (message "Done!")
))

; #info-update-section-toc <toc-buffer-name> is called at the beginning of
; each section of the document being flattened.  It maintains the section
; number counters, and builds the list in the buffer <toc-buffer-name>.
; This is used internally by flatten-troff-document.
; 
(defun (#info-update-section-toc    	$string
    (if (= &tree-level 2)
	(progn 
	    (++ $lvlcntr2)
	    (setq $lvlcntr3 0)
	    (setq $lvlcntr4 0)
	    (setq $lvlcntr5 0)
	)
	(if (= &tree-level 3)
	    (progn 
		(++ $lvlcntr3)
		(setq $lvlcntr4 0)
		(setq $lvlcntr5 0)
	    )
	    (if (= &tree-level 4)
		(progn 
		    (++ $lvlcntr4)
		    (setq $lvlcntr5 0)
		)
		(if (= &tree-level 5)
		    (++ $lvlcntr5)
		)
	    )
	)
    )
    (setq $string $lvlcntr2)
    (if $lvlcntr3
	(progn 
	    (setq $string (concat $string "\." $lvlcntr3))
	    (if $lvlcntr4
		(progn
		    (setq $string (concat $string "\." $lvlcntr4))
		    (if $lvlcntr5
			(setq $string (concat $string "\." $lvlcntr5))
		    )
		)
	    )
	)
    )
    (append-string-to-buffer
	(arg 1)
	(concat $string " " $title "\n")
    )
))

;----------------------------------------------------------------------

; table-of-contents generates a table of the nodes in the tree under the
; current node, with each level indented from the previous level.
; 
(defun (table-of-contents   $toc-node	$toc-root
    (setq $toc-node (arg 1 ": table-of-contents (into node) [Contents] "))
    (if (! (length $toc-node))
	(setq $toc-node "Contents")
    )
    (setq $toc-root (#info-full-current-node))
    (flatten-document "toc"
;	(if &tree-level
	    (progn
		(temp-use-buffer $doc-buffer
		    (provide-prefix-argument &tree-level
			(tab)
		    )
		)
		(append-string-to-buffer $doc-buffer
		    (concat &info-current-node "\n")
		)
	    )
;	)
    )
    (with-this-node
	(add-to-node-menu "Contents")
    )
    
    (info-go-node $toc-node)
    (with-this-node
	(beginning-of-file)
	(error-occurred (replace-string "[body]" (concat
	    "Table of contents from node " $toc-root
	)))
	(#info-set-named-button "Up" $toc-root)
	(node-list-to-child-menu "toc")
	(add-to-node-menu "Rebuild")
	(string-to-resource "Rebuild" (concat
	  "(save-node (info-go-up) (table-of-contents \"" $toc-node "\"))"
	))
    )
    (message "Type 'u' to return to the root of the tree")
))


(setq-default &current-level 0)

; build-tree-from-map builds the menus in a node hierarchy according to the
; structure dictated by the indentation of the names in the current node's
; child menu.  This restructures the document according to an edited table
; of contents, for instance.
; 
; NOTE: Assumes one node name per line, and every line has a node name!
; 
(defun (build-tree-from-map	$info-file
    (mark-node-child-menu)
    (copy-region-to-buffer "*node-child-menu*")
    (setq $info-file &info-current-file)
    (temp-use-buffer "*node-child-menu*"
	(use-syntax-table "info-syntax-table")	; so #info-parse-button works
	(set-prefix-string "*")
	(setq &info-current-file $info-file)
	(beginning-of-file)
	(#build-subtree-from-map)
    )
    (novalue)
))

; #build-subtree-from-map builds the subtree that starts with the name
; on the current line.
; 
; This calls itself recursively on each inferior level in the tree.
; Starts with node whose name is on current line.
; Leaves dot at the first line that is at the next outer level, or at eob.
; 
(defun (#build-subtree-from-map
    $level-indent  $level-buffer     
    $most-recent-name   $continue	    $node-name
    
    (setq $level-buffer (concat "level" (++ &current-level)))
    (setq $level-indent (#current-indent))
    (setq $most-recent-name "")
    (temp-use-buffer $level-buffer (erase-buffer))
    (setq $continue 1)
    (while (&	(! (eobp)) $continue)
	(beginning-of-line)
	(progn &info-target-file &info-target-node
	    (#info-parse-button)
	    (setq $node-name (#info-full-target-node))
	)
	(message (concat "Currently coping with " $node-name))
	(if (= (#current-indent) $level-indent)
	    ; on same level, add to this level's list
	    (progn
		(setq $most-recent-name $node-name)
		(append-string-to-buffer $level-buffer (concat
							   $node-name "\n"
		))
		(next-line)
	    )
	    (> (#current-indent) $level-indent)
	    ; inner level, start a new one
	    (progn	    $child-list-buffer
		(setq $child-list-buffer (#build-subtree-from-map))
		(save-excursion
		    (with-node $most-recent-name
			(node-list-to-child-menu $child-list-buffer)
		    )
		)
		; uncomment to stick the results in buffers, as opposed 
		; to the actual nodes
		; (temp-use-buffer $most-recent-name
		;   (yank-buffer $child-list-buffer)
		; )
		(setq $most-recent-name "")
	    )
	    ; else is outermore level, this level is done
	    (setq $continue 0)
	)
	(if (length $most-recent-name)
	    ; the node has no children
	    (save-excursion
		(with-node $most-recent-name
		    (error-occurred 
			(mark-node-child-menu)
			(erase-region)
		    )
		)
	    )
	    ; (temp-use-buffer $most-recent-name
	    ;		(erase-buffer)
	    ; )
	)
    )
    (-- &current-level)
    $level-buffer
))


;----------------------------------------------------------------------
; RICH TEXT <=> TROFF MACROS
;----------------------------------------------------------------------

; This eventually may be more usefull if major changes are made in the syntax
; of the rich-text.  Something more along the lines of 
; 
;   @	indicates the next one or two characters are going to be a formatting
;	command.
; 
;   xx	one or two character formatting command, always followed by a
;	space.
; 
;   {}	begin or end arguments to the formatting command.  These are optional.
;	Formatting commands may be simple '@xx' option-setters like "don't
;	include a footer on this page".  If curly brackets are not included
;	like this, it also may mean some special character such as a bullet or
;	copyright symbol is to be printed.
; 
;   ~~	begin or end arguments to the formatting command that are not text to
;	be printed sequentially in the style indicated by the most recent
;	formatting command, but are more properly arguments to the command
;	that change the way the command behaves.  This includes things like
;	font type, section headers etc..
; 
;   actual text The argument to a formatting command that IS supposed to be
;		printed.  Should have the typical \~, \{, \}, \\, and \* to
;		allow for these characters.
; 
; Thus, a rich-text document would be comprised of zero or more constructs of
; the following form (things in brackets are optional, things in brackets
; followed by a * there may be more than one of.).
; 
; 	@xx [{[~~]* [actual text] }]
; 
; Rich text should be convertable into postscript or troff.  Troff should be
; translatable back into rich text, but not postscript (which is much more
; complex).

(defun (rich-to-troff
    
    ; EMBEDDED TROFF
    ; This currently only copes with B and I, but more may be added easily.
    (save-excursion
	(beginning-of-file)
	(error-occurred 
	    (re-replace-string 
		"@\\([BI]\\)[ \t]*{\\([^}\n]*\\)}"
		"\\\\f\\1\\2\\\\fP"
	    )
	)

	; ONE LINERS
	; This currently copes with MT FI KY Ip Nd Bf Ev KY and Ix.
	; BUG: This puts a blank line between troff directives on
	; consecutive lines.
	(beginning-of-file)
	(error-occurred 
	    (re-replace-string
		"[ \t\n]*@\\([^{@]+\\){\\([^}\n]*\\)}[ \t\n]*"
		"\n.\\1 \\2\n"
	    )
	)
    )
))

(defun (troff-to-rich
    ; EMBEDDED TROFF
    (save-excursion
	(beginning-of-file)
	(error-occurred
	    (re-replace-string 
		"\\\\f\\([BI]\\)\\([^\\\\]*\\)\\\\fP"
		"@\\1{\\2}"
	    )
	)

	; ONE LINERS

	(error-occurred
	    (re-replace-string
		"\n\\.\\([^ \t\n]+\\) *\\([^\n]*\\)$"
		" @\\1{\\2}"
	    )
	)
    )
)) 

