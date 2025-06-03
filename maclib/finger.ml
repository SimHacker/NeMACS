; finger.ml	extract a full name correctly from a finger entry
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package defines the finger-name function, which converts the user's
; full name from the format commonly found in Unix passwd file entries (see
; the function users-full-name) into a more likely rendition of their name.
; Many systems (especially bsd Unix) store the user's full name as the first
; one of several comma-separated fields.  finger-name extracts everything up
; to the first comma, if any, and replaces & in the string with the user's
; login name.
;
;SYNOPSIS
;
;   finger-name	    return user's full name as a string
;
;DESCRIPTION
;
; The users-full-name function can  give confusing  results if Emacs
; is configured to use the gecos field and that  field is  formatted as a
; finger database  (i.e.    with full  name as  the first  one of several
; comma-separated fields).  This often happens on BSD UNIXes.
; The  finger-name function  defined here  solves this  problem.  It
; stops collecting characters for the user's name on a comma, if there is
; one.  It also does the &-substitution defined in finger.  
;
;SEE ALSO
;
;   finger(1)
;
;HISTORY
;  {2}	10-Oct-85  Steve Barber at Rabbit Software
; 	Fixed bug where & expansion didn't occur in last
; 	position before a comma. Also fixed so it won't 
; 	capitalize a capital letter.
;
;  {1}	11-Jul-84  Eric S. Raymond at Rabbit Software
;	Created.
;-------------------------------------------------------------------------

(defun (toupper $c
	(setq $c (arg 1 "Character: "))
	(if (& (> $c 96) (< $c 123))
	    (setq $c (- $c 32)))
	$c))

(defun (finger-name	$i $fname $lname
	(setq $fname (users-full-name))
	(setq $lname (users-login-name))
	(setq $i 1)
	(while (& (<= $i (length $fname)) (!= (substr $fname $i 1) ","))
	    (if (= (substr $fname $i 1) "&")
		(setq $fname
		    (concat
			(substr $fname 1 (- $i 1))
			(char-to-string (toupper (string-to-char $lname)))
			(substr $lname 2 -1)
			(substr $fname (+ $i 1) (- $i))
		    )
		)
	    )
	    (++ $i)
	)
	(if (= (substr $fname $i 1) ",")
	    (setq $i (- $i 1)))
	(substr $fname 1 $i)
    )
)

; finger.ml ends here ----------------------------------------------------
