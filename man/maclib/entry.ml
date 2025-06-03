(defun (goto-field  gffld
	(setq gffld (arg 1 "Field: "))
	(get-field gffld)
))

(defun (clean-field empty	lc ds
	(goto-field (arg 1 "Field: "))
	(setq lc (error-occurred (arg 2)))
	(setq ds (dot))
	(exchange-dot-and-mark)
	(beginning-of-line)
	(search-forward ":")
	(backward-character)
	(delete-white-space)
	(forward-character)
	(if (setq empty (looking-at "[ \t]*$"))
	    (delete-white-space))
	    (if lc (progn (set-mark) (end-of-line) (case-region-lower)))
	(beginning-of-line)
	(exchange-dot-and-mark) (goto-character ds)
	empty
))
(defun (fix-entry
	(if (!= (current-buffer-name) db-entry-buf)
		(error-message))
	(message "Fixing entry") (sit-for 0)
	(clean-field "token" 1)
	(clean-field "type")
	(clean-field "index term")
	(clean-field "type index")
	(if (clean-field "default binding" 1)
	    (progn src
		(exchange-dot-and-mark) (end-of-line)
		(setq src (get-tty-string "Default Binding? "))
		(if (length src)
		    (progn
			(insert-string (concat "\t" src)))
		    (progn
			(beginning-of-line)
			(kill-to-end-of-line)
			(kill-to-end-of-line)
		    ))	
	    )
	    (sit-for 0)
	)
	(if (clean-field "source")
	    (progn src
		(exchange-dot-and-mark) (end-of-line)
		(setq src (get-tty-string "Source? "))
		(if (length src)
		    (progn
			(if (= src "p") (setq src "primitive"))
			(insert-string (concat "\t" src))
		    ))
	    )
	)
	(sit-for 0)

	(goto-field "summary")
	(beginning-of-line)
	(previous-line)
	(backward-character)		; over the \n (to keep it from .LPing)
	(exchange-dot-and-mark)
	(end-of-line)
	(forward-character)
	(narrow-region)
	(error-occurred (re-replace-string "^\\.[LP]P" ""))
	(error-occurred (re-replace-string "^[ \t\n]*" ""))
	(error-occurred (re-replace-string "^" ".LP\n"))
	(widen-region)
	(sit-for 0)

	(goto-field "level 0 description")
	(beginning-of-line)
	(previous-line)
	(exchange-dot-and-mark)
	(end-of-line)
	(forward-character)
	(narrow-region)
	(error-occurred (re-replace-string "^\\.[LP]P" ""))
	(error-occurred (re-replace-string "^[ \t]*" ""))
	(error-occurred (re-replace-string "^\n*" ""))
	(widen-region)
	(sit-for 0)

	(goto-field "level 1 description")
	(beginning-of-line)
	(previous-line)
	(exchange-dot-and-mark)
	(narrow-region)
	(error-occurred (re-replace-string "\n\n\n*" "\n.PP\n"))
	(error-occurred (re-replace-string "^[ \t]*" ""))
	(widen-region)
	(sit-for 0)

	(beginning-of-file)
	(message "Eliminating plurals") (sit-for 0)
	(error-occurred (re-replace-string "^\\(..*\\)(e*s):" "\\1:"))

	(message "Fixing example") (sit-for 0)
	(goto-field "example")
	(beginning-of-line)
	(previous-line)
	(exchange-dot-and-mark)
	(end-of-line)
	(forward-character)
	(if (& (!= (dot) (mark)) (! (looking-at "\\.[DR]S")))
	    (progn
		(insert-string ".DS\n")
		(exchange-dot-and-mark)
		(insert-string ".DE\n")
	    ))

	(message "Done!")
))

(defun (insert-name	tn
    (save-excursion
	(setq tn (get-field "token"))
    )
    (insert-string (concat "\n.MT " tn "\n"))
))

(defun (insert-error-template   iettkn
	(setq iettkn (get-field "token"))
	(goto-field "level 1 description")
	(insert-string "Errors:_\n.KS\n.MT ")
	(insert-string iettkn)
	(insert-string "\ngenerates an error if:\n")
	(insert-string ".RS 8\n.IP -\n\n.RE\n.KE\n_")
	(if (!= (following-char) '\n') (insert-character '\n'))
	(search-reverse ".IP -") (next-line)
))

(defun (insert-see-also
	(goto-field "system")
	(insert-string "See also:_\n.MT \n_")
	(if (!= (following-char) "\n") (insert-character '\n'))
	(search-reverse ".MT ") (end-of-line)
))
(defun (unquote
    (save-restriction 
	(end-of-line)
	(set-mark)
	(beginning-of-line)
	(narrow-region)
	(re-replace-string "\"\\([^\"][^\"]*\\)\"" "\\1")
    )
))


(defun (tp-elim
	(beginning-of-line)
	(re-search-forward "^\\.TP")
	(region-around-match 0)
	(erase-region)
	(delete-white-space)
	(insert-string ".IP \"")
	(set-mark)
	(next-line)
	(beginning-of-line)
	(kill-to-end-of-line)
	(exchange-dot-and-mark)
	(yank-from-killbuffer)
	(insert-string "\" ")
	(end-of-line)
	(delete-next-character)
))

(defun (change-if
	(beginning-of-line)
	(error-occurred  (re-replace-string "^#if[^ \t]*[ \t][ \t]*\\([^ \t\n]*\\)$" ".if '\\\\*(OS'\\1' \\\\{"))
	(error-occurred  (re-replace-string "^#endif[ \t][ \t]*\\([^ \t\n]*\\)$" "\\\\} \\\\\" \\1"))
))

(defun (check-system
	(defun (db-entry-mung-hook
		(set case-fold-search 1)
		(error-occurred (re-search-forward "^system[ \t]*:[\t]*[^ \t\n]"))
	))
	(apply-to-entries)
))

(bind-to-key "insert-name"	"\ei")
(bind-to-key "fix-entry"	"[213z")	; keypad R6
(bind-to-key "unquote"		"[211z")	; keypad R4
;(bind-to-key "mung-next-entry"	"[218z")	; keypad R11
(bind-to-key "tp-elim"		"[233z")	; keypad F6
