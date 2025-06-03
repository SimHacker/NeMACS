; which.ml 
;
; This library is UNSUPPORTED - it is not guaranteed to work.
; 
; simple which-hunter -- finds 'which'es not preceded by a comma or 
; preposition and offers to change them to 'that'.  To use it, execute
; which-hunt and type 'z' for each 'which' you want to change, anything
; else to leave it alone, ^G to quit.
;	Allan Fisher@CMU

(defun 
    (which-hunt ch
	(save-excursion 
	    (beginning-of-file)
	    (while 
		   (! (error-occurred 
			  (search-forward "which")
			  (error-occurred 
			      (backward-word)
			      (backward-word)
			  )))
		   (if (! (looking-at 
			      "of\\|at\\|in\\|to\\|for\\|on\\|under\\|beneath\\|beside\\|upon\\|despite\\|by\\|with\\|before\\|after\\|from\\|across\\|through\\|against\\|around\\|about\\|than\\|during"))
		       (progn (forward-word)
			      (if (! (looking-at ","))
				  (progn 
					 (forward-word)
					 (backward-word)
					 (message "z - zap, else continue :")
					 (setq ch (get-tty-character))
					 (if (= ch 'z')
					     (progn (delete-next-word)
						    (insert-string "that"))
					     (if (= ch 7)
						 (error-message "Quit!")
						 (forward-word)))
				  )
				  (forward-word))
		       )
		       (progn (forward-word)
			      (forward-word))
		   )))
	(message "Done!")
    ))
