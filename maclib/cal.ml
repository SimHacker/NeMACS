; cal.ml	    calendar functions
;
;	    Copyright (c) 1988 UniPress Software, Inc.
;	    

(defun (cal-mode
    (set-point-select-hook "go-date-node")
))

(defun (go-date-node
    (info-go-node (get-date-from-calendar))
))

; get-date-from-calendar returns a string representing the date indicated by
; the position of dot in the calendar as produced by the Unix cal(1) program.
; This tries to get the date nearest dot.  Clicking on a month name returns
; that month without a day.  Ifon a year returns the year.
;
; if dot is on		    returns
;		day number	12-Dec-88
;		month name	Dec 1988
;		year		1988
;
; Only the first three characters of the month names are significant, and case
; is ignored.

; None of these will match each other's targets, except that
; &year-re will match days.  We just check days first, that's all.
;
(setq-default &day-re	"[ \t]*\\([1-3]*[0-9]\\)[^0-9]")
(setq-default &year-re	"[ \t]*\\([0-9][0-9]+\\)")
(setq-default &month-re "[ \t]*\\([A-Za-z][A-Za-z][A-Za-z]\\)")
(setq-default &longyear-re  "[ \t]*\\([0-9][0-9][0-9][0-9]\\)")

(defun (match-to-string
    (save-excursion
	(region-around-match (arg 1 ": match-to-string (index) "))
	(region-to-string)
    )
))
(defun (get-date-from-calendar
    $ldot   $col
    $day $month $year $shortyear

    (save-excursion
	(setq $col (current-column))
	(break-string-reverse " \t")
	(if (looking-at &day-re)
		(setq $day (match-to-string 1))
	    (looking-at &year-re)
		(setq $year (match-to-string 1))
	    (looking-at &month-re)
		(setq $month (match-to-string 1))
	)

	(if (= $month 0)
	    (progn
		;find the month
		(while  (&  (!= $ldot (dot))
			    (save-excursion (beginning-of-line)
				(&  (! (looking-at &month-re))
				    (! (looking-at &longyear-re))

				)
			    )
			)
			(setq $ldot (dot))
			(previous-line)
		)
		; If we found a month name, use that.  Otherwise,
		; we ran up against the top; just leave month zero.
		(if (save-excursion (beginning-of-line)
			(looking-at &month-re)
		    )
		    (progn		$rcol $lcol
			(move-to-column $col)
			(re-search-forward "\\w\\|$")
			(setq $rcol (- (current-column) $col))
			(beginning-of-word)
			(set-mark)
			(skip-blanks-backward)
			(if (! (bolp))
			    (backward-character)
			)
			(setq $lcol (- $col (current-column)))
			(if (< $rcol $lcol)
			    (exchange-dot-and-mark)
			)
			(if (bolp)	(next-word)
			    (eolp)	(previous-word)
			)
			(if (looking-at &month-re)
			    (setq $month (match-to-string 1))
			)
		    )
		)
	    )
	)
	(if (= $year 0)
	    (progn  ; now after month; see if year name follows it
		(next-word)
		(if (looking-at &year-re)
		    (setq $year (match-to-string 1))
		    (setq $year 1988)
		)
	    )
	)
	(if (!= $month 0)
;	    (setq $month (substr $month 1 3))
	)
	(if (!= $year 0)
	    (setq $shortyear (substr $year -2 2))
	)

	(if (& (= $day 0) (= $month 0))
		$year
	    (= $day 0)
		(concat $month "-" $shortyear)
		(concat $day "-" $month "-" $shortyear)
	)
    )
    ; the year might be after the month name, or it may be
))
