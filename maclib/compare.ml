; compare.ml	    compare text in two windows
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package is useful for locating differences in similar files.  The
; function compare-windows scans two windows simultaneously, comparing their
; contents, stopping when it encounters a difference between the two, or when
; it reaches the end of the buffer.
; 
; SYNOPSIS
; 
;   compare-windows		comparison between two windows
;
;
;DESCRIPTION
; 
; To begin the comparison, place the dot at the beginning of one of the two
; pieces of text to be compared, switch to the other window, and place the
; dot at the beginning of the other piece of text.  (If there are more than
; two windows, the two windows to be compared must be adjacent, and the dot
; must be left in the upper one.)  When this function is invoked, it will
; search forward, stopping when either a difference is encountered or the
; end of the buffer is reached.
; Characters in the string contained in compare-white-space are
; invisible for the purposes of comparison.
;
; HISTORY
;  {5}   8-Apr-88  Mike Gallaher (mg) at unipress
;	Renamed to compare.ml, srccom -> compare-windows,
;	&srccom-white-space -> compare-white-space.  Old names are synonyms.
;  {4}	 7-Jan-87  Glenn Skinner (glenn) at ivrel
;	Added &srccom-white-space and associated code for considering
;	all white space to be invisible for the purpose of comparison.
;
;  {3}	 4-Jul-84  Eric S. Raymond at Rabbit Software
;	Cleaned up documentation.
;
;  {2}	14-Dec-82  Agin
;	Completely rewritten for increased efficiency.
;
;  {1}	 1-Jun-82  Jerry Agin at Carnegie-Mellon University
;	Created.

; User configuration: white space characters.

(setq-option-default compare-white-space " \t\n\^l\^m")

(defun (compare-windows
	$m1 $size

	(while
	    (progn
		$eob1 $eob2 $c1 $c2

		(setq $m1 (dot))
		(setq $size 1)
		(while (& (! (eobp)) (#compare-strings $size))
		    (*= $size 2)
		)
		(if (! (eobp))
		    (while (> $size 0)
			(#compare-strings $size)
			(/= $size 2)
		    )
		)

		; The scan can terminate for one of three reasons:
		; 1) We reached eob in one or both buffers.
		; 2) There is a true mismatch.
		; 3) There is a spurious mismatch caused by differing
		;    white space characters in the interior of the
		;    regions examined when $size hit its maximum value.
		; In case 3, the characters following dot in both windows
		; will be identical (after skipping leading white space),
		; and we should respond by restarting the scan.

		; Gather information for discriminating the cases.
		(span-string-forward compare-white-space)
		(setq $eob1 (eobp))
		(setq $c1 (following-char))
		(next-window)
		(span-string-forward compare-white-space)
		(setq $eob2 (eobp))
		(setq $c2 (following-char))
		(previous-window)
		; Evaluate the continuation condition:
		(& (! $eob1) (! $eob2) (= $c1 $c2))
	    )
	    (novalue)
	)
	(if (= (dot) $m1)
	    (error-message "First characters are different!")
	)
))

(defun     (#compare-strings
	$csize $s1 $s2 $cm1 $cm2

	(setq $csize (arg 1))

	(span-string-forward compare-white-space)
	(push-mark)
	(set-mark)
	(setq $cm1 (dot))
	(goto-character (+ $cm1 $csize))
	(setq $s1 (region-to-string))
	(pop-mark)

	(next-window)
	(span-string-forward compare-white-space)
	(push-mark)
	(set-mark)
	(setq $cm2 (dot))
	(goto-character (+ $cm2 $csize))
	(setq $s2 (region-to-string))
	(pop-mark)

	(if (= $s1 $s2)
	    (progn
		  (previous-window)
		  1
	    )
	    (progn
		  (goto-character $cm2)
		  (previous-window)
		  (goto-character $cm1)
		  0
	    )
	)
    )
)

(novalue)
