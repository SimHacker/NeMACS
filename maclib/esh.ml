; esh.ml	invoke Emacs as esh to simulate a shell
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; If you invoke Emacs as 'esh' (that is, if you create a link named 'esh' to
; the executable Emacs image, and then invoke that link), it will invoke this
; package, which starts up a shell window with no modeline, so that it looks
; very much like you have a normal shell running on the terminal.
; The simulation is not perfect, but it is close enough to fool many people.
;

(defun (#shell-hook
    ; turn off the modeline
    (set-window-flags (| (set-window-flags) 1))
    (setq _buffer-window-flags 1)
    (setq-default process-history-limit 200)
))
(shell)

(if (is-function-bound sun-menu)
    (session-font "gallant.r.19")
)
