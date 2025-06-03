; docgen.ml	documentation database maintenance functions
; 
; These functions use the database manipulation functions defined in 
; dbman.ml to maintain the documentation databases.  docgen knows
; about the format of documentation entries, as defined in docentry.doc.
; dbman.ml does not; it simply presents the database entries as chunks
; of text to the functions in docgen.
; 
(load "dbman.ml")
(setq-default db-dir		(expand-file-name "$man/db"))
(setq-default &fe-tmac-dir	(expand-file-name "$man/tmac"))
(setq-default &fe-buffer 	"Formatted Entry")

; Set up the hooks called by dbman to do the right thing for docgen.
; If you redefine the dbman hooks for special applications, you
; can restore them to these defaults by calling docgen-revert-hooks.
;
(defun (docgen-revert-hooks
	(defun (db-entry-mung-hook	(&docgen-entry-mung-hook)))
	(defun (db-entry-update-hook	(&docgen-entry-update-hook)))
))
(docgen-revert-hooks)


; Define hooks for the dbman.ml functions.  These take away the ^L that
; terminates the entry before the action is called, and replace it before
; the entry is written back into the database.  The update hook also makes
; sure that the entry ends with a newline.
; 


(defun (&docgen-entry-mung-hook
	(error-occurred (replace-string "\^L" ""))
	1			; ensure processing will continue
))

(defun (&docgen-entry-update-hook  save
    (setq save (confirm "Save changes (y/n)? "))
    (if save 
      (update-last-modified)
    )
    (end-of-file)
    (set-mark)
    (re-search-reverse "[^ \t\n]")
    (forward-character)
    (erase-region)
    (insert-string "\n")
    (if (!= db-current "fix")
	(insert-string "\^L")
    )
    save
  )
)

(defun 
  (update-last-modified time-string
    (beginning-of-file)
    (if (error-occurred (re-search-forward "^Last Modified:"))
       (progn 
	 (end-of-file)
	 (insert-string "Last Modified:\t")
       )
       (progn 
         (kill-to-end-of-line)
	 (insert-string "\t")
       )
    )
    (setq time-string (current-time))
    (setq time-string (concat (substr time-string 9 2)  "-"
                              (substr time-string 5 3)  "-"
                              (substr time-string -2 2)))
    (insert-string (concat time-string " " (users-full-name) " at "
							(system-name)))
  )
)

(defun
  (db-edit-hook
    (local-bind-to-key "format-entry" "f")
  )
)

(setq-default paragraph-delimiters
		"^\n\\|^[@.' \t].*\n\\|^_$\\|_[ \t]*$\\|^#.*\n")


;
;
; functions for formatting database entries
;
(declare-global &fe-last-template)
(defun (format-entry	fecmd fename fetemplate
	(setq fename (db-get-next-key 0))
	(if (|	prefix-argument-provided
		(! (is-bound &fe-last-template))
		(= &fe-last-template ""))
	    (setq fetemplate (expand-file-name
			        (concat "$man/D.refman/" db-current ".tmpl")))
;	    (setq fetemplate (get-tty-file "Template file: "))
	    (setq fetemplate &fe-last-template))

	(setq &fe-last-template fetemplate)
	(setq fecmd 
		(concat (expand-file-name "$man/bin/fe")
			" " 
			db-current-full 
			" "
			fename
			" "
			fetemplate
		))
	(message "Formatting entry for '" fename "'")
	(sit-for 0)
	(save-window-excursion
		(switch-to-buffer &fe-buffer)
		(erase-buffer)
		(insert-string fecmd) (newline)
		(set-mark)
		(fast-filter-region fecmd)
		(beginning-of-file)
		(while (looking-at "\n\n*\\|Emacs V2\.00.*\n")
		    (progn
			(region-around-match 0)
			(erase-region)))
;		(error-occurred (re-replace-string "\^H\^H*__*" ""))
;		(error-occurred (re-replace-string "_\^H" ""))
		(error-occurred (re-replace-string "\^M" "\n"))
		(error-occurred (replace-string "_" "-"))
		(delete-other-windows)
		(message "Recursive edit on " fename ", type ^C to exit")
		(recursive-edit)
	)
))


