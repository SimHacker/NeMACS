; paragraphs.ml   functions to identify and move over paragraphs
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;
;  forward-paragraph	ESC-{	jump to end of the current paragraph
;
;  backward-paragraph	ESC-{	jump to begining of the current paragraph
;
;  mark-paragraph		place dot at start, mark at end of
;				paragraph after or around dot
;
;  set-paragraph-delimiters	sets the paragraph delimiting sequences
;
;  strip-paragraph		removes prefix string from a paragraph
;
;DESCRIPTION
; 
; Paragraphs are identified by a regular expression that matches the
; boundary between paragraphs.  This RE is set by the function
; set-paragraph-delimiters to account for the prefix string that is in
; effect in the buffer.  This is normally taken care of by the major mode
; that is in effect in the buffer, so in most circumstances you don't
; need to set the paragraph delimiters.
;

;----------------------------------------------------------------------
; NOTE: The following describes experimental code that is not used by
; default.  If you do not care to experiment, ignore everything below
; this line.
;----------------------------------------------------------------------
;
; This package has experimental code to identify paragraph boundaries by
; examining each line around dot.  This scheme tries to be more general,
; but it is prohibitively slow, so it is turned off by default.  To enable
; it, set the variable &paragraph-scan-lines nonzero.  Don't try this
; unless you are prepared to closely examine the code to understand exactly
; what it does.
;
; To delineate paragraphs, the lines in the buffer are classified as
; "paragraph-beginning" lines, "paragraph-delimiting" lines, and lines that
; are neither.  You can change Emacs' idea of what constitutes a paragraph
; by defining functions to tell it whether a given line is a
; paragraph-delimiting line (#line-delimits-paragraph-p) or a
; paragraph-beginning line (#line-begins-paragraph-p).  For brevity, we
; refer to these lines hereafter as "beginning" and "delimiting" lines.
;
; By default:
;   delimiting lines are those that either
;	    are blank or contain only a prefix string
;	or  begin with one of the characters in the string ".'@"
;	    (these are assumed to contain formatting commands, e.g.,
;	    nroff directives, that are not to be touched.)
;	or  have an indentation different from left-margin
;
;   beginning lines are those that either
;	    begin with paragraph-begin-re
;	or  whose indentation is paragraph-column, when this is different from
; 	    left-margin
; 	
; A paragraph begins with a beginning line or the first non-delimiting line
; after a delimiting line.  It ends with the line before the next beginning
; line or before the next delimiting line.  delimiting lines are part of no
; paragraph.
; 
;
; beginning-of-paragraph	moves dot to the beginning of the current
; 				paragraph
; 
; end-of-paragraph		moves to the nearest blank line below the
; 				dot or to the end of the buffer.
;
;SEE ALSO
;
;   Globalpro.ml
;   sentences.ml    functions to move over sentences
;   indent.ml	    prefix string and indent hooks
;   justify.ml	    fill-paragraph, paragraph style options
;
;----------------------------------------------------------------------------

(declare-buffer-specific &paragraph-scan-lines)
(declare-buffer-specific &paragraph-delimiters paragraph-column)

; executes its arguments with the buffer bounds narrowed to the current
; paragraph.
;
(defun (do-inside-paragraph
    (save-restriction
	(save-excursion
	    (mark-paragraph)
	    (narrow-region)
	)
	(progn-args 1)
    )
))

;----------------------------------------------------------------------
; set paragraph delimiters to given string.  If no string given, uses the
; default value of &paragraph-delimiters (which usually causes paragraphs to
; be delimited by blank lines).  Calls set-prefix-string with current values
; of prefix-string and prefix-string-re to set up the prefix string.  If
; prefix string is then non-null, it will be reflected in the paragraph
; delimiter.  Remembers the string given in &paragraph-delimiters-seed
; (without the prefix-string tacked on) so the user doesn't have to know
; about the prefix string stuff.
;

(declare-buffer-specific &paragraph-delimiters-seed)

(defun (set-paragraph-delimiters    $spd-default
    (set-prefix-string)	    ; make sure prefix-string-re agrees with
			    ; prefix-string
    (setq $spd-default (get-default "&paragraph-delimiters-seed"))
    (if (! (length &paragraph-delimiters-seed))
	(setq &paragraph-delimiters-seed $spd-default))

    (if (| (error-occurred
		(setq &paragraph-delimiters-seed (arg 1 (concat
				      ": set-paragraph-delimiters ("
				      &paragraph-delimiters-seed ") "))))
	   (! (length &paragraph-delimiters-seed))
	)
	; no or null arg, or error reading arg.  Use default value.
	(setq &paragraph-delimiters-seed $spd-default)
    )
    ; tack an re that matches line with only prefix string onto it
    (setq &paragraph-delimiters
	(concat &paragraph-delimiters-seed
		(if (& (length &paragraph-delimiters-seed)
		       (length prefix-string-re))
		    "\\|"   "")
		prefix-string-re
		(if (length prefix-string-re) "$" "")
	)
    )
))

;----------------------------------------------------------------------
; primitives for delimiting paragraphs
;----------------------------------------------------------------------
; return nonzero if current line begins a paragraph
; 
(defun (#line-begins-paragraph-p    $curindent
    (beginning-of-line)
    (setq $curindent (#current-indent))
    (| (bobp)
       (& (!= $curindent left-margin)
	  (! (& paragraph-column (= $curindent paragraph-column)))
       )
    )
))

; return true if current line is part of no paragraph
;
(defun (#line-delimits-paragraph-p
    (beginning-of-line)
    (looking-at (concat prefix-string-re "$\\|^$\\|^[.'@]"))
))

;----------------------------------------------------------------------
; paragraph motion primitives
;----------------------------------------------------------------------
; Move to the end of the current paragraph.
; We assume that the line that begins the next paragraph is the line
; immediately after that which ends this one.
;
(defun (forward-paragraph
    (prefix-argument-loop
	(beginning-of-line)
	(if &paragraph-scan-lines
	    ; scan each line looking for those that begin paragraph.
	    (progn  left-margin
		  (setq left-margin (#current-indent))
		  (next-line)
		  (while (! (| (eobp)
			       (#line-delimits-paragraph-p)
			       (#line-begins-paragraph-p)))
			(next-line)
		  )
		  (beginning-of-line)
	    )
	    ; else look for re
	    (if (error-occurred (re-search-forward &paragraph-delimiters))
		(end-of-file)
		(re-search-reverse "")
	    )
	)
    )
))


; go to beginning of the line that starts this paragraph
;
(defun (backward-paragraph
    (if &paragraph-scan-lines
	; scan each line looking for those that begin and end
	; paragraphs
	(progn  left-margin
	    (setq left-margin (#current-indent))
	    (while (! (| (#line-begins-paragraph-p)
			 (#line-delimits-paragraph-p)))
		(setq left-margin (#current-indent))
		(previous-line)
	    )
	    (next-line)
	)
	; do not scan.  look for re instead.
	(progn
	   (if (error-occurred (re-search-reverse &paragraph-delimiters))
	       (beginning-of-file)
	       (re-search-forward "")
	   )
	   (if (looking-at "\n") (next-line))
	)
    )
    (beginning-of-line)
))

(synonym-function "backward-paragraph" "beginning-of-paragraph")
(synonym-function "forward-paragraph" "end-of-paragraph")

;----------------------------------------------------------------------
(defun (mark-paragraph
    (set-mark)
    (forward-paragraph)
    (exchange-dot-and-mark)
    (backward-paragraph)
))

(defun (strip-paragraph
    (save-excursion
	(mark-paragraph)
	(strip-prefix-from-region)
    )
))

; paragraphs.ml -------------------------------------------------------------
