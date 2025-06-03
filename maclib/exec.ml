; exec.ml   executes mlisp functions given on command line
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package allows calls to mlisp code on the command line that invoked
; Emacs.
;
;DESCRIPTION
; Calls are of the form:
;
;	emacs -lexec.ml '+<mlisp call>' ... <file> ...
;
; For example:
;
;	emacs -lexec.ml '+(end-of-file)' '+(search-reverse "defun")' file.l
;
; The mlisp function calls are executed in the order specified on
; the calling line.
;
; Copyright 1983, University of Maryland, College Park

(progn exec-str $i $char
    (setq $i 1)
    (setq exec-str "(progn ")
    (while (< $i (argc))
	(setq $char (substr (argv $i) 1 1))
	(if (= "+" $char) (setq exec-str
			    (concat exec-str (substr (argv $i) 2 999999)))
	    (!= "-" $char) (error-occurred (visit-file (argv $i))))
	(++ $i)
    )
    (setq exec-str (concat exec-str ")"))
    (execute-mlisp-string exec-str)
)
