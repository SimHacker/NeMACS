; fonts.ml	 This generates a prescript program to list all the available
; fonts in a canvas subwindow.
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
(defun (fonts		$y 
    (temp-use-buffer "*fonts2*"
	(erase-buffer)
    )
    (temp-use-buffer "*fonts*"
	(erase-buffer)
	(set-mark)
	(filter-region "cd /usr/lib/fonts/fixedwidthfonts;ls -1|grep -v README")
	(for-each-line-in-buffer
	    (progn
		(beginning-of-line)
		(insert-string "/")
		(end-of-line) 
		(insert-string " dup findfont def")
		(temp-use-buffer "*fonts2*"
		    (insert-string %word " setfont x y moveto (" %word
			") show /y y 20 sub def\n"
		    )
		)
	    )
	)
    	(beginning-of-file)
	(insert-string "clear frame\n"
			"(Available Fonts) framelabel\n"
			"canvas erasepage\n")
    	(end-of-file)
	(insert-string "/x 100 def\ngetwinsize /y exch def pop\n")
	(yank-buffer "*fonts2*")
	(insert-string "endcanvas endframe framemainloop\n")
    )
))
