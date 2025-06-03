; morse.ml	morse code presentation functions
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This file assumes that the primitive "morse" has been defined by the morse
; presentation service (which may be done internally to Emacs or externally
; via a sound server engine).
; 
;   morse-region
;   morse-current-buffer
;   morse-current-line
;   morse-mode
;   morse-error-messages    minor mode
;   morse-announcements	    minor mode

(defun (morse-region
    (morse (region-to-string))
))

(defun (morse-current-buffer
    (save-excursion
	(mark-whole-buffer)
	(morse-region)
    )
))

(defun (morse-current-line
    (save-excursion
	(mark-line)
	(morse-region)
    )
))

(defun (#morse-input-filter
    (morse-current-line)
    (newline)
))

(declare-buffer-specific @morse-mode)
(defun (morse-mode
    (#enter-minor-mode "@morse-mode"
	(local-rebind "#morse-input-filter" "newline" "\r")
						 ; new "enter" method
	(local-rebind "newline" "newline" "\r")  ; new "enter" method
    )
))

(setq-default &morse-error-messages 0)

(defun (#morse-error-hook
    (set-mini-string (last-error-message))
    (sit-for 0)
    (morse (last-error-message))
    0
))

(defun (morse-error-messages
    (#enter-minor-mode "&morse-error-messages"
	(set-error-hook "#morse-error-hook")
	(set-error-hook "nothing")
    )
))


(defun (#morse-announce-hook
    (set-mini-string (announcement-message))
    (sit-for 0)
    (morse (announcement-message))
    0
))

(setq-default &morse-announcements 0)

(defun (morse-announcements
    (#enter-minor-mode "&morse-announcements"
	(set-announce-hook "#morse-announce-hook")
	(set-announce-hook "nothing")
    )
))
