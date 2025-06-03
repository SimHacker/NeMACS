; pascal.ml	    major mode for editing pascal code.
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; pascal-mode is a major mode that provides "power-assist" for Pascal
; programmers.  By default, Emacs will edit all files whose names have a
; ".p" extension in pascal-mode.  You can arrange that other files use
; pascal-mode by using auto-major-mode in your .emacs_pro, or by invoking
; pascal-mode  by hand in each such file.
;
; Pascal mode distinguishes between code and text within comments.  In comment
; context, the mode tries to act as much like text mode as possible, while
; still preserving the comment delimiters and "continuation"s.  Pascal
; considers comments to be in any text delimited by {}'s or (*/*)'s.
;
; Pascal mode expands Pascal language constructs when you type a Pascal
; keyword.  You can disable this expansion by setting the variable
; pascal-expand-keywords to 0.  If show-bubble is nonzero, the templates will
; include bubble placeholders that pop when you type into them.
;
;SYNOPSIS:
; 
;   pascal-mode	    turns on pascal mode in the current buffer.
;
;KEY BINDINGS:
; 
;     pascal-return			    \^j
;     newline				    \^m
;     flash-close-paren			    )
;     indent-region			    \^x>
;     dedent-region			    \^x<
;     #fill-for-context			    \ej
;     goto-next-bubble			    \e\^i
;     delete-optional-marker		    \em
;     delete-optional-part		    \e\^d
;
;FUNCTIONS:
;
; The following are meant to be invoked by the user:
; 
;   pascal-mode			    sets up the current buffer for editing
;				    pascal code.
;   
;   menu-pascal-mode		    Menu of things you can do in pascal mode.
; 
;   edit-pascal-mode-options	    Routine called to edit the variables
;				    that will change flavors. If new
;				    variables are added, they should be
;				    put into there also.
;				    
;   
; The following are bound to keys in pascal-mode:
; 
;   pascal-return		    This is directly bound to ^J. It senses
;  				    whether the buffer is in code or comment
;				    mode and indents differently according
;				    to mode.
;				    
;   pascal-newline-and-indent	    similiar to above, but used mainly from
;				    within the template expansion routines.
;				    
;VARIABLES:
;
;   pascal-indent-delta		    indenting every pascal-indent-delta
;				    columns.
;				    Default = 3
;				    
;   pascal-expand-keywords	    expand keyword templates?
;				    Default = 1
;   
;   show-optional-part		    If nonzero, language construct templates
;				    will include optional parts.
;				    Default = 1
;				    
;   show-optional-marker	    If nonzero, language construct templates
;				    will enclose optional parts with marker
;				    characters (|), which may be removed by
;				    delete-optional-marker.
;				    Default = 1
;
;   pascal-eol-inserts-semi	    return appends ";" is there aint
;				    already one. Default = Off.
;				    
;   pascal-comment-begin	    What character to (primarily) consider
;				    beginning a comment. This will affect
;				    the comment-fill stuff. This and the
;				    next variable should be considered the
;				    "preferred" comment delimiters. Please
;				    make sure that comment delimiters match,
;				    it is set up so that they *can* be 
;				    different, but most compilers will not 
;				    stomach that.
;				    Default = "(*"
;				    
;   pascal-comment-end		    Similiar to above.
;				    Default = "*)"
;   
;   pascal-comment-continue	    The "continuation" character. I.e.
;				    when a comment spans multiple lines,
;				    what to prefix to the line.
;				    Default = "*"
;				    
;INTERNALS
; 
; The routine invoked by #fill-for-context -- #pascal-indent-code is
; a bit of an experimental piece of code.  It is based on a
; "keyword-tripping" indentation scheme that will at some point be
; turned into a more generalized indentation engine.
;
; The following are used internally:
; 
;   pascal-comment-mode		    More or a less sets up a text mode.
;   
;   sense-dot-in-pascal-comment	    A routine written to be
;				    used in place of "sense-dot-in-comment"
;				    since the older sense routine is unable
;				    to deal with multiple comment delimiters.
;				    This is a shortcoming of comments.ml, and
;				    will be fixed.
;				    
;   indent-pascal		    The `runtime' indentation computer.It
;				    bases the indentation of the current
;				    line on the indentation of the previous
;				    line. This is called by pascal-return.
;				    
;   #do-pascal-mode-keybinds	    Sets up the pascal keymap described above.
;   
;   menu-pascal-constructs	    Has hooks into the template insertion
;				    routines. See next paragraph.
; 
;   #pascal-context-sensor	    To replace the normal context sensor,
;				    just utters "pascal-mode" or
;				    "pascal-comment-mode" as appropriate.
;				    
;   #pascal-fill-code		    The above-mentioned experimental routine
;				    that fills code
;				    
;   #pascal-fill-comment	    Sucks off {} (*/*) sets and does a
;				    justify-paragraph. Simple - no?
;   
;
; VARIABLES:
;   The are a few regular-expression variables lying around -- most of
; these are for formmating or region-marking commands.
;
;   Template functions
; 
;	The following routines are the guts of the template insertion stuff.
;	They rely heavily on insert-bubble and insert-option from bubbles.ml.
;	They do the obvious.  pascal-* are what are bound to the hooked
;	abbrevs, the #insert-* do the insertion, and are hung from the menu
;	for pascal mode.
;  
;   pascal-begin-end		
;   #insert-begin-end	 
;   pascal-for-do		
;   #insert-for-do	
;   pascal-while-do	
;   #insert-while-do	
;   pascal-repeat-until	
;   #insert-repeat-until
;   pascal-if-then	
;   #insert-if-then	
;   pascal-case		
;   #insert-case	
;   pascal-procedure	
;   #insert-procedure	
;   pascal-function	
;   #insert-function	
;   pascal-program	
;   #insert-program	
;
; HISTORY:
;   25-Mar-88	Tp Brisco (brisco) at Unipress.
;	I took a square wheel and made it round.
;	This was originally based on the pascal1.ml and pascal2.ml files
;	which were touted as pascal modes. I believe that about one routine
;	made it from those files and everything has been reworked so heavily
;	and added to so much that it no longer even resembles the original
;	code. This code is experimental in and of the fact that it is helping
;	in the generalization of major modes and has given me experience to
;	start writing "major mode generators", as well as giving me a chance
;	to press on the generality of the bubbles-and-options code which
;	will soon be dropped into other major modes. These are refered to
;	as "spicy" major modes.  This is also helped me to sound out some
;	thoughts on a generalized mechanism for formatting code according
;	to an algorithm implemented in the pasindent.ml file. It is a keyword
;	based fashion for code indentation. It was originally thought that
;	the code used here would be too slow for use in mlisp, but it has
;	turned out to be speedy enough to use as is -- though in the future
;	it will be replaced by the new general mechanism.
;
; 
;----------------------------------------------------------------------


(setq-option-default	pascal-comment-begin      "(*")
(setq-option-default	pascal-comment-end        "*)")
(setq-option-default	pascal-comment-continue   "*")
(setq-option-default	pascal-indent-delta       3)
(setq-option-default	pascal-expand-keywords    1)
(setq-option-default	pascal-eol-inserts-semi   0)
(setq-option-default	option-begin-char         "{") ; this makes optional
(setq-option-default	option-end-char           "}") ; parts comments!
(setq-option-default	show-optional-part        1)
(setq-option-default	show-optional-marker      1)
(setq-option-default	bubble-begin-char         "<")
(setq-option-default	bubble-end-char           ">")

(if (= "V2.15" (emacs-version))
    (load "columns.ml") ; For tabs-use-only-spaces
)

(load "bubbles.ml")

(autoload "#pascal-indent-code" "pasindent.ml")

; set this biggie up for justifying.
; 
(setq-default		&pascal-keyword-regexp (concat 
    "\\bbegin\\b\\|\\bvar\\b\\|\\btype\\b\\|"
    "\\bif\\b\\|\\bwhile\\b\\|\\brepeat\\b\\|\\bcase\\b\\|"
    "\\bfor\\b\\|\\bexit\\b\\|\\brecord\\b\\|\\bwith\\b"
))

(setq-option-default	&pascal-begin-comment-re "{\\\|(\\*") ; "{" or "(*"
(setq-option-default	&pascal-end-comment-re   "}\\\|\\*)") ; "}" or "*)"
(setq-option-default	&pascal-continue-comment-re "[ 	]*\\*")


;----------------------------------------------------------------------
; Pascal Mode State
;------------------------------------------------------------------------


; pascal-mode sets up the current buffer for editing pascal code.
; 
(defun (pascal-mode
;    (pass-prefix-argument
        (#enter-major-mode "pascal-mode"
            (progn 
                (setq mode-string	    "Pascal")
		(setq major-code-mode       "pascal-mode")
                (setq major-comment-mode    "pascal-comment-mode")

                (setq @context-sensor       "#pascal-context-sensor")
		(setq @fill-code-action	    "#pascal-fill-code")
                (setq @fill-comment-action  "#pascal-fill-comment")

                (setq abbrev-mode	    1)
                (setq tabs-use-only-spaces  1)
                (setq &use-prefix-string    0)

		(use-syntax-table "pascal")
		(use-abbrev-table "pascal")
		(#setup-bubbles)
		(set-comment-delimiters "(*" "*)" "*")
                (#do-pascal-mode-keybinds)
                (error-occurred (#pascal-mode-hook))
            )
    );)
))

; pascal-comment-mode -- set up *something* to handle comments.
;
(defun (pascal-comment-mode
;    (pass-prefix-argument
        (#enter-major-mode "pascal-comment-mode"
            (progn
                (setq mode-string "Pascal comment")
                (setq &use-prefix-string 1)
                (local-bind-to-key "#newline-and-indent" "\^j")
                (setq abbrev-mode 0)
            )
        )
;    )	
))


; edit-pascal-mode-options -- edit variables for pascal-mode
; 
(defun (edit-pascal-mode-options
    (provide-prefix-argument 1
        (edit-options
            "pascal-eol-inserts-semi"
            "pascal-comment-begin"
            "pascal-comment-end"
            "pascal-comment-continue"
            "pascal-indent-delta"
            "pascal-expand-keywords"
            "option-begin-char"
            "option-end-char"
            "show-optional-part"
            "show-optional-marker"
            "bubble-begin-char"
            "bubble-end-char"
        )
    )
    (setq &pascal-continue-comment-re
        (concat "[ 	]*\\" pascal-comment-continue))
    (#setup-bubbles)	; in case bubble-{begin,end}-char changed
))

;========================================================================
;                             Pascal Mode Menu
;------------------------------------------------------------------------

(defun (menu-pascal-mode
    (menu "Pascal Mode Main Menu"
        "Edit Pascal Mode Variables" (edit-pascal-mode-options)
        "Pascal Constructs"          (menu-pascal-constructs)
    )
))

; #call-safely accounts for an annoying difference between V2.15 and V2.2.
; This ``safely'' calls the #insert routines by turning off any keyword
; expansion that might occur.
;				    
(defun (#call-safely $a $e
    (setq $a abbrev-mode)
    (setq $e pascal-expand-keywords)
    (setq abbrev-mode 0)
    (newline)
    (backward-character)
    (setq pascal-expand-keywords 0)
    (arg 1)
    (setq abbrev-mode $a)
    (setq pascal-expand-keywords $e)
))

(defun (menu-pascal-constructs
    (menu "Pascal Constructs"
        "Begin end"     (#call-safely (#insert-begin-end))
        "For do   "     (#call-safely (#insert-for-do))
        "While do "     (#call-safely (#insert-while-do))
        "Repeat until"  (#call-safely (#insert-repeat-until))
        "If then else"  (#call-safely (#insert-if-then))
        "Procedure"     (#call-safely (#insert-procedure))
        "Function"      (#call-safely (#insert-function))
        "Program"       (#call-safely (#insert-program))
    )
))


;----------------------------------------------------------------------
; Things bound to keys
;----------------------------------------------------------------------

; pascal-return -- if pascal-eol-inserts-semi, then put a ; @ end
; of line and then do indent-pascal
; 
(defun (pascal-return
    (if (sense-dot-in-pascal-comment)
        (#newline-and-indent)
        (progn 
            (skip-blanks-backward)
            (if (&  pascal-eol-inserts-semi
                    (! (looking-at ";")))
                (insert-string ";")     
            )
            (newline)
            (previous-line)
            (pascal-newline-and-indent)
            (delete-next-character)
        )
    )
))

(defun (pascal-newline-and-indent
    (indent-pascal)
))

;----------------------------------------------------------------------
; context sensing
;----------------------------------------------------------------------

; #pascal-context-sensor -- sense a slightly more complicated mode
; than the default sensor can handle.
; 
(defun (#pascal-context-sensor
    (if (sense-dot-in-pascal-comment)
        "pascal-comment-mode"
        "pascal-mode"
    )
))

; sense-dot-in-pascal-comment -- sense whether dot is in a pascal comment
; or not. This was needed instead of the usual "sense-dot-in-comment"
; as pascal has *2* types of comments.
;
(defun (sense-dot-in-pascal-comment $cdot $bdot $edot
    (setq $cdot (dot))
    (save-excursion
        (if (! (error-occurred (re-search-reverse &pascal-begin-comment-re)))
            (progn
                (setq $bdot (dot))
                (if (! (error-occurred (re-search-forward
                                           &pascal-end-comment-re)))
                    (progn
                        (setq $edot (dot))
                        (if (& (<= $bdot $cdot)
                               (>  $edot $cdot)
                            )
                            1
                            0
                        )
                    )
                    1
                )               
            )
            0
        )
    )
))

;----------------------------------------------------------------------
; Comment and code indentation
;----------------------------------------------------------------------

; indent-pascal computes and does the indentation for the next line.  Used in
; conjunction with pascal-return.
; 
(defun (indent-pascal $colno $save
    (setq $save (dot))
    (setq $colno (current-indent))
    (if (looking-at option-begin-char)  ; skip over optional-marker if any
        (forward-character))
    (end-of-line)
    (backward-word)
    (if
        (& (looking-at ".*{") (! (looking-at ".*}")))
        (progn 
            (end-of-line)
            (newline-and-indent)
        )
        
        (looking-at "[ \t]*begin\\b")
        (progn 
            (end-of-line)
            (newline)
            (slide-to-column (+ $colno pascal-indent-delta))
        )
        
        0   ;-- (looking-at "[ \t]*end\\b") dedents when it's too late...
        (progn 
            (end-of-line)
            (newline)
            (slide-to-column (- $colno pascal-indent-delta)))
        (| 
            (looking-at "[ \t]*var\\b\\|[ \t]*type\\b\\|[ \t]*const\\b")
            (looking-at "[ \t]*if\\b\\|[ \t]*while\\b\\|[ \t]*case\\b")
            (looking-at "[ \t]*for\\b\\|[ \t]*loop\\b\\|[ \t]*with\\b")
            (looking-at "[ \t]*of\\b") ; for case statement.
        )
        (progn 
            (end-of-line)
            (newline)
            (slide-to-column (+ $colno pascal-indent-delta)))
        (looking-at "[ \t]*else\\b")
        (progn 
            (save-excursion 
                (previous-line)
                (beginning-of-line)
                (if (looking-at ".*;")
                    (progn 
                        (search-forward ";")
                        (message
                            "Warning: semi-colon before 'else'."))))
            (end-of-line)
            (newline)
            (slide-to-column (+ $colno pascal-indent-delta)))
        (looking-at "[ \t]*repeat\\b")
        (progn 
            (end-of-line)
            (newline)
            (slide-to-column (+ $colno pascal-indent-delta))
            (save-excursion 
                (newline)
                (slide-to-column $colno)
            )
        )
        (looking-at "[ \t]*exit\\b")
        (progn 
            (end-of-line)
            (newline)
            (slide-to-column (+ $colno pascal-indent-delta)))
        (looking-at ".*\\brecord\\b")
        (progn 
            (end-of-line)
            (newline)
            (slide-to-column (+ $colno pascal-indent-delta))
        )
        (progn
            (goto-marker $save)
            (end-of-line)
            (newline-and-indent)
        )
        
    )
))

; #pascal-fill-code is installed as the fill-code action in pascal-mode.
; It is invoked when the user types ESC-J in code context.
; 
(defun (#pascal-fill-code $saveabbrev $saveexpand
    (setq $saveabbrev abbrev-mode)
    (setq $saveexpand pascal-expand-keywords)
    (message "working...")
    (sit-for 0)
    (setq abbrev-mode 0)
    (setq pascal-expand-keywords 0)
    (save-excursion
        (beginning-of-file)
        (#pascal-indent-code)
    )
    (setq abbrev-mode $saveabbrev)
    (setq pascal-expand-keywords $saveexpand)
    (message "Done")
))


; #pascal-fill-comment is installed as the fill-comment action in pascal-mode.
; It is invoked when the user types ESC-J in comment context.  It sucks out
; the pascal-y comment stuff and run fill-paragraph on the region.  Why is it
; easier to spend 5 minutes re-inventing the wheel, but 3 days to understand
; the code in comments.ml?
; 
(defun (#pascal-fill-comment $icol $sis
    (save-excursion 
        (mark-paragraph) ; Mark Paragraph gladly marks the whole comment
        (narrow-region)
        ; Now strip out all of the comment stuff.
        (beginning-of-file)
        (re-search-forward &pascal-begin-comment-re)
        (setq $icol (- (current-column) 1))
        (setq $sis &use-prefix-string)
        (setq &use-prefix-string 0)
        (beginning-of-file)
        (error-occurred (re-replace-string &pascal-begin-comment-re ""))
        (error-occurred (re-replace-string &pascal-end-comment-re ""))
        (error-occurred (re-replace-string &pascal-continue-comment-re ""))
        (error-occurred (re-replace-string "^[ 	]*\n" ""))
        ; Comment stuff gone. Now just fill the paragraph.
        (fill-paragraph)
        (beginning-of-file)
        (slide-to-column (- $icol (length pascal-comment-begin)))
        (insert-string pascal-comment-begin)
        (end-of-file)
        (slide-to-column $icol)
        (insert-string pascal-comment-end)
        (beginning-of-file)
        (next-line)
        (while (! (is-last-line))
            (beginning-of-line)
            (delete-white-space)
            (slide-to-column $icol)
            (insert-string (concat pascal-comment-continue " "))
            (next-line))
        (widen-region)
        
    )
    (setq &use-prefix-string $sis)
))


;========================================================================
;                              Pascal Templates
;------------------------------------------------------------------------

(defun (pascal-begin-end
    (if (& (! (sense-dot-in-pascal-comment))
            pascal-expand-keywords)
        (progn 
            (delete-previous-word)
            (#insert-begin-end)
            0
        )
        (progn
            1
        )
    )
))

(defun (#insert-begin-end $place
    (setq $place (dot))
    (insert-string "begin")
    (pascal-newline-and-indent)
    (insert-bubble "statement")
    (pascal-newline-and-indent)
    (provide-prefix-argument pascal-indent-delta (backward-character))
    (insert-string "end")
    (goto-marker $place)
    (goto-next-bubble)
))



(defun (pascal-for-do
    (if (& (! (sense-dot-in-pascal-comment))
            pascal-expand-keywords)
        (progn 
            (delete-previous-word)
            (#insert-for-do)
            0
        )
        1
    )
))

(defun (#insert-for-do temp-marker $place
    (setq $place (dot))
    (insert-string "for ")
    (insert-bubble "iteration_expression")
    (insert-string " do ")
    (insert-bubble "statement")
    (goto-marker $place)
    (goto-next-bubble)
))


(defun (pascal-while-do
    (if (& (! (sense-dot-in-pascal-comment))
            pascal-expand-keywords)
        (progn 
            (delete-previous-word)
            (#insert-while-do)
            0
        )
        1
    )
))

(defun (#insert-while-do $place
    (setq $place (dot))
    (insert-string "while (")
    (insert-bubble "expression")
    (insert-string ") do ")
    (insert-bubble "statement")
    (goto-marker $place)
    (goto-next-bubble)
))


(defun (pascal-repeat-until
    (if (& (! (sense-dot-in-pascal-comment))
            pascal-expand-keywords)
        (progn 
            (delete-previous-word)
            (#insert-repeat-until)
            0
        )
        1
    )
))

(defun (#insert-repeat-until $place
    (setq $place (dot))
    (insert-string "repeat")
    (pascal-newline-and-indent)
    (insert-bubble "statement_list")
    (newline-and-indent)
    (provide-prefix-argument pascal-indent-delta (backward-character))
    (insert-string "until (")
    (insert-bubble "expression")
    (insert-string ");")
    (goto-marker $place)
    (goto-next-bubble)
))


(defun (pascal-if-then
    (if (& (! (sense-dot-in-pascal-comment))
            pascal-expand-keywords)
        (progn 
            (delete-previous-word)
            (#insert-if-then)
            0
        )
        1
    )
))

(defun (#insert-if-then $place
    (setq $place (dot))
    (insert-string "if (")
    (insert-bubble "expression")
    (insert-string " ) then ")
    (insert-bubble "statement")
    (pascal-newline-and-indent)
    (insert-optional
        "else"
        (insert-string " ")
        (insert-bubble "statement"))
    (goto-marker $place)
    (goto-next-bubble)
))

(defun (pascal-case
    (if (& (! (sense-dot-in-pascal-comment))
            pascal-expand-keywords)
        (progn
            (delete-previous-word)
            (#insert-case)
            0
        )
        1
    )
))

(defun (#insert-case $place
    (setq $place (dot))
    (insert-string "case ")
    (insert-bubble "expression")
    (insert-string " of ")
    (pascal-newline-and-indent)
    (insert-bubble "case_statement_list")
    (pascal-newline-and-indent)
    (provide-prefix-argument pascal-indent-delta (backward-character))
    (insert-string "end;")
    (goto-marker $place)
    (goto-next-bubble)
))

(defun (pascal-procedure
    (if (& (! (sense-dot-in-pascal-comment))
            pascal-expand-keywords)
        (progn 
            (delete-previous-word)
            (#insert-procedure)
            0
        )
        1
    )
))

(defun (#insert-procedure $place
    (setq $place (dot))
    (insert-string "procedure ")
    (insert-bubble "identifier")
    (insert-string " ")
    (insert-optional
        ""
        (insert-string "( ")
        (insert-bubble "parameter_list")
        (insert-string " )")
    )
    (insert-string ";")
    (pascal-newline-and-indent)
    (insert-optional
        "var"
        (pascal-newline-and-indent)
        (insert-bubble "declaration_list")
    )
    (pascal-newline-and-indent)
    (provide-prefix-argument pascal-indent-delta (backward-character))
    (insert-bubble "statement")
    (goto-marker $place)
    (goto-next-bubble)
))


(defun (pascal-function
    (if (& (! (sense-dot-in-pascal-comment))
            pascal-expand-keywords)
        (progn 
            (delete-previous-word)
            (#insert-function)
            0
        )
        1
    )
))

(defun (#insert-function $place
    (setq $place (dot))
    (insert-string "function ")
    (insert-bubble "identifier")
    (insert-string " ")
    (insert-optional
        ""
        (insert-string "( ")
        (insert-bubble "parameter_list")
        (insert-string " )")
    )
    (insert-string " : ")
    (insert-bubble "return_type")
    (insert-string ";")
    (pascal-newline-and-indent)
    (insert-optional
        "var"
        (pascal-newline-and-indent)
        (insert-bubble "declaration_list")
    )
    (pascal-newline-and-indent)
    (provide-prefix-argument pascal-indent-delta (backward-character))
    (insert-bubble "statement")
    (goto-marker $place)
    (goto-next-bubble)
))


(defun (pascal-program
    (if (& (! (sense-dot-in-pascal-comment))
            pascal-expand-keywords)
        (progn 
            (delete-previous-word)
            (#insert-program)
            0
        )
        1
    )
))

(defun (#insert-program $place
    (setq $place (dot))
    (newline)           ; Get around keyword @ eobp bug for now.
    (backward-character); 
    (insert-string "program ")
    (insert-bubble "identifier")
    (insert-string " ")
    (insert-optional
        ""
        (insert-string "( ")
        (insert-bubble "parameter_list")
        (insert-string " )")
    )
    (insert-string ";")
    (pascal-newline-and-indent)
    (insert-optional
        "var"
        (pascal-newline-and-indent)
        (insert-bubble "declaration_list")
    )
    (pascal-newline-and-indent)
    (provide-prefix-argument pascal-indent-delta (backward-character))
    ; Normally, we could just call #insert-begin-end here, but this
    ; is a special case. We know that (usually) a main program
    ; begin/end pair ends the text file. So this end should
    ; end with a ".", not a ";"
    (insert-string "begin")
    (pascal-newline-and-indent)
    (insert-bubble "statement")
    (pascal-newline-and-indent)
    (provide-prefix-argument pascal-indent-delta (backward-character))
    (insert-string "end.")
    (newline)
    (goto-marker $place)
    (goto-next-bubble)
))


; #do-pascal-mode-keybinds -- makes key bindings for pascal mode in current
; buffer's local map.
; 
(defun (#do-pascal-mode-keybinds
    (local-rebind "pascal-return"   "#newline-and-indent"       "\^j")
    (local-rebind "newline"	    "newline"			"\^m")
    (local-rebind "#fill-for-context"	"fill-paragraph"	"\ej")

    (local-bind-to-key "indent-region"          "\^x>")
    (local-bind-to-key "dedent-region"          "\^x<")
))

;----------------------------------------------------------------------
; load-time initialization
;----------------------------------------------------------------------

; use-pascal-syntax-table -- new entries, esp. for {}
; 
(use-syntax-table "pascal"
    (modify-syntax-entry "w    _")  ; Add ``_'' as a word character
    (modify-syntax-entry "(){ *(")  ; Set (* as starting a comment
    (modify-syntax-entry "   })*")  ; Set *) as ending a comment
    (modify-syntax-entry ")(   )")  ; Set ) to match (
    (modify-syntax-entry "(]   [")  ; Set ] to match [
    (modify-syntax-entry ")[   ]")  ; Set [ to match ]
    (modify-syntax-entry "(}{  {")  ; Set { to start a comment
    (modify-syntax-entry "){ } }")  ; Set } to end a comment
)

; use-pascal-abbrevs -- define the hooked abbrevs to kick off
; expansion of constructs. Primitive for now.
; 
(use-abbrev-table "pascal"
    (define-hooked-local-abbrev "begin"     "begin"     "pascal-begin-end")
    (define-hooked-local-abbrev "repeat"    "repeat"    "pascal-repeat-until")
    (define-hooked-local-abbrev "while"     "while"     "pascal-while-do")
    (define-hooked-local-abbrev "for"       "for"       "pascal-for-do")
    (define-hooked-local-abbrev "if"        "if"        "pascal-if-then")
    (define-hooked-local-abbrev "case"      "case"      "pascal-case")
    (define-hooked-local-abbrev "proc"      "procedure" "pascal-procedure")
    (define-hooked-local-abbrev "procedure" "procedure" "pascal-procedure")
    (define-hooked-local-abbrev "func"      "function"  "pascal-function")
    (define-hooked-local-abbrev "function"  "function"  "pascal-function")
    (define-hooked-local-abbrev "program"   "program"   "pascal-program")
    ; I intentionally *dont* define "prog" to run pascal-program. Because
    ; it is a fairly common error to type "prog" instead of "proc" and
    ; it would be annoying to have to keep deleting all that stuff.
)

