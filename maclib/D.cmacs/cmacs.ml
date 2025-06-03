; cmacs.ml	CMacs top level.
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This package augments the standard elec-c package.  It adds a third context
; for cpp statements as well as C comments and C code.
; 
; Invoke "cmacs-mode" to prepare a buffer for editing C programs.
; Invoke "c++macs-mode" to prepare a buffer for editing C++ programs.
; 
; In cmacs-mode buffers, the word description search list is set to "cmacs",
; which has standard C library functions and Unix system calls and library
; functions.  You can create your own database and add descriptions of your
; own functions to it.  If you ask for the description of a function that has
; no description in the database, cmacs tries to find the function's
; definition in the source files using the tags package, and displays its
; header.  The function header includes the function name and type
; declaration, the declaration of the formal arguments, and any comments that
; precede or follow the header itself.  If you comment your code properly,
; with a descriptive comment on each function definition, you don't have to
; create your own database.
; 
; Facilities in Cmacs:
; 
;   list-included-files	    display a list of all files that are included by
;			    the program in the current buffer
; 
;   explain-c-declaration-at-dot    show an English description of the C
;			    declaration in which dot lies (see cdecl.ml).
;
;   construct-c-declaration construct a C language declaration from an
;			    English-like description of the desired data type
; 			    (see cdecl.ml).
; 
;   construct-c-cast	    construct a C language cast from an English-like
; 			    description of the desired data type (see
; 			    cdecl.ml)
; 
;   show-c-function-header  displays in a typeout window the header of the
; 			    function in which dot currently lies.  This
; 			    includes the function type and name declaration,
; 			    the formal argument declarations, and any comments
; 			    that precede or follow the header itself.
; 
; Other facilities of interest to C programmers:
; 
;   examine-collapsed-buffer	examine the buffer in collapsed form, showing
;			    only those lines that are indented past a certain
; 			    point. (CtrlMouseMiddle by default)
; 
;   grep-token	    	    find all instances of a token (word) occurring in
; 			    a given list of files.  You can then step to each
; 			    occurrence by using next-command-error.
; 
;   grep-function-call	    find all calls to the given function occurring in
;			    a given list of files.  You can then step to each
; 			    occurrence by using next-command-error.
; 
; From elec-c:
; 
;   list-c-functions-in-buffer  show the names of all C functions defined
;			    in the current buffer.
; 
; LATER
; 
; (setq-default default-compile-it-command "ccxx \\!q ")
; 
;   Support the concept of a "project" as a set of files (assumed to lie
;   in a tree under a single directory), with associated description
;   database, tag-table, and possibly even format options.
;   Allow for easy switching between projects.
; 
; Integrate boxcomments.ml.
; 
; Function argument lists could be displayed by having a "bubble" token
; representing each formal argument.  When anything is inserted into the
; bubble, it pops, leaving collapsing whitespace.  (Collapsing whitespace
; behaves similarly to tabs.)
;----------------------------------------------------------------------

(load "bubbles.ml")

(setq-option-default c++mode 0)

(declare-buffer-specific
    c++mode
)

;----------------------------------------------------------------------
; potentially generally useful functions
;----------------------------------------------------------------------

; move to the beginning of the line of which the current line is a
; continuation.  A line is a continuation line if the line before it ends
; with backslash.
(defun (beginning-of-continued-line
    (++ $go)
    ; We''re in a continuation line if the previous line(s) end with \.
    ; skip to the beginning of the first line that ends with \.
    (beginning-of-line)
    (while (& (! (bobp)) $go)
	(backward-character)
	(if (! (setq $go (= (preceding-char) 0x5c))) ; prev. line ends with \.
	    (forward-character))
	(beginning-of-line)
    )
))

;======================================================================
; menus
;======================================================================

(defun (cmacs-main-menu
    (point-menu "CMacs Main Menu"
	  "Narrow Bounds"		(cmacs-narrow-menu)
	  "Tag Operations"		(cmacs-tag-menu)
	  "Compilation Operations"	(cmacs-compile-menu)
	  "C Program Operations"	(cmacs-program-menu)
	  "Description Database"    	(cmacs-description-menu)
	  "Format Options"	    	(cmacs-format-menu)
	  "System Interface"		(cmacs-system-menu)
	  "C Construct Menu"		(cmacs-construct-menu)
	  "Help menu"			(cmacs-help-menu)
    )
))


; declare synonyms for invoke-major-mode to call
(synonym-function "cmacs-main-menu" "menu-cmacs-mode")

(defun (cmacs-narrow-menu
    (point-menu "Narrow bounds to..."
	"Widen to Entire Buffer" (widen-region)
	"Function Definition"	(narrow-bounds-c-function)
	"C Brace Block"		(narrow-bounds-block)
	"Comment"		(narrow-bounds-comment)
    )
))

