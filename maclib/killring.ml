; KillRing.ml -- killing/copying/yanking to/from rings.
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; SYNOPSIS:
; This uses an array to keep track of the last &KillRingSize kills
; in a "ring" configuration - i.e. when a kill kills up the array,
; all other kills are slid down and the new one is entered at the top.
; So there will always be (at least) the last &KillRingSize kills
; in the array.
;
; **
; ** Warning: reloading this file will cause the KillRing to be 
; ** re-initialized, thus blowing away all previous kills.
; **
;
; VARIABLES:
;   &KillRing	     -- holds the array of kills.
;   &KillRingSize    -- size of the kill ring.
;   &PreviousKill    -- the index of the last kill. Used for yanks
;   
; FUNCTIONS:
;   AddToRing	     -- 
;			the base function of the kills/copies. It
;		        adds the string passed to it appropriately
;		        into the "ring" (array). It does the sliding
;		        down of elements and sets &PreviousKill for
;		        yank to use.
;   kill-to-killring -- 
;			copies a region to a string, erases the region,
;		        and then hands to string to AddToRing to be
;		        added to the ring.
;   copy-to-killring --
;			copies a region to a string, and then hands
;			the string to AddToRing to be added to the ring.
;   yank-last-kill-from-killring --
;			attempts to yank only the last kill from the
;			ring. It will not effect subsequent yanks.
;   yank-from-killring --
;			attempts to yank the most previous kill from
;			the ring into the current buffer. Successive
;			yanks move backward in the killring. When
;			the 1'st element is reached, it wraps around
;			to the highest numbered kill in the ring.
;			It tries to be smart about reaching back in
;			order to cut down the searching time.
;
; OTHER FUNCTIONS:  (wrapper functions)
;   KillRingSetUp
;			sets up keybindings to look like "normal"
;			kill operators. Except, all kills go via
;			the rings. Uses functions from below
;			and above. Any additional suggestions for
;			bindings and/or new functions are welcome.
;   killring-to-end-of-line
;			sets the region from dot to EOL.
;   killring-to-end-of-word
;			sets the region from dot to EOW.
;   killring-current-line
;			kills entire current line to killring
;   killring-to-beginning-of-sentence
;			kills from dot to BOS to killring
;   killring-to-end-of-sentence
;			kills from dot to EOS to killring
;   killring-comment-line
;			kills comment on current line to killring
;   killring-to-pos
;			reads a command keystroke, kills from
;			dot to whereever that command leaves
;			dot to killring.
;
; KEYBINDINGS ( from KillRingSetUp )
;    kill-to-killring			^W
;    copy-to-killring			ESC-W
;    yank-last-kill-from-killring	^Y
;    yank-from-killring			ESC-Y
;    killring-to-end-of-line		^K
;    killring-to-end-of-word		ESC-D
;    killring-to-beginning-of-sentence	ESC-^K
;    killring-to-end-of-sentence	^X-^?
;    killring-comment-line		ESC-^K
;
;  The Key bindings are meant to seem as similiar to the kill
; methods that the user is used to -- i.e. the kill-buffer concept
; of killing regions.
; 
; HISTORY
;
;  {1}  15-Feb-88 Tp Brisco (brisco@unipress)
;	Created.
;


(declare-global &KillRing)
(declare-global &KillRingSize)
(declare-global &PreviousKill)
(setq-default &KillRingSize 20)
(setq &KillRing (new-array &KillRingSize))

;
; AddToRing -- add a "string" to the kill ring.
; 
(defun (AddToRing   $str $size $idx
    (setq $str (arg 1 ":Foobar?:"))
    (setq $size &KillRingSize)
    (setq $idx 1)
    
    ; First, look for an empty slot.
    (while (& (<= $idx &KillRingSize)
	       (!= "" (array &KillRing $idx)))
	(++ $idx))
    
    ; If $idx < &KillRingSize, then we have an
    ; open slot, otherwise, shift everything
    ; down one.
    (if (<= $idx &KillRingSize)
	(progn 
	    (setq-array &KillRing $idx $str)
	    (setq &PreviousKill $idx))
	(progn
	    (setq $idx 1)
	    (while (< $idx &KillRingSize)
		(setq-array &KillRing $idx
		    (array &KillRing (+ $idx 1)))
		(++ $idx))
	    (setq-array &KillRing &KillRingSize $str)
	    (setq &PreviousKill &KillRingSize)))
))
	    

