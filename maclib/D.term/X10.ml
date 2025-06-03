; X10.ml    X10R4 window system support

; Avoid these next three variables -- turning them
; all on can cause an infinte loop of updating the
; windows.
(setq pop-up-frames		0)
(setq auto-frame-to-top		0)
; 
(setq-default update-frames-on-timeout	0) ; tickles a bug in emacs
(setq-default mouse-track-frame 0)   
	; Hmm. With it off, there are no frame access loops, but no next-frame
	; With it on, frame access loops, but next-frame available.

; Set high bit means ESC
(setq map-meta-to-prefix	1)
(setq use-meta-bit		1)

; Set the font directory
(setq-default font-dir "/usr/new/X/lib/font")

; Setup the method for accessing "system-menu"
(defun (system-menu   $i $arg $title
    (setq $title (arg 1))
    (temp-use-buffer "*menu*"
	(erase-buffer)
	(insert-string "(x-show-menu \"" $title "\"\n")
    )
    (setq $i 2)
    (while (< $i (nargs))
	(setq $arg (arg $i))
	(temp-use-buffer "*menu*"
	    (end-of-file)
	    (insert-string "\"" $arg "\"\n")
	)
	(+= $i 2)
    )
    (temp-use-buffer "*menu*"
	(end-of-file)
	(insert-string ")\n")
	(execute-mlisp-buffer)
    )
    (setq menu-selection-string (arg (* 2 (+ x-menu-selection 1))))
    (setq menu-selection-number x-menu-selection)
    (arg (+ (* 2 (+ x-menu-selection 1)) 1))
))

; Mouses
(load "mouse.ml")
; Font handling
(load "font.ml")
; Frame handling
(load "frame.ml")

(novalue)
