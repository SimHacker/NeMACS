; $Header: trw-occur.ml,v 1.1 86/03/21 17:26:08 ljp Exp $
;-----------------------------------------------------------------------------
; occur.ml	show all occurrences of a pattern in a buffer
;
;SYNOPSIS
;   occurrences			display all lines containing a given RE
;   grab-extra-lines <number>	display <number> lines before and after
; 				each previously-found occurrence.
;   next-occurrence		move dot to the next occurrence.
;   occurrences-use-grep	if 1, occurrences will attempt to grep for
; 				the RE; otherwise, occurrences will use
; 				re-searches.
;   occurrences-grep-program	program used by occurrences if
; 				occurrences-use-grep is true.  The default
; 				is "egrep -n".
;
;DESCRIPTION
;   The occur package allows one  to  find  the occurences of a string in a
;   buffer.  It contains three functions:
;
; occurrences		Prompts for a regular expression, and then lists
; 			(in a new buffer called "Occurrence buffer") all
; 			occurrences of the specified pattern.  The line number
; 			(from the original buffer) of each occurrence will
; 			also be displayed in the Occurrence buffer.
; 
; grab-extra-lines	Prompts for a number, and then displays (in the
; 			Occurrence buffer) that number of lines (from the
; 			original buffer) around each line in the occurrence
; 			buffer.
; 
; next-occurrence	Similar to next-error, it moves the line (in the
; 			Occurrence buffer) that contains the next occurrence
; 			(after the Occurrence buffer's dot) to the top of
; 			its window, then moves dot in the original buffer
; 			to the line containing that occurrence.
; 
; Typically, one would use occurrences to set up the Occurrence buffer,
; edit out any "uninteresting" occurrences, and then use grab-extra-lines
; and/or walk through the occurrences with next-occurrence.
;
; VARIABLES
;
; occurrences-extra-lines
;               is  a  global  variable  that  controls  how   many   extra
;               surrounding  lines  are  printed  in  addition  to the line
;               containing the string found.  If this variable is less than
; 		1 then NO additional lines are printed.  If this variable is
; 		greater than 0 then it will print that many lines before
;		and after the line on which the string was found.  If
;		occurrences-extra-lines were 0, then using "occurrences"
; 		on the string "novalue" on this file would cause the
; 		following line (minus the initial semicolons and indentation)
; 		to be printed in the Occurrence buffer:
; 				167: 	(novalue)
;		If occurrences-extra-lines were 1 (or if one typed
; 		"ESC-x grab-extra-lines 1") after finding the occurrences
; 		of "novalue", then the occurrence buffer would look like
; 		this:
; 				****** line 167 ******
; 					(pop-to-buffer "Occurrence buffer")
; 					(beginning-of-file)
; 					(novalue)
;
; case-fold-search	Since occurrences uses re-search-forward to actually
; 			find occurrences, case-fold-search determines
; 			whether case will be ignored.
;
; KEY BINDINGS
; 
; ESC-^N			locally bound to next-occurrence in the
; 				buffer in which occurrences was called
; 				and in the Occurrence buffer.
; 
;HISTORY
;{1}	11-Dec-86  Laura J. Pearlman (ljp) at trwrb
;	Added the    occurences-use-grep   and   occurrences-grep-program
;	variables.  Also  changed  the  binding  of grab-extra-lines from
;	^X^N to ESC-^N.
; 
;   14-Feb-86	Laura Pearlman at TRW
; 	Completely rewrote "Occurences" (which didn't work at all; it
; 	wasn't giving enough arguments to *something*), and changed the
; 	name to "occurrences".  Wrote grab-extra-lines and next-occurrence.
; 
; [1] Aug 15 1984  McL: Fixed a couple more bugs.  The modeline used to give
; 			the file name as the position and the seperator of
;	 		dashes needed a newline after it.
;   04-Jul-84  Eric S. Raymond at Rabbit Software
;	Fixed the misspelling 'Occurance', made standard documentation header.
;	Changed code to use regular-expression search.
;   09-Apr-81 (06:36:37)  Doug Philips
;	Added the &Occurrences-Extra-Lines variable.
;   02-Feb-81 (06:11:03)  Doug Philips
;	Occurrences implemented, to imitate the $XOccurrences command in
;	Twenex Emacs. Unfortunately, this Emacs doesn't allow one to scribble
;	on the screen, and then have emacs restore the screen, which would be
;	the way to go with this command.
;------------------------------------------------------------------------------

(defun (#grab-region-of-occurrence linenumber extralines
    (setq linenumber (arg 1))
    (setq extralines (arg 2))
    (if (- linenumber extralines)
	(progn 
	       (goto-line (- linenumber extralines))
	       (beginning-of-line)
	)
	(beginning-of-file)
    )
    (push-mark)
    (goto-line (+ linenumber extralines 1))
    (temp-use-buffer "Occurrence buffer")
    (if (> extralines 0)
	(insert-string (concat "****** line " linenumber " ******\n"))
	(insert-string (concat linenumber ": "))
    )
    (use-old-buffer &oldbuffer)
    (append-region-to-buffer "Occurrence buffer")
    (goto-line (++ linenumber))
    (pop-mark)
)
    (next-occurrence number
	(pop-to-buffer "Occurrence buffer")
	(if (& (error-occurred (re-search-forward "^\\([1-9][0-9]*\\):"))
	       (error-occurred (re-search-forward
				   "^****** line \\([1-9][0-9]*\\) ******")))
	    (error-message "No more occurrences.")
	    (progn 
		   (line-to-top-of-window)
		   (region-around-match 1)
		   (setq number (region-to-string))
		   (pop-to-buffer &oldbuffer)
		   (goto-line number)
	    )
	)
    )
    
    (occurrences string extra buffer number-of-occurrences
	(setq string (arg 1 "Find occurrences of pattern: "))
	(if (& (is-bound occurrences-extra-lines)
	       (> occurrences-extra-lines 0))
	    (setq extra occurrences-extra-lines)
	    (setq extra 0)
	)
	(setq buffer (current-buffer-name))
	(local-bind-to-key "next-occurrence" "\e\^n")
	
	(push-mark)
	(temp-use-buffer "Occurrence buffer")
	(erase-buffer)
	(setq needs-checkpointing 0)
	(declare-buffer-specific &oldbuffer)
	(setq &oldbuffer buffer)
	(local-bind-to-key "next-occurrence" "\e\^n")
	(use-old-buffer &oldbuffer)
	(setq number-of-occurrences 0)
	(save-window-excursion 
	    (if occurrences-use-grep
		(progn beginning-line
		       (setq beginning-line (- (current-line-number) 1))
		       (set-mark)
		       (end-of-file)
		       (copy-region-to-buffer "Occurrence buffer")
		       (temp-use-buffer "Occurrence buffer")
		       (beginning-of-file)
		       (set-mark)
		       (end-of-file)
		       (if
			  (error-occurred (fast-filter-region
					      (concat occurrences-grep-program " "
						      string)
			  ))
			  (progn 
				 (setq occurrences-use-grep 0)
				 (erase-buffer)
				 (use-old-buffer &oldbuffer)
			  )
			  (progn number
				 (setq number-of-occurrences
				       (- (current-line-number) 1))
				 (while (! (error-occurred
					       (backward-character)))
					(re-search-reverse
					    "^\\([1-9][0-9]*\\):")
					(region-around-match 1)
					(setq number (region-to-string))
					(+= number beginning-line)
					(delete-to-killbuffer)
					(insert-string number)
					(beginning-of-line)
				 )
			  )
		       )
		       (if (> occurrences-extra-lines 0)
			   (grab-extra-lines occurrences-extra-lines)
		       )
		)
	    )
	    
	    (if (! occurrences-use-grep)
		(progn 
		       (while (! (error-occurred (re-search-forward string)))
			      (#grab-region-of-occurrence (current-line-number) extra buffer)
			      (++ number-of-occurrences)
		       )
		       (exchange-dot-and-mark)
		       (pop-mark)
		)
	    )
	)
	(pop-to-buffer "Occurrence buffer")
	(end-of-file)
	(if (! (bolp)) (newline))
	(beginning-of-file)
	(message (concat "Found " number-of-occurrences
			 " lines containing `" string "' in "
			 buffer)
	)
    )
    (grab-extra-lines howmany where original-buffer
	(setq howmany (arg 1 "Grab how many lines around each match? "))
	(temp-use-buffer "Occurrence buffer")
	(setq original-buffer &oldbuffer)
	(mark-whole-buffer)
	(delete-region-to-buffer "Temporary Occurrence buffer")
	(temp-use-buffer original-buffer)
	(push-mark)
	(temp-use-buffer "Temporary Occurrence buffer")
	(beginning-of-file)
	(setq track-eol-on-^N-^P 0)
	(error-occurred (re-replace-string
			    "^\\([0-9][1-9]*\\):.*"
			    "****** line \\1 ******"))
	(while (! (error-occurred (re-search-forward 
				      "****** line \\([1-9][0-9]*\\) ******")))
	       (region-around-match 1)
	       (setq where (region-to-string))
	       (temp-use-buffer original-buffer)
	       (#grab-region-of-occurrence where howmany)
	       (temp-use-buffer "Temporary Occurrence buffer")
	)
	(delete-buffer "Temporary Occurrence buffer")
	(pop-to-buffer original-buffer)
	(exchange-dot-and-mark)
	(pop-mark)
	(pop-to-buffer "Occurrence buffer")
	(beginning-of-file)
	(novalue)
))

(declare-global occurrences-extra-lines)
(if (! (is-bound occurrences-use-grep))
    (progn 
	   (declare-global occurrences-use-grep)
	   (setq occurrences-use-grep 1)
    )
)
(if (! (is-bound occurrences-grep-program))
    (progn 
	   (declare-global occurrences-grep-program)
	   (setq occurrences-grep-program "egrep -n")
    )
)
