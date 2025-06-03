; capword.ml	adds case-changing commands
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package provides functions to change the case of the words.
; Unlike the "wired" case changing commands (case-word-xxxx), these
; commands will optionally move dot past the words changed.
;
;SYNOPSIS
; 
; case-flip-character 	inverts case of the character following dot
; 
; upper-case-word 	Changes all letters in current word to upper case
;
; lower-case-word   	Changes all letters in the current word to lower case
;
; capitalize-word 	Capitalizes the first letter in the current word.
;			All other characters in the word will be lower case.
;
;KEY BINDINGS
; 
;      Bindings         New Functions           Old Functions
;      --------         --- ---------           --- ---------
; 	ESC-u		upper-case-word		case-word-upper
;
; 	ESC-l		lower-case-word		case-word-lower
;
; 	ESC-c		capitalize-word		case-word-capitalize
;
;       NOTE:  \^^ is recommended for case-flip-character.
;
;DESCRIPTION
;
; The xxxx-word commands operate on the word that contains or follows the
; cursor, and operate on multiple words if given a prefix argument.
; Giving a negative prefix argument changes words before the
; cursor.  If the variable case-commands-move-dot is non-zero, these
; commands leave dot after the range of words changed (or before the words
; if the prefix argument is negative).  If case-commands-move-dot is zero,
; these commands leave dot where it was when they were invoked.
;
; The xxxx-word functions differ from the "wired" case-word-xxxx
; functions in that the latter never move dot.
; 
; These functions differ from the ITS/Tops-20 Emacs case-changing commands
; in that the latter start changing case at the character under dot,
; whereas these always start with the first character in the word.
; A future release will implement the variable case-commands-start-at-dot
; to allow either action to be specified.
;--------------------------------------------------------------------------

(setq-option-default case-commands-move-dot 1)

; case-commands-start-at-dot is intended to specify whether the xxxx-word
; functions should start changing case at dot instead of at the beginning
; of the containing word, but that is not yet implemented.
; 
; (setq-option-default case-commands-start-at-dot 0)

(defun (#capword-internal	$ci-org-dot $ci-moved-dot
    (setq $ci-org-dot (dot))
    (save-excursion
	(provide-prefix-argument prefix-argument
	    (mark-word))
	(setq $ci-moved-dot (mark))
	(if (> (dot) (mark))
	    (exchange-dot-and-mark))
	(if (< prefix-argument 0)
	    (setq prefix-argument (- 0 prefix-argument))
	)
	(prefix-argument-loop
	    (forward-word)
	    (arg 1)
	)
;	(arg 1)
    )
    (goto-character (if case-commands-move-dot
			 $ci-moved-dot
			 $ci-org-dot
		    )
    )
))

(defun (upper-case-word
    (provide-prefix-argument prefix-argument
	(#capword-internal
	    (case-word-upper)
	)
    )
))

(defun (lower-case-word
    (provide-prefix-argument prefix-argument
	(#capword-internal
	    (case-word-lower)
	)
    )
))

(defun (capitalize-word
    (provide-prefix-argument prefix-argument
	(#capword-internal
	    (case-word-capitalize)
	)
    )
))

(defun (case-flip-character $c
    (prefix-argument-loop
	(if (! (eobp))
	   (progn (setq $c (following-char))
		  (delete-next-character)
		  (insert-character
		     (if (& (<= 'a' $c) (<= $c 'z'))
			(- $c 040)
			 (& (<= 'A' $c) (<= $c 'Z'))  
			(+ $c 040)
			$c
		     )
		  )
	   )
	)
    )
    (novalue)
))

(global-rebind "upper-case-word" "case-word-upper"      "\eu")
(global-rebind "lower-case-word" "case-word-lower"      "\el")
(global-rebind "capitalize-word" "case-word-capitalize" "\ec")

(novalue)
