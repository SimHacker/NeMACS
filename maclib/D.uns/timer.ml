; timer.ml	compare execution times of two MLisp functions
; 
; This library is UNSUPPORTED - it is not guaranteed to work.
; 
;		Copyright (c) 1989 UniPress Software, Inc.
; 
; This is a simple way to test relative speeds of two MLisp functions, useful
; for comparing two implementations of the same task.  Invoking
; compare-execution-times will time the functions foo and bar, after first
; executing time-start-hook, if defined, and generate timing statistics into
; the buffer Time.
;

;----------------------------------------------------------------------
; Define the functions you want to compare as foo and bar.
;----------------------------------------------------------------------

(defun (foo
	(save-excursion 
	)
))

(defun (bar
	(save-window-excursion)
))


(defun (log-time
    (temp-use-buffer "Time"
	(end-of-file)
	(insert-string (concat (arg 1 "Time log info: ") ))
    )
))
(declare-global &time-start &time-end)
(defun (start-timing
    (setq &time-start (current-numeric-time))
))
(defun (stop-timing
    (setq &time-end (current-numeric-time))
))
(defun (log-index
    (temp-use-buffer "Time"
	(dot)
    )
))
(defun (init-log
    (temp-use-buffer "Time"
	(end-of-file)
    )
))

(defun (compare-execution-times	i n   logdot
    (setq n (arg 1 ": compare-execution-times (count) "))

    (init-log)
    (pop-to-buffer "Time")
    (temp-use-buffer "test")
    (error-occurred (time-start-hook))
    (setq logdot (log-index))
    (log-time (concat "  foo " n "x"))
    (start-timing)
    (sit-for 0)
    (setq i n)
    (while (-- i) (foo))
    (stop-timing)
    (time-stats logdot)

    (log-time (concat "  bar " n "x"))
    (start-timing)
    (sit-for 0)
    (setq i n)
    (while (-- i) (bar))
    (stop-timing)
    (time-stats logdot)
    (log-time "-------------------\n")
    (novalue)
))

(defun (time-stats
    (save-excursion
	(temp-use-buffer "Time")
	(to-col 30)
	(insert-string (- &time-end &time-start) " seconds\n")
    )
))
