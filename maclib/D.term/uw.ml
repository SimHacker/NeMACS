; uw.ml	    mouse support for uw terminal emulator windows
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This package enables Emacs to understand the mouse button events that UW
; encodes in the input stream.  The single mouse button is treated as if it
; were the left button on a three button mouse.  Only mouse down and mouse up
; events are encoded; mouse drag events are not.
; 
; To use this package:
; 
; Add the following to your emacs customization file ( $HOME/.emacs_pro):
; 
;   (if (! (error-occurred (getenv "UWIN")))
;	(load "uw.ml")
;   )
; 
; Run the uw window manager on the Unix system (type "uw" at the shell).  This
; creates one or more Unix shell session (uwtool) windows on the Mac.
; Make sure that the window will encode mouse button events by setting the
; "mouse action" to "send to host" in the "configure tty" subdialog of the
; "Settings..." menu dialog (whew! wish that were more accessible).
; 
; Start Emacs in one of the uwtool windows.  It will load uw.ml.
;   
; Use list-mouse-keys to see the key bindings available on the mouse.
; 
(defun (mouse-filter	 $b $c
    (setq mouse-y (- (get-tty-character) 32))
    (setq mouse-x (- (get-tty-character) 32))
    (setq $b (get-tty-character))
    (setq mouse-button-number 1)
    (if (bit& $b 0x40)
	(funcall (set-mouse-button-up-hook))
	(progn
	    (setq $c 1)				    ; only one button
	    (if (bit& $b 0x01) (bit|= $c 0x08))	    ; ctrl (command)
	    (if (bit& $b 0x02) (bit|= $c 0x04))	    ; shift
	    (if (bit& $b 0x08) (bit|= $c 0x10))	    ; option
	    (push-back-string (concat mouse-prefix-string
						(char-to-string $c)))
	)
    )
;    (sit-for 0)
    (message-for 0 "x = " mouse-x ", y = " mouse-y ", b = " (int-to-hex $b))
))
(bind-to-key "mouse-filter" "\em")
