; confirm.ml	    use prescript confirmer mechanism
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package allows a confirmer implemented in the presentation engine to be
; used to confirm Emacs operations.  Such confirmers will typically present a
; dialog box that displays the prompt, with "yes" and "no" buttons.  The
; details are entirely up to the implementation of the confirmer; see
; confirm.ps for an example.
; The confirmer must define a function called Confirm which accepts the prompt
; as a string argument, and returns a confirm-no or confirm-yes message to
; Emacs.
; 
; Loading this package sets up a #confirm-hook so that the confirm function
; will use the confirmer to ask for yes/no answers (see common.ml$confirm).  If
; you don't want this, set confirm-use-prescript to 0 to make confirm use its
; default action, which is to ask the question and read the answer from the
; minibuffer.
; 
; FUNCTIONS
; 
; prescript-confirm	    Accepts a single string argument, which is
; 			    displayed as the prompt.  Returns 1 if "yes" is
; 			    chosen, 0 if "no" is chosen.
;
; VARIABLES
; 
; confirm-use-prescript	    if nonzero, confirm uses the confirmer implemented
; 			    by the presentation engine to ask for yes/no.  (see
; 			    common.ml$confirm).
; 
;----------------------------------------------------------------------

(setq-default confirm-use-prescript 0)

; return 1 if "yes" chosen, 0 if "no" or menu aborted or other error
; 
(defun (prescript-confirm	$prompt %ps-confirmed
    (setq $prompt (arg 1 ":_prompt: "))
    (execute-prescript-string "(" $prompt ") Confirm")
    (while (! %ps-confirmed)
	(await-process-input)
    )
    (= 1 %ps-confirmed)
))
(defun (#prescript-confirm-no
    (setq %ps-confirmed -1)
))
(defun (#prescript-confirm-yes
    (setq %ps-confirmed 1)
))

; common.ml$confirm calls #confirm-hook if it is defined.  If it returns 1
; or 0, that value will in turn be returned by confirm.  If #confirm-hook
; returns -1, confirm will use the default confirmation method (asking in
; the minibuffer).
; 
; NOTE: A better way to decide on the confirmation method would be to create a
; real confirm-hook, with set-confirm-hook, etc, and have common.ml$confirm
; invoke it.
; 
(defun (#confirm-hook
    (if confirm-use-prescript
	(prescript-confirm (arg 1))
	-1			    ; tell confirm to use default method
    )
))
