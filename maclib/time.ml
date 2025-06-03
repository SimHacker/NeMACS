; time.ml	time formatting functions
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This file has the beginnings of a time-formatting package.
; Not enough of it is finished yet to be generally useful...
;
;SYNOPSIS
;
;DESCRIPTION
;
;SEE ALSO
;
;ERRORS
;BUGS
;
;HISTORY
;----------------------------------------------------------------------------

(defun (seconds-to-hhmmss   $s	$ss $mm $hh $days
	   (setq $s (arg 1 ": seconds-to-hhmmss "))
	   (setq $ss (% $s 60))
	   (setq $mm (% (/= $s 60) 60))
	   (setq $hh (% (/= $s 60) 24))
	   (setq $days (/= $s 24))
	   (concat (if $days (concat $days " days ") "")
		   (if $hh (concat $hh ":") (if $days "0:" ""))
		   (if (& $hh (< $mm 10)) "0" "")
		   (if $mm (concat $mm ":") (if $hh   "0:" ""))
		   (if (& $mm (< $ss 10)) "0" "")
		   $ss
	   )

))

; input format is dd hh:mm:ss
; NOTE: All fields must be present -- this doesn't assume missing fields
; are zero.  Someday it will...
(defun (hhmmss-to-seconds  $inp
    (setq $inp (arg 1 ": hhmmss-to-seconds "))
    (use-scratch-buffer
	(insert-string $inp)
	(beginning-of-file)
	(+	(* 24 3600  (#get-integer-in-buffer))	; days
		(* 3600	    (#get-integer-in-buffer))	; hours
		(* 60	    (#get-integer-in-buffer))	; minute
		(#get-integer-in-buffer)		; seconds
	)
    )
))

; #get-integer-in-buffer returns the numeric integer found in the buffer.
; Punctuation before the first numeric character is ignored.
; NOTE: This is confused by numbers with commas in them.
; 
(defun (#get-integer-in-buffer
    (if (looking-at "[:. \t]*\\([0-9]*[0-9]\\)")
	(progn
	    (region-around-match 1)
	    (+ (region-to-string))
	)
	0
    )
))

; accepts two date strings, returns their difference in dd hh:mm:ss

(defun (compute-time-difference	    $t1	$t2
    (seconds-to-hhmmss
	(abs (-	(hhmmss-to-seconds (arg 1 ":_time 1 (dd hh:mm:ss): "))
		(hhmmss-to-seconds (arg 2 ":_time 2: "))))
    )
))

; returns dd hh:mm:ss that is the sum of the times found in the current
; buffer
(defun (sum-times-in-buffer	$i
    (for-each-line-in-buffer
	(end-of-line)
	(+= $i (hhmmss-to-seconds (region-to-string)))
    )
    (seconds-to-hhmmss $i)
))

; time.ml -------------------------------------------------------------------
