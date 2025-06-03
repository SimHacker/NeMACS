; rtext.ml	view buffer as formatted text
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; An rtext-view interprets the contents of a buffer as formatted text, with
; embedded textual layout rules and directives such as mixed fonts, typefaces,
; super- and sub-scripting, etc.
;
; The second part of this file allows various facilities within Emacs, such as
; the word description facility, to use the the formatted text views.


(declare-buffer-specific
    @rtext-view		    ; nonzero if this buffer has an active rtext view
)
(setq-default &rtext-tab-size 8)

; rtext-view sets up the current buffer so that executing the buffer via
; ^X-^L will draw its formatted text in the canvas.
; 
(defun (rtext-view
    (pass-prefix-argument (#enter-view "@rtext-view"
	; turn it on
	(progn
	    (setq @ps-view-filter		"#rtext-view-filter")
	    (setq @ps-view-frame-class		"RTextFrame")
	    (setq @ps-view-header-file		"rtext.ps")
            (setq @view-is-ps			1)
	)
    ))
))


; #rtext-view-filter converts the text in the current buffer
; into postscript code that will render it.
; 
(defun (#rtext-view-filter  $pbuf
    (beginning-of-file)
    (error-occurred (re-replace-string "[()]" "\\\\&"))
    (while (! (eobp))
	(beginning-of-line)
;	(if (! (eolp))
;	    (progn
		(insert-string  "(")
		(end-of-line)
		(insert-string ") nl")
;	    )
;	)
	(next-line)
    )
    (beginning-of-file)
    (insert-string  "InitPage\n"
		    "erasepage TopOfPage /FixedPitch false def /RenderTabSize "
			&rtext-tab-size
			" def romanfont setfont\n"
    )
    (#ps-decode-effects)
    (end-of-file)
    (insert-string "\nEndOfPage\n")
))


;----------------------------------------------------------------------
; encoding effects by embedded character codes
;----------------------------------------------------------------------

; These are invoked in the unformatted rtext source buffer.
; 

(defun (embolden-word
    (backward-word)
    (insert-string "@b{")
    (forward-word)
    (insert-string "}")
))

(defun (enlarge-word
    (backward-word)
    (insert-string "@l{")
    (forward-word)
    (insert-string "}")
))

(defun (enlarge-region
    (save-excursion 
	(if (> (dot) (mark))
	    (exchange-dot-and-mark)
	)
	(insert-string "@l{")
	(exchange-dot-and-mark)
	(insert-string "}")
    )
))

(defun (italicize-region
    (save-excursion 
	(if (> (dot) (mark))
	    (exchange-dot-and-mark)
	)
	(insert-string "@i{")
	(exchange-dot-and-mark)
	(insert-string "}")
    )
))

(defun (embolden-word-globally
    (save-search
	(error-occurred
	    (re-replace-string (arg 1 ": embolden-word-globally ") "@b{&}")
	)
    )
))

;----------------------------------------------------------------------
; ps code massaging
;----------------------------------------------------------------------

; the #ps- commands operate on ps source code
; 

(defun (#ps-decode-effects
    (beginning-of-file)
    (save-search
	(error-occurred
	    (replace-string "\t" ") 1 tab (")
	)
	(error-occurred
	    (re-replace-string (concat "@\\([^{]*\\){\\([^}]*\\)}")
		(concat ") \\1 (\\2) r (")
	    )
	)
    )
))


;----------------------------------------------------------------------
; Rich text views of Emacs word descriptions
;----------------------------------------------------------------------

(setq-option-default draw-info-nodes 0)

; #emacs-doc-view-filter converts the Emacs word description in the current
; buffer to postscript, emboldening the word given by @emacs-doc-word (in the
; viewed buffer) whereever it occurs.
; 
(defun (#emacs-doc-view-filter	$edv-word
    (temp-use-buffer %view-buffer (setq $edv-word  @emacs-doc-word))
    (beginning-of-file)
    (set-mark)
    (insert-string $edv-word "    ")
    (enlarge-region)
    (insert-string "\n\n")
    (embolden-word-globally $edv-word)
    ; italicize info footnotes
    (save-search
	(error-occurred
	    (re-replace-string "*[Nn]ote\\([^:]*:[^:]*:\\)" "@i{\\1}")
	)
	(error-occurred
	    (re-replace-string "<\\([^>]*\\)>" "@i{\\1}")
	)
    )
    (#rtext-view-filter)
))

(declare-buffer-specific
    @emacs-doc-view		; nonzero if buffer has emacs-doc view
    @emacs-doc-word		; word of which buffer is a description
)

(setq-default @emacs-doc-word	"Whoops")

(defun (emacs-doc-view
    (pass-prefix-argument (#enter-view "@emacs-doc-view"
	(progn
	    (setq @ps-view-filter		"#emacs-doc-view-filter")
	    (setq @ps-view-frame-class		"RTextFrame")
	    (setq @ps-view-header-file		"rtext.ps")
            (setq @view-is-ps			1)
	)
    ))
))

; #show-word-description assumes the current buffer contains documentation on
; the word given by arg 1.  It draws the buffer in a viewport window.
; 
(defun (#show-word-description	$swd-word
    (setq $swd-word (arg 1 ": #show-word-description "))
    (setq @emacs-doc-word $swd-word)
    (provide-prefix-argument 1 (emacs-doc-view))
    (draw-current-buffer
	(label-frame $swd-word "paper")
	(open-frame)
    )
))

; #describe-entry-presentation-hook replaces the definition in
; desword.ml with one that renders the description
; in a canvas.
; 
; CROCK! CROCK!  We load desword.ml first if necessary so it won't get
; autoloaded later and override our special definition here.
; 
(if (! (is-function-bound "#describe-entry-presentation-hook"))
    (load "desword.ml")
)

(defun (#describe-entry-presentation-hook
    (if draw-word-descriptions
	(#show-word-description %desword-word)
	(#default-present-entry)
    )
))

;----------------------------------------------------------------------
; Rich text view of info node
;----------------------------------------------------------------------

(setq-option-default draw-word-descriptions 0)

(declare-buffer-specific
    @info-node-view		; nonzero if buffer has emacs-doc view
)

(defun (info-node-view
    (pass-prefix-argument (#enter-view "@info-node-view"
	(progn
	    (setq @ps-view-filter		"#info-view-filter")
	    (setq @ps-view-frame-class		"RTextFrame")
	    (setq @ps-view-header-file		"rtext.ps")
            (setq @view-is-ps			1)
	)
    ))
))

; #show-info-node assumes the current buffer contains an info node.
; 
(defun (#show-info-node	    $sin-node
    (setq $sin-node (arg 1 ": #show-info-node "))
    (provide-prefix-argument 1 (info-node-view))
    (draw-current-buffer
	(label-frame $sin-node "paper")
	(open-frame)
    )
))

; #info-view-filter converts the info node in the current buffer to
; postscript, emboldening the given word whereever it occurs.
; 
(defun (#info-view-filter
    (beginning-of-file)
    (mark-line)
    (narrow-bounds-region
	(error-occurred
	    (re-replace-string ":\\([^,\t\n]*\\)[,\t\n]"    "@b{\\1}  "
	    )
	)
    )
    (next-line)
    (beginning-of-line)

    ; italicize info footnotes
    (error-occurred
	(re-replace-string "* *[Nn]ote\\([^:]*:[^:]*:\\)" "(note @i{\\1})")
    )
    ; italicize strings enclosed in angle brackets
    (error-occurred
	(re-replace-string "<\\([^>]*\\)>" "@i{\\1}")
    )
    ; italicize menu labels, tab the contents
    (error-occurred
	(re-replace-string "^* [Mm]enu:[^\n]*$" "\n")
	(re-replace-string "^* \\([^:]*\\):[^:]*:[ \t]*" "@i{\\1}\t")
    )
    (#rtext-view-filter)
))

;----------------------------------------------------------------------
; interface to info.ml
;----------------------------------------------------------------------

; #info-presentation-hook is called by info just before it displays an info
; entry to the user.
; 
(defun (#info-presentation-hook
    (if draw-info-nodes
	(#show-info-node)
    )
))

(defun (#info-exit-hook
    (delete-drawing-frame)
))

