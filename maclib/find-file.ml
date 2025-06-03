; find-file.ml	defines an ITS-Emacs-style find-file and switch-to-buffer
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
;SYNOPSIS
; 
; find-file			ITS style find-file, uses sticky default
; its-switch-to-buffer		ITS style buffer switching
; expand-inline-filename	uses completion to type filename into buffer
; 
;KEYBINDINGS
;
; find-file			^X-^F
; its-switch-to-buffer		^X-b
; 
;DESCRIPTION
; 
; find-file edits the given file in a new buffer.  If invoked
; interactively, it asks for the file name in the minibuffer.  The
; directory part of the file name defaults to the directory of the file
; that the buffer is currently looking at.  It shows that default in the
; minibuffer, as if you had typed it.  To get a file in the default
; directory, just finish typing the rest of its name.  If you don't like
; the path you're presented with, use ^W to erase components, or ^U to kill
; the whole thing.  ESC and SPACE complete the pathname as far as possible.
; If pop-up-windows is true, pops up a new window to look at the file,
; otherwise uses the current window.
;
; expand-inline-file-name prompts for the name of the file, so you can type
; it in using completion and '?' help, and inserts the expanded name into
; the current buffer.  If you have typed part of the filename into the
; buffer already, it will type that part of the name for you, and remove it
; from the buffer.
; 
;----------------------------------------------------------------------


(defun (find-file	$new-file $defaults-simulate-typein
    (setq $defaults-simulate-typein defaults-simulate-typein)
    (setq defaults-simulate-typein 1)
    (setq $new-file

	; Use file-name-arg here if you want the current file's directory
	; (which may not always be the current working directory) to appear as
	; the default typein, even if you type ^U SPACE.
	; 
	; Use the push-back-string/get-tty-file code if you want the current
	; file's directory to appear as the *initial* default, which will be
	; replaced by the current working directory if you type ^U SPACE.
	; This gives more flexibility with fewer keystrokes.
	; 
;	(file-name-arg 1 ": find-file " 
;	    (file-directory-name (current-file-name))
;	)
 	(if (interactive)
 	    (progn
 		(push-back-string  (file-directory-name (current-file-name)))
 		(get-tty-file ": find-file ")
 	    )
 	    (arg 1)
 	)
    )
    (setq defaults-simulate-typein $defaults-simulate-typein)

    ; if buffer has associated file:  present same path, put file in other
    ; window if buffer has no file:  present working directory, put file in
    ; same window
    ; 
    (if (& (< (window-height) split-height-threshold) ;not split window..
	    (! (length (current-file-name)))) ;...& in buffer w/out file?
	(next-window)			;then switch so switch back
    )
    (visit-file $new-file)
    (novalue)
))

(defun (expand-inline-file-name	    $part
    (save-excursion
	(push-mark)
	(while (& (! (bolp))
		  (|  (= (preceding-char) '$')
		      (= "w" (get-syntax-entry "file-name" (preceding-char)))
		      (>= (preceding-char) 'A')
		      (&    (>= (preceding-char) '.')
			    (<= (preceding-char) '9')
		      )
		  )
	       )
	    (backward-character)
	)
	(setq $part (region-to-string))
	(erase-region)
	(pop-mark)
    )
    (push-back-character ' ')	; so get-tty-file will print the default
    ; this should really use simulate-minibuf-input...
    (push-back-string $part)
    (insert-string (get-tty-file ": expand-inline-file-name ") " ")
))


