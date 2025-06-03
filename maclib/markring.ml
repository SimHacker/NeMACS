;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;		Copyright (c) 1988 UniPress Software, Inc.
;			  mark rings, named marks			     ;
;			     transpose-regions				     ;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; 
; This file defines some nicer functions for marks, including making named
; marks (easily).  This does not generate any overhead for looking up names in
; an array or anything, it just sticks the "named mark" into the user's
; namespace as an array itself, and uses item 1 to keep track of the current
; place in the array.
; The only overhead generated is from the "execute-mlisp-string" function
; called fairly frequently in order to correctly de-reference the name of the
; array.  It is fairly quick.

;
; FUNCTIONS:
;   declare-new-mark	    Used internally only. Adds a mark
;			    onto the "top" of the ring.
;   zero-mark-ring	    Writes 0's over the entire ring.
;			    Good for a corrupted ring, esp.
;			    during debugging.
;   mark-to-mark-ring	    writes dot into the named mark ring
;   to-next-mark-in-ring    goes to next mark after current dot.
;   delete-mark-from-ring   removes mark that matches dot from ring.
;   order-mark-ring	    orders mark ring numerically (watch out!)
; 
;   transpose-regions	    transposes two regions defined by 3 marks & dot
; 
; 
;   named-mark		    puts a mark value into a global name
;
; Any of the above functions takes a prefix-argument to prompt for the
; ringname, otherwise, all actions default to "&SysMarkRing"
; (except named-mark, which takes a name)
; 
; VARIABLES:
;   &LastMarkRing	    Last Mark Ring referenced.
;   &RingSize		    Max size of ring.
;   &NamedMark		    Last referenced named mark
;   
;
; HISTORY
;
; {1}  15-Feb-88 Tp Brisco (brisco@unipress)
;	Created.
;


; Declare a global holder for the last mark-ring referenced.
; Easier for things like running down a ring of marks.
; Also, the default ring name is defined.

(setq-option-default &RingSize 20)

(declare-global
    &LastMarkRing
)

(if (! (is-bound &SysMarkRing))
    (progn 
	(setq-default &SysMarkRing (new-array &RingSize))
	(setq-array &SysMarkRing 1 2)
	(setq-default &SysMarkRingName "&SysMarkRing")
    )
)

;
; declare-new-mark:
; Just add the string passed in into the namespace.
; It is currently declared globally, this will allow
; for mark-rings across buffers and files, but it
; might cause namespace problems. The only real
; solution is to have "mark-to-global-mark-ring"
; and "mark-to-local-mark-ring", it should be easy
; enough to do, just by calling different
; declare-new-mark functions.
; 
(defun (declare-new-mark $name $nbuf
    (setq $name (arg 1 "mname"))
    (setq $nbuf
	(concat
	    "(declare-global " $name ")(setq "
	    $name " (new-array " &RingSize "))"
	    "(setq-array " $name " 1 2)"
    ))
    (execute-mlisp-string $nbuf)
))

;
; zero-mark-ring -- Zero out a mark-ring
; 
(defun (zero-mark-ring $zringname $size
    (if prefix-argument-provided
	(setq $zringname (arg 1 (concat ": zero-mark-ring named:" "("
				    &LastMarkRing ") ")))
	(setq $zringname &SysMarkRingName))
    (if (= $zringname "")
	(setq $zringname &LastMarkRing)
	(setq &LastMarkRing $zringname))
    (setq $size &RingSize)
    (while $size
	(execute-mlisp-string (concat 
				"(setq-array " $zringname " " $size " 0)"))
	(-- $size))
    (execute-mlisp-string
	(concat
	    "(setq-array " $zringname " 1 2)"))
    (novalue)
))

