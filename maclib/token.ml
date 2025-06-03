; token.ml  searches for C coded functions and C tokens
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;
;	Front end to grep to search for tokens and function calls.
;	This version only knows about C code. To use, just
;	(load "token.ml").
;
; 	find-token		Searches forward for the given token.
;
;	grep-token		greps a set of files for the given token.
;
;	grep-function-call	greps a set of files for calls to and the
;				definition of the given function.
;
;	grep-all-function-defs greps a set of files for function definitions
;				NOTE: This only works if the function
;				definitions have the name in column 1,
;				followed by the formal args in parens on
;				the same line, and no other lines begin in
;				column 1 except comments and preprocessor
;				directives.
;
;DESCRIPTION
;
;	This package is useful for finding instances of strings
;	delimited by non-alphanumeric characters, which are called
;	"tokens".  In C code, which is what this package is intended
;	to work with, a token might be variable name, a macro with no
;	arguments, or a language keyword.
;	Function calls are similar to tokens, except that they are
;	followed, after possible whitespace, by an open parenthesis.
;
;SEE ALSO
;
;	grep.ml
;
;BUGS
;
;	Finds tokens that are inside of comments.
;	Primarily intended to be used with C code.  Though it will
;	work with other things, it may need to be extended for the
;	type of text, e.g. to keep a certain type of symbol from
;	being thought of as a token.
;----------------------------------------------------------------------


(defun (find-token $token
    (setq $token (arg 1 (concat ": find-token [" (get-word-in-buffer) "] ")))
    (if (= $token "") (setq $token (get-word-in-buffer)))
    (provide-prefix-argument prefix-argument
	(re-search-forward (concat "[-+\t (\\*[]" $token "[][\t ;,+)-]"))
    )
))

(defun (find-function-call $token
    (setq $token
	(arg 1 (concat ": find-function-call [" (get-word-in-buffer) "] ")))
    (if (= $token "") (setq $token (get-word-in-buffer)))
    (provide-prefix-argument prefix-argument
	(re-search-forward (concat $token "[\t ]*("))
    )
))

(defun (grep-token $token $tfiles
    (setq $token
	(arg 1 (concat ": grep-token [" (get-word-in-buffer) "] ")))
    (if (= $token "") (setq $token (get-word-in-buffer)))
    (setq $tfiles (get-tty-string ":_files "))
    (grep (concat "\"[-+\n\t (\\*[]" $token "[][\t\n ;,+)-]\"") $tfiles)
))

(defun (grep-function-call $token $ffiles
    (setq $token
	(arg 1 (concat ": grep-function-call [" (get-word-in-buffer) "] ")))
    (if (= $token "") (setq $token (get-word-in-buffer)))
    (setq $ffiles (get-tty-string ":_files "))
    (grep (concat "\"" $token "[\t ]*(\"") $ffiles)
))

(defun (grep-all-function-defs $ffiles
    (setq $ffile (get-tty-string ": grep-all-function-defs (in files) "))
    (grep (concat "'^[^#/ \t][^ \t(]*[ \t]*('") $ffiles)
))