; kill-c-function uses mark-entire-c-function to mark the current
; function and then does a delete-to-killbuffer. This will
; delete the entire function to the killbuffer.
(defun (kill-c-function
    (mark-entire-c-function)
    (delete-to-killbuffer)
))

; narrow-bounds-function narrows the virtual bounds of the current buffer to
; enclose the function that lies before or around dot, leaving dot in the same
; relative position.  If given arguments, it narrows the bounds, executes the
; arguments progn-style, and widens the bounds.  If given no arguments,
; narrows the bounds permanently, until widen-region is invoked or an
; enclosing save-restriction is exited.
; 
(defun (narrow-bounds-function
    (if (dot-in-cpp-statement)
	(mark-cpp-statement)
	(mark-entire-c-function)
    )
))

; narrow-bounds-comment narrows the virtual bounds of the current buffer to
; enclose the comment that lies around or before dot, leaving dot in the same
; position.  If given arguments, it narrows the bounds, executes the arguments
; progn-style, and widens the bounds.  If given no arguments, narrows the
; bounds permanently, until widen-region is invoked or an enclosing
; save-restriction is exited.
; 
(defun (narrow-bounds-comment
    (save-excursion
	(mark-comment)
	(beginning-of-line)
	(pass-mlisp-args 1 -1 (narrow-bounds-region))
    )
))

(defun (cmacs-tag-menu
    (point-menu	"Tag Operations"
	  "Visit body of first matching tag" (goto-tag-in-buffer)
	  "Visit body of next matching tag"
		(provide-prefix-argument 1 (goto-tag))
;	  "Show a tag's declaration"	    (novalue)
	  "Push to tag named at dot"	    (call-interactively (visit-tag))
	  "Pop last tag visit"		    (exit-recursive-edit)
"" 0
	  "Recompute tags from known files" (recompute-all-tags)
	  "Make new tags file"		    (call-interactively (make-tag-table))
	  "Record tags in current file"	    (tag-current-file)
"" 0
	  "Find all calls of a function"    (grep-function-call)
	  "Find all instances of a token"   (call-interactively (grep-token))
	  "Find next instance of a token"   (call-interactively (find-token))
    )
))

(defun (cmacs-compile-menu
    (point-menu	"Compilation Operations"
	"Goto next error"		(next-command-error)
	"Compile with last command"	(compile-it)
	"Use new compilation command"   (call-interactively
					    (set-compilation-command))
	"Kill compilation in progress"  (kill-command-execution)
	"Edit makefile"			(edit-make-file)
	"Create makefile"		(generate-make-file)
    )
))

(defun (cmacs-program-menu
    (point-menu	"C Program Operations"
	"Construct C declaration"	(construct-c-declaration)
	"Construct C cast"		(construct-c-cast)
	"Explain C declaration at dot"  (explain-c-declaration-at-dot)
;	"Parenthesize expression"	(parenthesize-expression)
	"Insert Function Call Template"	(insert-c-function-call-template)
	"List included files"		(list-included-files)
	"List defined functions"	(list-c-functions-in-buffer)
	"List cpp statements"		(list-cpp-statements)
	"Examine Collapsed Buffer"	(examine-collapsed-buffer)
	"Narrow Bounds to Function"	(narrow-bounds-c-function)
	"Show Current Function Header"	(show-c-function-header)
	"Kill Current Function"		(kill-c-function)
    )
))

(defun (cmacs-description-menu
    (point-menu	"Description Databases"
	"Describe word at dot"		(describe-word-in-buffer)
	"Edit description of word"	(edit-word-description
					    (get-word-in-buffer))
	"Edit search list"		(edit-description-search-list)
	"Use other search list"		(call-interactively
					    (set-description-search-list))
    )
))

