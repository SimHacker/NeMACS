; elec-c.ml	major mode for entering and editing C source code
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;   This is the major mode for editing C source.  It provides basic functions
; such as parenthesis matching, movement over program statements and blocks,
; and automatic code formatting.  This mode understands the distinction
; between text inside of comments and program code, and maintains the comment
; continuation character at the beginning of lines, where appropriate.  For
; instance, ESC-j fills paragraphs inside of comments while leaving the
; comment delimiters at the beginning of the line.  In elec-c-mode, the word
; description database (^X-^D) is set up to display brief descriptions (i.e.,
; calling sequences) of Unix system calls and C library functions from the
; quickinfo database (see describe.ml).
;
;SYNOPSIS
;
;   elec-c-mode	    turn on electric-c mode
;   voltage	    toggle high-voltage expansion of C constructs
;
;KEY BINDINGS
;
; ^J 	    In general, creates a new line and inserts whitespace to move
; 	    the cursor to the proper indentation column for that line.  In
; 	    C code, this is determined by examining the previous line (or
; 	    lines).  In a comment, inserts the comment continuation
; 	    character at the same column that it is in on the current line,
; 	    if use-comment-continuation is turned on, and moves to the same
; 	    indentation as the current line.
; 
; ESC-j     formats the function containing or before dot if dot is outside
; 	    of a comment.  If dot is within or at the start of a comment,
; 	    it fills the current paragraph in the comment.  It tries to
; 	    infer the comment style by its present appearance:  the left
; 	    margin of the text of the comment will be aligned under that of
; 	    its first line, and comment continuation characters will be
; 	    inserted at the beginning of each line if the second line of
; 	    the comment has one.  If they either the comment begin or end
; 	    sequence (or both) is on a line by itself, it will remain
; 	    there, although the comment end will be aligned under the
; 	    comment begin.  (Note that at present it is not possible to
; 	    fill or justify text within comments that have begin and end
; 	    delimiters on each line of the paragraph.)
;
; ESC-e	    Outside of a comment, moves forward past the next closing brace on
; 	    the same nesting level as dot is now (forward-brace).  Inside a
; 	    comment, moves forward past the next end of sentence
; 	    (forward-sentence).
; 
; ESC-a	    Outside of a comment moves backward past the last opening brace on
; 	    the same nesting level as dot is now (backward-brace).  Inside a
; 	    comment, moves backward past the last beginning of sentence
; 	    (backward-sentence).
;
; ESC-{	    Moves backward past the beginning of the C function definition
;	    containing or before dot (backward-c-function-body).
;
; ESC-}	    Moves forward past the end of the C function definition
;	    containing or after dot (forward-c-function-body).
; 
; ^X-^D	    Displays a one-line description of the system call or library
; 	    function on or after whose name dot now lies.  This is done by
; 	    setting the description-search-list is set to "describe".  You
; 	    can modify an existing description function, or create a new
; 	    description of your own functions and variables, by supplying a
; 	    prefix argument (^U-^X-^D).  To create your own personal
; 	    database of such descriptions, use the command
;
;		    cd $HOME; dbcreate describe
; 
; 	    Thereafter, descriptions you create will be placed in that
; 	    database, which will be searched before the system-wide
; 	    quickinfo database.  See the desword.ml and describe.ml
; 	    libraries for more details on how to use this word description
; 	    mechanism, including how to use other databases.
; 
; ^X-:	    Remembers the style of the current comment (whether continuation
; 	    lines begin with '*', and whether /* and */ are on lines by
; 	    themselves) so that future comments will be made to look like the
; 	    current one.  This has an effect only if preserve-comment-style is
; 	    zero, since otherwise the comments retain their existing style.
; 
; ,	    automatically inserts a space following it if elec-c-magic-comma
; 	    is nonzero
; 
; ;	    automatically opens a new line with the proper indentation for the
; 	    next statement if elec-c-magic-semi is nonzero.
; 
; ) } ]	    Each of the closing parentheses "flashes" the cursor to its
;	    matching open parenthesis for a short time, determined by the
; 	    variable paren-flash-interval.
; 
; {	    Creates a new brace block if elec-c-magic-brace is nonzero.  The
; 	    matching close brace is placed on its own line, with a properly
; 	    indented blank line in between.
; 
; ( [	    Open parentheses and open square bracket automatically inserts
; 	    their closing mate if the variable elec-c-auto-close-paren is
; 	    nonzero.
; 
;FUNCTIONS
; 
; The following functions move over and mark parts of C function definitions.
; 
;   forward-c-function	    Moves dot forward just past the end of the current
;			    function definition.
; 
;   backward-entire-c-function	Moves dot backward past the beginning of the
; 				header of the current function, including the
; 				name and type declarations and any preceding
; 				comment.
;
;   backward-c-function-body	Moves dot backward to the enclosing function's
; 				opening brace.
;
; 
;   mark-c-function-body    Marks the body of the function containing or
; 			    after dot.  sets dot at beginning of function
; 			    body (i.e., at the opening brace) and mark at
; 			    the beginning of the line just after the
; 			    closing brace.
;
;   mark-c-function-header  Sets dot at the beginning and mark at the end of
; 			    the header of the current function.  The header is
; 			    often a good description of the function, since it
; 			    contains the type, name, argument declarations,
; 			    and leading comment.
; 
;   mark-entire-c-function  Marks the entire function definition (including
; 			    header) containing or after dot.  Sets dot at
; 			    the beginning of the function header, mark at
; 			    the beginning of the line just after the
; 			    closing brace.
;
;   forward-brace	    Moves forward past the next } on the current
;			    level.
; 			    
;   backward-brace	    Moves backward past the last { on the current
;			    level.
; 
;   mark-paren-block	    Sets dot at the beginning of the first parenthesis
; 			    block ends after its current position, and mark at
; 			    the end of the block.
; 
;   mark-brace-block	    Sets dot at the beginning of the first curly-brace
;			    block that ends after its current position, and
; 			    mark at the end of the block.
; 
;   narrow-bounds-c-function	Narrows the virtual buffer bounds to the c
; 				function definition (including header)
; 				containing or after dot.  This renders the
; 				rest of the buffer invisible (and
; 				inaccessible) until you invoke widen-region.
; 
;   narrow-bounds-block		narrows the virtual buffer bounds to enclose
;				the C statement block (enclosed in curly
;				braces) that lies after or around dot.
;
; 
;   list-c-functions-in-buffer	displays a list in a typeout window of the
;				names of all the functions defined in the
;				current buffer, and if
;   fancy-list-c-functions	is set to 1, then a "full" list is
;				shown, if off, then the old style of
;				the name only is shown. (see below)
; 
; 
;   
; The following functions are not specific to elec-c-mode, but are useful
; for C programs.
;
;   compile-it		^X-^E	Invokes the make program to compile a
; 				program, recording compiler error messages
; 				so you can visit the offending lines in the
; 				source code via next-command-error. See
; 				compile.ml.
;
;   next-command-error	^X-^N	visits each line reported in error by the
; 				compiler in the last make command executed
; 				by compile-it.
; 
;VARIABLES
;
; The following are the option variables you can set to control the way
; elec-c-mode formats your code, and how much "help" it offers in typing in
; new code.  The first group listed here are global -- they affect all
; buffers that are in elec-c-mode.
;
; 
;   elec-c-magic-brace		if nonzero, typing a left brace will insert
; 				the matching closing brace and indent it
; 				according to elec-c-indent-style.  Default
;				value is 1.
;
;   elec-c-split-declarations	if nonzero, ESC-j will split variable
; 				declarations over multiple lines, with each
; 				variable on its own line.  Default value is
; 				0.
; 
;   elec-c-indent-style 	Determines the block formatting style
; 				(1=kernel, 2=allman, 3=whitesmiths).  See
; 				the DESCRIPTION section for more
; 				information.  Default value is 1 (kernel
; 				style).
; 
;   elec-c-magic-semi 		if nonzero, typing semicolon inserts a
; 				semicolon, opens a new line, and inserts
; 				whitespace to move dot to the proper
; 				indentation for that line.  Default value
;				is 0.
;
;   elec-c-magic-comma		if nonzero, typing a comma inserts a comma
; 				followed by a space.  Default value is
;				zero.
; 
;   elec-c-auto-close-paren	if nonzero, typing one of the open
; 				parenthesis characters '(' or '['
; 				automatically inserts the matching closing
; 				paren as well.
;
; The following variables can have different values in each buffer.
; 
;   fixed-tab-width		Lines at each level of indentation will be
; 				indented this many columns to the right of
; 				those at the next outer level of
; 				indentation.
; 
;   use-comment-continuation	If nonzero, the comment continuation prefix
; 				'*' will be placed at the beginning of each
; 				line in a comment, aligned under the comment
; 				begin sequence.  This affects lines that are
; 				inserted by ^J and by auto-filling, and
; 				determines whether ESC-j will maintain the
; 				'*'.  This only has an effect if
; 				preserve-comment-style is nonzero; otherwise,
; 				it is set automatically from the existing
; 				style of the comment.
;
;   preserve-comment-style 	If nonzero, then ESC-j will examine the
; 				style of the current comment, and try to
; 				preserve that style.  If zero, the comment
; 				will be forced to conform to the style
; 				dictated by the current settings of the
; 				comment style options.  An easy way to set
; 				these options is to place dot inside a
; 				comment that looks the way you want future
; 				comments to look, and invoke
; 				set-comment-style (^X-:).  See comments.ml
; 				for a discussion of the comment-style
; 				options.
;   fancy-list-c-functions	If nonzero, when functions are listed
;				in the typeout window, it will include
;				the type of the function, and declaration
;				of it's parameters. If zero, then only
;				the function names will be listed.
; 
;DESCRIPTION
;
; elec-c-mode sets up the buffer to be generally hospitable for editing C
; code, such as setting the syntax tables (to identify the parenthesis
; characters, and what characters constitute words), the C-library
; description database, and the flashing of matching parentheses.  In
; addition, it can perform automatic formatting of code as you type it in,
; or when you ask it to do so.  You can set several option variables to
; control how much automatic "help" elec-c provides, and how you would like
; it to format your code.
;
; Typing one of the open parenthesis characters, '(' or '[', will
; automatically insert the matching closing parenthesis if
; elec-c-auto-close-paren is nonzero.  You can always quote (with ^Q) the
; left "paren" to avoid the expansion.
; 
; Typing a closing parenthesis or brace will "flash" the matching open
; parenthesis.  If auto-align-close-paren is nonzero, it will also be
; automatically aligned in the same column as either the matching close paren
; or the column in which lies the first character of the line containing
; the matching parenthesis, depending on the indentation style you have
; chosen via the elec-c-indent-style option.  (See paren.ml.)
; 
; The variable elec-c-indent-style can be used to control the indentation
; style of the blocks generated by open braces (if elec-c-magic-brace is
; nonzero) and of the functions formatted by indent-c-function (ESC-j
; outside of a comment).  The default value is 1, and the examples above
; are in Allman style; you can set it in your .emacs_pro if you want a
; different style.
;
;	The styles available are:
;
;	1 = Kernel style:
;	        <if-while-for> (<control-clause>) {
;	                <body>
;	        }
;
;	2 = Allman style:
;	        <if-while-for> (<control-clause>)
;	        {
;	                <body>
;	        }
;
;	3 = Whitesmiths style:
;	        <if-while-for> (<control-clause>)
;	                {
;	                <body>
;	                }
;
; Else clauses are indented like if-while-fors except that the control
; clause is absent.
; 
; If elec-c-magic brace is nonzero, typing an open brace '{' inserts the
; matching close brace as well, indenting it according to the current
; format style, and puts the cursor at the point in the block where code is
; to be placed.
;
; You can arrange to invoke elec-c-mode automatically for every file you
; visit with a .c or .h suffix by including in your .emacs_pro file the
; following commands:
;
;		(auto-major-mode "elec-c-mode" "*.c")
;		(auto-major-mode "elec-c-mode" "*.h")
;
; You can a "hook" function in your .emacs_pro to customize elec-c-mode
; to suit your taste by setting variables, etc.  No error is raised if you
; don't define it.  Following the conventions for major mode user hooks,
; the hook is named "#elec-c-mode-hook".
;
;INTERNAL FUNCTIONS
; These functions are used by the internals of elec-c, and are not of general
; use.
; 
;   backward-c-function-header	Assumes that dot lies on the open-brace of a
; 			    function definition, and Moves dot backward past
; 			    the end of the header of the current function.
; 			    This includes the argument declarations, the name
; 			    and type declaration, and any comment that may
; 			    precede the header itself.  This may miss the
; 			    first part of the header if it is not preceded by
; 			    a blank line or a line with a comment end.
; 
; 
;SEE ALSO
; 
; compile-it			in compile.ml for the "make" facility
; 
; describe-word-in-buffer	in desword.ml for the word description
;				facility
; 
; paren.ml			for parenthesis flashing controls
;
;----------------------------------------------------------------------
;UNIMPLEMENTED FEATURES
;
; The following are as yet unimplemented:
; 
;   elec-c-strip-braces 	If nonzero, blocks containing a single
; 				statement will get the braces and extra
; 				indent stripped off.  Default value
; 				is 1.
;---------------------------------------------------------------------------

(setq-option-default	elec-c-split-declarations	0)
(setq-option-default	elec-c-indent-style		1)
(setq-option-default	elec-c-strip-braces		1)
(setq-option-default	elec-c-expand-keywords		0)
(setq-option-default	elec-c-magic-semi		0)
(setq-option-default	elec-c-magic-brace		1)
(setq-option-default	elec-c-magic-comma		0)
(setq-option-default	elec-c-auto-close-paren		0)
(setq-option-default	fancy-list-c-functions		1)

(setq-option-default	elec-c-mode-icon		"paper")

; the following no longer works because of flash-close-paren, but
; that could easily be made to do it if it turns out to be worth it.
;    (setq-option-default elec-c-space-after-right-paren 0)


;----------------------------------------------------------------------
; potentially generally useful functions
;----------------------------------------------------------------------

(defun	    (preceding-word                 ; return preceding word
    (backward-word)
    (set-mark)
    (forward-word)
    (region-to-string)
))

; return position within current buffer as an integer
;
(defun	    (current-position
    (+ (dot) 0)
))

; return 1 if dot lies between the two given markers

(defun (dot-between-markers	$lo $hi
    (setq $lo (min (arg 1) (arg 2)))
    (setq $hi (max (arg 1) (arg 2)))
    (& (>= (dot) $lo) (< (dot) $hi))
))


;----------------------------------------------------------------------
; context sensing functions
;----------------------------------------------------------------------

; elec-c-mode uses the comment/code context facility in common.ml.  It uses the
; default context-sensor function, sense-comment-context, so the major modes
; here need only set the variables major-code-mode and major-comment-mode.
; There are two contexts:  elec-c-mode, which is used for C code, and
; elec-c-comment-mode, which is used for C comments.  Each of these is a
; full-fledged major-mode.  Although they may be invoked directly by the user
; if desired, it is much easier to invoke examine-context (ESC-^T by default),
; which invokes the proper major mode for the current context.
; 

;----------------------------------------------------------------------
; context-specific major modes
;----------------------------------------------------------------------

; The common context sensing function in common.ml, examine-context, invokes
; whichever of these is chosen by sense-comment-context.
; 
; Whereas elec-c-mode distinguishes comment and code contexts, it further
; distinguishes several "subcontexts" within code.  The variable
; @elec-c-code-context is set to the name of the current subcontext by
; functions that can identify it.  This is currently not used for anything.
; 
;	main arguments
;	if condition
;	else body
;	for control
;	while condition
;	do condition
;	switch condition
;	case condition
; 

(declare-buffer-specific @elec-c-code-context)   ; hold current context

; elec-c-mode is used for the c code itself; elec-c-comment-mode is used for
; comments.
; 
(defun (elec-c-mode			    ; initialize elec-c mode
    (#enter-major-mode "elec-c-mode"
	; turn it on
	(progn
	    (setq mode-string "elec-c")
	    (set-buffer-icon-image elec-c-mode-icon)
	    (setq tag-regexp 
		    "^[A-z].*(.*)\\|^#\\W*define\\|struct\\W*{\\|^}[ \t]*\\w"
	    )
	    (#elec-c-keybind)
	    (use-abbrev-table "elec-c")
	    (use-syntax-table "elec-c")

	    ; set up our context-specific modes
	    (setq major-comment-mode	"elec-c-comment-mode")
	    (setq major-code-mode	"elec-c-mode")
	    ; by not explicitly setting @context-sensor here, we
	    ; use the default context sensor, sense-comment-context
	    ; by not explicitly setting @fill-comment-action, we use the
	    ; default, #fill-inside-comment
	    (setq @fill-code-action "indent-c-function")

	    (set-indent-hook "#c-code-indentation")
	    (set-comment-delimiters "/*" "*/" "* ")
	    (set-paragraph-delimiters "^\n")

	    ; It turns out to be a bad idea to set these in the major-mode
	    ; entry function, because they cause variables to be reset
	    ; mysteriously after the user has set them manually.
	    ; 
	    (setq auto-align-close-paren	1)
	    (setq align-close-paren-with-open	0)
	    (error-occurred (#elec-c-mode-hook))
	)
    )
))

; There isn't much to do in comments; in general, this tries to act like text
; mode.
; 
(defun (elec-c-comment-mode
    (#enter-major-mode "elec-c-comment-mode"
	(progn
	    (setq mode-string "C comment")
	    (set-indent-hook "#comment-indent-hook")
	    (set-begin-fill-hook "#comment-begin-fill-hook")
	)
    )
))

(defun (menu-elec-c-comment-mode
    (menu-text-mode)
))


;----------------------------------------------------------------------
; option settings
;----------------------------------------------------------------------

; Enable lots of automatic assistance if given nonzero argument, disable if
; given zero argument.  If interactive or given no argument, toggles.
(defun	    (voltage	$v
    (if (| (interactive)
	   (error-occurred (setq $v (arg 1))))
	(setq $v (! elec-c-expand-keywords))
    )
    (setq elec-c-expand-keywords $v)
    (setq elec-c-magic-brace $v)
    (setq elec-c-magic-comma $v)
    (setq elec-c-auto-close-paren $v)
    (message ": voltage is now " (if $v "high" "low"))
))

;----------------------------------------------------------------------
; c code indentation
;----------------------------------------------------------------------

; #c-code-indentation examines the current context and returns the column to
; which the next line should be indented.
; 
; possible improvements include;
;	skipping cpp and comments wherever they occur, rather than just at
;	    the ends of lines
;	making ESC-i on a cpp line work, such that nested #ifdefs etc, look
;	    pretty.
;	it should rely more on backward-ballanced-paren-line than looking
;	    backward for the last open curly bracket.

(defun (#c-code-indentation
    (setq &use-prefix-string 0)
    (save-excursion
	; if this line begins with a } then find it's mate and return it's
	; current-indent
	(narrow-bounds-line)
	(beginning-of-file)
	(if (! (error-occurred (re-search-forward "^[ \t\n]*}")))
	    (progn
		  (widen-region)
		  (backward-balanced-paren-line)
		  (current-indent)
	    )
	    ; otherwise, go back to the last non-blank, non-cpp line, and
	    ; look there, ignoring comments on that line only
	    (progn
		  (widen-region)
		  (beginning-of-line)
		  (span-string-reverse " \t\n")
		  (while (&  (! (bobp))
			     (progn
				 (beginning-of-line)
				 (looking-at "^#")
			     )
			 )
			 (span-string-reverse " \t\n")
		  )
		  (end-of-line)
		  (narrow-bounds-line)
		  ; the following regexp is not airtight, but servicable.
		  ; it looks back for a * after the first /*, and not the
		  ; whole */
		  (error-occurred (re-search-reverse "/\\*[^\\*]*\\*/"))
		  (widen-region)
		  (span-string-reverse " \t")
		  (if (= 123 (preceding-char))
		      (+ (current-indent) (abs fixed-tab-width))
		      (current-indent)
		  )
	    )
	)
    )
))


;----------------------------------------------------------------------
; context-dependent quantity operations
;----------------------------------------------------------------------

; move forward past next statement, or forward sentence if
; inside a comment.
;
(defun (#elec-c-forward-sentence
    (if (dot-in-comment)
	(forward-sentence)
	(forward-brace)
    )
))
; move backward past next matching open paren, or backward sentence if
; inside a comment.
;
(defun (#elec-c-backward-sentence
    (if (dot-in-comment)
	(backward-sentence)
	(backward-statement)
    )
))


;======================================================================
; functions to deal with C function definitions
;----------------------------------------------------------------------

; These functions draw the analogy of C function definitions to paragraphs.
; NOTE:  These are presently highly dependent on formatting conventions,
; and are easily confused by deviations from them.

;----------------------------------------------------------------------
; identifying C function definitions and parts thereof
;----------------------------------------------------------------------

; sets dot at beginning, mark at end of function definition body that ends
; after dot
;
(defun (mark-c-function-body
    (forward-c-function)
    (set-mark)
    (backward-c-function-body)
    (beginning-of-line)
))

; tries to mark the function body as well as the declaration header.
; will not always get all of the header if it is not preceded by a blank
; line or a line with a comment end.
;
(defun (mark-entire-c-function
    (forward-c-function)
    (set-mark)
    (backward-entire-c-function)
))

(synonym-function "mark-entire-c-function" "mark-c-function")

(defun (mark-c-function-header
    (forward-c-function)
    (backward-c-function-body)
    (set-mark)
    (backward-c-function-header)
))

(defun (forward-c-function
;    (previous-line)
    (re-search-forward "^}")
    (end-of-line)
    ; we may be at end of buffer, but we don't care
    (error-occurred (forward-character))
))

; skip back past beginning of function header, stopping short of its
; leading comment.
; 
(defun (backward-c-function-header
    ; simple-minded - look for blank line, formfeed, or comment end
    (push-mark)
    (if (&	(error-occurred (re-search-reverse "^$\\|\^L"))
		(error-occurred (re-search-reverse "\\*/"))
	)
	; if we didn''t get anywhere that way, try looking for function
	; definition
	(if (= (dot) (mark))
	    (re-search-reverse "'^[^#/ \t][^ \t(]*[ \t]*('")
	)
    )
    (pop-mark)
    (beginning-of-line)
))

(setq-default elec-c-assume-^{ 0)

(defun (backward-c-function-body
    (if elec-c-assume-^{
	(progn 
	    (re-search-reverse "^{")
	)
	(progn 
;	    (forward-c-function)
	    (backward-brace)
	)
    )
))

; move backward to beginning of function header
; will not always get all of the header if it is not preceded by a blank
; line or a line with a comment end.
;
(defun (backward-entire-c-function
    (backward-c-function-body)
    (backward-c-function-header)
))

; narrow-bounds-c-function narrows the virtual buffer bounds to enclose the C
; function that lies before or around dot, including its body, header, and
; leading comment.
;
(defun (narrow-bounds-c-function
    (save-excursion
	(mark-entire-c-function)
	(pass-mlisp-args 1 -1 (narrow-bounds-region))
    )
))

; narrow-bounds-block narrows the virtual buffer bounds to enclose the C
; statement block (enclosed in curly braces) that lies after or around dot.
;
(defun (narrow-bounds-block
    (save-excursion
	(mark-brace-block)
	(beginning-of-line)
	(pass-mlisp-args 1 -1 (narrow-bounds-region))
    )
))

; list-c-functions-in-buffer displays a list of all C functions defined in the
; current buffer.
; If this function is called interactively it will list the functions
; contained in the current buffer in a typeout window.
; If called non-interactively, it inserts the list into the buffer given by
; the argument, or into the current buffer if given no argument.
; 
; Setting "fancy-list-c-functions" to 1 will cause the listing to include the
; parameter declarations and the function type.  Setting it to 0 causes only
; the function names to be shown.
; 
; This version of list-c-functions is based on "forward/backward" C functions
; instead of regular expressions.  Let's put the smarts where it counts...
; 
; BTW: forward-c-function should return an error when there is no
; next function. The stuff following with $PrevDot is to get
; around the problem with forward-c-function.
; 
(defun (list-c-functions-in-buffer $num-funcs $file   typeout-prompt
    (setq $file (file-leaf-name (current-file-name)))
    (#insert-or-typeout (interactive) "*CFuncs*"
	(setq @editor-class-name	"C function list")
	(setq @editor-object-name	(concat
	    "list of functions in " $file
	))
	(setq @editor-exit-description "exit")
	(setq @editor-description (concat
	    "Editing list of functions in " $file ".\n"
	    "You can't yet change anything by editing this list.\n"
	))
	(temp-use-buffer @editor-client-buffer	$PrevDot
	    (beginning-of-file)
	    (while  (&  (! (error-occurred (mark-c-function-header)))
			(!= $PrevDot (dot))
		    )
		(check-for-abort)
		(setq $PrevDot (dot))
		(copy-region-to-buffer "*CWork*")
		(exchange-dot-and-mark)
		(forward-c-function)
		(++ $num-funcs)
		(temp-use-buffer "*CWork*"
		    (end-of-file)
		    (newline)
		    (beginning-of-file)
		    ; if fancy, then list func type & args & types of args.
		    ; else, just list the function name and args.
		    (if fancy-list-c-functions
			(progn 
			    (error-occurred (re-replace-string "[ \t\n]+" " "))
			    (error-occurred (re-replace-string "/\*.*\*/"   ""))
			)
			(progn
			    (error-occurred (search-forward "("))
			    (beginning-of-line)
			    (set-mark)
			    (beginning-of-file)
			    (erase-region)
			    (end-of-line)
			    (set-mark)
			    (end-of-file)
			    (erase-region)
			)
		    )
		    (temp-use-buffer "*CFuncs*"
			(end-of-file)
			(yank-buffer "*CWork*")
			(newline)
		    )
		    (erase-buffer)
		) ; end temp-use-buffer *CWork*
	    ) ; end while not error-occurred
	)
	(setq typeout-prompt (concat
	    " Found " $num-funcs " functions defined in: " $file
	))
    )
    $num-funcs
))



;----------------------------------------------------------------------
; filter the current function definition through indent
;----------------------------------------------------------------------

(defun (indent-c-function $eff-dot $eff-size
    (setq $eff-dot (+ (dot)))
    (setq $eff-size (buffer-size))
    (save-excursion
	(mark-c-function-body)
	(filter-region
	    (concat
		emacs-library-directory "indent"
		" -st"
		(if (> right-margin 3) (concat " -l" (- right-margin 3)) "")
		(if fixed-tab-width (concat " -i" (abs fixed-tab-width)) "")
		(if  elec-c-split-declarations " -bc " " -nbc ")
		(if (= elec-c-indent-style 2) " -bl" "")
		(if (= elec-c-indent-style 3) " -bw" "")
	    )
	)
    )
    (goto-character (/ (* (buffer-size) $eff-dot) $eff-size))
    (message "Done!")
))

;----------------------------------------------------------------------
;  magic characters
;----------------------------------------------------------------------

; #elec-c-left-brace calls #elec-c-open-block to fill in a braces-block at the
; current indent level.
; 
(defun (#elec-c-left-brace
    (if (& (eolp) elec-c-magic-brace (dot-in-code))
	(#elec-c-open-block "{}" 0)		  ; Open a new block.
	(insert-character '{')
    )
))

; Moves the brace nearest dot up or down n lines
;
(defun (#elec-c-move-brace
    (save-excursion
	(forward-brace)
	(beginning-of-line)
	(set-mark)
	(next-line)
	(beginning-of-line)
	(delete-region-to-buffer "*c*")
	(indent-line)
	(next-line)
	(yank-buffer "*c*")
    )
))

(defun	    (#elec-c-semicolon $noflag
    (if (& elec-c-magic-semi (looking-at "[\t ]*$"))
	(progn
	    (setq $noflag 1)
	    (delete-white-space)
	    (insert-character ';')
	    (save-excursion
		(beginning-of-line)
		(set-mark)
		(end-of-line)
		(narrow-region)
		(beginning-of-line)
		(if (! (error-occurred (search-forward "(")))
		    (setq $noflag 1))
		(widen-region)
	    )
	    (if (! $noflag)
		(newline-and-indent))
	)
	(insert-character ';')
    )
))
    
(defun	    (#elec-c-comma
    (insert-character ',')
    (if (& elec-c-magic-comma (dot-in-code))
	(insert-character ' ')
    )
))
    
(defun	    (#elec-c-left-paren                        ; insert paren pair
    (if (& elec-c-auto-close-paren (dot-in-code))
	(progn
	    (pass-prefix-argument (insert-string "()"))
	    (backward-character)
	)
	(pass-prefix-argument (insert-character '('))	;)
    )
))
(defun	    (#elec-c-left-bracket                      ; insert bracket pair
    (if (& elec-c-auto-close-paren (dot-in-code))
	(progn
	    (insert-string "[]")
	    (backward-character)
	)
	(insert-character '[')
    )
))

;----------------------------------------------------------------------
; block manipulation
;----------------------------------------------------------------------

(defun	    (backward-brace $level
    (if (error-occurred (search-reverse "}"))
	(error-message "Cannot find end of block!")
    )
    (setq $level 1)
    (while (> $level 0)
	(re-search-reverse "[{}]")
	(if (= (following-char) '{')
	    (-- $level)
	    (++ $level)
	)
    )
    (dot)
))
    
(defun	    (forward-brace $level
    (if (error-occurred (search-forward "{"))
	(error-message "Cannot find beginning of block!"))
    (setq $level 1)
    (while (> $level 0)
	(re-search-forward "[{}]")
	(if (= (preceding-char) '{')
	    (++ $level)
	    (-- $level)
	)
    )
))
    
(defun	    (beginning-of-block  $mymark     ; jump to head of {} block
    (insert-string "}")
    (setq $mymark (dot))
    (if (error-occurred (backward-brace))
	(progn
	    (goto-character $mymark)
	    (delete-previous-character))
	(save-excursion
	    (goto-character $mymark)
	    (delete-previous-character))
    )
))
    
(defun (end-of-block                   ; jump to end of {} block
    (beginning-of-block)
    (forward-brace)
))

; leave dot at first statement within the next block
; 
(defun (#enter-block
    (search-forward "{")
    (if (looking-at "[ \t]*$")
	(progn
	    (next-line)
	    (skip-blanks-forward)
	)
    )
))

; open-block creates a new block delimited by curly braces in the style
; indicated by the elec-c-indent-style variable, with an empty line with
; the proper indentation for the level inside the new block.  It accepts a
; string containing {} as a skeleton.  If the string also contains (), dot
; is left between the parens when the function exits; otherwise it is left
; between the braces.
;
; The second argument is an integer interpreted as follows:
;	0   do not insert whitespace before the leading brace (do-while)
;	1   insert whitespace before leading brace (all other constructs)
;	2   force leading brace on next line (function body)
; 
    
(defun (#elec-c-open-block	$brace-body	$condition
    ; if the string contained (), remember the position between the () in
    ; $condition, else leave $condition zero.
    (save-restriction
	(push-mark)
	(insert-string (arg 1))             ; insert structure skeleton
	(narrow-region)
	(beginning-of-file)                 ; want the first open paren
	(if (! (error-occurred (search-forward "(")))
	    (setq $condition (dot))
	)
    )
    ; we assume that the string always contains {}, so this search will
    ; always find them
    (save-window-excursion
	(end-of-line)
	(search-reverse "}")            ; find the brace body location
	(setq $brace-body (dot))
	(newline-and-indent)
	(if (= elec-c-indent-style 3)	; Whitesmiths style
	    (tab))
;	(previous-line)
;	(search-forward "{")            ; find it
;	(backward-character)
	(goto-character $brace-body)
	(search-reverse "{")            ; find block open brace
	(if (= (arg 2) 1)			; if new-block enabled
	    (if (= elec-c-indent-style 1)	; if kernel style
		(insert-string " ")             ;   just insert space
		(progn                          ; else
		    (newline-and-indent)        ;   start new block
		    (if (= elec-c-indent-style 3)      ; Whitesmiths
			(tab))
		)
	    )
	    (= (arg 2) 2)
	    (newline)
	    ; arg 2 must be zero; if whitesmiths, indent the open brace
	    (= elec-c-indent-style 3)      ; Whitesmiths
		(tab)
	)
    )
    ; dot is now at control clause if any
    (search-forward "}")
    (end-of-line)
    ; Now, make sure that the body region is full visible.
    (if (! (dot-is-visible))
	(next-page))
    (if (eobp)
	(newline))
    (goto-character $brace-body)	    ; move inside braces
    (add-indent)			    ; open and indent a new line
    ; if () were given, then go back to them, otherwise stay inside {}
    (if $condition
	(goto-character $condition))
))

;----------------------------------------------------------------------
; Statement parsing.  These examine existing code to find interesting
; points within it.  They use quick-and-dirty shortcuts based on
; peculiarities of C syntax, and depend on formatting style as follows:
;   - function bodies must have their opening '{' in column 1
;
;----------------------------------------------------------------------

(setq-default &top-level-anchor 0)
(defun (goto-top-level
    (if &top-level-anchor
	(goto-character &top-level-anchor)
	(re-search-reverse "^{")
    )
    (setq &top-level-anchor (dot))
))

(setq-default &statement-lo 0)
(setq-default &statement-hi 0)

; the following are very simple-minded and will be made more powerful
; later...
(defun (find-beginning-of-statement
    (backward-character)
    (if (looking-at "}")
	(progn 
	    (backward-brace)
	)
	(re-search-reverse "if\\|while\\|for\\|do\\|switch")
    )
))

(defun (find-end-of-statement	$brace-open $brace-close
    ; save bounds of the next brace block after dot on this level.
    ; If there isn't one, then $brace-{open,close} will be left zero and
    ; the loop below will stop after the first semicolon.
    (error-occurred
	(save-excursion
	    (mark-brace-block)
	    (setq $brace-open (dot))
	    (setq $brace-close (mark))
	)
    )
    ; find the first semicolon, that is not in a for condition,
    ; and is before the opening brace or after the closing brace.
    (while (& (! (error-occurred (re-search-forward ";")))
	      (dot-in-condition)
	      (> (dot) $brace-open)   ; semi is after opening brace
	      (< (dot) $brace-close)  ; semi is before closing brace
	   )
	(check-for-abort)
    )
    ; dot is now on the character after that semicolon.
    ; if the semicolon appeared before the open brace, take it to be
    ; the statement end.  Otherwise, take the close brace to be the end.
    (if (> (dot) $brace-open)
	(goto-character $brace-close)
    )
))

(defun (dot-in-condition	$dc-lo $dc-hi
    ; if the search fails, $dc-lo and $dc-hi will be zero so
    ; dot-between-markers will return 0
    (error-occurred
	(save-excursion
	    ; we don't need "do" in this list because its condition is
	    ; always preceded by "while" anyway so "while" already takes
	    ; care of it!
	    (re-search-reverse "if\\|while\\|for")
	    (mark-paren-block)
	    ; assume that parenthesized blocks will never contain
	    ; if/while/for/do, so it's safe to assume that the first
	    ; if/while/for/do before dot is the one whose condition would
	    ; enclose it.  Here we leave $dc-hi set to zero if the block is
	    ; not a paren block (i.e., it was '{' instead) so that
	    ; dot-between-markers will return zero.
	    (if (looking-at "(")
		(setq $dc-hi (mark)))
	    (setq $dc-lo (dot))
	)
    )
    (dot-between-markers $dc-lo $dc-hi)
))

; parse-current-statement leaves &statement-lo and &statement-hi set to
; enclose the current statement.
;
(defun (parse-current-statement
    (if (! (dot-between-markers &statement-lo &statement-hi))
	(progn 
	    (find-end-of-statement)
	    (setq &statement-hi (dot))
	    (find-beginning-of-statement)
	    (setq &statement-lo (dot))
	)
    )
))

(defun (forward-statement
;    (forward-brace)
    (find-end-of-statement)
))

(defun (backward-statement
;   (backward-brace)
    (find-beginning-of-statement)
))

; are these really useful?  Hopefully they will be unnecessary.
(defun (forward-expression
))
(defun (backward-expression
))

;----------------------------------------------------------------------
; Parentheses
;----------------------------------------------------------------------

; parenthesize the expression around dot according to operator precedence
; rules
;(defun (parenthesize-expression
;    (message "parenthesize-expression not yet implemented")
;))

; marks first paren block that ends after dot
(defun (mark-paren-block
    (forward-paren)
    (set-mark)
    (backward-paren)
))
; marks first curly-brace block that ends after dot
(defun (mark-brace-block
    (forward-brace)
    (set-mark)
    (backward-brace)
))

;----------------------------------------------------------------------
; miscellaneous functions
;----------------------------------------------------------------------

; add-indent adds a level of indenting to the current line
; 
(defun	    (add-indent
    (#newline-and-indent)
))
    
; subtract-indent removes a level of indenting from the current line
; 
(defun	    (subtract-indent $n
    (setq $n (abs fixed-tab-width))
    (while (> $n 0)
	(-- $n)
	(if (= (preceding-char) "\t")
	    (progn
		(delete-previous-character)
		(insert-string "       ")       ; 7 spaces
	    )
	    (delete-previous-character)
	)
    )
))
    
(defun (#elec-c-indent
    (end-of-line)
    (add-indent)
))
    
(defun (#elec-c-expand-keyword-p
    (& (eolp) elec-c-expand-keywords (dot-in-code))
))

;======================================================================
; Control construct expansion.  These functions are most often called
; as abbrev-hooks, so they return 0 or 1.  They are sometimes called
; by other things.
;======================================================================
    
;#elec-c-main expands to a main (possibly with arguments)
;    
(defun	  (#elec-c-main				; insert main construct
    (if (#elec-c-expand-keyword-p)
	(progn
	    (setq @elec-c-code-context "main arguments")
	    (beginning-of-line)                 ; put main at margin
	    (delete-white-space)
	    (end-of-line)
	    (#elec-c-open-block " (){}" 2)	; force { to bol
	    0
	)
	1
    )
))
    

; #elec-c-argc expands to arc/argv declarations for the main().
; 
(defun	    (#elec-c-argc		; auto declare argc/argv
    (if (save-excursion			; only if in main formal arg list
	   (beginning-of-line)
	   (looking-at "^main[ \t]*(")
	)
	(progn
	    (search-forward ")")
	    (backward-character)
	    (insert-string ", argv")
	    (search-forward "{")
	    (backward-character)
	    (insert-string "int\targc;\nchar\t*argv[];\n")
	    (#enter-block)
	    0
	)
	1
    )
))

(defun	  (#elec-c-if					 ; insert if construct
    (if (#elec-c-expand-keyword-p)
	(progn
	    (setq @elec-c-code-context "if condition")
	    (#elec-c-open-block " (){}" 1)
	    0
	)
	1
    )
))
    
(defun (#elec-c-else			; insert else construct
    (if (#elec-c-expand-keyword-p)
	(progn
	    (setq @elec-c-code-context "else body")
	    (#elec-c-open-block "{}" 1)
	    0
	)
	1
    )
))

(defun (#elec-c-else-if			; insert else construct
    (if (#elec-c-expand-keyword-p)
	(progn
	    (setq @elec-c-code-context "else if body")
	    (#elec-c-open-block "{}" 1)
	    0
	)
	1
    )
))

(defun	    (#elec-c-for 			; insert for construct
    (if (#elec-c-expand-keyword-p)
	(progn
	    (setq @elec-c-code-context "for control")
	    (#elec-c-open-block " (;;){}" 1)
	    0
	)
	1
    )
))

(defun	    (#elec-c-while			 ; insert while construct
    (if (#elec-c-expand-keyword-p)
	(progn
	    (setq @elec-c-code-context "while condition")
	    (#elec-c-open-block " (){}" 1)
	    0
	)
	1
    )
))

(defun	    (#elec-c-do				; insert do construct
    (if (#elec-c-expand-keyword-p)
	(progn
	    (setq @elec-c-code-context "do condition")
	    (#elec-c-open-block " {} while ();" 0)
	    0
	)
	1
    )
))

(defun	    (#elec-c-switch			; insert switch construct
    (if (#elec-c-expand-keyword-p)
	(progn
	    (setq @elec-c-code-context "switch condition")
	    (#elec-c-open-block " (){}" 1)
	    0
	)
	1
    )
))

(defun	    (#elec-c-case		 ; single case statment
    (if (#elec-c-expand-keyword-p)
	(progn
	    (setq @elec-c-code-context "case condition")
	    (insert-string " :break;")          ; expand case statement
	    (search-reverse "b")
	    (add-indent)
	    (search-reverse ":")                ; goto case condition
	    (#elec-c-indent)
	    (search-reverse ":")                ; goto case condition
	    0
	)
	1
    )
))

(defun	    (#elec-c-default		 ; case default
    (if (#elec-c-expand-keyword-p)
	(progn
	    (insert-string ":break;")
	    (search-reverse "b")
	    (add-indent)
	    (previous-line)
	    (#elec-c-indent)
	    (search-forward ";")
	    0
	)
	1
    )
))
    
; #c-keyword inserts its first argument and executes its second argument,
; which should be one of the above abbrev-hook functions.
; 
(defun (#c-keyword
    (insert-string (arg 1))
    (arg 2)
))

;----------------------------------------------------------------------

(defun (#elec-c-keybind
    (local-rebind "#fill-for-context"		"fill-paragraph")
    (local-rebind "set-comment-style"		"set-paragraph-style")

    (local-rebind "#elec-c-backward-sentence"	"backward-sentence")
    (local-rebind "#elec-c-forward-sentence"    "forward-sentence")
    (local-rebind "backward-c-function-body"	"backward-paragraph")
    (local-rebind "forward-c-function"		"forward-paragraph")

    ; function that must be bound to certain keys
    (local-bind-to-key "#elec-c-left-brace"	"{")
    (local-bind-to-key "#elec-c-left-bracket"	"[")
    (local-bind-to-key "#elec-c-left-paren"	"(")
    (local-bind-to-key "#elec-c-comma"		",")
    (local-bind-to-key "#elec-c-semicolon"	";")

    (local-bind-to-key "flash-close-paren"	"}" ")" "]")
    (local-bind-to-key "tab"			"\t")
))
    
; "main line" code executed when elec-c.ml is loaded
;    
(use-abbrev-table "elec-c"
    (define-local-abbrev "#d" "#define")
    (define-local-abbrev "#i" "#include")
    (define-local-abbrev "#en" "#endif")
    (define-hooked-local-abbrev "if"      "if"      "#elec-c-if")
    (define-hooked-local-abbrev "else"    "else"    "#elec-c-else")
    (define-hooked-local-abbrev "elif"    "else if" "#elec-c-else-if")
    (define-hooked-local-abbrev "for"     "for"     "#elec-c-for")
    (define-hooked-local-abbrev "while"   "while"   "#elec-c-while")
    (define-hooked-local-abbrev "do"      "do"      "#elec-c-do")
    (define-hooked-local-abbrev "switch"  "switch"  "#elec-c-switch")
    (define-hooked-local-abbrev "case"    "case"    "#elec-c-case")
    (define-hooked-local-abbrev "default" "default" "#elec-c-default")
    (define-hooked-local-abbrev "main"    "main"    "#elec-c-main")
    (define-hooked-local-abbrev "argc"	  "argc"    "#elec-c-argc")
)
    
(use-syntax-table "elec-c"
;   (modify-syntax-entry "      ")
    (modify-syntax-entry "w    _")  ; make underscore part of a word
    (modify-syntax-entry "w    #")
    ; add all the various types of C parens.
    (modify-syntax-entry "(}   {")
    (modify-syntax-entry "(]   [")
    (modify-syntax-entry "()   (")
    (modify-syntax-entry "){   }")
    (modify-syntax-entry ")[   ]")
    (modify-syntax-entry ")(   )")

    (modify-syntax-entry "     """)  ; else forward/backward paren fails
    (modify-syntax-entry "     '")   ; else forward/backward paren fails
    (modify-syntax-entry "\\    \\") ; prefix char
; The following will be done by set-comment-delimiters
;   (modify-syntax-entry "  { */")   ; begin comment
;   (modify-syntax-entry "   }/*")   ; end comment
)


(novalue)

; elec-c.ml ends here ------------------------------------------------------
