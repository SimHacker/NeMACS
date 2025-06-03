; window.ml	commands for doing things to windows
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; Here are definitions of new window manipulation commands that try to
; minimize screen repainting, which can make life much easier on slow
; terminal connections.
;
;DESCRIPTION
;
; split-window-nicely	splits the current window without moving the text
; 			around.  This is much friendlier at slow baud
; 			rates, since it takes very little time to repaint
; 			the screen afterwards.  If it is given an argument
; 			n, it makes the top window be n lines high if n is
; 			positive, or the bottom window n lines high if n is
; 			negative.  If invoked interactively, the argument
; 			is read as a prefix argument; if invoked from
; 			MLisp, it is read as the first MLisp argument.
;
; delete-window-nicely	deletes the current window, but gives the space
; 			back to the window above (if prefix argument given)
; 			or below (if no prefix argument) in such a way that
; 			the text in that window does not move around.
;
; delete-other-windows-nicely	deletes the other windows, giving the space
; 			taken by the windows above to text before dot, and
; 			the space taken by windows below to text below dot,
; 			in such a way that the text in the current window
; 			does not move around.
; 
; transpose-windows	swaps the current window with the next window.  The
;			"next window" is the one to which next-window would
;			move -- if the current window is the last one (bottom)
;			the next window is the first window (top).
;
; split-to-buffer	pops up a new window on the given buffer.  Accepts a
;			prefix argument that gives the size of the new window.
;			Recommended key binding is ^X-s.
;
; top-mini-window	moves the miniwindow to the top of this frame.  This
;			does not affect other frames.  The miniwindow is
;			used to display announcement messages, such as "Wrote
;			the file", and error messages.  It is also used to
;			collect typein from the user.
;			
; bottom-mini-window	moves the miniwindow to the bottom of this frame.
;			This does not affect other frames.
; 
;----------------------------------------------------------------------

; set-window-height makes the current window be exactly the given height,
; unless it cannot be changed because it or its neighbors are frozen.
; 
(defun (set-window-height   $height
    (setq $height (arg 1 ": set-window-height (lines) "))
    (while (error-occurred
	    (provide-prefix-argument (-	 $height
					 (window-height)
				     )
		(enlarge-window)
	    )
	)
	(-- $height)
    )
))

(defun (split-window-nicely	$topheight $oldheight
    (if (interactive)
	(if prefix-argument-provided
	    (setq $topheight prefix-argument)
	    (setq $topheight (/ (window-height) 2))
	)

	(if (error-occurred
		(setq $topheight (arg 1 ": split-window-nicely ")))
	    (setq $topheight (/ (window-height) 2))
	)
    )

    (if (< $topheight 0)
	(+= $topheight (- (window-height) 1))
    )
    (save-excursion
	(set-mark)
	(beginning-of-window)
	(split-current-window)	    ; split, leaves us in bottom window
	(previous-window)
	(line-to-top-of-window)
	(exchange-dot-and-mark)	    ; put dot back where it was, mark
				    ; beginning of top window
	(provide-prefix-argument (- (window-height) $topheight)
	    (shrink-window)
	)
	(next-window)
	(exchange-dot-and-mark)	    ; mark at old dot, dot at start of top
	(provide-prefix-argument (+ 1 $topheight)
	    (next-line)
	)
	(line-to-top-of-window)
	(exchange-dot-and-mark)	    ; put dot back (mark is moved though)
    )
))

(defun (delete-window-nicely	$count $begin $winsize
    (if (| prefix-argument-provided
	   (= (current-window) 1)
	)
	; give space back to window below
	(progn
	    (save-excursion
		(next-window)
		(beginning-of-window)
		(setq $winsize (window-height))
		(setq $begin (dot))
		(previous-window)
	    )
	    (provide-prefix-argument 0 (delete-window))
	    (save-excursion
		(goto-character $begin)
		(provide-prefix-argument (- (window-height) $winsize)
		    (previous-line))
		(line-to-top-of-window)
	    )
	)
	; giving space to window above.  delete-window does the right thing
	; here.
	(delete-window)
    )
))

(defun (delete-other-windows-nicely $lines $window
    (if (= (current-window) 1)
	; give space back to first window. delete-other-windows works
	; nicely here.
	(delete-other-windows)
	(progn
	    (setq $window (current-window))
	    (setq $lines 0)	    ; find out how many lines will be
	    (top-window)	    ; deleted by adding up the size of
	    (while (< (current-window) $window)	    ; windows above the
		(progn		    ; current one.
		    (+= $lines (+ 1 (window-height)))
		    (next-window)
		)
	    )
	    (delete-other-windows)  ; delete the other windows
	    (provide-prefix-argument $lines (scroll-one-line-down))
				    ; move dot back down the number of
				    ; lines it "scrolled" up when we
				    ; deleted the other windows.
	)
    )
))
 