;
; mark-to-mark-ring -- Add "dot" to ring variable as a new value.
; If "variable" does not exist, then it will
; declare it globally (?) and then put it into there.
; We may wish to split this into two functions,
; "mark-to-global-mark-ring" and "mark-to-local-mark-ring" in order
; to try and save the user's sanity.
(defun (mark-to-mark-ring $ringname $flag $nub $adot
    (if prefix-argument-provided
	(setq $ringname
	   (arg 1 (concat ": mark-to-mark-ring named:" "(" &LastMarkRing ") ")))
	(setq $ringname &SysMarkRingName))
    (if (= $ringname "")
	(setq $ringname &LastMarkRing)
	(setq &LastMarkRing $ringname))
    (setq $flag 0)
    
    ; if an error is generated on an access, then declare it globally.
    (if (error-occurred
	    (execute-mlisp-string (concat "(= (array " $ringname " 1) 0)")))
	(progn 
	    (declare-new-mark $ringname)
	    (setq $flag 1)))
    
    ; Now, we have a real array.
    ; the next free element in the array is indexed
    ; by the first element of the array
    
    (setq $adot (dot))
    (execute-mlisp-string
	(concat
	    "(setq-array " $ringname " (array " $ringname " 1) "
	    "(dot))"))
    ; the extra " -1" surrounding everything is to return the correct
    ; number of elements in the array -- or "ring"
    (- (execute-mlisp-string
	   (concat
	       "(setq-array " $ringname " 1 (+ (array " $ringname
	       " 1) 1))")) 2)
))

;
; to-next-mark-in-ring -- Goto the next "mark" value in the ring
; that occurs after "dot"
; 
(defun (to-next-mark-in-ring $tnringname $nof $c $idx $max
    (if prefix-argument-provided
	(setq $tnringname
	    (arg 1
	      (concat ": to-next-mark-in-ring named:" "(" &LastMarkRing ") ")))
	(setq $tnringname &SysMarkRingName))
    (if (= $tnringname "")
	(setq $tnringname &LastMarkRing)
	(setq &LastMarkRing $tnringname))
    (setq $c (dot))
    (setq $idx 2)
    (setq $max (execute-mlisp-string
		   (concat "(array " $tnringname " 1)")))
    (while (& (< $idx $max)
	       (< (execute-mlisp-string
		      (concat "(array " $tnringname " " $idx ")"))
		   $c))
	(++ $idx))
    (if (| (& (= $idx $max)
	       (!= 0 (execute-mlisp-string
			 (concat "(array " $tnringname " " $max ")"))))
	    (< $idx $max))
	(goto-marker
	    (execute-mlisp-string
		(concat
		    "(array " $tnringname " " $idx ")")))
	(goto-marker
	    (execute-mlisp-string
		(concat
		    "(array " $tnringname " " 2 ")"))))
    $idx
))

;
; delete-mark-from-ring -- delete the current "mark" from the ring.
; User must be on mark. "to-next-mark-in-ring" will take a user to
; the next mark. This will delete the mark, and shift the rest down.
; 
(defun (delete-mark-from-ring $dmringname $cdot $dmflag $rcnt $icnt
    (if prefix-argument-provided
	(setq $dmringname
	    (concat
		(arg 1
		    ": delete-mark-from-ring named:" "(" &LastMarkRing ") " )))
	(setq $dmringname &SysMarkRingName))
    (if (= "" $dmringname)
	(setq $dmringname &LastMarkRing)
	(setq &LastMarkRing $dmringname))
    (setq $cdot (dot))
    (setq $dmflag 1)
    (setq $rcnt (execute-mlisp-string (concat "(array " $dmringname " 1)")))
    (setq $icnt 1)
    (while (& $dmflag $rcnt)
	(if (!= $cdot (execute-mlisp-string
			  (concat "(array " $dmringname " " $icnt ")")))
	    (progn 
		(-- $rcnt)
		(++ $icnt))
	    (setq $dmflag 0))
    )
    ; if ! $dmflag, then we have found the mark. else, we are not on one.
    (if (! $dmflag)
	(progn
	    (setq $rcnt (execute-mlisp-string
			    (concat "(array " $dmringname " 1)")))
	    (execute-mlisp-string
		(concat "(setq-array " $dmringname " 1 " (- $rcnt 1) " )"))
	    (++ $icnt)
	    (while (<= $icnt $rcnt)
		(execute-mlisp-string
		    (concat
			"(setq-array " $dmringname " " (- $icnt 1) " (array "
			$dmringname " " $icnt " ))"))
		(++ $icnt)
	    )
	)
	(error-message (concat
			   "Ring " $dmringname " not found"))
    )
))

