; frame.ml	frame management commands
; 
;	    Copyright (c) 1988	    UniPress Software, Inc.
;
; Emacs can maintain multiple display frames, each of which may contain one or
; more views of buffers.
; 
; Frame management functions allow Emacs frames to be opened, closed
; (iconified), moved, reshaped, and restacked.  The layout of frames may be
; saved and restored.  For other fun hacks, see font.ml and instrument.ml.
;
; next-frame	    ^X-N    Move to the next open frame.  If mouse-track-frame
;			    is nonzero, the mouse cursor (hence the input
;			    focus) is forced into the frame and it is brought
;			    to the top, so you can start typing into the frame
;			    immediately.
;			    
; previous-frame    ^X-P    Move to the previous open frame.  If
;			    mouse-track-frame is nonzero, the mouse cursor
;			    (hence the input focus) is forced into the frame
;			    and it is brought to the top, so you can start
;			    typing into the frame immediately.
;			    
; delete-current-frame ^X-K deletes current frame.  If given a prefix
;			    argument, deletes the buffer too.
; 
; update-all-frames ESC-o   Updates all open frames, including the current
;			    frame.
; 
; delete-other-frames	    Deletes all frames except the current frame.
; 
; close-other-frames	    Closes all frames except the current frame.
;
; 
; close-all-frames	    Closes all frames, including the current frame.
; 
; open-all-frames	    Opens all frames, including the current frame.
; 
; clone-frame		    Creates a frame that is a copy of the current one,
;			    with the same views of the same buffers.  The
;			    clone frame will be the same size as the current
;			    frame, and will be placed on top of it.
; 
; tidy-frames		    moves all the frames to nice positions.
; 
; tidy-icons		    moves all the icons to nice positions.
; 
; create-pop-up-frame	    Creates a pop up frame in the next position.
;			    This is used to create the frames that pop up
;			    automatically if pop-up-frames is on.  To create
;			    new frames manually, you should usually use
;			    clone-frame instead.
; 
; frame-control-bar	    Displays a control window consisting of only a
;			    modeline at the top of the frame and makes it the
;			    current window.  When this window is current, keys
;			    that normally do cursor motion will move the frame
;			    around instead.  A second modeline-only window is
;			    a proxy for editing the frame label.
; 
; label-frame		    sets the frame and icon labels to the given string
;			    and offers to set the icon image.
; 
; save-frame-layout	records, in the given buffer, the attributes of the
;			active frames so that they may later be restored by
;			restore-frame-layout.  The previous contents of the
;			buffer are lost.  The record notes which frame is
;			current.  For each frame, the attributes saved include
;			the frame's location, size, frame and icon labels,
;			icon image, whether open or closed, mapped or
;			unmapped.
; 
; restore-frame-layout	configures the session's frames according to the frame
;			layout record in the given buffer, previously produced
;			by save-frame-layout.
; 
; edit-frame-layout	offers the printable description of the frame layout
;			in a buffer for editing.  This is useful for making
;			precise settings before saving the description.
; 
; edit-frame-list	pops up a window on the list of existing frames so
;			that the user may type commands to delete, open,
;			close, hide, show, bring to top, or bring to bottom
;			any of the frames.
;
; 
; #frame-list-editor	places the current buffer in a mode suitable for
;			editing the list of frames as produced by list-frames.
;
; 	
; list-frames		displays the list of frames in a typeout window.  You
;			can edit the list, as with edit-frame-list, by
;			entering a recursive edit on the typeout window (^R).
;
; 
; use-pop-up-frame  frame-name buffer-name [progn-expression]
; 
;   Displays the given buffer in the pop up frame whose name is given.  For
;   now, the "frame name" is the name of a variable that will be set to the
;   frame index of the frame.  The frame label will default to the name of the
;   buffer.  The body may invoke functions that affect the appearance of the
;   frame, such as set-frame-label, set-frame-client-size, etc.
; 
;   For example,
; 
;	    (use-pop-up-frame "&instrument-frame"    "instruments"
;		(setq displayed-tab-size    39)
;		(setq wrap-long-lines	    0)
;		(setq ctlchar-with-^	    1)
;		(set-frame-label	    "Emacs instruments")
;		(set-frame-client-size	    7 70)
;		(beginning-of-file)
;	    )
;
; 
; fit-frame-to-region	Resizes the current frame so that it fits around the
;			region as nearly as possible.  To create a new frame
;			viewing the text in the current region, invoke
;			clone-frame to produce a copy of the current frame.
;			(If you want to use a different font in the new frame,
;			use set-frame-font-name now.)  Then use
;			fit-frame-to-region to shrink it to enclose only the
;			region.  You can now move the frame elsewhere or
;			iconify it.
; 
; WIRED FUNCTIONS
; 
;   set-icon-image	    sets the image displayed in the frame's icon to
;			    the given image from the icon font.  This may be a
;			    numeric index or the name as defined in
;			    NeWS/icon.ps.  See display-icons for a way to
;			    browse the icons from within Emacs.
; 
; OPTION VARIABLES
; 
;   pop-up-frames		If nonzero, things that pop up a window create
;				a pop-up frame.  This includes visit-file,
;				pop-to-buffer, etc.
;
;   update-frames-on-timeout	If nonzero, all frames will be update upon the
;				key timeout.  This can be slow.  See
;				update-all-frames for a way to update on
;				command.
;
;   mouse-track-frame		If nonzero, the mouse cursor will be forced,
;				via mouse-to-frame-x-y, into the Emacs frame
;				that acquires the Emacs input focus (i.e.  the
;				first time Emacs reads a command after that
;				frame becomes current).
;				
;   focus-track-frame		If nonzero, the window system's input focus
;				will be forced, via frame-grab-input-focus,
;				into the Emacs frame that acquires the Emacs
;				input focus (i.e.  the first time Emacs reads
;				a command after that frame becomes current).
;				
;   auto-frame-to-top		If nonzero, the current frame will be
;				brought to the top when it asks for input.
;   
; SEE ALSO
; 
;   display-icons		Interactively choose the icon for the
;				current frame from a palette.
; 
;   display-font		View all the characters in a given font.
;
;   NeWS.ml			NeWS-specific options and commands
;----------------------------------------------------------------------


