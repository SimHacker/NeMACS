; debug.ml	MLisp debugging routines, single-step-handler
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This implements the MLisp debugger subsystem.  It is a dynamic subsystem
; -- it temporarily takes over the buffer in which it is running, and may
; even make other buffers visible.  Commands typed at the window are
; interpeted by the debugger subsystem rather than the buffer's normally
; active subsystem.
; 
;
;SYNOPSIS
;   debug		    toggle compiler's debugging-info generation
;
;   show-error		    visit MLisp source line where last error occurred
;
;   single-step-handler	    interactive debugger for MLisp execution
;
;DESCRIPTION
;
; debug		    	Toggles the variable compile-mlisp-debugging-hooks,
; 			which must be non-zero to cause debugging
; 			information to be kept for each MLisp package
; 			loaded thereafter.
;
; show-error		visits the file where the last mlisp error occurred
; 			and places the cursor at the point of the error.
;
; single-step-handler	This is not a user-callable function.  It is called
; 			by the internals of the MLisp interpreter just
; 			before it evaluates a statement when the variable
;			single-step is turned on.  This function sets the
; 			modeline of the current buffer to indicate
; 			single-step mode, and interprets single-step
; 			commands read from the keyboard.
;
; To use the debugging facility on MLisp code, that code must have been
; compiled (i.e., loaded) when the variable compile-mlisp-debugging-hooks
; was nonzero.  You can invoke the function "debug" to toggle and display
; its value.  Merely loading the package with debugging on does not cause
; anything special to happen when the code is executed; you must first enable
; single-stepping to step through the code.  There are three ways to enable
; single-stepping:
;   -	invoke step-through with the name of a function you want to step
; 	through.  Whenever the function is invoked thereafter, the
; 	single-step handler will be called.  To disable the stepping on
; 	subsequent calls, invoke don't-step-through with the function name.
;   -	set the variable single-step yourself.  If single-step is on, the
;   	single-step handler will be invoked before each MLisp statement is
;   	executed.  step-through is really just a way to arrange to have the
;	interpreter turn on single-step when the function is executed.
;
; If you need to step through only part of an MLisp function you can (setq
; single-step 1) anywhere within that function.  This will start single
; stepping from that point on.  When the function is done "single-step"
; will be reset to the value it had before the function was invoked, which
; is normally 0.  Of course, you can always reset "single-step" at any time
; inside the function by saying (setq single-step 0).
;
;
;HISTORY
; {7}	04-Feb-87	Devon@AI made it use #keymap-dispatch-on-input