(defun (split-to-buffer	$buf
    (setq $buf (buffer-name-arg 1 ": split-to-buffer "))
    (pass-prefix-argument (call-interactively (split-window-nicely)))
    (if (> prefix-argument 0)
	(previous-window)
    )
    (switch-to-buffer $buf)
))

(defun (save-window	$sw-win
    (setq $sw-win (current-window))
    (progn-args 1)
    (goto-window $sw-win)
))

; transpose current window with the next window
; If current window is bottom one, switches it with the one above it.
; Does nothing if there is only one window.
; 
(defun (transpose-windows
	$start-dot-1	$start-dot-2
	$size-1		$size-2
	$buffer-1	$buffer-2

    ; do nothing if there is only one window
    (if (> (number-of-windows) 1)
	(progn
	    ; if in the bottom window, switch it with the one above it
	    (if (= (current-window) (number-of-windows))
		(previous-window)
	    )
	    (save-excursion 
		(beginning-of-window)
		(setq $start-dot-1 (dot))
	    )
	    (setq $size-1 (window-height))
	    (setq $buffer-1 (current-buffer-name))
	    (next-window)
	    (save-excursion
		(beginning-of-window)
		(setq $start-dot-2 (dot))
	    )
	    (setq $size-2 (window-height))
	    (setq $buffer-2 (current-buffer-name))

	    (delete-window)
	    (split-window-nicely $size-2)
	    (previous-window)

	    ; now we are at the top of the uppermost window.
	    (switch-to-buffer $buffer-2)
	    (goto-character $start-dot-2)
	    (line-to-top-of-window)
	    (next-window)
	    (switch-to-buffer $buffer-1)
	    (goto-character $start-dot-1)
	    (line-to-top-of-window)
	)
    )
))

(defun (move-mode-line-up
    (if (= (current-window) (- (mini-window) 1))
	; want to move the miniwindow''s modeline
	(save-excursion
	    ; We have to code around an oddness in the window-drawing code
	    ; that keeps from clearing the minibuffer if it is empty, which
	    ; would otherwise cause it to trail garbage as we move it up.
	    ; We first move down to the next window, which will be the
	    ; minibuffer if it is active (non-empty).  If it is, then we
	    ; needn''t do anything further -- the display update will clear
	    ; the line formerly occupied by it.  Otherwise, we write a
	    ; space into the minibuffer to make it non-empty so that it
	    ; will get cleared on the next display update.
	    (goto-window (mini-window))
	    (if (! (buffer-size))
		(message " ")
	    )
	    (pass-prefix-argument (enlarge-window))
	)
	; it is not the bottom modeline
	(progn
	    (pass-prefix-argument (shrink-window))
	)
    )
))

;----------------------------------------------------------------------
; miniwindow control functions
;----------------------------------------------------------------------

(defun (bottom-mini-window
    (delete-mini-window)	    ; delete existing one, if any
    (goto-window (number-of-windows))
    (error-occurred
	(split-current-window)
    )
    (set-window-flags 8)    ;  turn off modeline
    (provide-prefix-argument (- (window-height) 1)
	(shrink-window)
    )
    (make-mini-window)
    (set-window-flags 8)    ;  turn off modeline
    (previous-window)
))

(defun (top-mini-window
    (delete-mini-window)	    ; delete existing one, if any
    (goto-window 1)
    (error-occurred		    ; go to top window
	(split-current-window)
	(previous-window)
    )
    (set-window-flags 0)	    ;  turn on modeline
    (provide-prefix-argument (- (window-height) 1)
	(shrink-window)
    )
    (make-mini-window)		    ; this switches to minibuffer
    (set-window-flags 0)	    ;  turn on modeline
    (setq mode-line-format  "-----  typein window -----")
    (next-window)
))

;----------------------------------------------------------------------
; Placard window - "permanent" window at top of screen
;----------------------------------------------------------------------

; use-placard-window behaves somewhat like use-typeout-window, except that
; it leaves the window up instead of taking it down.  This is an alternative
; to pop-up-frames.
; 
(defun (use-placard-window   $buf
    (setq $buf (arg 1 ": display-in-placard-window (buffer) "))
    (temp-use-buffer $buf
	(progn-args 1)
    )
    (save-excursion
	(if (! (buffer-is-visible $buf))
	    (progn
		(overlay-top-window 6)
		(switch-to-buffer $buf)
		(setq mode-line-format
"--------------------------------------------------")
		(freeze-window 1)
		(guard-window 1)
	    )
	    (pop-to-buffer $buf)
	)
    )
))

