; tags.ml	quickly goto function definitions in program code
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; The tags package creates a database that contains the names of functions
; defined in a set of program source files, in which file each is defined,
; and their positions within their files.  Once the database is built, you
; can quickly visit the definition of a function just by giving its name to
; the goto-tag function.  Tags will still be able to locate function
; definitions even after modifications to the file move them around.
; 
;SYNOPSIS
;
;   add-tag		add current line to database
;   goto-tag		goto location of given tag
;   tag-files		generate the database
;   recompute-all-tags	update the database
;   visit-function	visit the tag dot is in
;   visit-tag-table	use other than the normal tag table
;
;KEY BINDINGS
;
;   ^X^G is recommended by the author for goto-tag.
;
;DESCRIPTION
; 
; The database used by the tag package (the 'tagtable') correlates strings
; called "tags" or "tag names" with locations in the source files.  For
; instance, it can be used to visit the definition of a given function by
; tagging the location at which each function definition appears with a tag
; (key) that is the name of the function.
; 
; The following functions manipulate tag-tables.
; 
;   visit-tag-table 	Normally the name of the tagfile is
;			".tags" in the current directory.  If
;			you want to use some other tagfile,
;			visit-tag-table lets you do that.  
;
;   tag-files	 	Accepts a list of file names (with wildcards
; 			allowed), empties the current tag-table, and
; 			replaces its contents with a fresh tag table built
; 			by scanning all the given source files.  It
; 			determines the language of the contents of the file
; 			from the extension.  This command may take a while
; 			on large directories; be prepared to wait.  A
; 			common use is to type "tag-files *.c".
;
;   recompute-all-tags	Refreshes the current tag-table by rebuilding the
; 			entry for each file that already has one in the
; 			tag-table.  This is used to rebuild an entire tag
; 			file if you've made very extensive changes to the
; 			source files mentioned and the tag package is no
; 			longer able to find functions.  The tag table
; 			contains hints to help the system locate the tagged
; 			function, which may become out of date as you make
; 			changes to the source files.  You should recompute
; 			the tag table periodically but it is not really
; 			necessary unless tags starts complaining "can't
; 			find tag matching xxx" when you ask it to find a
; 			tag.
;
;   add-tag		Adds the current line to the current tagfile.  This
; 			is typically invoked on function definition lines,
; 			variable declarations, macro definitions, etc.  The
; 			tag name (or key) is taken from the text on the
; 			line, and is typically the name of the function,
; 			variable, macro, etc., defined by the line.
; 			
;
;   goto-tag		goto-tag accepts a tag name as a string argument,
; 			and visits the location associated with the tag.
;			The tag name may be the name of a function,
; 			variable, or macro, or may actually be a substring of
; 			the name (actually, any substring of the tagged line).
;			If goto-tag is given a numeric argument then rather
; 			than asking for a new string it will use the old
; 			string and search for the next occurrence of that
; 			string in the tagfile.  This is used for stepping
; 			through a set of tags that contain the same string.
; 			For instance, if you invoke "goto-tag printf", and
; 			the tag-table includes printf, sprintf, and
; 			fprintf, that goto-tag would move to the first
; 			matching function that appeared in the tag-table,
;			say, printf.  Thereafter, ^U-ESC-x goto-tag[RETURN]
; 			would move to sprintf; typing it again would move
; 			to fprintf.
;
;   visit-function	Invokes goto-tag, giving as the tag name the word
; 			around dot in the current buffer, and enters a
; 			recursive edit so you can look around in the
; 			function definition for a while, and return to
; 			where you were before by typing ^C.  This is
; 			typically used when you have dot positioned at some
; 			function invocation, and want to look at the
; 			function.
;
;LATER
;
;   Add list-tags (matching pattern), which would list all the tags
;   that contain a given string.  You could go to any of those by
;   mousing it (or otherwise point-selecting it).
; 
;   Provide for different tag table formats, in particular for those used
;   by ctags/vi.  Should be able to identify format of existing table and
;   use it, but new tables would be created in the format specified by an
;   option variable (say, tags-preferred-table-format).
;
;   Provide a way to specify the source file language.  Each language might
;   have a hook function that finds the next function definition and
;   extracts the function name from it.
; 
;   Generalize the idea of "function" to include global variable
;   declarations, macro definitions, struct declarations, other interesting
;   places.
;
;
;HISTORY
;  {1}	1-Nov-81  James Gosling
;	Created.
;----------------------------------------------------------------------------