(defun (debug
    (#enter-minor-mode "compile-mlisp-debugging-hooks")
    (message
	"Packages that you load from now on "
	(if compile-mlisp-debugging-hooks "will" "won't")
	" be debuggable"
    )
))

(defun (show-error $fn $p
    (setq $fn (break-file-name))
    (setq $p (break-character-position))
    (if (= $fn "")
	(message "The last error wasn't from an MLisp function.")
	(progn
	    (visit-file $fn)
	    (widen-region)
	    (goto-character $p)))
    (novalue)
))

; the 'c' single-step command does not work because it must be able to turn
; off single-stepping.  The MLisp interpreter currently always reverts
; single-step to the value it had before the handler was executed, so the
; handler itself cannot set single-step and have it stick.  This will have
; to wait until a future release to get fixed.
;
(defun	(single-step-handler
	    $ssh-file $ssh-pos $ssh-ldot
	    $ssh-lmark $ssh-action
    (setq $ssh-ldot (dot))
    (if (error-occurred (setq $ssh-lmark (mark)))
	(setq $ssh-lmark -1))
;    (switch-to-frame (current-frame)
	(save-excursion $omode
	    (setq $omode mode-line-format)
	    (setq $ssh-file (break-file-name))
	    (setq $ssh-pos (break-character-position))
	    (if (buffer-exists $ssh-file)
		(pop-to-buffer $ssh-file)
		(visit-file $ssh-file))
	    (setq mode-line-format " %[(Single stepping) buffer: %b %] ")
	    (goto-character $ssh-pos)
	    (save-input-redirection
		(#keymap-dispatch-on-input "@single-step-keymap"
		    (if expert-user "Single Step: "
				"Single Step: (Type ? for help) ")
		    (current-window)
		    1))
	    (setq mode-line-format $omode))
	; action code $ssh-action has been set to one of the following:
	;    1 = step through this statement
	;    0 = step over this statement
	;   -1 = turn off single stepping, continue
	;   -2 = turn off single stepping, abort
	;        step up to this statement''s caller
	(if (= -1 $ssh-action)	; stop stepping, continue
	    (progn
		  (message "Exiting single-step mode, continuing program.")
		  (setq single-step 0))
	    (= -2 $ssh-action)	; stop stepping, abort
	    (error-message "Exiting single-step mode, aborting program.")
	    $ssh-action		; step through
	    (if prefix-argument-provided
		(provide-prefix-argument prefix-argument
		    (&step-through-arg-1))
		(&step-through-arg-1))
	    ; must be zero		; step over
	    (if prefix-argument-provided
		(provide-prefix-argument prefix-argument (arg 1))
		(arg 1)
	    )
	)
;    )
))

;----------------------------------------------------------------------
; debugger subsystem commands bound to keys
;----------------------------------------------------------------------
; #keymap-dispatch-on-input should take care of this
;(defun (#ssh-meta
;    (#push-back-meta-command)
;))

(defun (#ssh-line-0
    (line-to-top-of-window)
))

(defun (#ssh-scroll-1
    (scroll-one-line-up)
))

(defun (#ssh-edit
    (save-excursion (recursive-edit))
))

(defun (#ssh-step-down
    (setq $ssh-action 1)
    (#subsys-end)
))

(defun (#ssh-step-over
    (setq $ssh-action 0)
    (#subsys-end)
))

(defun (#ssh-step-continue
    (setq $ssh-action -1)
    (#subsys-end)
))

(defun (#ssh-step-up
    (message "can't step up because my brain hurts")
    (#subsys-again)
))

(defun (#ssh-quit
    (setq $ssh-action -2)
    (#subsys-end)
))

(defun (#ssh-unknown-command
    (message "Invalid single-step command - type '?' for help")
    (beep)
))

(defun (#ssh-show-point
    (save-excursion
	(pop-to-buffer $ssh-ldot)
	(goto-character $ssh-ldot)
	(message-for 10 "Dot is here.  [Type V to view value of variable]"))
))

(defun (#ssh-show-dot
    (save-window-excursion
	(pop-to-buffer $ssh-ldot)
	(goto-character $ssh-ldot)
	(message-for 10 "Dot is here."))
))

(defun (#ssh-show-mark
    (if (< $ssh-lmark 0)
	(message-for 10 "Mark not set.")
	(save-window-excursion
	    (pop-to-buffer $ssh-lmark)
	    (goto-character $ssh-lmark)
	    (message-for 10 "Mark is here.")))
))

(defun (#ssh-value  
;    (error-occurred
	(temp-use-buffer (concat $ssh-ldot) $v
	    (setq $v (get-tty-variable ": view variable "))
	    (message-for 20 $v " = " (execute-mlisp-string $v))
	)
;    )
))

(defun (#ssh-help
    (use-typeout-window "*debug-help*"
	(insert-string
"You are in single-step mode.  Type one of the following characters:\n"
"    <space>	step into next statement\n"
"    s		step over next statement\n"
;"    u		step up to next statement's caller\n"
;"    c		continue program, stop single-stepping\n"
"    ^G or q	abort program, stop single-stepping\n"
"    d		show position of dot\n"
"    m		show position of mark\n"
"    ^R		enter recursive edit\n"
"    v		view value of variable\n"
"    ? or ^_	display this message\n"
	)
	(beginning-of-file)
    )
    (delete-buffer "*debug-help*")
))


;----------------------------------------------------------------------
; Load time initialization 
;----------------------------------------------------------------------

; local map should accept meta-digits to ease scroll control and perhaps
; eventually other commands will want arguments as well, for instance we
; might want to be able to step n at a time, or step up n levels.

(define-keymap "@single-step-keymap" "#ssh-unknown-command")
(use-local-map "@single-step-keymap"
    (local-bind-to-key "#ssh-line-0"			"!")
    (local-bind-to-key "#ssh-scroll-1"			"\^Z")
    (local-bind-to-key "#ssh-show-dot"			"p" "d" "l")
    (local-bind-to-key "#ssh-show-point"		"p")
    (local-bind-to-key "#ssh-step-up"			"u")
    (local-bind-to-key "#ssh-show-mark"			"m")
    (local-bind-to-key "#ssh-edit"			"r" "\^R")
    (local-bind-to-key "#ssh-value"			"v")
    (local-bind-to-key "#ssh-step-down"			" ")
    (local-bind-to-key "#ssh-step-over"			"s")
    (local-bind-to-key "#ssh-step-continue"		"c")
    (local-bind-to-key "#ssh-step-up"			"u")
    (local-bind-to-key "#ssh-quit"			"q" "\^G")

    ; Since the debugger subsystem doesn't really have a single associated
    ; buffer (as is its right as a dynamic subsystem), we can't use
    ; set-point-help-hook.  Perhaps we really want a global "dynamic" help action that
    ; would override the others?
    ;
    (local-bind-to-key "#ssh-help"			"?")
    (local-rebind "#ssh-help"	"point-help"		#help-key)
)

; full-stack-trace generates a listing of the MLisp call stack in the buffer
; *stack-trace*.
; The listing is annotated with MLisp arguments and prefix arguments.
; The listing is not displayed; use dump-stack-trace to see it.
; 
(defun (full-stack-trace
    (temp-use-buffer "*stack-trace*"
	(dump-stack-trace)
	(beginning-of-file)
	(#full-stack-trace-helper)
	(if (buffer-is-visible) (beginning-of-file))
    )
))

(setq-option-default full-stack-trace-with-args		0)

(defun (#full-stack-trace-helper
    (in-callers-environment
	(beginning-of-line)
	(if prefix-argument-provided
	    (insert-string "pfx:" prefix-argument " ")
	)
	(if (& full-stack-trace-with-args
	       (! (interactive)))
	    (progn =i =arg =type
		(insert-string "(")
		(end-of-line)
		(while (<= (++ =i) (nargs))
		    (setq =type (type (setq =arg (arg =i))))
		    (if (= "string" =type)
			(insert-string " """ (arg =i) """")
			(insert-string " " (arg =i))
		    )
		)
		(insert-string ")")
		(next-line)
	    )
	)
	(in-callers-environment (#full-stack-trace-helper))
    )
))

(novalue)

