; graph.ml	display buffer as graph
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; A graph-view views a buffer as a description of a graph.  The buffer may
; contain formatting information for the graph, followed by the data to be
; graphed.  The data consists of an x y pair on each line.  
; 
; Executing the buffer will draw the graph in the graph frame.
; 
; Some parameters that control the appearance of the graph may be placed in
; PostScript header comments at the beginning of the buffer.
; 
;	Title
;	XMin XMax YMin YMax XTic YTic XLabel YLabel
;
;----------------------------------------------------------------------


; #graph-view-filter converts the number pairs in the current buffer
; into postscript code that will draw the graph.
; 
(defun (#graph-view-filter  $pbuf
    (beginning-of-file)
    (set-mark)
    (re-search-forward "^[^%]")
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
    (insert-string "erasepage initgraph\n")
    (re-replace-string "\\([^ \t\n]\\)$" "\\1 plotxy")
    (end-of-file)
))

(declare-buffer-specific @graph-view)

(defun (graph-view 
    (pass-prefix-argument (#enter-view "@graph-view"
	; turn it on
	(progn
	    (setq @ps-view-filter		"#graph-view-filter")
	    (setq @ps-view-frame-class		"GraphFrame")
	    (setq @ps-view-header-file		"graph.ps")
            (setq @view-is-ps			1)
	)
    ))
))
