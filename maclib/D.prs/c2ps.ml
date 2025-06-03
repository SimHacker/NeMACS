; c2ps.ml	views text as C code to be compiled into PS and drawn
;
; c2ps-view	sets up the current buffer so that draw-current-buffer
;		and print-current-buffer will compile the C code and display
;		the result of its execution
;
; 
(setq-default c2ps-library-directory   "$src/../c2ps/")
(setq-default c2ps-command
    (concat c2ps-library-directory "c2pscom - -")
)

(defun (#c2ps-view-filter
    (mark-whole-buffer)
    (filter-region c2ps-command)
    (beginning-of-file)
    (set-mark)
    (insert-file (concat c2ps-library-directory "prorunt.ps"))
    (end-of-file)
    (insert-file (concat c2ps-library-directory "epirunt.ps"))
    (mark-whole-buffer)
))
(declare-buffer-specific @c2ps-view)

(defun (c2ps-view
    (pass-prefix-argument (#enter-view "@c2ps-view"
	(progn
	    (setq @ps-view-filter		"#c2ps-view-filter")
;	    (setq @ps-view-frame-class		"C2PSFrame")
;	    (setq @ps-view-header-file		"c2ps.ps")
	    (setq @view-is-ps			1)
	)
    ))
))