;
; kill-to-killring -- kill regions to a ring
; -- named killrings?
; 
(defun (kill-to-killring $Str
    (setq $Str (region-to-string))
    (erase-region)
    (AddToRing $Str)
    (novalue)
))

;
; copy-to-killring -- copy a region to a ring
; 
(defun (copy-to-killring $Str
    (setq $Str (region-to-string))
    (AddToRing $Str)
    (novalue)
))

;
; yank-last-kill-from-killring -- use only the last kill
; from the killring. does not alter subsequent yanks.
;
(defun (yank-last-kill-from-killring
    (insert-string (array &KillRing &PreviousKill))
))

;
; yank-from-killring -- make successive yanks
; from the kill ring.
; 
(defun (yank-from-killring $lastkill $i
    ; wrap around on zero'th kill
    (if (! &PreviousKill)
	(if (!= "" (array &KillRing &KillRingSize))
	    (setq &PreviousKill &KillRingSize)
	    (progn
		(setq &PreviousKill 1)
		(while (& (<= &PreviousKill &KillRingSize)
			   (!= (array &KillRing &PreviousKill) ""))
		    (++ &PreviousKill))
		(-- &PreviousKill))))  
    (insert-string (array &KillRing &PreviousKill))
    (-- &PreviousKill)
))


;
; killring-to-end-of-line
; Kills from dot to EOL
; 
(defun (killring-to-end-of-line $c
    (setq $c (dot))
    (set-mark)
    (end-of-line)
    (if (= (dot) $c)
	(delete-next-character)
	(kill-to-killring))
))

;
; killring-to-end-of-word
; Kills from dot to EOW
; 
(defun (killring-to-end-of-word
    (set-mark)
    (end-of-word)    
    (kill-to-killring)
))

;
; killring-current-line
; Kills from BOL to EOL
;
(defun (killring-current-line $c
    (beginning-of-line)
    (set-mark)
    (setq $c (dot))
    (end-of-line)
    (if (= $c (dot))
	(delete-next-character)
	(kill-to-killring))
))

;
; killring-to-beginning-of-sentence
; Kills from dot to BOS.
; 
(defun (killring-to-beginning-of-sentence
    (set-mark)
    (backward-sentence)
    (kill-to-killring)
))

;
; killring-to-end-of-sentence
; Kills from dot to EOS
; 
(defun (killring-to-end-of-sentence
    (set-mark)
    (forward-sentence)
    (kill-to-killring)
))

;
; killring-comment-line
; Delete the comment on the current line to the killring
; 
(defun (killring-comment-line $krcl-go-for-it
    (save-restriction
	(mark-line)
	(narrow-region)
	(setq $krcl-go-for-it
	    (| (! (error-occurred (re-search-forward comment-begin-re)))
		(sense-dot-in-comment)
	    )
	)
    )
    (if (& $krcl-go-for-it (mark-comment))  ; A Test Comment!
	(progn
	    (kill-to-killring)
	    (delete-white-space)
	)
    )
))
	    
;
; killring-to-pos
; Reads a command keystroke, kills from dot to whereever that command
; leaves dot, something like the vi 'd' command
; 
(defun (killring-to-pos
    (push-mark)
    (pass-prefix-argument
	(funcall
	    (binding-of-key (get-tty-keys ""))))
    (kill-to-killring)
    (pop-mark)
))

;
; KillRingSetUp -- setup bindings for kill rings.
; Setup ring operations to look "normal" -- i.e.
; user shouldn't notice any difference, except
; yanks will be nicer.
;
(defun (KillRingSetUp
    (bind-to-key "kill-to-killring"		    "\^W")
    (bind-to-key "copy-to-killring"		    "\ew")
    (bind-to-key "yank-last-kill-from-killring"	    "\^Y")
    (bind-to-key "yank-from-killring"		    "\ey")
    (bind-to-key "killring-to-end-of-line"	    "\^K")
    (bind-to-key "killring-to-end-of-word"	    "\ed")
    (bind-to-key "killring-to-beginning-of-sentence"  "\e\^k")
    (bind-to-key "killring-to-end-of-sentence"	    "\^x\^?")
    (bind-to-key "killring-comment-line"	    "\e\^k")
))

(novalue)