;
; order-mark-ring - order a mark-ring numerically.
; Bubble sort - bleech.
; 
(defun (order-mark-ring $l $r $ll $rr $size $ring $flag $idx
    (if prefix-argument-provided
	(setq $ring (arg 1 (concat 
			       ": order-mark-ring named:"
			       "(" &LastMarkRing ") ")))
	(setq $ring &SysMarkRingName))
    (if (= "" $ring)
	(setq $ring &LastMarkRing)
	(setq &LastMarkRing $ring))
    (setq $size (execute-mlisp-string (concat 
					"(array " $ring " 1)")))
    (setq $size (- $size 1))  ; fixup for pointer
    (setq $flag 1)
    (setq $idx  2)
    (while $flag
	(setq $flag 0)
	(while (< $idx $size)
	    (setq $ll (execute-mlisp-string
			  (concat "(array " $ring " " $idx " )")))
	    (setq $l (+ $ll 0))
	    ; Need to put mark values into $ll and $rr in order to preserve
	    ; the variables during shifting. $r and $l are used for comparision
	    ; only.
	    (setq $rr (execute-mlisp-string
			  (concat "(array " $ring " " (+ $idx 1) " )")))
	    (setq $r (+ $rr 0))
	    
	    (if (> $l $r)
		(progn
		    (setq $flag 1)
		    (execute-mlisp-string (concat
					    "(setq-array " $ring " " $idx
					    " $rr)"))
		    (execute-mlisp-string (concat
					    "(setq-array " $ring " " (+ $idx 1)
					    " $ll)"))))
	    (++ $idx)
	)
	(setq $idx 2)
    )
))

;
; transpose-regions -- transpose arbitrary regions.
; Takes a mark ring, and uses the last series of marks
; as delimeters for the regions to be transposed.
; It will use the 3 previous marks, and current dot
; to delimit the 2 regions.
;

(defun (transpose-regions $tring $topring $m1 $m2 $m3 $m4 $one $two
    (if prefix-argument-provided
	(setq $tring
	    (arg 1
		(concat
		    ":transpose-regions marked by markring named ("
		    &LastMarkRing ") ")))
	(setq $tring &SysMarkRingName))
    (if (= "" $tring)
	(setq $tring &LastMarkRing)
	(setq &LastMarkRing $tring))
    (setq $topring
	(execute-mlisp-string (concat 
				"(array " $tring " 1)")))
    (-- $topring) ; point at last *used* space
    (setq $m3
	(execute-mlisp-string (concat 
				"(array " $tring " " $topring ")")))
    (setq $m2
	(execute-mlisp-string (concat 
				"(array " $tring " " (- $topring 1) ")")))
    (setq $m1
	(execute-mlisp-string (concat
				"(array " $tring " " (- $topring 2) ")")))
    (setq $m4 (dot))
    (set-mark)
    (goto-marker $m3)
    (setq $two (region-to-string))
    (erase-region)
    (goto-marker $m1)
    (set-mark)
    (goto-marker $m2)
    (setq $one (region-to-string))
    (erase-region)
    (goto-marker $m1)
    (insert-string $two)
    (goto-marker $m3)
    (insert-string $one)
    (novalue)
))


;
; Named Marks -- give a name to a mark
;
; Save a mark into a name in the user's global namespace.
; We may want to make "local" and "global" named marks.

(declare-global &NamedMark) ; the last referenced named mark
(declare-global &SysNamedMark)
(declare-global &SysNamedMarkName)
(setq &SysNamedMark (new-array &RingSize))
(setq &SysNamedMarkName "&SysNamedMark")

;
; named-mark -- set a named mark, or enter it into the namespace
; I use the name "named-mark" in anology with "mark".
; 
(defun (named-mark $mname $c
    (if prefix-argument-provided
	(setq $mname (arg 1 ":named-mark named:"))
	(setq $mname &SysNamedMarkName))
    (if (= "" $mname)
	(setq $mname &NamedMark)
	(setq &NamedMark $mname))
    (setq $c (dot
    ))
    ; It's probably quicker to redeclare the variable each
    ; time it is re-assigned to instead of generating the
    ; overhead of checking to see if an error is generated on
    ; a reference to it.
    (execute-mlisp-string
	(concat
	    "(declare-global " $mname ")(setq " $mname " $c)"))
    (concat $mname " ==> " $c " " (+ 0 $c))
))

(novalue)
