 ; view.ml   present views of buffers in frame or printer
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; A buffer may have one or more views associated with it, in addition to the
; conventional Emacs text-window view.  Each view graphically displays
; the contents of a buffer in a graphics window.  You can print out
; the graphical view on a PostScript printer.
; 
; 
;Displaying views in a graphics window
; 
;   draw-current-buffer	    Renders the object described by the current buffer
;			    in its drawing frame.  This is invoked from the
;			    text frame that is editing the textual description
;			    of the object.  Each buffer may have a single
;			    drawing view in addition to its text view.  (It
;			    won't always be this limited.)  The drawing view
;			    is set up by a function such as panel-view,
;			    rtext-view, or graph-view.  Each view has a frame
;			    associated with it on which it renders the image
;			    of the object in the buffer.
;			
;Printing views of a buffer
; 
;   print-current-buffer    prints the current buffer on the printer according
;			    to the buffer's primary view.
; 
;   print-buffer	    prints the given buffer on the printer according
;			    to the buffer's primary view.
; 
;   print-window	    prints the portion of the buffer visible in the
;			    current window.
; 
;
;Simple views
; 
;   text-view		    is a simple view that renders ASCII text in
;			    2-columns, small fixed-pitch font.

; 
;   postscript-view	    is a simple view that renders the postscript code
;			    in the buffer in an Emacs PS frame.
; 

;----------------------------------------------------------------------
; rendering buffers in frames as PostScript
;----------------------------------------------------------------------


(setq-default @ps-view-frame			-1)
(setq-default @ps-view-frame-class		"MainEmacsWindow")
(setq-default @ps-view-printer-class		"")
(setq-default @ps-view-filter			"nothing")
(setq-default @view-is-ps			0)
(setq-default @ps-view-header-file		"")


(declare-buffer-specific

    ; These are set up by the views and are used by draw-current-buffer and
    ; print-current-buffer.
    ; 
    @ps-view-frame-class	; Names PS class used for display on screen
    @ps-view-printer-class	; Names PS class used for printing.
				; If @ps-view-printer-class is left null, it
				; is taken to be the same as
				; @ps-view-frame-class.

    @ps-view-filter		; Function that will be called to convert
				; the buffer to postscript.  The function
				; is actually called on a copy of the
				; buffer, so it may freely modify the
				; buffer.  The variable %view-buffer will be
				; bound to the name of the buffer of which
				; the view is being constructed. 

    @view-is-ps			; True if the view should be converted to PS
				; code and displayed.  If false, the view
				; will be shown as text.

    @ps-view-header-file        ; Names the header file or files, in
				; ps-library-directory, that should be
				; prepended to the file to define the
				; classes of objects that it uses.

    ; This is assigned by draw-current-buffer.  A view could also set it if
    ; it wants to use a preassigned frame.
    ; 
    @ps-view-frame		; The frame in which the drawing view of the
				; buffer is being displayed, or -1 if the
				; buffer has no drawing frame.
)

; (setq-default @test-print 0)
; (defun (test-print
;     (#enter-minor-mode "@test-print"
; 	(message (setq print-postscript-command	">/tmp/lpr"))
; 	(message (setq print-postscript-command	"|lpr -Pps"))
;     )
; ))

(defun (edit-printer-options
    (edit-options "print-")
))

;----------------------------------------------------------------------
; Printing the file
;----------------------------------------------------------------------

; #queue-printer-request print-cmd  header-file-list doc-file-list job-name
; 
; is only used internally within this module by printer methods.  It prints
; the files named by header-file-list and doc-file-list by concatenating
; them and piping them into the command given by print-cmd.  Then it deletes
; the files given by doc-file-list.
;
; print-cmd is a Unix system command that will print its standard input.
; For PostScript printers, this should be a command which sends the standard
; output to the printer for direct execution.
; 
; job-name is usually printed on the banner page.  It should describe to the
; user the thing that is being printed, usually the file of interest.
; 
; header-file-list is a string consisting of the names of one or more header
; files that will be prepended to the doc files; the header files are
; typically PostScript definitions.
; 
; doc-file-list is a string consisting of the names of one or more files that
; comprise the user's document.  The header files are usually supplied with
; Emacs, while the doc files are created by the user.  The doc-files are
; deleted after they have been sent to the printer. 
; 
(defun (#queue-printer-request	    $qpr-docfiles
    (setq $qpr-docfiles (arg 3))    ; only evaluate doc-file-list arg once!
    (start-process
	(concat
	    "cat " (arg 2) " " $qpr-docfiles "| "
	    (arg 1)
	    " -#" print-number-of-copies
	    "; rm -f " $qpr-docfiles
	)
	"print"
    )
    (message "Queued " (arg 4) " for printing via " (arg 1))
))

(defun (print-current-buffer
    	$jobname   $viewfile	$filter	$frame  $dbuf
	$printercmd $printerfile	%view-buffer

    (setq $jobname (if (> (nargs) 0)
		       (arg 1 ": print-current-buffer (job name) ")
		       (current-buffer-name))
    )

    (setq %view-buffer (setq $dbuf (current-buffer-name)))
    (setq $filter @ps-view-filter)
    (setq $frame (if (length @ps-view-printer-class)
		     @ps-view-printer-class
		     @ps-view-frame-class
		 )
    )

    ; If the drawing view has a filter, copy the buffer to a scratch buffer,
    ; filter it, and send the result to the printer.  Otherwise,
    ; just send the buffer itself to the printer.
    ; 
    (if (!= $filter "nothing")
	(save-excursion
	    (setq $dbuf "*draw*")
	    (copy-current-buffer $dbuf)
	    (temp-use-buffer $dbuf
		(setq needs-checkpointing 0)
		(save-excursion (funcall $filter))
		(progn-args 1)
		(beginning-of-file)
		(insert-string " " $frame " SF ")
		(insert-string 
		    "{ currentfile cvx exec showpage } curDsp send\n"
		)
;		(insert-string "{\n")
;		(end-of-file)
;		(insert-string
;		    "\n} /setpaintclient curDsp send /paint curDsp send\n"
;                )
	    )
	)
    )
    (setq $viewfile
	(if (|	(! (length @ps-view-header-file))
		(file-exists @ps-view-header-file)
	    )
	    @ps-view-header-file
	    (concat ps-library-directory @ps-view-header-file)
	)
    )
    (setq $printercmd
	(if @view-is-ps
	    print-postscript-command
	    print-text-command
	)
    )
    (setq $printerfile
	(if @view-is-ps
	    print-postscript-header-file
	    print-text-header-file
	)
    )

    (temp-use-buffer $dbuf  $pcb-tmpfile
        (#queue-printer-request	
	    $printercmd
            (concat $printerfile " " $viewfile)
	    (current-buffer-to-temp-file)
            $jobname
        )
    )
    (novalue)	; so as not to trash the message
))


; print-region prints the contents of the current region.
; See print-current-buffer for options that affect it.
; 
(defun (print-region   $tmpfile
    (save-restriction
	(narrow-bounds-region
	    (print-current-buffer 
		(concat "Region from " (current-buffer-name))
	    )
	)
    )
))

; print-window prints the visible part of the buffer that is being viewed in
; the current window.
; See print-current-buffer for options that affect it.
; 
(defun (print-window   $tmpfile
    (save-excursion
    	(mark-window)
	(print-region)
    )
))

(defun (print-buffer
    (temp-use-buffer (arg 1 ": print-buffer (buffer) ")
	(print-current-buffer)
    )
))

;----------------------------------------------------------------------
; Drawing the view in a frame
;----------------------------------------------------------------------

; create-ps-frame creates a PS frame associated with the current buffer.  The
; frame will be a PS frame in the Emacs side; the class in the PS (display
; server) side is whatever class is given by @ps-view-frame-class.
; The file given by @ps-view-header-file will be loaded if that class is not
; known to the server, in the hope that the file will define it.
; 
(defun (create-ps-frame	    $buf
    (setq $buf (current-buffer-name))

    (ps-autoload @ps-view-frame-class @ps-view-header-file)
    (ps-autoload "UnderErrorHandler" "ehandler.ps")

;    (setq default-frame-type 1)
    (set-default-frame-class @ps-view-frame-class
	(create-pop-up-frame)
    )

    (switch-to-buffer $buf)
    (setq @ps-view-frame (current-frame))
    (set-frame-buffer (current-buffer-name))
    (set-frame-type 1)
    (label-frame (concat "View of " (current-buffer-name)) "artist")
))

; %view-buffer is bound during the view filter.  It names the buffer of
; which this view is being constructed.
; 
(defun (draw-current-buffer	$buf	$filter	$frame	%view-buffer
    (setq %view-buffer (setq $buf (current-buffer-name)))
    (setq $filter @ps-view-filter)

    ; If this text frame does not have an associated drawing frame, create
    ; one.
    ;
    (if (< @ps-view-frame 0)
	(create-ps-frame)
    )

    (setq $frame @ps-view-frame)

    ; If the drawing view has a filter, copy the buffer to a scratch buffer,
    ; filter it, and send the result to the presentation engine.  Otherwise,
    ; just send the buffer itself to the engine.
    ; 
    (if (!= $filter "nothing")
	(save-excursion
	    (setq $buf "*draw*")
	    (copy-current-buffer $buf)
	    (temp-use-buffer $buf
		(setq needs-checkpointing 0)
		(save-excursion (funcall $filter))
		(beginning-of-file)
		(insert-string " " $frame " SF {\n {\n")
		(end-of-file)
		(insert-string
		    "\n } UnderErrorHandler \n"
		    "} /setpaintclient curDsp send /paint curDsp send\n")
	    )
	)
    )
    (switch-to-frame $frame
	(temp-use-buffer $buf
	    (execute-ps-buffer)
	    (progn-args 1)
	)
	(frame-to-top)
	(open-frame)
    )
))


(defun (delete-drawing-frame
    (if (>= @ps-view-frame 0)
	(progn
	    (delete-frame @ps-view-frame)
	    (setq @ps-view-frame -1)
	)
    )
))

;----------------------------------------------------------------------
; Paged views
;----------------------------------------------------------------------

; A buffer in ps-page-mode is considered to be partitioned into pages,
; each of which begins with a PostScript "Page" header comment
; "%%Page:<nn>", where nn is the page number within the document.
; 

; ps-page-mode sets up the current buffer for viewing as a set of pages,
; rather than as one large document.  Each page begins with a line
; beginning with "%%Page:".  In this mode, keys that normally would do
; draw-current-buffer instead invoke draw-body, which draws only the body
; around or before dot.
; 
(defun (ps-page-mode
    (setq body-regexp "^%%Page:")
    (use-global-map (current-local-keymap)
	(local-rebind "draw-body" "draw-current-buffer")
    )
))

; draw-body draws the body of text around or before dot.  A buffer is most
; often partitioned into a set of bodies separated by the regular expression
; given by the variable body-regexp.  Some types of text require more
; complex partitionings, where a simple regular expression is not sufficient
; to identify them.  See body.ml for more information.
; 
(defun	(draw-body
    (with-this-body
	(re-search-forward body-regexp)
	(next-line)
	(beginning-of-line)
	(narrow-bounds-region)
	(draw-current-buffer)
    )
))


;----------------------------------------------------------------------
; interim view setup
;----------------------------------------------------------------------

; This supports only one alternate view, but it will get better.
; 

; #enter-view is called by view entry functions to turn alternate views
; on and off.  The first argument is the name of a variable that will be set
; nonzero if the minor mode is active and zero if it is not.
; This must be passed the prefix argument of the view entry function
; via pass-prefix-argument.  If the prefix argument is zero, it turns the
; mode off; if it is nonzero it turns it on.  If no prefix arg is given, it
; toggles the mode.
; 
(defun (#enter-view	$mvar	$mvalue
    (setq $mvar (arg 1))
    (setq $mvalue (execute-mlisp-string $mvar))
    (if (if prefix-argument-provided
	    prefix-argument
	    (! $mvalue)
	)
	; turn it on if it is not already
	(if (! $mvalue)
	    (progn
		(local-bind-to-key  "draw-current-buffer" "\^X\^L")
		(set $mvar  1)
		(if (> (nargs) 1)
		    (arg 2)
		)
	    )
	)
	; turn it off if it is not already
	(if $mvalue
	    (progn
		(delete-drawing-frame)
		(set $mvar	0)
		(if (> (nargs) 2)
		    (arg 3)
		)
	    )
	)
    )
    (message $mvar " is now " (if (execute-mlisp-string $mvar) "on" "off"))
    (novalue)
))

;----------------------------------------------------------------------
; Simple PS view of ASCII text
;----------------------------------------------------------------------

; postscript-view is a simple view that renders the postscript code in the
; buffer in an Emacs PS frame.
; 
(defun (postscript-view
    (#enter-view "@view-is-ps"
	(progn
	    (setq @ps-view-filter		"novalue")
	    (setq @ps-view-header-file		"")
	)
    )
))

; text-view is a simple view that renders ASCII text in 2-columns, small
; fixed-pitch font.
; 
(defun (text-view
    (#enter-view "@view-is-ps"
	(progn
	    (setq @ps-view-filter		"nothing")
	    (setq @ps-view-header-file		"textview.ps")
	)
	(progn
	    (setq @ps-view-filter		"novalue")
	    (setq @ps-view-header-file		"")
	)
    )
))

