; boxcomments.ml    boxes and unboxes C comments within regions
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;
; box-region		box in C comments
; debox-region		removes box around comment
; edit-boxed-comment	(obsolete) recursive-edits the text of a boxed
;			comment.
;
;DESCRIPTION
;
; box-region	encloses the region between dot and mark
;		in a box comment
; 
;			/*********************\
;			* 		      *
;			* this is an example  *
;			* of a boxed region   *
;			* 		      *
;			\*********************/
;
; debox-region		removes box comments as stated above.
;
; edit-boxed-comment	grabs the body of the nearest comment into a scratch
;			buffer, and presents it for editing in text-mode in a
;			transient editor window.  Updating via ^X-^S or
;			exiting via ^C replaces the original comment with
;			the contents of the buffer enclosed in a box comment.
;
; create-boxed-comment	presents an empty scratch buffer in text-mode in a
;			transient editor window into which you may type the
;			body of a comment.  Updating via ^X-^S or exiting via
;			^C inserts the new comment into the buffer at dot.
;---------------------------------------------------------------------------

(defun (box-region $longest $len $save
    (setq $save tabs-use-only-spaces)
	(save-excursion
	    (setq tabs-use-only-spaces 1)
	    (narrow-region)
	    (beginning-of-file)
	    (while (& (eolp) (! (eobp)))
		(delete-next-character)
	    )
	    (insert-character '\n')
	    (setq $longest 0)
	    (error-occurred 
		(while (! (eobp))
		    (end-of-line)
		    (if (> (setq $len (current-column)) $longest)
			(setq $longest $len)
		    )
		    (forward-character)
		)
	    )
	    (end-of-file)
	    (while (& (! (bobp)) (= (preceding-char) '\n'))
		(delete-previous-character)
	    )
	    (insert-string "\n\n")
	    (beginning-of-file)
	    (insert-string "/*")
	    (setq $len 0)
	    (while (< $len $longest)
		(insert-character '*')
		(++ $len)
	    )
	    (insert-string "*\\\n")
	    (error-occurred
		(while (! (eobp))
		    (insert-string "* ")
		    (end-of-line)
		    (slide-to-column (+ $longest 3))
		    (insert-string " *")
		    (forward-character)
		)
	    )
	    (end-of-file)
	    (insert-string "\\*")
	    (setq $len 0)
	    (while (< $len $longest)
		(insert-character '*')
		(++ $len)
	    )
	    (insert-string "*/\n")
	    (widen-region)
	)
	(setq tabs-use-only-spaces $save)
))


(defun (debox-region
    (save-excursion 
	(mark-comment)
	(narrow-bounds-region
	    (beginning-of-file)
	    (error-occurred (re-replace-string "/\\*[\\*]*" ""))
	    (if (eolp) (delete-next-character))
	    (error-occurred (re-replace-string "[\\*]*\\*/[\n]*" ""))
	    (error-occurred (re-replace-string "^[ \t]*\\*[ \t]" ""))
	    (error-occurred (re-replace-string "[ \t]*\\*$" ""))
	)
    )
))

; Inserts a boxed comment at dot
; 
(defun (create-boxed-comment	$rmargin
    (setq $rmargin right-margin)
    (#start-editor-window "*comment-edit*"
	(setq @editor-save-action	"#update-boxed-comment")
	(setq @editor-class-name	"box comment")
	(setq @editor-object-name	0)
	(setq @editor-object-description	(concat 
	    "box comment for " @editor-client-buffer
	))
	(setq @editor-description (concat
"Creating box comment for buffer " @editor-client-buffer "\n"
"When you exit, whatever you leave in this buffer\n"
"will become a comment in a box.\n"
	))
	(text-mode)
	(setq right-margin (- $rmargin 5))
	(erase-buffer)
    )
))

(defun (edit-boxed-comment	$rmargin    $dot
    (setq $dot (dot))
    (setq $rmargin right-margin)
    (save-excursion
	(mark-comment)
	(copy-region-to-buffer "*comment-edit*")
    )
    (#start-editor-window "*comment-edit*"
	(debox-region)
	(setq @editor-save-action	"#update-boxed-comment")
	(setq @editor-class-name	"box comment")
	(setq @editor-object-name	$dot)
	(setq @editor-object-description	(concat 
	    "box comment for " @editor-client-buffer
	))
	(setq @editor-description (concat
"When you exit, whatever you leave in this buffer\n"
"will become a comment in a box in the buffer " @editor-client-buffer ".\n"
	))
	(text-mode)
	(setq right-margin (- $rmargin 5))
    )
))


; #update-boxed-comment is installed as the @editor-save-action
; in create-boxed-comment and edit-boxed-comment.  It inserts the contents
; of the current buffer into the buffer named by @editor-client-buffer and
; encloses it in a box comment.
; 
(defun (#update-boxed-comment	$cbuf	$object-name
    (setq $object-name @editor-object-name)
    (setq $cbuf (current-buffer-name))
    (pop-to-buffer @editor-client-buffer
	(if (!= $object-name 0)
	    (progn
		  (goto-character $object-name)
		  (mark-comment)
		  (erase-region) ; to erase the old comment
	    )
	)
	(set-mark)
	(yank-buffer $cbuf)
	(box-region)
    )
    (make-buffer-unmodified)
))