; The following applies to all tag table implementations.
; 
; A "locus" is a specific spot in a given source file; for instance, an
; Emacs marker specifies a locus.  A "tag" is a name, given as a string,
; that identifies a locus.  A "tag table", in its most general sense, is a
; mechanism that maps a set of tags into a set of locii -- it converts a
; given tag name into a locus which may be visited.
; 
; More specifically, a tag table consists of a set of entries, one for each
; file.  Each entry in turn consists of a set of slots, one for each locus.
; Each of these slots contains information that may be used to find the
; locus in the source file.
; 
; The following applies only to the current tag table implementation, and
; will be different for different implementations.
;
;   A tag file is a sequence of lines of the following items:
;
;   ^_filename
;   ^Atagline^Bposition
;
;   Each tagline/position pair refers to the preceding filename.
;

(setq-default &tag-buffer "*TAG*")
(setq-default &tag-table-file   ".tags")

;----------------------------------------------------------------------
; tags internal primitives
;----------------------------------------------------------------------

(declare-global
    &tag-target-fn		    ; internally used by tag table builders
    &tag-string		    ;  "    "    "
    &tag-position	    ;  "    "    "
    &last-tag-pattern	    ; last pattern given to #tag-first-locus
    &last-tag-re	    ; re matching slot in tagtable for last pattern
			    ; given to #tag-first-locus
)

;----------------------------------------------------------------------
; Source file format.  These are the only things that know about the format
; of source files.
;----------------------------------------------------------------------

; Moves dot to the next taggable locus in the current file.
; This is taken to be the first match of tag-regexp that does not lie
; within a comment.
; Called by #tag-all-locii-in-current-file.
;
(defun (#next-taggable-locus
    (while (progn (re-search-forward tag-regexp)
	       (sense-dot-in-comment))
    )
))

; Moves dot past current locus so next may be found.  Called by
; #tag-all-locii-in-current-file after it has tagged (via #tag-this-locus)
; the last locus found by #next-taggable-locus.
; 
(defun (#done-taggable-locus
    (next-line)
))

; #init-locus-finder is called by #open-tag-table-entry when the entry for
; the current file is first opened.  If the file has no associated major
; mode that set tag-regexp, we give it a likely value here based on its
; extension.  This is a last resort; the major mode always has first shot at
; setting tag-regexp.
; 
(defun (#init-locus-finder	    $ext
    (setq $ext (substr &tag-target-fn -2 2))
    (setq tag-regexp
	(if
	    (= $ext ".l") "^(def"
	    (| (= $ext ".c") (= $ext ".h"))
		"^[A-z].*(.*)\\|^#\\W*define\\|struct\\W*{\\|^}[ \t]*\\w"
	    (= $ext "ml") "^(defun[ \t\n]*("
	    (= $ext "ss") "@section\\|@chapter\\|@subsection"
	    (= $ext ".p") "function\\|procedure"
	    (= $ext ".ps") "^/"
	    (= $ext ".a") "function\\|procedure\\|package\\|task"
	    (= $ext ".ada") "function\\|procedure\\|package\\|task"

	    (error-message (concat "Can't tag " &tag-target-fn))
	)
    )
))

; #get-tag-in-buffer returns as a string the tag nearest dot.  For now, this is
; the word before or around dot; if the word is followed by whitespace, that is
; included as well to avoid matching other tag strings that are supersets of
; the desired tag string.
; 
(defun (#get-tag-in-buffer
    (save-excursion
	(beginning-of-word)
	(set-mark)
	(end-of-word)
	(if (looking-at "[ \t]")
	    (re-search-forward "")
	)
	(region-to-string)
    )
))

;----------------------------------------------------------------------
; Tag table file manipulation.  These only know that the tag table is a
; file, and do not care about the format of its contents.
;----------------------------------------------------------------------

; opens the given file as the tag table.  The file must be in the tag-table
; format as produced by #tag-this-locus et al.
; 
(defun (#open-tag-table
    (temp-use-buffer &tag-buffer
	(if (error-occurred (read-file (arg 1)))
	    (progn
		(change-current-filename (expand-file-name (arg 1)))
		(message "New tag file " (arg 1))
	    )
	)
	(beginning-of-file)
	(setq read-only 0)
    )
))

(defun (#save-tag-table
    (temp-use-buffer &tag-buffer
	(write-current-file)
    )
))

