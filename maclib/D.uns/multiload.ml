; precompile.ml	    compile mlisp libraries
;
; This library is UNSUPPORTED - it is not guaranteed to work.
; 
;		Copyright (c) 1989 UniPress Software, Inc.
; 
; This is done during installation to pre-compile MLisp libraries.
;
(defun (compile-libraries	$files
    (setq $files
	(arg 1 ": compile-libraries (names, wildcard ok) "))
    (pop-to-buffer "*compiled libraries*"
	(erase-buffer)
	(set-mark)
	(insert-string $files)
	(filter-region (concat
	    "cd " emacs-library-directory "maclib; ls `cat`"
	))
	(for-each-line-in-buffer
	    (save-excursion
		(error-occurred (compile-library %word))
		(sit-for 0)
	    )
	)
    )
))
