; From: reed!agb (Alexander G. Burchell)
; Subject: ROT13 functions for Gosling EMACS
; Date: 21 Nov 85 06:15:29 GMT
; 
; 	Here is some fun and useful code for Gosling EMACS.  To use it,
; just get in your file, and either set the mark at the start of the text
; to be rotated (usually ^@), then go to the end of it and use "rot13-region".
; Or, you may rotate the entire buffer with "rot13".
; 
; Have Fun!			    Alexander G. Burchell
; 						
; UUCP:	..!{decvax,ucbvax,hplabs,ihnp4,zehntel}!tektronix!reed!agb
; MAIL:	Box 172, Reed College, 3203 SE Woodstock Dr., Portland OR 97202

(defun
   (rot13 odot
	  (setq odot (dot))
	  (message "Rotating buffer")
	  (sit-for 0)
	  (beginning-of-file)
	  (set-mark)
	  (end-of-file)
	  (rot13-region)
	  (goto-character odot))
   (rot13-region
	  (filter-region "tr A-Za-z N-ZA-Mn-za-m")
	  (message "done"))
)
