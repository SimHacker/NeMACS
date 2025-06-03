; translate.ml -- translate a high-level Panel specification language into
;
;		Copyright (c) 1988 UniPress Software, Inc.
; prescript suitable to feeding to an engine.
; 

; get-word-at-dot - Gets the next word from do leaving
; dot after the word
;
(defun (get-word-at-dot
    (forward-word)
    (backward-word)
    (set-mark)
    (forward-word)
    (region-to-string)
))

; Translate a high level panel specification into one in prescript
(defun (translate $pseudo-panel-buffer $prescript-buffer $FrameName
    $nestdepth $ItemTitle $ItemType $Temp $EOBDot
    $ButtonBuffer
    ; Get the Buffer to work on
    (setq $pseudo-panel-buffer (arg 1 "translate Panel-Buffer?:"))
    (if (= "" $pseudo-panel-buffer)
	(setq $pseudo-panel-buffer (current-buffer-name))
	(switch-to-buffer $pseudo-panel-buffer))
    (setq $prescript-buffer (concat $pseudo-panel-buffer ".PRS_T"))
    (copy-current-buffer $prescript-buffer)
    (switch-to-buffer $prescript-buffer)
    (beginning-of-file)
    (set-mark)
    (end-of-file)
    (backward-character)
    (setq $EOBDot (dot))
    (exchange-dot-and-mark)
    
    ; Now chomp on the "frame" definition
    (search-forward "frame") ; Find "frame"
    (setq $FrameName (get-word-at-dot)) ; Get the ID
    (beginning-of-line)
    (kill-to-end-of-line)
    (insert-character '/')
    (insert-string $FrameName)
    (insert-string " null newframe def")
    (beginning-of-line)
    (setq $ItemTitle $FrameName)
    (setq $nestdepth (current-indent))
    (next-line)
    (while (>= $EOBDot (dot))
	(if (< $nestdepth (current-indent))
	    (progn
		(setq $nestdepth (current-indent))
		(insert-string (concat $ItemTitle " begin\n"))
		(while (= $nestdepth (current-indent))
		    (forward-word)
		    (backward-word)
		    (setq $Temp (get-word-at-dot))
		    (backward-word) ; A little look-ahead
		    (if (| (= "button" $Temp)
			    (= "slider" $Temp))
			(progn  $SavBuffer $Name $SaveDot;  special case -
			    (setq $SavBuffer (current-buffer-name))
			    (setq $ButtonBuffer (concat $SavBuffer ".B"))
			    (setq $SaveDot (dot))
			    (forward-word)
			    (setq $Name (get-word-at-dot))
			    (append-region-to-buffer $ButtonBuffer)
			    (switch-to-buffer $ButtonBuffer)
			    (beginning-of-file)
			    (erase-buffer)
			    (insert-string (concat "/" $Name " " 
					       $ItemTitle " " $Temp " def\n"))
			    (insert-string (concat $Name 
					       " /item_label_image ("
					       $Name ") put\n"))
			    (mark-whole-buffer)
			    (append-region-to-buffer $SavBuffer)
			    (switch-to-buffer $SavBuffer)
			    (goto-marker $SaveDot)
			    (kill-current-line)
			    (while (> (current-indent) $nestdepth)
				(setq $SaveDot (dot))
				(beginning-of-line)
				(insert-string (concat $Name " "))
				(beginning-of-line)
				(forward-word)
				(forward-word)
				(backward-word)
				(insert-character '/')
				(end-of-line)
				(insert-string " put")
				(kill-current-line)
				(set-mark)
				(end-of-file)
				(newline)
				(yank-from-killbuffer)
				(insert-string 
				    (concat "\n" $ItemTitle " Refresh\n"))
				(goto-marker $SaveDot)
			    )
			)
			(progn 
			    (insert-character '/')
			    (end-of-line)
			    (insert-string " def")
			    (next-line)
			    (beginning-of-line))
		))
		(insert-string "end\n"
	    ))
	    (progn ; the else from the above if - we've hit a new level
		(setq $ItemType (get-word-at-dot))
		(setq $ItemTitle (get-word-at-dot))
		(beginning-of-line)
		(setq $nestdepth (current-indent))
		(kill-to-end-of-line)
		(insert-character '/')
		(insert-string (concat $ItemTitle " " $FrameName " "))
		(insert-string (concat "new" $ItemType "subwin def\n"))
			
	    )
	)
	(next-line)
	(beginning-of-line)
    )
    ; Now we've translated the entire buffer into the prescript.
    ; Do a few nice things, like translate "-" pairs into
    ; parens instead
    (beginning-of-file)
    (while (! (error-occurred (search-forward "\"")))
	(delete-previous-character)
	(insert-character '(')
	(search-forward "\"")
	(delete-previous-character)
	(insert-character ')')
    )
    (end-of-file)
    ; Now do things that we would expect.
    ; Set the Top level frame to visible
    ; and start the dispatcher
    (insert-string (concat "\n" $FrameName " /Visible true put\n"))
    (insert-string "dispatch_sunview_event\n")
    ;
    ; Now back to the beginning to look pretty
    (beginning-of-file)
    (insert-string
	(concat
	    "/Refresh { % - refresh an item \n"
	    "\t/win exch def\n"
	    "\twin /Visible false put\n"
	    "\twin /Visible true put\n"
	    "} def\n\n"))
    (beginning-of-file)
    ;
    ; Clean up a little bit if necessary.
    ; This cheaper than deleteing the buffer each time we create/use
    ; it
    (if (buffer-exists $ButtonBuffer)
	(delete-buffer $ButtonBuffer))
    (current-buffer-name)   ; return this value
))

(novalue)