; windows-on-all-buffers creates a modeline-only window for each
; existing buffer.  This is a handy alternative to edit-buffer-list.
; 
(defun (windows-on-all-buffers	$$w
    (use-scratch-buffer
	(delete-other-windows)
	(for-each-selected-buffer
	    (| prefix-argument-provided
	       (! (buffer-is-scratch %buffer-to-test))
	    )
	    (save-excursion
		(goto-window (++ $$w))
		(split-window-nicely 0)
		(previous-window)
		(switch-to-buffer %buffer-to-test)
		(setq %buffer-scan-continue
		    (< $$w (number-of-windows))
		)
	    )
	)
    )
))


; next-screen-line moves to the next line in the current window, but moves
; to the next window when at the bottom of the window instead of scrolling
; as next-line does.  This skips the modeline (if the window
; has one), unless the window is only one line high.
; NOTE: This tries to handle prefix args but doesn't always work if more
; than one window is crossed.  Fix this!
; 
(defun (next-screen-line		$ldot
    (setq $ldot (dot))
    (if (|  (is-last-line)
	    (progn (pass-prefix-argument (next-line)) (! (dot-is-visible)))
	)
	(progn	$col $line
	    (goto-character $ldot)
	    (setq $col (current-column))
	    (setq $line (- (window-height) (dot-is-visible)))
	    (next-window)
	    (beginning-of-window)
    
	    (setq $line (- prefix-argument $line))
	    (provide-prefix-argument (-- $line) (next-line))
	    (beginning-of-line)
	    (move-to-column $col)
	)
    )
))

; previous-screen-line moves to the previous line in the current window, but
; moves to the previous window when at the top of the window instead of
; scrolling as previous-line does.  This skips the modeline (if the window
; has one), unless the window is only one line high.
; 
(defun (previous-screen-line		$ldot	$line	$col
    (setq $ldot (dot))
    (setq $line (dot-is-visible))
    
    (if (|  (is-first-line)
	    (< $line prefix-argument)
	)
	(progn
	    (goto-character $ldot)
	    (setq $col (current-column))
	    (setq $line (dot-is-visible))
	    (previous-window)
	    (end-of-window)

	    (setq $line (- prefix-argument $line))
	    (provide-prefix-argument (-- $line) (previous-line))
	    (beginning-of-line)
	    (move-to-column $col)
	)
	(pass-prefix-argument (previous-line))
    )
))

; window-edit-mode binds ^N and ^P so they move between windows, and ^O and ^K
; so they enlarge and shrink the window.  This is similar to frame-control-bar
; in that it draws analogy in resizing windows to commands that move over,
; insert, and delete text.
; 
(declare-global @window-edit-mode)
(defun (window-edit-mode
    (#enter-minor-mode "@window-edit-mode"
	(progn
	    (global-rebind "next-screen-line"		"next-line")
	    (global-rebind "previous-screen-line"	"previous-line")
	    (global-rebind "enlarge-window"	"newline-and-backup")
	    (global-rebind "shrink-window"	"kill-to-end-of-line")
	)
	(progn
	    (global-rebind "next-line"			"next-screen-line")
	    (global-rebind "previous-line"		"previous-screen-line")
	    (global-rebind "newline-and-backup"		"enlarge-window")
	    (global-rebind "kill-to-end-of-line"	"shrink-window")
	)
    )
))

;----------------------------------------------------------------------
; Window flags
;----------------------------------------------------------------------

(setq-default #wf-frozen	1)
(setq-default #wf-guarded	2)
(setq-default #wf-inverse	4)
(setq-default #wf-nomodeline	8)
(setq-default #wf-topmodeline	16)
(setq-default #wf-noinvmodeline	32)

(defun (or-window-flags
    (set-window-flags (bit| (set-window-flags) (arg 1 ": or-window-flags ")))
))

(defun (and-window-flags
    (set-window-flags (bit& (set-window-flags) (arg 1 ": and-window-flags ")))
))

(defun (xor-window-flags
    (set-window-flags (^ (set-window-flags) (arg 1 ": xor-window-flags ")))
))

; turn the current window''s modeline on or off
; 
(defun (toggle-mode-line
    (xor-window-flags #wf-nomodeline)
))

;----------------------------------------------------------------------

(global-rebind "split-window-nicely"		"split-current-window")
(global-rebind "delete-window-nicely"		"delete-window")
(global-rebind "delete-other-windows-nicely"	"delete-other-windows")
 
