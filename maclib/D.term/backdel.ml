;---------------------------------------------------------------------------
; backdel.ml	 set up backspace for deletion
; 
;		Copyright (c) 1988 UniPress Software, Inc.
; 
;SYNOPSIS
;   Binds functions that had been bound to DEL to backspace.
;
;KEYBINDINGS
;
;DESCRIPTION
;   If your terminal has its backspace key more conveniently placed
;   than its DEL key you may want to use backspace where you would
;   have otherwise used DEL.  This package tries to set this up for you.
;   It will bind the functions that had been bound to sequences including
;   DEL to corresponding sequences using backspace instead.
;
;SEE ALSO
;   xonxoff.ml
;
;BUGS
;   This scheme is messy because it assumes it knows which keys you
;   are using for prefix characters.
;
;HISTORY
; {1}	21-Jun-85  Mike Gallaher (mg) at Unipress
;	Created.
;
;----------------------------------------------------------------------

      (bind-to-key "delete-previous-character"	"\^H")
      (bind-to-key "delete-previous-word"	"\e\^H")
      (bind-to-key "kill-to-beginning-of-sentence" "\^X\^H")

