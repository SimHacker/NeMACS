; cdecl.ml	front-end for C language declaration -> English translator
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This package offers explanations of C language declarations, converting a
; given declaration into an English-like description.  It can also
; construct a C language declaration from a similar English-like
; description.  It is very simpleminded -- it doesn't know about typedefs,
; initializations, and may be easily confused.  It can be very helpful to
; untangle (or weave) complex declarations once in a while, however.
; 
; This uses the public-domain cdecl program found in the mod.sources
; archives.  The sources for this program are in src/D.helpers/D.cdecl.
; Below are excerpts from the man page, which may be found in its entirety
; in man or src/D.helpers/D.cdecl.
; 
; FUNCTIONS 
; 
; explain-c-declaration		asks for a c declaration, displays verbose
;				transliteration of it.
; 
; explain-c-declaration-at-dot	displays verbose transliteration of the C
;				declaration around dot.
; 
; construct-c-declaration   	Allows you to enter the English-like
; 				description of a C declaration, and tries
; 				to generate a C language declaration from
; 				it.  If given a prefix argument, generates
; 				a C cast instead of a declaration.  For the
; 				specification of the English-like language
; 				used to specify declarations, see below.
;
; construct-c-cast		Allows you to enter the English-like
; 				description of a C cast, and tries to generate
; 				a C language cast from it.  For the
; 				specification of the English-like language used
; 				to specify declarations, see below.
;
; INTERNAL FUNCTIONS
; 
; get-c-declaration-at-dot	Returns as a string the C declaration
;				surrounding dot.  This is not very bright
; 				at the moment. {2} It is still not 
;				horribly bright, but it starts dealings
;				with structs and unions.
;
; 
; DECLARATION LANGUAGE
;      There are four statements in the  language.   The  "declare"
;      statement  composes  a  C  type-declaration  from  a verbose
;      description.  The "cast" statement composes a C type-cast as
;      might  appear  in  an  expression.   The "explain" statement
;      decodes a C type-declaration, producing a  verbose  descrip-
;      tion.  The "help" statement describes the others.
; 
;      The following grammar describes the language.  In the  gram-
;      mar,  words in "<>" are non-terminals, bare lower-case words
;      are terminals that stand for  themselves.   Bare  upper-case
;      words  are  other  lexical  tokens:  NOTHING means the empty
;      string; NAME means a C identifier; NUMBER means a string  of
;      decimal digits; and NL means the new-line character.
; 
;      <program>    ::= NOTHING
;                     | <program> <stat> NL
;      <stat>       ::= NOTHING
;                     | declare NAME as <decl>
;                     | cast NAME into <decl>
;                     | explain <cdecl>
;                     | help
;      <decl>       ::= array of <decl>
;                     | array NUMBER of <decl>
;                     | function returning <decl>
;                     | function ( NAME ) returning <decl>
;                     | pointer to <decl>
;                     | <type>
;      <cdecl>      ::= <cdecl1>
;                     | * <cdecl>
;      <cdecl1>     ::= <cdecl1> ( )
;                     | <cdecl1> [ ]
;                     | <cdecl1> [ NUMBER ]
;                     | ( <cdecl> )
;                     | NAME
;      <type>       ::= <typename> | <modlist>
;                     | <modlist> <typename>
;                     | struct NAME | union NAME | enum NAME
;      <typename>   ::= int | char | double | float
;      <modlist>    ::= <modifier> | <modlist> <modifier>
;      <modifier>   ::= short | long | unsigned
; 
; EXAMPLES
; 
;      To declare an array of pointers to functions like malloc(3),
;      do 
; 	    declare  fptab as array of pointer to function returning
; 	    pointer  to  char
;      
;      The  result  of  this  command  is
; 
; 	    char *(*fptab[])()
; 
;      When  you  see  this  declaration  in someone else's code, you can
;      make sense out of it by  doing 
; 
; 	    explain char *(*fptab[])()
; 
;      The proper declaration for signal(2) can not be described in cdecl's
;      language (it can't be described in C either).  An adequate declaration
;      for most purposes is given by
; 
; 	    declare signal as  function  returning  pointer to function 
; 	    returning int
; 
;      The function declaration that results has two sets of empty
;      parentheses.  The author of such a function might wonder where the
;      parameters go.  The following provides the solution:
; 
; 	    declare signal as function (args) returning pointer to function
; 	    returning int
; 
;      which yields:
; 
; 	    int (*signal(args))()
; 
;----------------------------------------------------------------------
;
; HISTORY
;
; {2}	17-Feb-87 Tp Brisco (brisco@unipress)
;	    Beefed out the get-c-declaration-at-dot to be somewhat
;	    more hardy. It will deal with struct and unions (by
;	    tearing them apart) and with multiple variables on
;	    a line of declaration. (i.e. "int i,j;"). It may seem
;	    a little strange, but I tried to adhere to C syntax as
;	    to whether the contents of structs/unions are analyzed,
;	    or whether the struct itself is analyzed.  An "explain"
;	    on the keywords "struct" or "union" will tell about the
;	    contents of the struct/union. On an instance of a struct
;	    / union, it will tell you about that particular instance
;	    in terms of the struct / union.  This will never be able
;	    to tell you about the contents of a "enum" structure,
;	    because there is really nothing to tell, and "cdecl" will
;	    not accept them.
; {1}	The Epoch The Phantom.
;	    Created.
; 

(defun (explain-c-declaration	$ecd-decl
    (setq $ecd-decl (arg 1 ": explain-c-declaration "))
    (use-typeout-window "*cdecl*"
	(erase-buffer)
	(set-mark)
	(insert-string "explain ")
	(insert-string $ecd-decl)
	(newline)
	(exchange-dot-and-mark)
	(error-occurred (replace-string ";" ""))
	(filter-region (concat emacs-library-directory 
			   (if c++mode "c++decl" "cdecl")
	))
	(beginning-of-file)
	(if (is-bound $flag) ; {2} possibly inherited from (same)-at-dot
	    (if (= 1 $flag)
		(progn
		    (end-of-file)
		    (newline)
		    (beginning-of-file)
		    (error-occurred
			(re-replace-string " int"
			    (concat " " $name)))
		    (beginning-of-file))))
    )
))
(defun (explain-c-declaration-at-dot $name $flag
    (if prefix-argument-provided
	(construct-c-declaration)
	(explain-c-declaration (get-c-declaration-at-dot))
    )
))

;
; {2}
; get-c-declaration-at-dot -- a more studly attempt at reading
; and parsing c declarations to form them into sugar-coated balls
; for cdecl. (see $src/D.helpers/D.cdecl).
; This is a little cheap. It probes around to see if the current
; line looks like a "aggregate" construct, if so, it tears it
; apart into little things and feeds it to cdecl.
; E.g. "typedef struct foo { int i,j; char x; } bar;" gets turned
; into "int i\nint j\nchar x\n" and stuffed into cdecl which
; can then handle it. THIS DOES NOT HANDLE ENUM's -- I cannot
; figure out anyway to get cdecl to accept a enum construct
; (tho it claims it will - it also claims it will accept typedef
; and structs). Although this is a really big routine, it is
; still cheezy. Note that this works, it does not try to check
; for "tricky" things, like multiple definitions on a line
; (e.g. "int i;char j;") - it is not an adversary.
; 
(defun (get-c-declaration-at-dot $str $sueflag $tmp $sueplace
    (setq $sueflag 0)	    ; set Struct Union Enum flag off.
    (setq $sueplace 0)	    ; 1 for describing struct, 2 for contents
    (save-excursion
	(beginning-of-line)
	(set-mark)
	(end-of-line)
	(narrow-region)
	; If there is a curly brace on the line, assume that we
	; are looking at a struct/typedef or union definition,
	; try to include it all.
	(if (! (error-occurred (search-reverse "}")))
	    (progn
		(setq $sueflag 1) ; Struct Union Enum
		(setq $sueplace 1)
		(end-of-line)
		(set-mark)
		(widen-region)
		(search-reverse "{")
		(beginning-of-line)
		(narrow-region)
	    )
	)
	;	(end-of-line)
	(if (& (! $sueflag)
		(! (error-occurred (search-reverse "{"))))
	    (progn
		(setq $sueflag 1)
		(setq $sueplace 2)
		(beginning-of-line)
		(set-mark)
		(widen-region)
		(search-forward "}")
		(narrow-region)
	    )
	)
	(setq $str (region-to-string))
	(widen-region)
    )
    ; do the serious munching here ....
    ; Here we strip out the curly braces and words like "struct"
    ; and then we massage it to look nice for cdecl.
    (temp-use-buffer "*cdecl-work*"
	(erase-buffer)
	(insert-string $str)
	(newline)
	(beginning-of-file)
	(if (= $sueplace 1)
	    (progn $typedef
		(if (error-occurred (search-forward "typedef"))
		    (progn 
			(search-forward "{")
			(backward-character)
			(set-mark)
			(search-forward "}")
			(erase-region)
			(beginning-of-file)
			(delete-white-space)	; now "struct foo bar ;"
			(beginning-of-file)
			(error-occurred (replace-string "\;" ""))
			(end-of-line)
			(re-search-reverse "[structunion]* [a-zA-Z_]* ")
			(set-mark)
			(beginning-of-line)
			(setq $name (region-to-string))
			(setq $flag 1)
			(erase-region)
			(insert-string "int ")
			(setq $sueflag 0)
		    )
		)
	    )
	)
	(if $sueflag	; if it's a S.U.E definition
	    (progn	; try and kill the "struct" or whatever 
		(if (! (error-occurred (search-forward "struct")))
		    (progn
			(backward-word)
			(kill-to-end-of-line)
			(beginning-of-file)
		    )
		)   ; and try and kill of the curly braces
		(if (! (error-occurred (search-forward "union")))
		    (progn
			(backward-word)
			(delete-next-word)
			(beginning-of-file)
		    )
		)
		(if (! (error-occurred (search-forward "typedef")))
		    (progn
			(backward-word)
			(delete-next-word)
			(beginning-of-file)
		    )
		)
		(if (! (error-occurred (search-forward "{")))
		    (delete-previous-character))
		(delete-white-space)
		(beginning-of-file)
		(search-forward "}")
		(backward-character)
		(kill-to-end-of-line)
		(delete-white-space)
		(beginning-of-file)
	))
	; blow away the blank lines, this is important for the
	; re-contructing of the variables/types around commas
	(while (& (! (error-occurred (re-search-forward "^$")))
		   (! (eobp)))
	    (delete-next-character))
	; up to the top to start over.
	; trim out comments, semi-colons, and deal with commas.
	(beginning-of-file)
	(while (! (eobp))
	    (beginning-of-line)
	    (set-mark)
	    (end-of-line)
	    (narrow-bounds-region
		(error-occurred (re-search-reverse comment-begin-re))
		(beginning-of-line)
		(if (! (error-occurred (search-forward ";")))
		    (progn
			(delete-previous-character)
			(kill-to-end-of-line)))
		(beginning-of-line)
		; Here, split the line at the comma.
		; check the first word on the previous line,
		; if it is "explain" then get the second word.
		; This should be the type.
		; Insert it appropriately.
		(while (! (error-occurred (search-forward ",")))
		    (progn
			(backward-character)
			(newline)
			(delete-next-character)
			(previous-line)
			(beginning-of-line)
			(setq $tmp (get-word-in-buffer))
			(if (= $tmp "explain")
			    (progn
				(forward-word)
				(forward-word)
				(backward-character)
				(setq $tmp (get-word-in-buffer))
			    )
			)
			(next-line)
			(beginning-of-line)
			(insert-string
			    (concat "explain " $tmp " "))
		    )
		)
	    )
	    ; Insert the word "explain" onto every line that is
	    ; not the first. This is because other routines
	    ; pre-pend "explain " onto the string to get
	    ; cdecl to "explain" it.
	    (next-line)
	    (beginning-of-line)
	    (insert-string "explain ")
	)
	; If we've been doing S.U.E constructs, there is
	; garbage on the last line.
	; If we haven't then there is an extraneous "explain"
	; at the bottom.
	(if $sueflag
	    (progn
		(end-of-file)
		(beginning-of-line)
		(kill-to-end-of-line)
	    )
	    (progn
		(beginning-of-file)
		(error-occurred (re-replace-string "^explain $" ""))
	    )
	)
	(widen-region)
	(beginning-of-file)
	(mark-whole-buffer)
	(setq $str (region-to-string))
    )
    $str
))
	    

; return, as a string, the C declaration at dot
(defun (old-get-c-declaration-at-dot $str
    (save-excursion
	(mark-line)
	(narrow-bounds-region
	    (exchange-dot-and-mark)
	    (error-occurred (re-search-reverse comment-begin-re))
	    (error-occurred (search-reverse ";"))
	    (region-to-string)
	)
    )
))

;----------------------------------------------------------------------
; constructing casts and declarations from verbose descriptions
;----------------------------------------------------------------------

(defun (construct-c-cast
    (provide-prefix-argument 1 (construct-c-declaration))
))

(defun (construct-c-declaration		$ccd-cmd
    (setq $ccd-cmd (if prefix-argument-provided "cast  into " "declare  as "))
    (#start-editor-window "*cdecl*"
	(setq @editor-save-action	    "#ccd-update")
	(setq @editor-save-description	"translate")
	(setq @editor-exit-description	"translate & exit")
	(setq @editor-class-name	"C declaration")
	(setq @editor-object-name	"C declaration")
	(setq @editor-description (concat 
"Editing English description of C declaration\n"
"When you exit this recursive edit, the English description\n"
"you leave in the buffer will be translated into a C declaration,\n"
"which will be inserted in the buffer " @editor-client-buffer " where\n"
"dot was when you started.\n"
	))
	(erase-buffer)
	(insert-string $ccd-cmd)
	(backward-word)
	(backward-character)
    )
))

; #ccd-update filters the cdecl description in the current buffer through 
; cdecl to produce a C declaration.  If it succeeds, it offers to insert the
; declaration into the client buffer at dot.
; 
(defun (#ccd-update	$ccd-decl
    (copy-current-buffer "*scratch*")
    (temp-use-buffer "*scratch*"
	(end-of-file)		    ; make sure it ends with '\n'
	(if (!= (preceding-char) '\n')
	    (insert-character '\n')
	)
	(filter-region (concat emacs-library-directory "cdecl"))
	(end-of-file)		    ; make sure it doesn't end with '\n'
	(if (= (preceding-char) '\n')
	    (delete-previous-character)
	)
	(insert-character ';')
	(mark-whole-buffer)
	(setq $ccd-decl (region-to-string))
    )
    (if (= "syntax error;" $ccd-decl)
	(error-message "Error in syntax: \"" (buffer-to-string) "\"")
	(if (length $ccd-decl)
	    (pop-to-buffer @editor-client-buffer
		(if (confirm (concat ":_insert '" $ccd-decl "'? "))
		    (insert-string $ccd-decl "\n")
		)
	    )
	)
    )
))

