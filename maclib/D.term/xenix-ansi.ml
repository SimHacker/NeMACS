; xenix-ansi.ml	    IBM-PC/AT console Xenix
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; These functions support special features on the console of an IBM-PC/AT
; or compatible machine running Xenix.
; 
;   set-console-80x25
;   set-console-40x13
; 
(defun (set-console-40x13
    (set-mark)
    (filter-region
	"stty B40x25</dev/console" )
    (set-screen-lines 13)
    (set-screen-columns 40)
))
(defun (set-console-80x25
    (set-mark)
    (filter-region
	"stty B80x25</dev/console" )
    (set-screen-lines 25)
    (set-screen-columns 80)
))