; The following determine the size and location of newly created pop-up
; windows.  A terminal-specific file (e.g.  NeWS.ml) may have set these before
; we get here, so the settings below won't be done.
;
; You can force your own settings in .emacs_pro by using setq-default.
;

(setq-option-default pop-up-frame-dx	    6)
(setq-option-default pop-up-frame-dy	   -20)
(setq-option-default pop-up-frame-width    572)
(setq-option-default pop-up-frame-height   626)
(setq-option-default pop-up-frame-x	    80)
(setq-option-default pop-up-frame-y	   200)

(setq-option-default icon-dx	64)
(setq-option-default icon-dy	-84)
(setq-option-default icon-x	0)
(setq-option-default icon-y	100)

;----------------------------------------------------------------------
; pop-up-frames
;----------------------------------------------------------------------

(declare-buffer-specific
    @pop-up-client-buffer	; the buffer to which messages should be sent
    @pop-up-client-frame	; the frame to which messages should be sent
)

; use-pop-up-frame  frame-name buffer
; 
; Switches to the pop-up frame whose name is given and displays the given
; buffer in it.  If the frame does not exist, it will be created.  creates a
; pop-up frame viewing the given buffer and executes its args in that frame..
; The buffer that is current when this is called becomes the pop-up's client,
; to which messages may be sent by the pop-up subsystem.  The frame name
; argument must be the name of a global variable.
; 
(defun (use-pop-up-frame   $buf	$cf $cb $frame $framename
    (setq $framename (arg 1 ": use-pop-up-frame (frame name) "))
    (setq $buf (arg 2 ":_on buffer "))
    (setq $cf (current-frame))
    (setq $cb (current-buffer-name))

    (error-occurred (switch-to-frame (get-default $framename)))
    (if (= (current-frame) $cf)
	(set-default $framename (if pop-up-frames
				    (create-pop-up-frame)
				    (current-frame)
				)
	)
    )
    (delete-other-windows)
    (switch-to-buffer $buf)
    (or-window-flags #wf-nomodeline)	    ; turn off modeline

    (setq @pop-up-client-frame $cf)
    (setq @pop-up-client-buffer $cb)

    (if (interactive)
	(set-buffer-frame)
	(pass-mlisp-args 2 -1 (set-buffer-frame))
    )
    (open-frame)
    (frame-to-top)
    (show-frame)
    (update-current-frame)
))

; create-pop-up-frame creates a popup frame in the next position as specified
; by pop-up-frame-x et al.  If the terminal-specific file (e.g.  NeWS.ml) has
; defined the variable #key-frame-resumed, then we assume that it gives a
; string that will be sent as command input when the frame has fully resumed
; itself, so we can defer setting its attributes until it is ready to accept
; them.  The function #frame-resumed is bound to the sequence given by
; #key-frame-resumed, so it will be invoked when the frame sends it.
; Otherwise, we assume that the frame is ready immediately.
; 
(defun (create-pop-up-frame
	%frame-x %frame-y %frame-width %frame-height %frame-label
	%icon-image %icon-label

    (setq %frame-x pop-up-frame-x)
    (setq %frame-y pop-up-frame-y)
    (setq %frame-width pop-up-frame-width)
    (setq %frame-height pop-up-frame-height)

    (setq %frame-label	(if (length @frame-label)
			    @frame-label
			    (concat "Frame " (current-frame) ": "
				(current-buffer-name))
			)
    )
    (setq %icon-image	@icon-image)
    (setq %icon-label	(if (length @icon-label)
			    @icon-label
			    (current-buffer-name)
			)
    )

    (set-frame-defaults)

    (+= pop-up-frame-x pop-up-frame-dx)
    (if (< (+= pop-up-frame-y pop-up-frame-dy) 0)
	(setq pop-up-frame-y 200)
    )
    (if (single-frame-terminal)
	(create-terminal
	    (get-tty-string ":_device to use for new frame: "))
	(progn
	    (setq @buffer-frame (create-frame))

	    (if (is-bound #key-frame-resumed)
		(progn	%awaiting-frame
		(recursive-edit)
	    )
		(#frame-resumed)
	)
    )
    )
))

(setq-option-default show-new-frames 1)

(defun (#frame-resumed
    (if show-new-frames
	(show-frame)
    )
    (if (is-bound %awaiting-frame)
	(exit-recursive-edit)
    )
))

(if (is-bound #key-frame-resumed)
    (bind-to-key "#frame-resumed"	#key-frame-resumed)
)

(defun (tidy-frames	$x $y
    (if (single-frame-terminal)
	(error-message "only one frame available")
    )
    (setq pop-up-frame-x 0)
    (setq pop-up-frame-y (framebuffer-height)) ; top
    (for-each-frame
	(set-frame-location pop-up-frame-x
			    (- pop-up-frame-y (get-frame-height)))
	(+= pop-up-frame-x pop-up-frame-dx)
	(if (< (+= pop-up-frame-y pop-up-frame-dy) 0)
	    (setq pop-up-frame-y (framebuffer-height))
	)
	(update-current-frame)
    )
))

(defun (tidy-icons	$x $y
    (if (single-frame-terminal)
	(error-message "only one frame available")
    )
    (setq $x icon-x)
    (setq $y icon-y)
    (for-each-frame
	(set-icon-location $x $y)
	(if (< (+= $y icon-dy) 0)
	    (progn
		(+= $x icon-dx)
		(setq $y (- (framebuffer-height) 64))
	    )
	)
	(update-current-frame)
    )
))

; stick-frame-on-top-of-this-one is a kludge that reshapes the given frame
; so that it sits above the current frame, and is exactly as wide.
; This is intended for placing associated panel frames on top of their
; clients.
; 
(defun (stick-frame-on-top-of-this-one
     	$x $y $w $h $frame

    (if (single-frame-terminal)
	(error-message "only one frame available")
    )
    (setq $frame (arg 1 ": stick-frame-on-top-of-this-one (frame id) "))

    (setq $x (get-frame-x))
    (setq $y (+ (get-frame-y) (get-frame-height)))
    (setq $w (get-frame-width))
    (setq $h 80)

    (switch-to-frame $frame
	(hide-frame)
	(set-frame-location $x $y)
	(set-frame-size $w $h)
	(show-frame)
	(update-current-frame)
    )
))

;----------------------------------------------------------------------

; use-frame switches to the frame whose index is given.  If there is no
; frame with that index, creates a new frame.  (The new frame may not have
; the given index, but this hardly matters.)  If given arguments beyond the
; frame index, evaluates them progn-style and switches back to the frame
; that was current originally.
; 
; Compare this with switch-to-frame, which quietly stays in the current frame
; if no frame has the given index.
; 
(defun (use-frame   $uf-f   $uf-cf  
    (setq $uf-f (arg 1 ": use-frame (index) "))
    (setq $uf-cf (current-frame))
    (error-occurred (switch-to-frame $uf-f))
    (if (!= (current-frame) $uf-f)
	(progn show-new-frames	; leave this zero so frame will be invisible
				; unless our args do show-frame
	    (create-pop-up-frame)
	)
    )
    (if (> (nargs) 1)
	(progn
	    (progn-args 2)
	    (switch-to-frame $uf-cf)
	)
    )
))

(defun (clone-frame	$cf-font
    (set-default-frame-shape (get-frame-shape))
    (setq $cf-font (current-font))
    (save-window-layout "*window-layout*")
    (call-interactively (create-frame))
    (restore-window-layout "*window-layout*")
    (set-buffer-frame)
    (switch-to-font $cf-font)
))

;----------------------------------------------------------------------
; miscellaneous frame functions
;----------------------------------------------------------------------

(defun (display-in-frame    $f $b
    (setq $f (arg 1 ": display-in-frame (frame) "))
    (setq $b (arg 2 ":_buffer: "))
    (switch-to-frame (execute-mlisp-string $f)
	(switch-to-buffer $b)
	(sit-for 0)
    )
))

; cut-region-to-frame copies the contents of the current region into a scratch
; buffer and displays it in a new frame.  It evaluates its arguments, if any,
; in the scratch buffer in the new frame.
; 
(defun (cut-region-to-frame	$crf-w $crf-h	$crf-buf $crf-cbuf
    (if (single-frame-terminal)
	(error-message "only one frame available")
    )
    (setq $crf-cbuf (current-buffer-name))
    (switch-to-frame (current-frame)
	(copy-region-to-buffer
	    (setq $crf-buf (#scratch-buffer-name "clip")))
	(setq $crf-w (window-width))
	(setq $crf-h (count-lines-region))
	(setq $crf-h (min $crf-h 40))
	(use-pop-up-frame "&clip-frame" $crf-buf
	    (set-frame-client-size  $crf-w $crf-h)
	    (set-icon-image	    "clip")
	    (set-icon-label	    $crf-cbuf)
	    (set-frame-label	    (concat "Clip from " $crf-cbuf))
	    (beginning-of-file)
	    (progn-args 1)
	)
    )
))

; fit-frame-to-region resizes the current frame so that it encloses the
; region.
; 
(defun (fit-frame-to-region	$h $l	$w $r
    (if (single-frame-terminal)
	(error-message "only one frame available")
    )
    (narrow-bounds-region
; 	(save-excursion
; 	    (end-of-file)
; 	    (setq $r (current-column))
; 	    (beginning-of-file)
; 	    (setq $l (current-column))
; 	    (if (< $r $l)
; 		(progn 
; 		    (setq $w $r)
; 		    (setq $r $l)
; 		    (setq $l $w)
; 		)
; 	    )
; 	    (if (! (setq $w (- $r $l)))
; 		(setq $w (window-width))
; 	    )
; 	)
	(delete-other-windows)
	(mark-whole-buffer)	; dot at start, mark at end
	(line-to-top-of-window)
;	(set-left-offset (-- $l))
    )
    (setq $h (count-lines-region))
    (setq $h (min $h 60))
    (setq $h (max $h 1))
    (+= $h 2)
;    (set-frame-client-size $w $h)
    (set-frame-client-size 0 $h)
))


;----------------------------------------------------------------------
; window layout
;----------------------------------------------------------------------

; #windows-description returns as a string an MLisp
; program that will restore the present layout of the windows in the 
; current frame.
;
(defun (#windows-description
    (concat
	"   (set-window-layout \""
		    (quote-mlisp-string (get-window-layout)) "\")\n"
    )
))

; get-window-layout returns the layout of the windows within the current
; text frame as a string that may be given to set-window-layout.
; 
(defun (get-window-layout
    (save-window-layout "*scratch*")
    (buffer-to-string "*scratch*")
))

; set-window-layout configures the windows in the current text frame
; according to the given string, previously returned by get-window-layout.
; 
(defun (set-window-layout
    (string-to-buffer "*scratch*"   (arg 1))
    (restore-window-layout "*scratch*")
))

; push-window-layout pushes the window layout of the current frame onto the
; window layout stack so that it may later be restored by a matching
; pop-window-layout.
;  
(defun (push-window-layout
    (save-window-layout "*scratch*")
    (temp-use-buffer (if (> (nargs) 0) (arg 1) "*window-layout-stack*")
	(beginning-of-file)
	(yank-buffer "*scratch*")
	(insert-string "\n-------\n")
    )
))

; pop-window-layout restores to the current frame the window layout most
; recently pushed by push-window-layout.  Note that this window layout may
; have been pushed from a different frame.
; 
(defun (pop-window-layout
    (if (! (error-occurred 
	    (temp-use-buffer
		    (if (> (nargs) 0) (arg 1) "*window-layout-stack*")
		(beginning-of-file)
		(re-search-forward "\n---*\n")
		(region-around-match 0)
		(erase-region)
		(set-mark)
		(beginning-of-file)
		(delete-region-to-buffer "*scratch*")
	    )
	))
	(restore-window-layout "*scratch*")
    )
))

;----------------------------------------------------------------------
; frame settings of this frame
;----------------------------------------------------------------------

; #frame-description returns as a string an MLisp
; program that will restore the state of the current frame, but not its
; placement (location).
; 
(defun (#frame-description
    (concat 
"   (set-icon-label	    \"" (get-icon-label)	"\")\n"
"   (set-icon-image	    \"" (get-icon-image)	"\")\n"
"   (set-frame-label	    \"" (get-frame-label)	"\")\n"
"   (set-frame-font-name    \"" (get-frame-font-name)	"\")\n"
;"   (set-frame-shape	    \"" (get-frame-shape)	"\")\n"
"   (set-frame-client-size  "	(get-frame-client-width) " "
				(get-frame-client-height) ")\n"
    (#windows-description)
"   (set-frame-buffer	    \"" (get-frame-buffer)	"\")\n"
    )
))

; #frame-placement returns as a string an MLisp program that will restore
; the current frame to its present location.
; 
(defun (#frame-placement
    (concat
"   (set-frame-location     "	(get-frame-x) " " (get-frame-y) ")\n"
"   (set-icon-location	    "	(get-icon-x) " " (get-icon-y) ")\n"
	(if (frame-is-open)
"   (open-frame)\n"
"   (close-frame)\n"
	)
	(if (frame-is-visible)
"   (show-frame)\n"
"   (hide-frame)\n"
	)
    )
))

(defun (save-frame-settings $sfl-buf
    (setq $sfl-buf 
	(if (nargs) 
	    (arg 1 ": save-frame-settings (in buffer) ")
	    ""
	)
    )
    (if (= "" $sfl-buf)
	(setq $sfl-buf "*frame-settings*")
    )
    (temp-use-buffer $sfl-buf
	(erase-buffer)
	(insert-string (#frame-description))
    )
))

(defun (restore-frame-settings	$rfl-buf
    (setq $rfl-buf 
	(if (nargs) 
	    (arg 1 ": restore-frame-settings (from buffer) ")
	    ""
	)
    )
    (if (= "" $rfl-buf)
	(setq $rfl-buf "*frame-settings*")
    )
    (temp-use-buffer $rfl-buf
	(execute-mlisp-buffer)
    )
))

; push-frame-settings pushes frame settings (size, colors, window layout) of
; the current frame onto the frame settings stack so that it may later be
; restored by a matching pop-frame-settings.
;  
(defun (push-frame-settings
    (save-frame-settings "*scratch*")
    (temp-use-buffer (if (> (nargs) 0) (arg 1) "*frame-settings-stack*")
	(beginning-of-file)
	(yank-buffer "*scratch*")
	(insert-string "\n-------\n")
    )
))

; pop-frame-settings restores to the current frame the frame settings most
; recently pushed by push-frame-settings.  Note that these settings may have
; been pushed from a different frame.
; 
(defun (pop-frame-settings
    (if (! (error-occurred 
	    (temp-use-buffer
		    (if (> (nargs) 0) (arg 1) "*frame-settings-stack*")
		(beginning-of-file)
		(re-search-forward "\n---*\n")
		(region-around-match 0)
		(erase-region)
		(set-mark)
		(beginning-of-file)
		(delete-region-to-buffer "*scratch*")
	    )
	))
	(restore-frame-settings "*scratch*")
    )
))

(defun (edit-frame-settings
    (#start-editor-window "*frame-settings*"
	(save-frame-settings "*frame-settings*")
	(beginning-of-file)
	(#frame-settings-editor)
    )
))

(defun (list-frame-settings
    (#insert-or-typeout (interactive)	"*frame-settings*"
	(save-frame-settings)
	(#frame-settings-editor)
    )

))

(defun (#frame-settings-editor
    (#enter-subsystem "#frame-settings-editor"
	(progn
	    (setq @editor-save-action	"execute-mlisp-buffer")
	    (setq @editor-class-name	"frame settings")
	    (setq @editor-object-name	"frame settings")
	    (setq @editor-description	(concat
	"The MLisp code controlling the settings of the current frame\n"
	"is displayed in a typeout window.  You can edit the MLisp code\n"
	"to change the settings of the current frame.  When you exit\n"
	"by typing %w" @editor-exit-action
	" , the settings of the current frame will be set\n"
	"according to the settings in the buffer.\n"
	    ))
	)
    )
))

(autoload "#color-description"	    "color.ml")

; save-frame-settings-in-resource saves the settings of the current frame in
; the FrameSettings resource of the current buffer.
; 
(defun (save-frame-settings-in-resource
    (string-to-resource "Frame"
	(concat
	    (#frame-description)
	    (#color-description)
	)
    )
))

(defun (save-context	$cname $wl	info-auto-create-nodes
    (setq info-auto-create-nodes 1)
    (setq $cname (arg 1 ": save-context (in node) "))
    (setq $wl (#windows-description))
    (save-window-layout
	(info "contexts" $cname)
	(with-this-node
	    (string-to-resource "Frame" $wl)
	)
	(info-go-node "(contexts)index")
	(with-this-node
	    (add-to-node-menu $cname)
	)
    )
))


;----------------------------------------------------------------------
; Frame layout of all frames
;----------------------------------------------------------------------

; save-frame-layout-in-resource saves the settings of the current frame in
; the FrameSettings resource of the current buffer.
; 
(defun (save-frame-layout-in-resource	$sfl-buf
    (setq $sfl-buf  (current-buffer-name))
    (save-frame-layout "*frame-layout*")
    (temp-use-buffer "*frame-layout*"
	(mark-whole-buffer)
	(put-resource "FrameLayout" $sfl-buf)
    )
))

(defun (save-frame-layout   $sfl-buf  $sfl-frame
    (setq $sfl-buf 
	(if (nargs) 
	    (arg 1 ": save-frame-layout (in buffer) ")
	    ""
	)
    )
    (if (= "" $sfl-buf)
	(setq $sfl-buf "*frame-layout*")
    )
    (setq $sfl-frame (current-frame))
    (temp-use-buffer $sfl-buf
	(erase-buffer)
	(for-each-frame
	    (temp-use-buffer $sfl-buf
		(end-of-file)
		(insert-string "(use-frame " (current-frame) "\n"
		    (#frame-description)
		    (#color-description)
		    (#frame-placement)
		    "   (update-current-frame)\n"
		    ")\n"
		)
	    )
	)
    )
    (temp-use-buffer $sfl-buf
	(end-of-file)
	(insert-string "(switch-to-frame " $sfl-frame ")\n")
    )
))


(defun (restore-frame-layout	$rfl-buf
    (setq $rfl-buf 
	(if (nargs) 
	    (arg 1 ": restore-frame-layout (from buffer) ")
	    ""
	)
    )
    (if (= "" $rfl-buf)
	(setq $rfl-buf "*frame-layout*")
    )
    (temp-use-buffer $rfl-buf
	(execute-mlisp-buffer)
    )
))

; edit-frame-layout edits the textual description of the layout and
; appearance of all frames.
; 
(defun (edit-frame-layout
    (#start-editor-window "*frame-layout*"
	(save-frame-layout)
	(beginning-of-file)
	(#frame-layout-editor)
    )
))

(defun (list-frame-layout
    (#insert-or-typeout (interactive)	"*frame-layout*"
	(save-frame-layout)
	(#frame-layout-editor)
    )
))

(defun (#frame-layout-editor
    (#enter-subsystem "#frame-layout-editor"
	(progn
	    (setq @editor-save-action	"execute-mlisp-buffer")
	    (setq @editor-class-name	"frame layout")
	    (setq @editor-object-name	"frame layout")
	    (setq @editor-description	(concat 
	"The MLisp code controlling the layout of the current frame\n"
	"is displayed in a typeout window.  You can edit the MLisp code\n"
	"to change the layout of the current frame.  When you exit\n"
	"by typing %w" @editor-exit-action
	" , the layout of the current frame will be set\n"
	"according to the settings in the buffer.\n"
	    ))
	)
    )
))

;----------------------------------------------------------------------
; Saving and restoring the session
;----------------------------------------------------------------------

(setq-default memory-file-name "~/.emacs_session")

; save-session <buffer> saves a description of the current session in
; <buffer>.  This stores buffers, their visited files, and the frames.
; 
(defun (save-session	$ss-file
    (setq $ss-file
	(if (nargs)
	    (file-name-arg 1 ": save-session (in file) " memory-file-name)
	    memory-file-name
	)
    )
    (save-file-info "*file-layout*")
    (temp-use-buffer "*session*"
	(erase-buffer)
	(save-frame-layout "*session*")
	(beginning-of-file)
	(yank-buffer "*file-layout*")
	(write-named-file $ss-file)
    )
    (setq memory-file-name $ss-file)
))

(defun (restore-session	$ss-file
    (setq $ss-file memory-file-name)
    (error-occurred 
	(simulate-minibuf-input $ss-file
	    (setq $ss-file (arg 1 ": restore-session (from file) "))
	)
    )
    (load $ss-file)
))

;----------------------------------------------------------------------
; frame control utilities
;----------------------------------------------------------------------

; for-each-frame progns its argument repeatedly, with each of the frames in
; turn as the current frame.
; 
(defun (for-each-frame	$fef-i	$fef-count
    (while (progn 
	(switch-to-frame $fef-i
	   (if (= $fef-i (current-frame))
	       (progn 
		   (progn-args 1)
		   (++ $fef-count)
	       )
	   )
	)
        (++ $fef-i)
	(< $fef-count (number-of-frames))
    ))
))

(defun (for-all-other-frames $cf
    (setq $cf (current-frame))
    (for-each-frame
	(if (!= (current-frame) $cf)
	    (progn-args 1)
	)
    )
))

(defun (update-current-frame
    (sit-for 0)
))

(defun (update-frame
    (switch-to-frame (arg 1 ": update-frame ")
	(update-current-frame)
    )
))

(defun (update-other-frames
    (for-all-other-frames
	(update-current-frame)
    )
))
(defun (update-all-frames
    (for-each-frame
	(update-current-frame)
    )
))

(defun (close-other-frames
    (for-all-other-frames
	(close-frame)
	(update-current-frame)
    )
))

(defun (close-all-frames
    (for-each-frame
	(close-frame)
	(update-current-frame)
    )
))

(defun (open-all-frames
    (for-each-frame
	(open-frame)
	(update-current-frame)
    )
))

(defun (delete-current-frame	$dcf-buf
    (setq $dcf-buf (current-buffer-name))
    (delete-frame (current-frame))
    (if prefix-argument-provided
	(delete-buffer $dcf-buf)
    )
))

(defun (close-current-frame	
    (close-frame (current-frame))
))

(defun (delete-other-frames
    (for-all-other-frames
	(delete-current-frame)
    )
))

;----------------------------------------------------------------------

; mouse-to-frame moves the mouse to the point where it when the
; current frame was last current.
; 
(defun (mouse-to-frame
    (if (& (frame-is-visible) (frame-is-open))
	(mouse-to-frame-x-y	(mouse-frame-x) (mouse-frame-y))
    )
))

;----------------------------------------------------------------------
; setting frame attributes
;----------------------------------------------------------------------

(defun (label-frame
    (set-buffer-icon-label 
	(set-frame-label (arg 1 ": label-frame "))
    )
    (set-buffer-icon-image (arg 2  ":_icon image: "))
))

;----------------------------------------------------------------------
; buffer-specific frame attributes.
;----------------------------------------------------------------------


; LATER: set-mode-menu, get-mode-menu


; @icon-image gives the icon that set-buffer-frame will assign to the frame
; when it is associated with a buffer.
; 
(setq-default @icon-image		    "emacs")
(setq-default @icon-label		    "")
(setq-default @frame-label		    "")
(setq-default @color-scheme		    "")	; NYI
(setq-default @mode-menu		    "")	; NYI
(setq-default @buffer-frame		    -1)


(declare-buffer-specific
    @icon-image
    @icon-label
    @frame-label
    @color-scheme
    @mode-menu
    @buffer-frame		; the buffer''s primary frame.  This is the
				; most recent frame in which a view of the
				; buffer was presented.
)

; set-buffer-frame sets the frame attributes to suit the current buffer.  It
; sets the frame and icon labels to reflect the name of the buffer, and the
; icon to specified previously by set-buffer-icon-image (major modes do this).
; The current buffer becomes associated with the current frame, so the frame
; will be deleted when the buffer is deleted.
; 
(defun (set-buffer-frame
    (setq @buffer-frame (current-frame))
    (set-frame-buffer (current-buffer-name))

    (set-frame-label	(if (length @frame-label)
			    @frame-label
			    (concat "Frame " (current-frame) ": "
				(current-buffer-name))
			)
    )
    (set-icon-image	@icon-image)
    (set-icon-label	(if (length @icon-label)
			    @icon-label
			    (current-buffer-name)
			)
    )
    (progn-args 1)
;    (execute-resource "FrameSettings")
))

; set-buffer-icon-image sets the image displayed in the icon of the buffer's
; associated frame.  Major modes and subsystems call this.  If major modes
; were to do set-icon-image directly, it might not be correct because a major
; mode may be invoked before a buffer has had a frame assigned to it.  If the
; buffer's associated frame is the current frame, its icon is set immediately.
; Otherwise, the image specification string is left in @icon-image where
; set-buffer-frame will use it to set a frame's icon when the frame is
; associated with the buffer.
;
(defun (set-buffer-icon-image
    (setq @icon-image (arg 1  ": set-buffer-icon-image "))
    (if (= @buffer-frame (current-frame))
	(set-icon-image @icon-image)
    )
))

; set-buffer-icon-label sets the label displayed in the icon of the buffer's
; associated frame.  Major modes and subsystems call this.  If major modes
; were to do set-icon-label directly, it might not be correct because a major
; mode may be invoked before a buffer has had a frame assigned to it.  If the
; buffer's associated frame is the current frame, its icon is set immediately.
; Otherwise, the label specification string is left in @icon-label where
; set-buffer-frame will use it to set a frame's icon when the frame is
; associated with the buffer.
;
(defun (set-buffer-icon-label
    (setq @icon-label (arg 1  ": set-buffer-icon-label "))
    (if (= @buffer-frame (current-frame))
	(set-icon-label @icon-label)
    )
))

(defun (set-buffer-frame-label
    (setq @frame-label (arg 1  ": set-buffer-frame-label "))
    (if (= @buffer-frame (current-frame))
	(if (length @frame-label)
	    (set-frame-label @frame-label)
	)
    )
))

; delete-buffer-frame deletes the current buffer's primary frame.
; 
(defun (delete-buffer-frame
    (if (>= @buffer-frame 0)
	(delete-frame @buffer-frame)
    )
    0
))

; update-buffer-frame <buffer> updates the given buffer's primary frame.  If
; given no argument, or a null argument, updates the frame of the current
; buffer.  This is called by things that modify the buffer and want to ensure
; that its primary text view is updated.
; 
(defun (update-buffer-frame
    (temp-use-buffer (if (nargs) (arg 1 ": update-buffer-frame (of buffer) ")
			 (current-buffer-name))
	(if (>= @buffer-frame 0)
	    (update-frame @buffer-frame)
	    (update-current-frame)
	)
    )
))

;----------------------------------------------------------------------
; Switch to a frame selected by a menu
;----------------------------------------------------------------------

; menu-switch-to-frame switches to the chosen frame
; 
(defun (menu-switch-to-frame
    (switch-to-frame (#menu-frame-labels "Switch to frame:"))
    (open-frame)
    (frame-to-top)
    (show-frame)
    (update-current-frame)
))

; #menu-frame-labels displays a menu of the labels of all the frames.  It
; returns the integer index of the chosen frame, or -1 if no frame was chosen.
; This is for use by other MLisp functions.
; 
(defun (#menu-frame-labels	$title
    (setq $title (arg 1 ": #menu-frame-labels "))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(for-each-frame
	    (temp-use-buffer "*scratch*"
		(insert-string (get-frame-label) "\n")
	    )
	)
    )
    (temp-use-buffer "*scratch*"
	(beginning-of-file)
	(error-occurred 
	    (re-replace-string "^[_ *].*\n" ""))
	(re-replace-string "^" "\"")
	(re-replace-string "$" "\"    0")
	(insert-string "(point-menu \"" $title "\"\n")
 	(end-of-file)
 	(insert-string ")")
	(execute-mlisp-buffer)
    )
    (-- menu-selection-number)
))

;----------------------------------------------------------------------
; frame list editor
;----------------------------------------------------------------------

(defun (list-frames
    (#insert-or-typeout (interactive) "*frames*"
	(setq needs-checkpointing 0)
	(setq @subsys-start-program "(list-frames)")
	(#frame-list-editor)
	(erase-buffer)
	(switch-to-frame (current-frame)
	    (for-each-frame
		(temp-use-buffer "*frames*"
		    (insert-string 
			(current-frame) "\t" (get-frame-label) "\n"
		    )
		)
	    )
	)
    )
))

(defun (edit-frame-list
    (#start-editor-window "*frames*"
	(list-frames)	; will invoke #frame-list-editor
    )
))

; #frame-list-editor sets up the current buffer as a buffer list editor.
; was: frame-list-mode, but now uses editor subsystem. broderic may 17, 89
; 
(defun (#frame-list-editor
    (#enter-subsystem "#frame-list-editor"
	(progn
	    (setq @editor-class-name	"frame list")
	    (setq @editor-object-name	"frame list")

	    (use-syntax-table "buffer-name")	; frames do not have their own...
	    (use-local-map		"@frame-list-keymap")

	    (set-point-select-hook	"#frame-list-pop-to-frame")
	    (set-point-delete-hook	"#frame-list-delete-frame")
	    (set-point-menu-hook	"#frame-list-menu")
	    (set-point-help-hook	"describe-editor-subsystem")

	    (#do-point-keybindings 1)	    ; enable e, ?, n, p

	    (setq @editor-description (concat
"You are editing a list of the existing frames.  You can move around in the\n"
"listing buffer, and do things to the frame on whose name dot lies by\n"
"typing one of the following commands:\n"
"    RETURN, e	Examine indicated frame\n"
"    d		Delete indicated frame\n"
"    r		Remove this listing line without harming the frame itself\n"
"    ^H, p	move to Previous line\n"
"    SPACE, n	move to Next line\n"
"    l		regenerate the list\n"
"    c		close (iconify) frame\n"
"    o		open (de-iconify) frame\n"
"    b		bring frame to bottom\n"
"    t		bring frame to top\n"
"    b		bring frame to bottom\n"
"    h		hide frame\n"
"    s		show frame\n"
"    q		quit (exit) this frame-list editor\n"
"    ?		help (this message)\n"
	    ))
	)
    )
))

(with-local-map "@frame-list-keymap"
    (local-rebind "illegal-operation" "self-insert")
    (local-bind-to-key "#frame-list-close-frame"    "c")
    (local-bind-to-key "#frame-list-open-frame"	    "o")
    (local-bind-to-key "#frame-list-hide-frame"	    "h")
    (local-bind-to-key "#frame-list-show-frame"	    "s")
    (local-bind-to-key "#frame-list-frame-to-top"   "t")
    (local-bind-to-key "#frame-list-frame-to-bottom" "b")
    (local-bind-to-key "restart-subsystem"	    "l")
    (local-bind-to-key "describe-editor-subsystem"  "?")
)


(defun (#frame-list-menu
    (point-menu (concat "Do to frame " (#frame-list-frame-id))
	"Pop to frame"	    (#frame-list-pop-to-frame)
	"Delete"	    (#frame-list-delete-frame)
	"Close"		    (#frame-list-close-frame)
	"Open"		    (#frame-list-open-frame)
	"Hide"		    (#frame-list-hide-frame)
	"Show"		    (#frame-list-show-frame)
	"Top"		    (#frame-list-frame-to-top)
	"Bottom"	    (#frame-list-frame-to-bottom)
	"Rebuild list"	    (restart-subsystem)
	"Help"		    (describe-editor-subsystem) ;(#frame-list-help)
    )
))

; #frame-list-frame-id returns the integer index of the frame whose listing
; line dot now lies
; 
(defun (#frame-list-frame-id
    (save-excursion
	(beginning-of-line)
	(get-word-in-buffer)
    )
))

(defun (#frame-list-frame-to-top
    (switch-to-frame (#frame-list-frame-id)
	(frame-to-top)
	(update-current-frame)
    )
))
(defun (#frame-list-show-frame
    (switch-to-frame (#frame-list-frame-id)
	(show-frame)
	(update-current-frame)
    )
))
(defun (#frame-list-hide-frame
    (switch-to-frame (#frame-list-frame-id)
	(hide-frame)
	(update-current-frame)
    )
))
(defun (#frame-list-open-frame
    (switch-to-frame (#frame-list-frame-id)
	(open-frame)
	(update-current-frame)
    )
))
(defun (#frame-list-close-frame
    (switch-to-frame (#frame-list-frame-id)
	(close-frame)
	(update-current-frame)
    )
))
(defun (#frame-list-frame-to-bottom
    (switch-to-frame (#frame-list-frame-id)
	(frame-to-bottom)
	(update-current-frame)
    )
))


(defun (#frame-list-pop-to-frame
    (switch-to-frame (#frame-list-frame-id))
    (open-frame)
    (frame-to-top)
;    (mouse-to-frame)
))

; #frame-list-delete-frame deletes the frame whose name appears at the
; beginning of the current line.  This is only to be installed as the
; point-delete action in a frame-list buffer.
;
(defun (#frame-list-delete-frame  $frame
    (beginning-of-line)
    (if (|  (!= (setq $frame (#frame-list-frame-id))
		(current-frame)
	    )
	    (confirm ":_really delete current frame? ")
	)
	(progn
	    (kill-current-line)
	    (delete-frame $frame)
	    (message "deleted frame " $frame)
	)
    )
))

; (defun (#frame-list-help   $listbuf
;     (use-typeout-window "*help*"
; 	(erase-buffer)
; 	(insert-string
; "You are editing a list of the existing frames.  You can move around in the\n"
; "listing buffer, and do things to the frame on whose name dot lies by\n"
; "typing one of the following commands:\n"
; "    RETURN, e	Examine indicated frame\n"
; "    d		Delete indicated frame\n"
; "    r		Remove this listing line without harming the frame itself\n"
; "    ^H, p	move to Previous line\n"
; "    SPACE, n	move to Next line\n"
; "    l		regenerate the list\n"
; "    c		close (iconify) frame\n"
; "    o		open (de-iconify) frame\n"
; "    b		bring frame to bottom\n"
; "    t		bring frame to top\n"
; "    b		bring frame to bottom\n"
; "    h		hide frame\n"
; "    s		show frame\n"
; "    q		quit (exit) this frame-list editor\n"
; "    ?		help (this message)\n"
; 	)
; 	(beginning-of-file)
;     )
; ))

;----------------------------------------------------------------------
; session-wide typein and announcement frame
;----------------------------------------------------------------------

(setq-default &typein-frame -1)		; use current frame
(setq-default &announcement-frame -1)	; use current frame
(setq-default &error-frame -1)		; use current frame

(declare-global @typein-frame)

(defun (toggle-typein-frame
    (if (single-frame-terminal)
	(error-message "only one frame available")
    )
    (#enter-minor-mode "@typein-frame"
	; turn it on
	(progn
	    (if (< &typein-frame 0)
		(save-window-excursion
		    (create-dbox-frame)
		    (make-typein-frame)
		    (setq &typein-frame (current-frame))
		    (setq &announcement-frame &typein-frame)
		    (setq &error-frame &typein-frame)

		    (toggle-cursor)
		    (set-frame-font-name    "Courier-Bold.18")
		    (set-font-fixed-pitch "true")
		    (set-frame-client-size  102 1)
		    (set-frame-location 0 872)
		    (set-window-layout
		       "1 0 0\n1 102 8 0  1 0 1	|  Minibuf0\n")
		)
	    )
	    (set-typein-hook "#typein-hook")
	    (set-announce-hook "#announce-hook")
	    (set-error-hook "#error-hook")
	)
	; turn it off
	(progn
	    (set-typein-hook "nothing")
	    (set-announce-hook "nothing")
	    (delete-frame &typein-frame)
	    (delete-frame &announcement-frame)
	    (delete-frame &error-frame)
	    (setq &typein-frame -1)
	    (setq &announcement-frame -1)
	    (setq &error-frame -1)
	)
    )
))

; make-typein-frame makes the current frame be the session-wide typein frame.
; 
(defun (make-typein-frame
    (if (single-frame-terminal)
	(error-message "only one frame available")
    )
    (delete-other-windows)
    (delete-mini-window)

    ; if frame is only one line high, split-current-window will error out
    ; 
    (error-occurred
	(split-current-window)
	(previous-window)
	(switch-to-buffer "*panel*")
	(next-window)
    )
    (make-mini-window)

    (setq &typein-frame (current-frame))
    (setq &announcement-frame (current-frame))
    (toggle-typein-frame 1)
))

(defun (#typein-hook
    (if (>= &typein-frame 0)
	(progn		$typein
	    (setq $typein "")
	    (if (switch-to-frame &typein-frame	$err
		    (toggle-cursor)
		    (setq $err (error-occurred
			(setq $typein (mini-window-get-typein
			    (&typein-break-space)
			    (&typein-prefix)
			    (&typein-prompt)
			))
		    ))
		    (toggle-cursor)
		    $err
		)
		(error-message (last-error-message))
	    )
	    $typein
	)
	(mini-window-get-typein
	    (&typein-break-space)
	    (&typein-prefix)
	    (&typein-prompt)
	)
    )
))

(defun (#announce-hook
    (if (>= &announcement-frame 0)
	(switch-to-frame &announcement-frame
	    (message-for 0 (announcement-message))
	    0
	)
	1	    ; use default announcement mechanism
    )
))

(defun (#error-hook
    (if (>= &error-frame 0)
	(progn
	    (message-for 0 (last-error-message))
	    0
	)
	1
    )
))


;----------------------------------------------------------------------
; frame positioning and sizing
;----------------------------------------------------------------------

; #rmove-frame <dx> <dy> moves the current frame by <dx>, <dy> in its parent
; coordinate space.
; 
(defun (#rmove-frame
    (set-frame-location
	(+ (arg 1 ": #rmove-frame (dx) ") (get-frame-x))
	(+ (arg 2 ":_dy ") (get-frame-y))
    )
))

; #rresize-frame <delta-width> <delta-height> resizes the current frame
; so that it is <delta-width>, <delta-height> bigger than it presently is.
; 
(defun (#rresize-frame
    (set-frame-size
	(+ (arg 1 ": #rresize-frame (dw) ") (get-frame-width))
	(+ (arg 2 ":_dh ") (get-frame-height))
    )
))

; #rresize-frame-client <delta-width> <delta-height>
; resizes the current frame so that its client is <delta-width>,
; <delta-height> bigger than it presently is.
; 
(defun (#rresize-frame-client
    (set-frame-client-size
	(+ (arg 1 ": #rresize-frame-client (dw) ") (get-frame-client-width))
	(+ (arg 2 ":_dh ") (get-frame-client-height))
    )
))

(defun (move-frame-up	    (#rmove-frame 0 prefix-argument)))
(defun (move-frame-down	    (#rmove-frame 0 (- prefix-argument))))
(defun (move-frame-right    (#rmove-frame prefix-argument 0)))
(defun (move-frame-left	    (#rmove-frame (- prefix-argument) 0)))
(defun (enlarge-frame-height (#rresize-frame-client 0 prefix-argument)))
(defun (shrink-frame-height (#rresize-frame-client 0 (- prefix-argument))))
(defun (enlarge-frame-width (#rresize-frame-client prefix-argument 0)))
(defun (shrink-frame-width  (#rresize-frame-client (- prefix-argument) 0)))

;----------------------------------------------------------------------
; Frame label typein
;----------------------------------------------------------------------

(setq-default &frame-mode-frame -1)
(defun (#frame-self-insert
    (if (!= &frame-mode-frame (current-frame))
	(progn
	    (setq &frame-mode-frame (current-frame))
	    (erase-buffer)
	    (insert-string (get-frame-label))
	)
    )
    (save-excursion
	(mark-whole-buffer)
	(set-frame-label (region-to-string))
    )
))

(defun (#frame-label-editor
    (#enter-subsystem "#frame-label-editor"
	(progn 
	    (setq @command-read-hook "#frame-self-insert")
	)
	(setq @command-read-hook "nothing")
    )
))

; This is a hack until key events in the frame canvas are handled properly.
; 
(setq-default @frame-control-bar 0)
(defun (frame-control-bar
    (#enter-minor-mode	"@frame-control-bar"
	(progn 
	    (save-window-layout (concat "*frame-" (current-frame) "*"))
	    (top-window)
	    (split-window-nicely 1)
	    (top-window)
	    (split-window-nicely 0)
	    (top-window)

	    (switch-to-buffer "*frame-label*")
	    (setq needs-checkpointing 0)
	    (setq mode-line-format
		"   frame label window    --  edit frame label here    ")
	    (#frame-label-editor)

	    (next-window)
	    (switch-to-buffer "*frame-control*")
	    (setq mode-line-format
		"   frame control window  --  motion commands move frame    ")
	    (use-local-map "@frame-keymap")
	)
	(progn
	    (restore-window-layout (concat "*frame-" (current-frame) "*"))
	)
    )
))

;----------------------------------------------------------------------
; Load time initialization
;----------------------------------------------------------------------

(with-local-map "@frame-keymap"
    (local-rebind "meta-digit"		"digit")
    (local-bind-to-key "argument-prefix"	"\eu")

    (local-rebind "move-frame-up"	"previous-line")
    (local-rebind "move-frame-down"	"next-line")
    (local-rebind "move-frame-right"	"forward-character")
    (local-rebind "move-frame-left"	"backward-character")

    (local-rebind "enlarge-frame-height" "enlarge-window")
    (local-rebind "shrink-frame-height"	"shrink-window")
    (local-bind-to-key "enlarge-frame-width"	"\ef")
    (local-bind-to-key "shrink-frame-width"	"\eb")
    (local-bind-to-key "enlarge-frame-height"	"\en")
    (local-bind-to-key "shrink-frame-height"	"\ep")
)