(defun (cmacs-format-menu
    (point-menu	"Format Options"
	"Indent current function"	(#fill-for-context)
	"High voltage off"		(voltage 0)
	"High voltage on"		(voltage 1)
	"Edit formatting options"	(edit-cmacs-mode-options)
	"Edit tab ruler"		(edit-ruler)
	"Set block format style"	(set-indent-style)
	"Sense comment/code context"	(examine-context)
	"Set comment style"		(set-comment-style)
    )
))

(defun (cmacs-construct-menu
    (point-menu	"C Construct Menu"
	"If ( expr ) { stmts }"		(#c-keyword "if" (#cmacs-if))
	"Else If ( expr ) { stmts }"  (#c-keyword "elif" (#cmacs-else-if))
	"Else { stmts }"		(#c-keyword "else" (#cmacs-else))
	"While ( expr ) Do { stmts }"	(#c-keyword "while" (#cmacs-while))
	"Do { stmts } While ( expr )"	(#c-keyword "do"    (#cmacs-do))
	"For ( init ; cond ; iter ) { stmts }"  (#c-keyword "for" (#cmacs-for))
	"Switch ( expr ) { cases }" (#c-keyword "switch" (#cmacs-switch))
	"Case value: stmts"	    (#c-keyword "case" (#cmacs-case))
	"Default: stmts"	    (#c-keyword "default" (#cmacs-default))
    )
))

(defun (cmacs-system-menu
    (point-menu	"System Interface"
	"Pop up shell window"		(shell)
	"Execute shell command"		(call-interactively
						(execute-shell-command))
	"Filter region through command"	(call-interactively (filter-region))
	"Mail"				(mail)
    )
))

(defun (cmacs-help-menu
    (point-menu	"Help Menu"
	"Describe word at dot"		(describe-word-in-buffer)
	"List operator precedence"	(list-operator-precedence)
	"Explain C declaration at dot"  (explain-c-declaration-at-dot)
	"Apropos"			(call-interactively (apropos))
	"Info"				(info)
	"Emacs tutorial"		(learn)
    )
))

;----------------------------------------------------------------------
; miscellaneous
;----------------------------------------------------------------------

(defun (set-indent-style
    (setq elec-c-indent-style 
	(point-menu	"C code block indenting style"
	    "Kernel"	    1
	    "Allman"	    2
	    "Whitesmiths"   3
	)
    )
))

(defun (#cmacs-fill-at-mouse
    (dot-to-mouse 
	(#fill-for-context)
    )
))

(defun (list-operator-precedence
    (if (error-occurred		description-search-list
	    (setq description-search-list "cmacs")
	    (describe-word "precedence")
	)
	(progn (message "Can't find precedence chart: "
		   (last-error-message))
	)
    )
    (novalue)
))
(synonym-function "list-operator-precedence" "page-49")

;----------------------------------------------------------------------
; miscellaneous things
;----------------------------------------------------------------------

; display a list of all #include directives in the current buffer
; 
(defun (list-included-files
    (list-lines "^#[ \t]*include" "include directives")
))

; list-cpp-statements
; 
(defun (list-cpp-statements
    (list-lines "^#" "cpp statements")
))

; show-c-function-header displays the header of the current function in a
; typeout window.
; 
(defun (show-c-function-header
;    (if (= major-mode "cmacs-mode")
	(progn
	    (save-excursion
		(mark-c-function-header)
		(span-string-forward " \t\n")
		(copy-region-to-buffer "*header*")
	    )
	    (use-typeout-window "*header*"
		(beginning-of-file)
	    )
	)
;    )
))

;----------------------------------------------------------------------
; compilation operations
;----------------------------------------------------------------------

; edit the makefile that make would get
; 
(defun (edit-make-file
    (visit-first-file "makefile" "Makefile")
))

; visit-first-file visits the first already existing file in the given
; list, or the last one in the list if none of them exist.
;
(defun (visit-first-file    $vff-n $vff-is
    (while (&  (<= (++ $vff-n) (nargs))
	       (! (setq $vff-is (file-exists (arg $vff-n)))))
    )
    ; $vff-is is nonzero if the file already exists
    (if (> $vff-n (nargs))
	(-- $vff-n))		; use last arg if no file found
    (visit-file (arg $vff-n))
))


; set the compilation command
; 
(defun (set-compilation-command
    (load "compile.ml")		; will not load if already has been
    (edit-options "default-compile-it-command")
    (message "Compilation command is now '" default-compile-it-command "'")
))

;----------------------------------------------------------------------
; function description
;----------------------------------------------------------------------

; These functions are invoked automatically by the describe-word facility.
; (describe-word looks for functions that have the description-search-list
; name as the prefix.)  These look up word descriptions in the cmacs
; database.  If the word has no description in the database, they show
; the function header, including the comment, found by the tags facility.
; (You must have built a tags table for that to work.)

; Insert description of %desword-key in current buffer.  Called by
; describe-word-in-buffer when the key is not found in any of the
; "describe" databases.
; 
(defun (#cmacs-entry-creation-hook
    (erase-buffer)
    (widen-region)  ; do it in this order so we'll see if a bug causes us
		    ; to be called on a narrowed buffer with important text
    (text-mode)
    (#insert-function-header %desword-key)
))

; #cmacs-fetch-entry is invoked by describe-word to insert the description
; of the word given by %desword-key into the current buffer at dot.
; Here, this description may be either
; 
;   1)	the description of the word from the cmacs database
;   2)  the function header found by looking up the word as a tag
; 
; In the first case, the word may be the name of a function.  The descriptions
; of functions in the cmacs database are kept in C declaration format.  For
; C++, we convert the declarations to C++ format.
;
; However, we don't want to do this in the second case because the function
; came from the user's code and is assumed already to be in the proper format.
; This keeps us from doing the transformation in the entry-presentation
; action, where it rightfully should be, because then we would no longer
; know where it came from.
; 
(defun (#cmacs-fetch-entry
    (&	(error-occurred
	    (fetch-database-entry %desword-sl %desword-key)
	    (beginning-of-file)

	    ; BUG:  c++mode is buffer-specific, but this is invoked in some
	    ; other buffer than the one the source code came from, so it
	    ; will always be zero here!!! We have to get the setting from
	    ; the original source buffer somehow...  Or use a different
	    ; search list for c++.
	    ; 
	    (if (& c++mode (! (is-bound %preparing-to-edit)))
		(#c-to-c++-declaration)
	    )
	)
	(! (is-bound %preparing-to-edit))
	(error-occurred
	    (#insert-function-header %desword-key)
	)
    )
))

(defun (#cmacs-entry-display-hook
    (if (& (is-bound &describe-briefly) &describe-briefly)
	(mark-line)
	(mark-whole-buffer)
    )
    (narrow-region)
))

; #c-to-c++-declaration converts the C format formal arg list declaration
; on the current line to the equivalent declaration in C++ format.  For
; example,
; 
;	read (fd, buf, count) int fd; char *buf; int count;
;	
;   is changed to
;   
;	read (int fd, char *buf, int count)

(defun (#c-to-c++-declaration
    $done $dotv $string $type $vardot $enddot

    (narrow-bounds-line
	(beginning-of-file)
	(search-forward "(")
	(save-excursion
	    (search-forward ")")
	    (backward-character)
	    (setq $enddot (dot))
	)
	(skip-blanks-forward)
	; now looking at the argument list
	(while (< (dot) $enddot)
	    (set-mark)	
	    (if (error-occurred (setq $string (get-word-in-buffer)))
		(progn
		    (goto-character $enddot)
		    (setq $string "")
		)
		(setq $vardot (dot))
	    )
	    (if (error-occurred (forward-word))
		(setq $done 1)
		(forward-character)
	    )
	    (skip-blanks-forward)
	    (setq $dotv (dot))
	    (if (! (error-occurred (search-forward $string)))
		(progn
		    (backward-word)
		    (skip-blanks-backward)
		    (set-mark)
		    (re-search-reverse "[);]")
		    (forward-character)
		    (skip-blanks-forward)
		    (setq $type (region-to-string))
		    (save-excursion
			(goto-character (+ $vardot))
			(insert-string $type " ")

		    )
		)
	    )
	    (goto-character (+ $dotv))
	)
	(goto-character (+ $enddot))
	(forward-character)
	(kill-to-end-of-line)
	(insert-character ';')
	(beginning-of-file)
    )
    (#describe-entry-presentation-hook)
))

; #insert-function-header inserts the declaration header of given function, as
; found by goto-tag, in the current buffer.  This will include the comment
; that precedes the header, if there is one.  If the tag is of a preprocessor
; macro definition, shows the entire #define statement.
; 
(defun (#insert-function-header    $ifh-mark $ifh-destbuf
    (setq $ifh-destbuf (current-buffer-name))
    (setq $ifh-mark
	(goto-tag
	    (concat
		(arg 1) 
		"[ \t]*("
	    ) 
	    0
	)   ; don''t display it
    )
    (if (+ $ifh-mark)
	(save-window-excursion
	    (switch-to-buffer $ifh-mark)
	    (goto-character $ifh-mark)
	    (if (dot-in-cpp-statement)
		(mark-cpp-statement)
		(mark-c-function-header)
	    )
	    (copy-region-to-buffer $ifh-destbuf)
	    0
	)
	1
    )
))

; insert-c-function-call-template inserts a prototypical function call that
; may be filled in.  The template is taken from the word description generated
; by the describe-word facility, so it may be either from the cmacs database
; or from the user's code via the tag facility.  Does nothing if invoked
; within a comment.
; 
; This returns zero or one appropriately so it may be installed as an abbrev
; hook.
; 
(defun (insert-c-function-call-template	    $word $temp
    (if (dot-in-code)
	(progn
	    (setq $word (get-word-in-buffer))
	    (setq $temp (#brief-word-description $word))
	    (set-mark)
	    (insert-string $temp)
	    (narrow-bounds-region
		(beginning-of-file)
		(set-mark)
		(error-occurred
		    (search-forward $word)
		    (erase-region)
		    (search-forward ")")
		    (insert-string ";")
		    (delete-white-space)
		    (kill-to-end-of-line)
		    (goto-or-create-comment)
		    (yank-from-killbuffer)
		    (beginning-of-file)
		    (insert-string " ")
		    (re-search-forward "([ \t]*")
		)
	    )
	    0
	)
	1
    )
))

;----------------------------------------------------------------------
; cmacs major mode
;----------------------------------------------------------------------

; c++macs-mode sets up the current buffer for editing c++ code. You can
; auto-execute it on "*.C", for instance.
; 
(defun (c++macs-mode
    ; go into some other major mode so cmacs-mode will actually turn on
    (funcall major-comment-mode)
    (setq c++mode 1)
    (pass-prefix-argument (cmacs-mode))
))

(defun (cmacs-mode
    (#enter-major-mode "cmacs-mode"
	(progn
	    (setq option-end-char (setq option-begin-char "|"))
	    (#setup-bubbles)    ; before elec-c-mode for keybinds
	    (elec-c-mode)
	    (if c++mode
		(progn
		    (setq major-comment-mode	"cmacs-star-comment-mode")
		    (setq mode-string		"C++macs")
		)
		(progn
		      (setq mode-string		"Cmacs")
		)
	    )
	    (setq major-code-mode		"cmacs-mode")
	    (setq description-search-list	"cmacs")

	    (setq @context-sensor		"cmacs-context")
	    (set-point-select-hook		"#cmacs-point-select")


	    ; facilities used by this major mode
	    (setq elec-c-expand-keywords 1) ; default expansion value
	    (setq abbrev-mode elec-c-expand-keywords)
	    (use-abbrev-table "#cmacs-abbrev-table")

	    (#cmacs-do-keybindings)
	)
    )
))

; #cmacs-check-include visits the include file and returns 0 if dot lies in
; a cpp #include directive.  It returns 1 if dot does not lie in an include.
;
; For now, this just looks in /usr/include for files delimited by <>.
; Later it might look in a path specified by the project node.
; 
(defun (#cmacs-check-include
    (save-excursion
	(beginning-of-line)
	(if (looking-at
	     "^#[ \t]*include[ \t]*\\([\"<]\\)\\([^\">]+\\)[\">]")
	    ; It is an #include directive
	    ; 
	    (progn	    $inlib		; visit the included file
		(region-around-match 1)
		(setq $inlib (= (region-to-string) "<"))
		    (if (error-occurred 
			    (region-around-match 2)
			)
			(save-command-context)
		    )
		(visit-file
		    (if $inlib 
			(concat "/usr/include/" (region-to-string))
			(region-to-string)
		    )
		)
		0
	    )
	    1	    
	)
    )
))
; #cmacs-point-select tries to describe
; This is installed as the point select action in cmacs-mode.
; 
(defun (#cmacs-point-select
    (if (#cmacs-check-include)
	; It is not any of the above, try the word description stuff.
	; It will show the cmacs database description, if there is one, or
	; the header found as a tag.
	; 
	(pass-prefix-argument (describe-word-in-buffer))
    )
))

(declare-buffer-specific &c++commenttype)

(defun (cmacs-star-comment-mode
;    (pass-prefix-argument 
	(#enter-major-mode "cmacs-star-comment-mode"
	    (progn
		(setq abbrev-mode 0)
		(elec-c-comment-mode)
		(setq mode-string "C++ Comment /* */") ; override elec-c
		(setq major-comment-mode "cmacs-star-comment-mode")
		(setq use-comment-continuation 1)
		(if (= &c++commenttype "/")
		    (progn
			(set-prefix-string "//")
			(setq prefix-string-re "^.*//\|$")
		    )
		    (progn
			(set-prefix-string "*")
			(setq prefix-string-re "^[ \t]*\*[ \t]*")
		    )
		)
	    )
	    (progn
		(setq abbrev-mode elec-c-expand-keywords)
	    )
	)
;    )
))

(defun (cmacs-slash-comment-mode
;    (pass-prefix-argument 
	(#enter-major-mode "cmacs-slash-comment-mode"
	    (progn
		(setq abbrev-mode 0)
		(elec-c-comment-mode)
		(setq mode-string "C++ Comment //") ; here to override elec-c
		(setq major-comment-mode "cmacs-slash-comment-mode")
		(setq use-comment-continuation 1)
		(set-prefix-string "//")
		(setq prefix-string-re "^.*//\|$")
	    )
	    (progn
		(setq abbrev-mode elec-c-expand-keywords)
	    )
	)
;    )
))

(defun (edit-cmacs-mode-options
    (edit-options
	"elec-c"
	"preserve-comment-style"
	"cmacs"
	"show-bubble"
	"show-optional"
    )
))

;======================================================================
; context sensor for code, comment, and cpp
;----------------------------------------------------------------------

(declare-buffer-specific @context-start)

; cmacs-context is installed as the context sensor function.  It returns the
; name of the proper major mode (i.e., the name of its setup function) for the
; context in which dot currently lies.  This will be the function named by
; major-code-mode, by major-comment-mode, or "elec-cpp-mode".
; 
; If the buffer *context* is visible in any window, either in this frame or
; in another, it will be filled with the header of the C function in which
; dot currently lies.
; 
(defun (cmacs-context
    (if (buffer-is-visible "*context*")
	(save-excursion	$frame
	    (error-occurred
		(mark-c-function-header)
		(span-string-forward " \t\n")
		(if (!= @context-start (dot))
		    (progn
			(setq @context-start (dot))
			(copy-region-to-buffer "*context*")
			(setq $frame (current-frame))
			(pop-to-buffer "*context*"
			    (beginning-of-file)
			    (if (!= (current-frame) $frame)
				(update-current-frame)
			    )
			)
		    )
		)
	    )
	)
    )
    (if (& c++mode 
	   (save-excursion
	       (set-mark)
	       (beginning-of-line)
	       (exchange-dot-and-mark)
	       (narrow-bounds-region
		   (! (error-occurred
			  (search-reverse "//") ; find // \n pairs
		   ))
	       )
	   )
	)
	"cmacs-slash-comment-mode"
	(if (sense-dot-in-comment)
	    (if c++mode "cmacs-star-comment-mode" major-comment-mode)
	    (if (dot-in-cpp-statement)
		"elec-cpp-mode"
		major-code-mode
	    )
	)
    )
))

; mark-cpp-statement puts dot at the beginning and mark at the end of the cpp
; statement before or around dot.
; 
(defun (mark-cpp-statement
    (re-search-reverse "^#")
    (set-mark)
    (end-of-line)
    (while (= (preceding-char) '\\')
	(next-line)
	(end-of-line)
    )
    (error-occurred (forward-character))
    (exchange-dot-and-mark)
))

; dot-in-cpp-statement returns nonzero if dot lies within a C preprocessor
; statement.
; 
(defun (dot-in-cpp-statement
    ; this is the same code as in beginning-of-continuation line
    ; but we''re trying for speed here 
    (save-excursion $go
	(++ $go)
	; We''re in a continuation line if the previous line(s) end with \.
	; skip to the beginning of the first line that ends with \.
	(beginning-of-line)
	(while (& (! (bobp)) $go)
	    (backward-character)
	    (if (! (setq $go (= (preceding-char) 0x5c)))
		(forward-character))	; prev. line ends with \.
	    (beginning-of-line)
	)
	; see if it begins with #
        (looking-at "^#")
    )
))

(defun (elec-cpp-mode
    (#enter-major-mode "elec-cpp-mode"
	(progn
	    (setq mode-string "cpp")
	)
    )
))

;======================================================================
; magic characters
;----------------------------------------------------------------------

; #cmacs-hash is bound to '#'.  If typed as the first nonblank character of a
; line, forces dot to column one by deleting leading whitespace.
; 
(defun (#cmacs-hash
    (pop-bubble-key)			; pop bubble if any
    (if (! (sense-dot-in-comment))	; (dot-in-code)
	(save-excursion
	    (beginning-of-line)
	    (if (looking-at "[ \t]*#")
		(delete-white-space)
	    )
	)
    )
    (examine-context)
))

;----------------------------------------------------------------------
; keybindings
;----------------------------------------------------------------------

; Make default cmacs keybindings.  Assumes that the special keys have been
; defined.
; 
(defun (#cmacs-do-keybindings
    ; mouse keybindings
    (if (is-bound #mouse-meta-right)
	(progn 
	    (local-bind-to-key "cmacs-main-menu" #mouse-meta-right)
	    (local-bind-to-key "#cmacs-fill-at-mouse" #mouse-ctrl-middle)
	    (local-bind-to-key "mouse-set-collapse-column" #mouse-ctrl-middle)
	)
    )

    ; keyboard keybindings
    (local-bind-to-key "#cmacs-hash"			"#")
    (local-bind-to-key "insert-c-function-call-template"    "\e'")
;    (local-bind-to-key "cmacs-main-menu"		"\em")
))


;----------------------------------------------------------------------
; Template expansion
;----------------------------------------------------------------------

; leaves dot at the first place a statement should be in the next block body.
; 
(defun (#cmacs-to-block-body
    (search-forward "{")
    (next-line)
    (goto-current-indent)
))

; These are roughly analogous to the elec-c "#elec-c-for" <&c> routines.


; These insert entire construct templates.  They may be invoked on their
; own, or they may be called by an abbrev hook.

(defun (#cmacs-insert-if
    (save-excursion
	(insert-string "if")
	(#elec-c-open-block " (){}" 1)
 	(insert-bubble "condition")
	(#cmacs-to-block-body)
	(insert-bubble "statement")
	(next-line)
	(end-of-line)
 	(#newline-and-indent)
 	(insert-optional "else"
	    (#elec-c-open-block "{}" 1)
 	    (insert-bubble "statement")
	    (search-forward "}")
	)
    )
    (search-forward "(")
))
(defun (#cmacs-insert-else
    (save-excursion 
	(insert-string "else")
	(#elec-c-open-block "{}" 1)
	(insert-bubble "statement")
    )
    (#cmacs-to-block-body)
))

(defun (#cmacs-insert-for
    (save-excursion
	(insert-string "for")
	(#elec-c-open-block " (){}" 1)
	(insert-bubble "start")
	(insert-string "; ")
	(insert-bubble "condition")
	(insert-string "; ")
	(insert-bubble "increment")
	(#cmacs-to-block-body)
	(insert-bubble "statement")
    )
    (search-forward "(")
))
(defun (#cmacs-insert-while
    (save-excursion
	(insert-string "while")
	(#elec-c-open-block " (){}" 1)
	(insert-bubble "condition")
	(#cmacs-to-block-body)
	(insert-bubble "statement")
    )
    (search-forward "(")
))
(defun (#cmacs-insert-do $sid
    (save-excursion
	(setq $sid abbrev-mode)
	(setq abbrev-mode 0)
	(insert-string "do")
	(#elec-c-open-block "{}" 1)
	(insert-bubble "statement")
	(search-forward "}")
	(insert-string " while (")
	(insert-bubble "condition")
	(insert-string ");")
    )
    (#cmacs-to-block-body)
))
(defun (#cmacs-insert-switch
    (save-excursion
	(insert-string "switch")
	(#elec-c-open-block " (){}" 1)	; 1 => insert space before brace
					; really should be style-dependent
	(insert-bubble "expression")
    )
    (search-forward "(")
))

(defun (#cmacs-insert-class
    (save-excursion
	(insert-string "class ")
	(insert-bubble "identifier")
	(insert-string " ")
	(#elec-c-open-block "{}" 1)	; 1 => insert space before brace
				    ; really should be style-dependent
	(end-of-line)
	(#newline-and-indent)
	(insert-optional "public: "
	    (insert-bubble "identifier")
	)
    )
    (forward-word)
    (skip-blanks-forward)
))
    
(defun (#cmacs-insert-default
    (save-excursion
	(insert-string "default: ")
	(if show-bubble
	    (insert-optional ""
		(insert-bubble "statement"))
	)
    )
    (forward-word)
    (skip-blanks-forward)
))

(defun (#cmacs-insert-case
    (save-excursion
	(insert-string "case ")
	(insert-bubble "constant")
	(insert-string ": ")
	(if show-bubble
	    (insert-optional ""
		(insert-bubble "statement")
	    )
	)
    )
    (forward-word)
    (skip-blanks-forward)
))

; assume we are in the formal arg list of main -- in fact, we should really
; check to see that we are before expanding this.
; 
(defun (#cmacs-insert-argc
    (if c++mode
	(progn
	    ; find out if they already put "int" there or not
	    (skip-blanks-backward)
	    (insert-string
		(if (= (preceding-char) '(')
		    "int argc, char *argv[]"
		    " argc, char *argv[]"
		)
	    )
	    (search-forward "{")
	    (next-line)
	    (goto-current-indent)
	)
	(progn
	    (search-forward ")")
	    (backward-character)
	    (insert-string "argc, argv")
	    (search-forward "{")
	    (backward-character)
	    (insert-string "int\targc;\nchar\t*argv[];\n")
	    (#enter-block)
	    0
	)
    )
))

(defun (#cmacs-insert-main
    (save-excursion
	(insert-string "main (")
	; (insert-optional "int argc, char *argv[]")
	(insert-string ")")
	(#elec-c-open-block "{}" 2)	; 2 => force brace to new line
				    ; really should be style-dependent
	(exchange-dot-and-mark)
    )
    (search-forward "(")
))

;----------------------------------------------------------------------
; abbrev hooks
;----------------------------------------------------------------------

; #place-abbrev is for use by abbrev hook functions.  If
; elec-c-expand-keywords is nonzero, it deletes the word before dot,
; evaluates its arguments, and returns zero.
; 
(defun (#place-abbrev
    (if (&  elec-c-expand-keywords
	    (eolp)
	    (dot-in-code)
	    (! (dot-in-quote))
	)
	(progn
	    (delete-previous-word)
	    (progn-args 1)
	    0			; do not insert triggering punctuation
	)
	1			; not expanding, so insert the punctuation
    )
))

; These are installed as the abbrev actions in #cmacs-abbrev-table.
; They call upon the things that actually insert the templates.


(defun (#cmacs-if	(#place-abbrev	(#cmacs-insert-if))))
(defun (#cmacs-else	(#place-abbrev	(#cmacs-insert-else))))
(defun (#cmacs-for	(#place-abbrev	(#cmacs-insert-for))))
(defun (#cmacs-while	(#place-abbrev	(#cmacs-insert-while))))
(defun (#cmacs-do	(#place-abbrev	(#cmacs-insert-do))))
(defun (#cmacs-switch	(#place-abbrev	(#cmacs-insert-switch))))
(defun (#cmacs-case	(#place-abbrev	(#cmacs-insert-case))))
(defun (#cmacs-default	(#place-abbrev	(#cmacs-insert-default))))
(defun (#cmacs-main	(#place-abbrev	(#cmacs-insert-main))))

(defun (#cmacs-argc	
    (if (&  elec-c-expand-keywords
	    (dot-in-code)
	    (save-excursion ; only if in main formal arg list
	       (beginning-of-line)
	       (looking-at "^[ \t]*main[ \t]*(")
	    )
	)
	(progn
	    (delete-previous-word)
	    (#cmacs-insert-argc)
	    0
	)
	1
    )
))

(defun (#cmacs-class (if c++mode (#place-abbrev	(#cmacs-insert-class)) 1)))

;----------------------------------------------------------------------
; load-time code
;----------------------------------------------------------------------


; we assume that describe.ml is already loaded

(autoload "explain-c-declaration-at-dot"		"cdecl.ml")
(autoload "construct-c-declaration"			"cdecl.ml")
(autoload "construct-c-cast"				"cdecl.ml")

(autoload "generate-make-file"				"makemake.ml")

(autoload "makefile-mode"				"makefile.ml")

(auto-major-mode "cmacs-mode"		"*.c")
(auto-major-mode "cmacs-mode"		"*.h")
(auto-major-mode "c++macs-mode"		"*.C")
(auto-major-mode "c++macs-mode"		"*.H")
(auto-major-mode "c++macs-mode"		"*.cxx")
(auto-major-mode "c++macs-mode"		"*.hxx")
(auto-major-mode "makefile-mode"	"*akefile")

(use-abbrev-table "#cmacs-abbrev-table"
    (define-local-abbrev "#d" "#define")
    (define-local-abbrev "#i" "#include")
    (define-local-abbrev "#en" "#endif")

    (define-hooked-local-abbrev	"if"	    "if"	"#cmacs-if")
    (define-hooked-local-abbrev	"else"	    "else"	"#cmacs-else")
    (define-hooked-local-abbrev	"for"	    "for"	"#cmacs-for")
    (define-hooked-local-abbrev	"while"	    "while"	"#cmacs-while")
    (define-hooked-local-abbrev	"do"	    "do"	"#cmacs-do")
    (define-hooked-local-abbrev	"switch"    "switch"	"#cmacs-switch")
    (define-hooked-local-abbrev	"case"	    "case"	"#cmacs-case")
    (define-hooked-local-abbrev	"default"   "default"	"#cmacs-default")
    (define-hooked-local-abbrev	"main"	    "main"	"#cmacs-main")
    (define-hooked-local-abbrev	"argc"	    "argc"	"#cmacs-argc")
    (define-hooked-local-abbrev	"class"	    "class"	"#cmacs-class")

    ; These are the most annoying anamolies in the C library...
    ; 
    (define-hooked-local-abbrev	"fputs"	    "fputs"
					"insert-c-function-call-template")
    (define-hooked-local-abbrev	"fread"	    "fread"
					"insert-c-function-call-template")
)

(if (error-occurred
	(move-to-head-of-search-list "cmacs"
		    (concat database-directory "common"))

	(if sys_sysv
	    (move-to-head-of-search-list "cmacs"
		(concat database-directory "sysv"))
	)
	(if sys_4.2bsd
	    (move-to-head-of-search-list "cmacs"
		(concat database-directory "bsd"))
	)
	(if sys_unisoft
	    (move-to-head-of-search-list "cmacs"
		(concat database-directory "unisoft"))
	)
    )
    (message "Warning: " (last-error-message))
)
(error-occurred (move-to-head-of-search-list "cmacs"  "~/describe"))

(novalue)
