; makemake.ml	generate makefile by scanning C source files
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; SYNOPSIS
;
;  generate-make-file    generate a makefile based on the source code files.
;
; DESCRIPTION
;
;  generate-make-file  takes 3 (mandatory) arguments. A `target executable',
;		    a `makefile name', and a list of C source files.
;		    generate-make-file then passes this information to the
;		    program "maketd" with the syntax:
;	        maketd -a -mMAKEFILENAME -TTARGETEXEC <C source list> OPTFLAGS
;		    ( OPTFLAGS are optional flags passed to `cc' ),
;		    maketd then examines the source files to generate a
;		    dependency list, and generates a makefile based on the
;		    dependency list.
;
;		    generate-make-file uses "execute-shell-command" to run
;		    the maketd program. A window will pop up to show
;		    any errors that may have occurred.
;
; SYNOPSIS
;
; generate-make-file	not bound to a key, asks for flags (offering the
;			previous ones first) and filenames, and then generates
;			a makefile based on the C source code passed to it.
;
; VARIABLES
;
;  @MakeMP		where the executable resides
;
;  @MakeTargetFlags	flag to specify the `target' executable.
;			Default = "a.out" (what else?)
;
;  @MakeMPFlags		flags to specify where included files can be
;			found.
;			
;  @MakeMPAddtlFlags	flags to be passed down to cc/cpp. This is where you
;			specify the "-I" flag for inclusion (see man cpp)
;			Default = ""
;			Can get it asked for by providing a prefix argument
;			to the call to "generate-make-file". Or, they can
;			be included in @MakeMPFlags. Default is
;			"-I /usr/include".
;  
;  @MMPSourceFiles	the `remembered' list of C source files.
;
;  @MMPMakefile		the `remembered' name of the makefile.
;
;  @MMPTarget		the `remembered' name of the executable to generate
;			the makefile for.
;
; HISTORY
;   {1}	23-Feb-88 Tp Brisco (brisco@unipress)
;	Created, as well as making trivial but significant changes to
;	the "mdep" program to include a target executable, and
;	dummy checks for filename extensions.
;


(setq-option-default @MakeMP (concat emacs-library-directory "mdep"))
(setq-option-default @MakeTargetFlags " -T")	; -T *must* end string. Syntax
						; is -TTARGET - no space.
(setq-option-default @MakeMPInclude "-r -I/usr/include ")
					    ; where to look for files
					    ; or -D define's for
					    ; proper file inclusion.
(declare-buffer-specific
    @MMPSourceFiles
    @MMPMakefile
    @MMPTarget
)

(defun (generate-make-file $stat
    (if (interactive)
	(progn 
	    (push-back-string (if (= @MMPMakefile "")
				  "Makefile"
				  @MMPMakefile))
	    (setq @MMPMakefile (get-tty-file ": Make Makefile named: "))
	    (push-back-string (if (= @MMPSourceFiles "")
				  (file-leaf-name (current-file-name))
				  @MMPSourceFiles))
	    (setq @MMPSourceFiles (get-tty-string "_on source files named: "))
	    (push-back-string (if (= @MMPTarget "")
				 "a.out"
				 @MMPTarget))
	    (setq @MMPTarget (get-tty-string "_target executable: "))
	    (if prefix-argument-provided
		(progn
		    (push-back-string @MakeMPInclude)
		    (setq @MakeMPInclude
			(get-tty-string 
			    "_additional flags (such as cpp flags): "
			)
		    )
		)
	    )
	)
	(progn
	    (setq @MMPMakefile (arg 1))
	    (setq @MMPSourceFiles (arg 2))
	    (setq @MMPTarget (arg 3))
	    (if prefix-argument-provided
		(setq @MakeMPInclude (arg 4))
	    )
	)
    )
    ; Check the status of file @MMPMakefile. Make sure that
    ; #1 - it exists (maketd will barf if not)
    ; #2 - it is writable.
    ; Abort with error if makefile exists but is not writable.
    ; If makefile does not exist, the create a null one.
    (setq $stat (file-exists @MMPMakefile))
    (if (= 0 $stat)
	(progn
	    (set-mark)
	    (append-region-to-file @MMPMakefile))
	(> 0 $stat)
	(progn
	    (error-message "Cannot write " @MMPMakefile " (" $stat ")")))
    (execute-shell-command
	(concat	@MakeMP @MakeTargetFlags @MMPTarget " "
		@MakeMPInclude " "
		@MMPSourceFiles " > " @MMPMakefile
	)
	"*MMP-output*")
    (if (interactive)
	(message 
	    "To create an executable, use " (how-to-invoke "compile-it")))
))
