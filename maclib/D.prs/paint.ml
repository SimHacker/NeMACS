; paint.ml	display buffer as graphic objects
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; A paint-view views a buffer as a description of a set of graphic objects.
; The buffer contains a program that draws the graphic objects.
; 
; Executing the buffer will draw the picture in the paint frame.
; 
; Some parameters that control the appearance of the picture may be placed in
; PostScript header comments at the beginning of the buffer.
; 

;----------------------------------------------------------------------


; #paint-view-filter converts the number pairs in the current buffer
; into postscript code that will draw the paint.
; 
(defun (#paint-view-filter  $pbuf
    (beginning-of-file)
    (set-mark)
    (if (! (error-occurred (re-search-forward "^[^%]")))
	(progn
	    (beginning-of-line)
	    (narrow-bounds-region
		(beginning-of-file)
		(error-occurred
		    (re-replace-string
			"^%%[ \t]*\\([^:]+\\):[ \t]*\\([^\n]*\\)$"
			"/\\1 \\2 def"
		    )
		)
		(end-of-file)
	    )
	)
    )
    (insert-string
	"erasepage\n"
;	"drawbegin\n"
    )
    (end-of-file)
;    (insert-string "drawend\n")
))

(declare-buffer-specific @paint-view)

(defun (paint-view 
    (pass-prefix-argument (#enter-view "@paint-view"
	; turn it on
	(progn
	    (setq @ps-view-filter		"#paint-view-filter")
	    (setq @ps-view-frame-class		"PaintViewFrame")
	    (setq @ps-view-header-file		"paint.ps")
            (setq @view-is-ps			1)
	)
    ))
))

; #paint-insert is bound to a key that is sent by the paint editor.
; It reads an argument as typein and inserts it into the buffer.
; LATER: Have this read the name (or index) of the buffer and
; the tag to be inserted or replaced.
(defun (#paint-insert $f
    ; it might get the wrong paint buffer, but at least it won't trash
    ; non-paint buffers...
    (switch-to-frame (current-frame)
	(if @paint-view
	    (progn
		(end-of-file)
		(insert-string (arg 1 ": #paint-insert ") "\n")
;		(update-current-frame)
	    )
	    (arg 1 ": #paint-insert ")
	)
    )
))

(#define-special-keys
    (define-key "#paint-insert-key" "\e[350z" "PaintInsert" "#paint-insert")
)
