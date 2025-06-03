; center-line.ml    centers text
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;   This library defines only one function, center-line, which centers
;   the current line between the right and left margins.  Where the number
;   of spaces is unequal the line will be placed one character space closer
;   to the left margin.
;
;SYNOPSIS
;
;   center-line	    centers the current line between left and right margins
;
;HISTORY
;   04-Jul-84  Eric S. Raymond at Rabbit Software
;	Added this documentation header.
;-----------------------------------------------------------------------------

(defun (center-line	$width
	(save-excursion
	    (beginning-of-line)
	    (delete-white-space)
	    (end-of-line)
	    (delete-white-space)
	    (setq $width (current-column))
	    (beginning-of-line)
	    (slide-to-column (/ (- (+ left-margin
			     (if (<= right-margin 200)
				right-margin
				 (<= default-right-margin 200)
				default-right-margin
				80
			     )
			  )
			  $width
		       ) 2
		    )
	    )
	)
    )
)

(defun (centre-line			; synonym for center-line
	(center-line)
       )
)
