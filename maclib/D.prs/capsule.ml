; capsule.ml -- watch for "Magic" headers in document-type files.
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; These should look (more or less) like the PostScript standard
; files. Magic should check the headers for pretty information
; and create panels based on the contents in there.
; The Syntax for triggering these actions are as follows:
;
;   %%!Emacs! comment comment comment comment
;   %% comment comment comment comment
;   %% comment comment comment comment
;   Panel Specification code
;   %%!scamE!
;
; The "Panel Specification code" should be of the form outlined
; in either translate.ml, or in the file panel_syntax.txt
;

(autoload "translate" "translate.ml")
(load "prescript.ml")
(load "panel.ml")

;
; find_first_line looks for the first line of the
; form "^%%!Emacs!.*$" (in regexp) and either puts
; us there and returns dot, or returns 0 (which 
; will never be a valid dot value)
; 
(defun (find-first-line
    (if (error-occurred (re-search-forward "^%%!Emacs!.*$"))
	0
	(dot))
))

;
; find_last_line looks for the last line of the panel
; description which is specified by the line containing
; (only) "^%%!scamE!$"
; 
(defun (find-last-line
    (if (error-occurred (re-search-forward "^%%!scamE!.*$"))
	0
	(dot))
))

;
; encapsulate - the panel description into a narrowed buffer
; 
(defun (encapsulate $sdot $edot $sbuffer $foo
    (setq $sdot (arg 1))
    (setq $edot (arg 2))
    (goto-marker $sdot)
    (beginning-of-line)
    (set-mark)
    (goto-marker $edot)
    (beginning-of-line)
    (setq $sbuffer  (concat (current-buffer-name) ".T"))
    (copy-region-to-buffer $sbuffer)
    $sbuffer
))

;
; next-comment -- goes to the line containing the comment
; - i.e. starting with "^%" and returns the dot value,
; or 0 on failure
;
(defun (next-comment
    (if (error-occurred (re-search-forward "^%"))
	0
	(dot))
))

;
; Magic -- called by visit-file hook. Goes to the beginning
; of the file and establishes a buffer with the high level
; panel description stuff (plus comments) in it. It then
; cleans out the comments and hands the buffer off to
; translate -- who returns the name of the buffer to be
; stuffed into a prescript process
; 
(defun (Magic $start-dot $end-dot $working-buffer $pres-buffer
    (read-file (current-file-name))
    (beginning-of-file)
    (setq $start-dot (find-first-line))
    (if (!= 0 $start-dot)
	(progn 
	    (setq $end-dot (find-last-line))
	    (if (!= 0 $end-dot)
		(progn 
		    (setq $working-buffer (encapsulate $start-dot $end-dot))
		    (setq $pres-buffer (translate $working-buffer))
		    (execute-prescript-buffer $pres-buffer)
		    (delete-buffer $pres-buffer)
		    (delete-buffer $working-buffer)
		    ; Now, make the "header" stuff appear invisible
		    (goto-marker $end-dot)
		    (next-line)
		    (set-mark)
		    (end-of-file)
		    (narrow-region)
		    (beginning-of-file)
		)
	    )
	)
    )
    0
))

; (set-visit-file-hook "Magic")
(novalue)