; moves dot to the tag file and executes its arguments.
;
(defun (#to-tag-buffer
    (temp-use-buffer &tag-buffer
	(if (& (= (buffer-size) 0) (= (current-file-name) ""))
	    (#open-tag-table &tag-table-file)
	)
	(progn-args 1)
    )
))

;----------------------------------------------------------------------
; Tag table format.  These implement the tag -> locus mechanism.
; They are the only things that know about the format of tag tables.
;----------------------------------------------------------------------

; Opens the entry in the tag table for the file named by &tag-target-fn.
; If the first arg is nonzero, it then clears the entry, otherwise it
; leaves the tag table's dot at the first slot in the table.
; 
(defun (#open-tag-table-entry	    $re	$clear
    (if (! (length tag-regexp))
	(#init-locus-finder)
    )
    (setq $clear (arg 1))
    ; The first string here assumes that entry headers (i.e., the
    ; file name) end with newline; the other assumes that they end
    ; at the beginning of the first slot.  This distinction was
    ; present in the original code.
    ; 
    (setq $re (if $clear    (concat "\^_" &tag-target-fn "\n")
			    (concat "\^_" &tag-target-fn "[^\^_]*")
	      )
    )
    (save-excursion
	(#to-tag-buffer
	    (beginning-of-file)
	    (if (error-occurred (re-search-forward $re))
		; no entry already, create a new entry for this file
		(progn
		    (beginning-of-file)
		    (insert-string "\^_" &tag-target-fn "\n")
		)
		; else clear the existing slots out of the entry
		(if $clear
		    (progn
			(set-mark)
			(while (= (following-char) '^A')
			    (next-line)
			)
			(erase-region)
		    )
		)
	    )
	)
    )
))

; generate into a scratch buffer a list of the files that have entries in
; the current tag table.  If interactive, display it in a typeout window.
; If non-interactive, evaluate args with that buffer as the current buffer.

(defun (list-tagged-files
    (temp-use-buffer "*tagged files*"
	(erase-buffer)
	(yank-buffer &tag-buffer)
	(keep-lines "^\^_")
	(beginning-of-file)
	(re-replace-string "^\^_" "")
	(if (interactive)
	    (use-typeout-window "*tagged files*")
	    (progn-args 1)
	)
    )
))

; #tag-mark-position marks the current source file position so that
; #tag-insert-position-marker can later insert its locus specification in
; the tag table slot.
; 
(defun (#tag-mark-position
    (mark-line)
    (setq &tag-position (+ (dot)))
    (setq &tag-string (region-to-string))
))

; #tag-insert-position-marker writes the slot for the line last marked by
; #tag-mark-position at the current position in the tag table.  Assumes
; that the tag table entry has already been opened by
; #open-tag-table-entry.
; 
(defun (#tag-insert-position-marker
    (temp-use-buffer &tag-buffer
	(insert-character '^A')
	(insert-string &tag-string)
	(insert-character '^B')
	(insert-string &tag-position)
	(newline)
    )
))

; Adds tag for the current locus to the tag file in this entry''s
; "next tag" slot.  The entry must have been previously opened via
; #open-tag-table-entry.
;
(defun (#tag-this-locus
    (#tag-mark-position)
    (#tag-insert-position-marker)
))

; Finds all the taggable points in the current file and adds them
; to the currently open tag table.
;
(defun (#tag-all-locii-in-current-file
    (setq &tag-target-fn (current-file-name))
    (#open-tag-table-entry 1)		    ; clear the file''s entry
    (save-excursion
	(error-occurred
	    (beginning-of-file)
	    (while 1
		(#next-taggable-locus)
		(check-for-abort 
		    (concat "Still tagging..."
			(save-excursion (mark-line) (region-to-string))
		))
		(#tag-this-locus)
		(#done-taggable-locus)
	    )
	)
    )
    (novalue)
))

;----------------------------------------------------------------------

; Move to the locus of the first tag that matches the given pattern.
; 
(defun (#tag-first-matching-locus
    (setq &last-tag-pattern (arg 1))
;    (setq &last-tag-re (concat "\^A.*" &last-tag-pattern "[^(]*("))
    (setq &last-tag-re (concat "\^A.*" &last-tag-pattern ".*"))
    (#to-tag-buffer
	(beginning-of-file)
    )
    (#tag-next-matching-locus)
))

; Move to the locus of the next tag that matches the pattern given to the
; last invocation of #tag-first-matching-locus.
; 
(defun (#tag-next-matching-locus
    (save-excursion
	(#to-tag-buffer
	    (if (error-occurred (re-search-forward &last-tag-re))
		(error-message "couldn't find tag matching " &last-tag-pattern))
	    (beginning-of-line)
	    (re-search-forward "\^A\\([^\^B]*\\)\^B\\(.*\\)")
	    (region-around-match 1)
	    (setq &tag-string (region-to-string))
	    (region-around-match 2)
	    (setq &tag-position (- (region-to-string) 300))
	    (save-excursion
		(re-search-reverse "\^_\\(.*\\)")
		(region-around-match 1)
		(setq &tag-target-fn (region-to-string))
	    )
	)
    )
))


;----------------------------------------------------------------------
; user-callable functions for manipulating tag tables
;----------------------------------------------------------------------

; change the current tag table
; 
(defun (visit-tag-table
    (#open-tag-table
	(setq &tag-table-file (arg 1 ": visit-tag-table "))
    )
))

; For all taggable locii in the given file, add a slot in the file''s entry
; in the current tag table.  Clears the file's entry first.
; 
(defun (tag-file
    (setq &tag-target-fn (arg 1 ": tag-file (filename) "))
    (check-for-abort (concat "Tagging " &tag-target-fn))
    (message-for 0 (concat "Tagging " &tag-target-fn))
    (error-occurred
	(temp-use-file &tag-target-fn
	    (#tag-all-locii-in-current-file)
	)
    )
))

; tag-current-file recomputes the tag pointers for the current file.
; 
(defun (tag-current-file
    (tag-file (current-file-name))
))

; tag-files adds tag table entries for all the files in the given list
; 
(defun (tag-files $fns
    (setq $fns (arg 1 ": tag-files (files, wildcards allowed) "))
    (message-for 0 "Building tag table for " $fns)
    (temp-use-buffer "*tag-temp*"
	(erase-buffer)
	(set-mark)
	(filter-region (concat "/bin/ls " $fns))
	(beginning-of-file)
	(while (! (eobp))
	    (set-mark)
	    (end-of-line)
	    (delete-white-space)
	    (tag-file (region-to-string))
	    (next-line)
	    (beginning-of-line)
	)
    )
    (message-for 0 "Saving tag table...")
    (#save-tag-table)
    (delete-buffer "*tag-temp*")
    (message "Finished making tag table")
    (novalue)
))


; Recompute the tags for all the files that have entries in
; the current tag table.
; 
(defun (recompute-all-tags
    (save-window-excursion
	; list-tagged-files generates a list of filenames, one per line,
	; and evaluates its arguments in that buffer.
	(list-tagged-files
	    (error-occurred
		(while (! (| (eobp) (pending-input)))
		    (mark-line)
		    (tag-file (region-to-string))
		    (next-line)
		)
	    )
	)
    )
    (#save-tag-table)
    (message "Finished recomputing tag table")
))

;----------------------------------------------------------------------
; user-callable functions for adding tags to the current tag table
;----------------------------------------------------------------------

; Add the current position to the current file's entry in the tag table.
; 
(defun (add-tag
    (setq &tag-target-fn (current-file-name))
    (save-excursion
	(#tag-mark-position)
    )
    (#open-tag-table-entry 0)	    ; don''t clear the entry
    (#tag-insert-position-marker)
))

;----------------------------------------------------------------------
; user-callable functions for examining tag bodies
;----------------------------------------------------------------------

; Moves to the definition of the given function.  If non-interactive,
; returns a marker giving the location of the definition but does not
; change the current buffer's dot.  If interactive or if second arg is
; nonzero, pops to the buffer and moves the function definition to the top
; of the window.
;
(defun (goto-tag	  $gt-dot
    (if prefix-argument-provided
	(#tag-next-matching-locus)
	(progn
	    (setq &tag-string (arg 1 ": goto-tag "))
	    (if (!= &tag-string "")
		(#tag-first-matching-locus &tag-string)
	    )
	)
    )
    (temp-use-file &tag-target-fn
	(goto-character &tag-position)
	(if (error-occurred (search-forward &tag-string))
	    (search-reverse "")
	)
	(beginning-of-line)
	(setq $gt-dot (dot))
    )
    (if (| (interactive) (arg 2))
	(progn 
	    (pop-to-buffer $gt-dot)
	    (goto-character $gt-dot)
	    (line-to-top-of-window)
	)
    )
    $gt-dot
))

; goto-tag-in-buffer interprets the word around dot in the current
; buffer as a tag, and goes to that tag.  For example, if dot were on the
; name of a function in C source program, goto-tag-in-buffer would go to the
; definition of that function.
; 
(defun (goto-tag-in-buffer  $t
    (setq $t (#get-tag-in-buffer))
    (message-for 0 "Searching for tag " $t)
    (pass-prefix-argument (goto-tag $t 1))
    (message "")
))

; visit-tag visits the body of the tag given by the word around dot in a
; recursive edit.
; 
(defun (visit-tag
    (save-window-excursion
	(do-recursive-edit
	    (progn
		(goto-tag-in-buffer)
		(setq @editor-class-name "tag body")
		(setq @editor-object-name (#get-tag-in-buffer))
		(setq @editor-description (concat
"You got here by invoking visit-tag.  When you exit the recursive edit\n"
"by %w" @editor-exit-action
", you will be returned to the point\n"
"from which you called visit-tag.\n"
		))

		(setq show-filename-in-mode-line 1)
		(message "Type " (where-is-bound @editor-exit-action)
		    " to go back")
	    )
	)
    )
))

(synonym-function "visit-tag" "visit-function")

; tags.ml ends here ---------------------------------------------------------
