; panel.ml	Control panel view of buffer
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; A panel-view interprets the contents of a buffer as a description of a
; control panel, specifying its size, appearance, placement, and the items in
; it.  Executing the buffer will rebuild the panel.
; 

;----------------------------------------------------------------------
; panel-view
;----------------------------------------------------------------------


; #panel-view-filter converts the panel description in the current buffer
; into postscript code that will draw the panel.
; 
(defun (#panel-view-filter  $pbuf

    ; No filter is needed at the moment, because the class EmacsPanelFrame
    ; knows how to treat the buffer's contents directly as a panel definition.
    ;

))

(declare-buffer-specific @panel-view)


; panel-view sets up the current buffer so that draw-current-buffer
; will create the panel it specifies in its drawing frame.
; 
(defun (panel-view
    (pass-prefix-argument (#enter-view "@panel-view"
	; turn it on
	(progn
            (ps-autoload "EmacsPanelFrame"   "panel.ps")

	    (setq @ps-view-filter		"#panel-view-filter")
	    (setq @ps-view-frame-class		"EmacsPanelFrame")
	    (setq @ps-view-header-file		"panel.ps")
            (setq @view-is-ps			1)
	)
    ))
))


;----------------------------------------------------------------------
; Throwable item hacks
;----------------------------------------------------------------------


(defun (create-throwable-item
    (ps-autoload "ThrowableItem" "animate.ps")
    (execute-psh-string (concat "EmacsDict begin\n"
	" framebuffer /new ThrowableItem send\n"
	"{ currentcursorlocation move\n"
	"  /PaintItem { erasepage\n"
	"	10 30 moveto (Print) show\n"
	"	10 10 moveto ("
		    (current-buffer-name) ") show 0 strokecanvas\n"
	"  } def\n"
	"  /ItemNotifyMsg { (\033[V2" (current-buffer-name) "\\n) } def\n"
	"  paint\n"
	"  StartItem\n"
	"} exch send\n"
	"end\n"
    ))
))
(defun (report-item-velocity
    (message (concat (arg 1 ":_vx ") " " (arg 2 ":_vy ")))
    (sit-for 0)
    (novalue)
))

(#define-special-keys
    (define-key "#key-Item" "\e[V1" "Throwable Item" "report-item-velocity")
    (define-key "#key-PrintItem" "\e[V2" "Print Item" "print-buffer")
)