;
; Database entry manipulation functions.  These do things to the entry
; itself, and thus depend on the structure of the entry.
;

; 
; get-field accepts a field name.  If that field exists in the current
; entry (i.e., the entry in which dot now lies), returns the contents of that
; field as a string.  If the field does not exist in the current entry,
; then checks to see if there was a non-zero second argument.  If there was,
; generates an error message "No such field <fieldname>".  If there
; was not, it just returns a null string.  Thus the second argument acts as
; "field required" flag.
;
(declare-global field-name field-contents)
(defun (get-field	name found
	(setq name (arg 1 "Field name: "))
	(beginning-of-file)
	(while (& (setq found (parse-field))
		  (!= (doc-norm-fn field-name) (doc-norm-fn name))))
	(if (! found)
		(progn
		    (setq field-contents "")
		    (if (& (! (error-occurred (arg 2))) (arg 2))
			(error-message "No such field \"" name "\""))
		))
	field-contents
       ))
;
; parse-field assumes dot is at the start of a field.  Leaves the
; field name in the variable field-name, and the contents in
; field-contents.  Leaves dot at the beginning of the next field, or end
; of buffer if no other field.
; Returns 0 if no next field found, 1 otherwise.
; Causes an error message "Unterminated field contents <field name>"
; if the field contents had an opening delimiter but no matching
; closing delimiter.
;
(defun (parse-field	found	delim
	(if (error-occurred
	         (re-search-forward (concat
			"^\\([^:]*\\):[ 	]*\\(.*\\)[ 	]*\n")))
	    (setq found 0)
	    (progn
		(setq found 1)
		(region-around-match 1)
		(setq field-name (region-to-string))
		(region-around-match 2)
		(setq field-contents (region-to-string))
		(region-around-match 0)
		(if (= (length field-contents) 1)
		    (progn		; multi-line
			(set-mark)
			(if (error-occurred 
			    (re-search-forward (concat "^" field-contents "$"))
			    (error-message
			         "Unterminated field contents for "
				 field-name)))
			(beginning-of-line)
			(setq field-contents (region-to-string))
			(exchange-dot-and-mark)
			(previous-line)
			(exchange-dot-and-mark)
			(next-line)
		    ))
	    ))
	found
       ))
;
; doc-norm-fn returns normalized field name - converts to lower case
; and removes all the spaces and hyphens.
;
(defun (doc-norm-fn
    (save-excursion	rf
	(setq rf (arg 1 "raw field: "))
	(temp-use-buffer "Scratch Stuff")
	(erase-buffer)
	(insert-string rf)
	(set-mark)
	(beginning-of-file)
	(case-region-lower)
	(error-occurred (re-replace-string "[ 	-]*" ""))
	(region-to-string)
    )))

(defun (contains	big	small
	(save-excursion
	    (setq big (doc-norm-fn (arg 1 "big string: ")))
	    (setq small (doc-norm-fn (arg 2 "small string: ")))
	    (temp-use-buffer "temp")
	    (setq case-fold-search 1)
	    (setq needs-checkpointing 0)
	    (erase-buffer)
	    (insert-string big)
	    (beginning-of-file)
	    (! (error-occurred (search-forward small)))
	)))

;
; Sample listing generator.  This is an example of a function that uses
; the primitives to produce a documentation listing for a given token.
; It accepts a token name and constructs a rudimentary manual entry that
; could be used in, say, a reference manual.
; 
(defun (build-listing	    token binding type type-index level-0 source
    (save-excursion 
	(setq token (arg 2 ": build-listing for token: "))
	(setq type (get-field "Type" 1))
	(setq binding (get-field "Default Binding"))
	(setq type-index (get-field "type index" "mlisp" 1))
	(setq level-0 (get-field "level 0 description" 1))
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
	(if (contains type-index "mlisp")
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


