; accent.ml	Accent insertion package for Suns
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package allows you to attach accents to characters as you type them into
; the buffer.  This actually works by changing the code of the "basic"
; character to a code that represents that character with the accent.  This
; requires the special serif.r.8 font supplied with the Emacs distribution.
; 
; The accent insertion functions are bound to keys in the right-hand keypad
; on the Sun keyboard:
; 
;   R1	    insert-acute
;   R2	    insert-grave
;   R3	    insert-cedilla
;   R4	    insert-umlaut
;   R5	    insert-circumflex
;   R6	    insert-slash
;   R7	    insert-e
;   R9	    insert-tilde
;   R13	    insert-micron
;   R15	    flip-character

(defun (insert-cedilla
	   (if (= (preceding-char) 'C') (insert-string "\307")
	       (= (preceding-char) 'c') (insert-string "\347")
	       (error-message "You cant attach a cedilla accent to a "
		   (char-to-string (preceding-char)))
	   )
	   (backward-character)(delete-previous-character)
	   (forward-character)
       )
    (insert-acute
	(if (= (preceding-char) 'A') (insert-string "\301")
	    (= (preceding-char) 'E') (insert-string "\311")
	    (= (preceding-char) 'I') (insert-string "\315")
	    (= (preceding-char) 'O') (insert-string "\323")
	    (= (preceding-char) 'U') (insert-string "\332")
	    (= (preceding-char) 'Y') (insert-string "\335")
	    (= (preceding-char) 'a') (insert-string "\341")
	    (= (preceding-char) 'e') (insert-string "\351")
	    (= (preceding-char) 'i') (insert-string "\355")
	    (= (preceding-char) 'o') (insert-string "\363")
	    (= (preceding-char) 'u') (insert-string "\372")
	    (= (preceding-char) 'y') (insert-string "\375")
	    (error-message "You cant attach a acute accent to a " 
		(char-to-string (preceding-char)))
	)
	(backward-character)(delete-previous-character)
	(forward-character)
    )
    (insert-slash
	(if (= (preceding-char) 'O') (insert-string "\330")
	    (= (preceding-char) 'o') (insert-string "\370")
	    (error-message "You cant attach a slash accent to a " 
		(char-to-string (preceding-char)))
	)
	(backward-character)(delete-previous-character)
	(forward-character)
    )
    (insert-umlaut
	(if (= (preceding-char) 'A') (insert-string "\304")
	    (= (preceding-char) 'E') (insert-string "\313")
	    (= (preceding-char) 'I') (insert-string "\317")
	    (= (preceding-char) 'O') (insert-string "\326")
	    (= (preceding-char) 'U') (insert-string "\334")
	    (= (preceding-char) 'a') (insert-string "\344")
	    (= (preceding-char) 'e') (insert-string "\353")
	    (= (preceding-char) 'i') (insert-string "\357")
	    (= (preceding-char) 'o') (insert-string "\366")
	    (= (preceding-char) 'u') (insert-string "\374")
	    (error-message "You cant attach a umlaut accent to a " 
		(char-to-string (preceding-char)))
	)
	(backward-character)(delete-previous-character)
	(forward-character)
    )
    (insert-circumflex
	(if (= (preceding-char) 'A') (insert-string "\302")
	    (= (preceding-char) 'E') (insert-string "\312")
	    (= (preceding-char) 'I') (insert-string "\316")
	    (= (preceding-char) 'O') (insert-string "\324")
	    (= (preceding-char) 'U') (insert-string "\333")
	    (= (preceding-char) 'a') (insert-string "\342")
	    (= (preceding-char) 'e') (insert-string "\352")
	    (= (preceding-char) 'i') (insert-string "\356")
	    (= (preceding-char) 'o') (insert-string "\364")
	    (= (preceding-char) 'u') (insert-string "\373")
	    (error-message "You cant attach a circumflex accent to a " 
		(char-to-string (preceding-char)))
	)
	(backward-character)(delete-previous-character)
	(forward-character)
    )
    (insert-grave
	(if (= (preceding-char) 'A') (insert-string "\300")
	    (= (preceding-char) 'E') (insert-string "\310")
	    (= (preceding-char) 'I') (insert-string "\314")
	    (= (preceding-char) 'O') (insert-string "\322")
	    (= (preceding-char) 'U') (insert-string "\331")
	    (= (preceding-char) 'a') (insert-string "\340")
	    (= (preceding-char) 'e') (insert-string "\350")
	    (= (preceding-char) 'i') (insert-string "\354")
	    (= (preceding-char) 'o') (insert-string "\362")
	    (= (preceding-char) 'u') (insert-string "\371")
	    (error-message "You cant attach a grave accent to a " 
		(char-to-string (preceding-char)))
	)
	(backward-character)(delete-previous-character)
	(forward-character)
    )
    (insert-e
	(if (= (preceding-char) 'A') (insert-string "\306")
	    (= (preceding-char) 'a') (insert-string "\346")
	    (error-message "You cant attach a e accent to a " 
		(char-to-string (preceding-char)))
	)
	(backward-character)(delete-previous-character)
	(forward-character)
    )
    (insert-micron
	(if (= (preceding-char) 'A') (insert-string "\305")
	    (= (preceding-char) 'a') (insert-string "\345")
	    (error-message "You cant attach a micron accent to a " 
		(char-to-string (preceding-char)))
	)
	(backward-character)(delete-previous-character)
	(forward-character)
    )
    (insert-tilde
	(if (= (preceding-char) 'A') (insert-string "\303")
	    (= (preceding-char) 'N') (insert-string "\321")
	    (= (preceding-char) 'O') (insert-string "\325")
	    (= (preceding-char) 'a') (insert-string "\343")
	    (= (preceding-char) 'n') (insert-string "\361")
	    (= (preceding-char) 'o') (insert-string "\365")
	    (error-message "You cant attach a tilde accent to a " 
		(char-to-string (preceding-char)))
	)
	(backward-character)(delete-previous-character)
	(forward-character)
    )
)
(defun (flip-character
	(if (= (preceding-char) 's') (insert-string "\247")
	    (= (preceding-char) 'u') (insert-string "\265")
	    (= (preceding-char) 'p') (insert-string "\266")
	    (= (preceding-char) '?') (insert-string "\277")
	    (= (preceding-char) 't') (insert-string "\336")
	    (= (preceding-char) 'b') (insert-string "\337")
	    (= (preceding-char) '!') (insert-string "\241")
	    (= (preceding-char) 0247) (insert-string "s")
	    (= (preceding-char) 0265) (insert-string "u")
	    (= (preceding-char) 0266) (insert-string "p")
	    (= (preceding-char) 0277) (insert-string "?")
	    (= (preceding-char) 0336) (insert-string "t")
	    (= (preceding-char) 0337) (insert-string "b")
	    (= (preceding-char) 0241) (insert-string "!")
	    (error-message "Can't flip a " (char-to-string (preceding-char))))
	(backward-character)
	(delete-previous-character)
	(forward-character)
    )
)

; Sun 2/120 & 3/160 bindings
; 
(bind-to-key "insert-acute"	    "\e[208z"); R1
(bind-to-key "insert-grave"	    "\e[209z"); R2
(bind-to-key "insert-cedilla"	    "\e[210z"); R3
(bind-to-key "insert-umlaut"	    "\e[211z"); R4
(bind-to-key "insert-circumflex"    "\e[212z"); R5
(bind-to-key "insert-slash"	    "\e[213z"); R6
(bind-to-key "insert-e"		    "\e[214z"); R7
(bind-to-key "insert-tilde"	    "\e[216z"); R9
(bind-to-key "insert-micron"	    "\e[220z"); R13
(bind-to-key "flip-character"	    "\e[222z"); R15

