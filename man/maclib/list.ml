(load "docgen.ml")
(defun (db-entry-action
	(build-listing (arg 1) (arg 2))
))
;
; Sample listing generator.  This is an example of a function that uses
; the primitives to produce a documentation listing for a given token.
; It accepts a token name and constructs a rudimentary manual entry that
; could be used in, say, a reference manual.
; 
(defun (build-listing	   token binding type type-index level-0 source
    (save-excursion 
	(setq token (arg 2 ": build-listing for token: "))
	(setq type (get-field "Type"))
	(setq binding (get-field "Default Binding"))
	(setq type-index (get-field "type index" "mlisp"))
	(setq level-0 (get-field "level 0 description"))
	(setq source (get-field "Source"))

	(switch-to-buffer "Listings")
	(end-of-file)
	(insert-string token)
; 
; if there is a default binding for this token
; 
	(if (! (|  (= binding "") (= binding "None")))
	    (progn
		(to-col 60)
		(insert-string binding)
	    ))
	(newline)
	(insert-string type)
	(if (contains type-index "mlisp-defined")
	   (progn
		(newline)
		(insert-string (concat "Defined in " source))
	   ))
	(newline)
	(insert-string level-0)
	(provide-prefix-argument 3 (newline))
    )
    (setq buffer-is-modified 0)
       ))
