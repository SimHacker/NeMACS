; engine.ml	engine process management
;
; This library is UNSUPPORTED - it is not guaranteed to work.
; 
;		Copyright (c) 1987 Glenn Skinner
;		Copyright (c) 1989 UniPress Software, Inc.
;
;	stripdelta.ml: version 1.4 of 11/15/87
;	Emacs MLisp
;	@(#)stripdelta.ml	1.4	11/15/87
;

(autoload "for-each-selected-buffer"	"buffer.ml")

(defun
	;
	; Given a sid and a buffer containing an SCCS file, obliterate
	; the corresponding delta from the representation of the file
	; in the buffer.  The sid must be the most recently applied one.
	; The checksum field of the resulting buffer will be incorrect
	; and will ultimately have to be patched up with "sccs admin -z".
	;
	; XXX:	Doesn't handle removed deltas.
	;
	(zapsid
		$sid $buf $prompt

		(setq $prompt ": zapsid (sid) ")
		(setq $sid (arg 1 $prompt))
		(setq $prompt (concat $prompt $sid " (from buffer) "))
		(setq $buf (arg 2 $prompt))

		(temp-use-buffer $buf
			$pat $patbeg $patend $patctl $serial $ID

			; Find the identification line for the sid in question.
			(beginning-of-file)

			; The identification line has a very rigid format.  Define
			; a search pattern that we can use to extract useful information
			; from it.
			(setq $pat
				(concat
					"^" (quote "\^Ad D ") (quote $sid) " "
					"[0-9][0-9]/[0-9][0-9]/[0-9][0-9] "
					"[0-9][0-9]:[0-9][0-9]:[0-9][0-9] "
					"[^ ]* "
					"\\([0-9]*\\) "
				)
			)
			(if	(error-occurred (re-search-forward $pat))
				(error-message "nonexistent sid """ $sid """")
			)
			; Extract the serial number from the match.
			(region-around-match 1)
			(setq $serial (region-to-string))
			; Set the mark in anticipation of returning here to remove
			; the delta table entry.
			(set-mark)

			; Look for a more recent delta.  If one exists, it will
			; occur before the one we just found.
			(beginning-of-line)
			(setq $pat (concat "^" (quote "\^Ad D ")))
			(if	(! (error-occurred (re-search-reverse $pat)))
				(error-message """" $sid """ is not most recent delta")
			)

			; Strip out the delta table entry.
			(exchange-dot-and-mark)
			; The entry starts with a line starting with "\^As ".
			(setq $pat (concat "^" (quote "\^As ")))
			(if	(error-occurred (re-search-reverse $pat))
				(error-message "malformed delta table entry")
			)
			(beginning-of-line)
			(set-mark)
			; It ends with a line contsisting of "\^Ae".
			(setq $pat (concat "^" (quote "\^Ae") "$"))
			(if	(error-occurred (re-search-forward $pat))
				(error-message "malformed delta table entry")
			)
			(beginning-of-line)
			(next-line)
			(delete-to-killbuffer)

			; March through the remainder of the buffer stripping out
			; regions controlled by this delta.  There are two variations.
			; The first is an insertion region, which is delineated by
			; control lines of the form
			;	\^AI <serial>
			;		...
			;	\^AE <serial>
			; Such a region must be stripped in its entirety, except for
			; any other stray control lines that may have crept into the
			; interior.  (The delta command is sloppy about maintaining
			; proper nesting.)  The second is a deletion region, which
			; is bracketed by control lines of the form
			;	\^AI <serial>
			;		...
			;	\^AE <serial>
			; Here, we must be careful to strip only the outer bracketing
			; control lines, thereby exposing the contents that this delta
			; elided.
			(setq $patbeg
				(concat "^" (quote "\^A") "\\([ID]\\) " (quote $serial) "$")
			)
			(setq $patend
				(concat "^" (quote "\^AE ") (quote $serial) "$")
			)
			(setq $patctl
				(concat "^" (quote "\^A") "[IDE] ")
			)
			(beginning-of-file)
			(while
				(! (error-occurred (re-search-forward $patbeg)))
				; Get the region type.
				(region-around-match 1)
				(setq $ID (region-to-string))
				; Find the region's far boundary.
				(beginning-of-line)
				(set-mark)
				(if	(error-occurred (re-search-forward $patend))
					(error-message "non-terminated region for serial " $serial)
				)
				(beginning-of-line)
				(next-line)
				; Strip out all lines associated with this delta
				; from the current region.
				(save-restriction
					(narrow-region)
					; First zap the bounding control lines, which
					; we know belong to this delta becuase of the
					; way we set up this region.
					(beginning-of-file)
					(kill-current-line)
					(end-of-file)
					(previous-line)
					(kill-current-line)
					; If it's an insertion region, zap all interior
					; non-control lines.
					(if (= $ID "I")
						(progn
							(beginning-of-file)
							(while (! (eobp))
								(if	(looking-at $patctl)
									(next-line)
									(kill-current-line)
								)
							)
						)
					)
				)
			)
		)
		(novalue)
	)

	;
	; Given a buffer containing a list of deltas as produced by
	; "sccs prt -c<cutoff> <filelist>", visit each file mentioned
	; in the list and strip off the indicated deltas.  The contents
	; of the buffer must be partially ordered such that the deltas
	; associated with a given file appear in most recent to least
	; recent order.
	;
	(stripdeltas
		$patline $cbn

		; Record where we are, so that we can return after doing
		; visit-files.
		(setq $cbn (current-buffer-name))

		; Set up $patline to match a leading prefix of each line,
		; with \1 matching the filename and \2 matching the sid.
		(setq $patline "^\\([^:]*\\):\t\t*D \\([^\t]*\\)\t")

		(save-excursion
			$filename $buffername $sidstr

			; Iterate through each line in the buffer.
			(beginning-of-file)
			(while (! (error-occurred (re-search-forward $patline)))
				(region-around-match 1)
				(setq $filename (expand-file-name (region-to-string)))
				(region-around-match 2)
				(setq $sidstr (region-to-string))

				; If we haven't already visited this file, do so.
				; We scan through all buffers looking for one that's
				; tied to the desired file.  If we don't find one, we
				; explicitly visit the file.  Finally, we rescan and
				; pick up the name of the file's buffer.
				(setq $buffername "")
				(for-each-selected-buffer
					(temp-use-buffer %buffer-to-test	; test
						(= (current-file-name) $filename)
					)
					(setq $buffername %buffer-to-test)	; success action
				)
				(if	(= $buffername "")
					(progn
						(visit-file $filename)
						(delete-window)
						(pop-to-buffer $cbn)
					)
				)
				(for-each-selected-buffer
					(temp-use-buffer %buffer-to-test	; test
						(= (current-file-name) $filename)
					)
					(setq $buffername %buffer-to-test)	; success action
				)

				; Strip out the indicated sid.
				(zapsid $sidstr $buffername)

				; Issue a progress report.
				(message "sid " $sidstr " zapped from " $buffername)
				(sit-for 0)
			)
		)

		(message "Done!")
		(sit-for 0)
		(novalue)
	)
)

