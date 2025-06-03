; marks.ml	    maintains a set of named marks
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package allows you to place markers in a buffer so that you can
; refer to them by a single character name.  They are normal marks, just
; like those set by set-mark -- they are "invisible", and maintain the same
; position relative to the text in the buffer as text is deleted and
; inserted.
;
; SYNOPSIS
;   set-named-mark
;   goto-named-mark
;   goto-mark
;   exchange-dot-and-named-mark
;   use-named-mark
;   list-marks
;
;DESCRIPTION
;
; 
;
;HISTORY
;   From University of Maryland.
;----------------------------------------------------------------------

(if (! (is-bound word-mode-prompt))
    (progn (setq-default word-mode-prompt 0)
	   (declare-buffer-specific word-mode-prompt)
    )
)

(defun (get-word $tmp
    (if word-mode-prompt (get-tty-string (arg 1))
	(progn
	    (message (arg 1))
	    (setq $tmp (get-tty-character))
	    (if (| (= $tmp 7) (= $tmp 27))
		(error-message "Aborted."))
	    (char-to-string $tmp)
	)
    )
))

;----------------------------------------------------------------------

(if (! (is-bound marks-variables))
    (setq-default marks-variables "(marks-list"))

(if (! (is-bound marks-pop-up-windows)) (setq-default marks-pop-up-windows 0))

(defun (set-named-mark $chr $mvar
    (setq $chr (if (interactive) (get-word "set named mark: ")
		    (arg 1)))
    ; (setq $mvar (concat "mark-" (double-dq $chr)))
    (setq $mvar (concat "mark-" $chr))
    (if (error-occurred (execute-mlisp-string $mvar))
	(setq marks-variables
	    (concat marks-variables " """ $mvar """"))
    )
    ; cannot use set-default because it coerces its arg to a string (ugh.)
    (error-occurred
       (execute-mlisp-string
	    (concat "(setq " $mvar " (dot))"))
    )
    (message (concat "mark '" $chr "' set"))
))

(defun (goto-named-mark $chr $mvar
    (setq $chr (if (interactive) (get-word "goto mark: ")
		    (arg 1)))
    (setq $mvar (concat "mark-" $chr))
    (goto-mark (execute-mlisp-string $mvar))
    (message (concat "at mark '" $chr "'"))
))

(defun (goto-mark $buf $tmp $flg
    (setq $buf (concat (arg 1) ""))
    (setq $tmp pop-up-windows)
    (setq pop-up-windows marks-pop-up-windows)
    (setq $flg (error-occurred (pop-to-buffer $buf)))
    (setq pop-up-windows $tmp)
    (if $flg (error-message "Unknown buffer - " $buf))
    (goto-character (arg 1))
))

(defun (exchange-dot-and-named-mark $tmp $chr $mvar
    (setq $tmp (dot))
    (setq $chr (if (interactive) (get-word "Exchange with mark: ")
		    (arg 1)))
    (setq $mvar (concat "mark-" $chr))
    (goto-mark (execute-mlisp-string $mvar))
    (set $mvar $tmp)
    (message (concat "Exchanged dot with mark '" $chr "'"))
))

(defun (use-named-mark $chr $mvar
    (setq $chr (if (interactive) (get-word "use named mark: ")
		    (arg 1)))
    (setq $mvar (concat "mark-" $chr))
    (if (!= (current-buffer-name) (concat (execute-mlisp-string $mvar) ""))
	(error-message "can't use mark from different buffer"))
    (set-mark)
    (goto-character (execute-mlisp-string $mvar))
    (exchange-dot-and-mark)
))

(defun (list-marks $i $j $buf $loc
    (#insert-or-typeout (interactive) "*help*"
	(erase-buffer)
	(insert-string "Mark\^I\^IBuffer\^I\^IPosition\^J")
	(insert-string "----\^I\^I------\^I\^I--------\^J")
	(setq $i 1)
	(while (<= $i (nargs))
	    (setq $j (arg $i))
	    (insert-string (substr $j 6 (- (length $j) 5)))
	    (if (error-occurred (setq $j (execute-mlisp-string $j)))
		(progn
		    (setq $buf "**Unknown**")
		    (setq $loc "**Mark**")
		)
		(progn
		    (setq $buf (concat $j ""))
		    (setq $loc (+ 0 $j))
		)
	    )
	    (insert-string "\^I\^I")
	    (insert-string $buf)
	    (insert-string "\^I")
	    (if (< (length $buf) displayed-tab-size) (insert-string "\^I"))
	    (insert-string $loc)
	    (insert-string "\^J")
	    (++ $i)
	)
    )
))
