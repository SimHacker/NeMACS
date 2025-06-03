; screenplay.ml		major mode for editing screenplays
; 
;	    Copyright (c) 1988 UniPress Software, Inc.
;
; To arrange that files with a .sp extension be edited in screenplay-mode:
;	(auto-major-mode "screenplay-mode" "*.sp")
; 
; screenplay-mode	sets up the current buffer for editing a screenplay.
; 
; The following keys are among the most interesting in screenplay mode:
; 
;   RETURN	    Begins the next context; for example, if you are typing
;		    in a scene title, hitting RETURN will format the scene
;		    title and open an empty space for you to type in the
;		    description for that scene.
;
;   TAB		    Switches to the next context without creating an empty
;		    space.  THIS WILL PROBABLY BE TAKEN OVER BY RETURN
;		    -- it will be better to have only one "magic" character,
;		    RETURN, rather than TAB as well.
; 
; 
; EXAMPLE:
; 
; 62	INT COMMAND CENTER - REBEL BASE - DAY		    62
;
;	The command center is quiet but tense, a marked contrast to the
;	rushing about on the hangar deck.  Only the buzz of complicated
;	electronic equipment overrides the silence.  General Rieekan watches
;	over the shoulder of a RADARMAN as hundreds of small dots dance
;	across a scope readout.  Leia joins him.
; 
;			    RADARMAN
;	    Imperial assault craft have landed on the far side.
;
;			    RIEEKAN
;	    If they reach the power generators, that will be the
;	    end of our energy shield.
;
; LATER:
;   list of scenes sorted by day/night, int/ext
;   list of scenes sorted by speakers
;   list of speakers and what scenes they are in
; 
;   renumber-scenes	assign sequential numbers to scenes.  Be careful of
;			references to other scenes.
;   
;   
; CONTEXTS:
;   scene
;	scene title
;	scene description
;	dialog
;	    speaker title
;	    speech
;
; Layout:   (based on indentation)
;   scene title
;
;	scene description
;
;	    speaker title
;	    speech
;
; Blank lines occur only:
;   after scene title
;   after scene descriptions
;   after speeches
; 
; Speeches and scene descriptions never have embedded blank lines.
; 
; RETURN    in scene title, begins scene description.
;	    in scene description, begins speech title
;	    in speech title, begins speech
;	    in speech, begins scene description (tab to get speech title)
;	    on blank line, begins new scene
; 
; TAB	    in scene description, begin speech title
; 
; 
;----------------------------------------------------------------------

(autoload "#setup-bubbles"  "bubbles.ml")

(defun (screenplay-mode
    (text-mode)

    (setq tab-stops "        T       T              T                T   T")
    (setq case-fold-search  1)
    (setq body-regexp	    "^[0-9]+")
    (setq @context-sensor   "screenplay-context-sensor")
    (use-abbrev-table	    "screenplay")

    (set-point-menu-hook "menu-screenplay-mode")
    (local-bind-to-key "screenplay-tab"	"\t")
    (local-rebind "next-scene" "forward-paragraph")
    (local-rebind "backward-scene" "backward-paragraph")

    (scene-title-mode)
    (#setup-bubbles)
))

(defun (menu-screenplay-mode
    (point-menu "Screenplay"
	"Begin new scene"	(begin-new-scene)
	"Next scene"		(next-scene)
	"Previous scene"	(progn 
				    (previous-scene)
				    (save-command-context)
				)
	"Fill paragraph"	(#fill-for-context)
	"Edit abbrevs"		(edit-screenplay-abbrevs)
	"List scenes in buffer"	(call-interactively (list-scenes))
	"List scenes sorted day/nite, int/ext"
				(call-interactively (list-sorted-scenes))
	"List speakers"		(call-interactively (list-speakers))
	"Renumber scenes"	(call-interactively (renumber-scenes))
    )
))

(defun (edit-screenplay-mode-options
    (edit-options
	"screenplay"
	"bubble"
    )
))
;----------------------------------------------------------------------
(defun (scene-title-mode
    (#enter-major-mode "scene-title-mode"
	(progn	    ; turn it on
	    (setq mode-string "Scene title")
	    (setq left-margin 1)
	    (setq right-margin 72)
	    (local-bind-to-key "begin-scene-description"  "\r")
	)
	(progn	    ; turn it off
	    (save-excursion	$number
		(beginning-of-scene)
		(set-mark)
		(forward-word)
		(setq $number (region-to-string))
		(end-of-line)
		(set-mark)
		(backward-word)
		(if (! (looking-at $number))	; if not already same number
		    (progn
			(if (looking-at "[0-9]+") ; if it is some other number
			    (delete-next-word)	; delete it
			)
			(end-of-line)
			(delete-white-space)
			(slide-to-column 67)
			(insert-string $number)
		    )
		)
		(mark-line)
		(case-region-upper)
	    )
	)
    )
))
(defun (scene-description-mode
    (#enter-major-mode "scene-description-mode"
	(progn
	    (setq mode-string "Scene description")
	    (setq left-margin 9)
	    (setq right-margin 67)
	    (local-bind-to-key "end-scene-description"  "\r")
	)
    )
))
(defun (speaker-name-mode
    (#enter-major-mode "speaker-name-mode"
	(progn
	    (setq mode-string "Speaker name")
	    (setq left-margin 32)
	    (setq right-margin 77)
	    (local-bind-to-key "begin-speech"  "\r")
	    (set-begin-fill-hook "#speaker-name-begin-fill-hook")
	)
	(progn
	    (set-begin-fill-hook "#text-begin-fill-hook")
	)
    )
))
(defun (speech-mode
    (#enter-major-mode "speech-mode"
	(progn
	    (setq mode-string "Speech")
	    (setq left-margin 17)
	    (setq right-margin 55)
	    (local-bind-to-key "begin-scene-description"  "\r")
	    (set-begin-fill-hook "#speech-begin-fill-hook")
	)
	(progn
	    (set-begin-fill-hook "#text-begin-fill-hook")
	)
    )
))

; screenplay-context-sensor returns, as a string, the name of the
; major mode appropriate for the context in which dot now lies.
; 
(defun (screenplay-context-sensor	$indent
    (setq $indent   (current-indent))
    (if (> $indent 17)	    "speaker-name-mode"
	(> $indent 9)	    "speech-mode"
	(> $indent 1)	    "scene-description-mode"
	(= $indent 1)	    "scene-title-mode"
    )
))

; current-scene-number returns the number assigned to the current scene.
; This is simply the number that most recently appears in column one.
; 
(defun (current-scene-number
    (save-excursion
	(if (error-occurred (re-search-reverse "^\\([0-9]+\\)"))
	    1
	    (progn (region-around-match 1) (region-to-string))
	)
    )
))

; backward-scene	go to start of this scene, or prev scene if at start
; forward-scene		go to end of this scene, or next scene if at end
; previous-scene	go to beginning of previous scene
; next-scene		go to beginning of next scene
; beginning-of-scene	go to beginning of this scene
; end-of-scene		go to end of this scene

(defun (backward-scene
    (if (error-occurred (re-search-reverse "^[0-9]+"))
	(beginning-of-file)
    )
))
(defun (forward-scene
    (next-scene)
    (end-of-scene)
))
(defun (beginning-of-scene
    (if (! (looking-at "^[0-9]+"))	; if not at beginning already
	(if (error-occurred (re-search-reverse ""))
	    (beginning-of-file)
	)
    )
))
(defun (end-of-scene
    (next-scene)
    (span-string-reverse " \t\n")
))
(defun (previous-scene
    (beginning-of-scene)
    (if (error-occurred (re-search-reverse "^[0-9]+"))
	(beginning-of-file)
    )
))
(defun (next-scene
    (end-of-line)
    (if (error-occurred (re-search-forward "^[0-9]+"))
	(end-of-file)
	(search-reverse "")
    )
))

; begin-new-scene finds the next logical place for a scene to begin,
; inserts a template title for the next scene, and enters
; scene-title-mode.
; 
(defun (begin-new-scene
    (next-scene)	    ; go to beginning of next scene
    (set-mark)
    (span-string-reverse " \t\n")
    (erase-region)
    (scene-title-mode)
    (insert-string "\n\n" (+ (current-scene-number) 1) "\t\n\n")
    (previous-line)
    (previous-line)
    (end-of-line)
    (save-excursion
	(insert-bubble "scene title")
    )
))

(defun (begin-scene-description
    (scene-description-mode)
    (end-of-line)
    (newline)
    (newline)
    (slide-to-column left-margin)
    (save-excursion
	(insert-bubble "scene description")
    )
))

; speech -> speaker name -> scene desc -> scene title

; end-scene-description is bound to return in scene-description-mode.
; 
(defun (end-scene-description
    (if (save-excursion
	    (goto-current-indent)
	    (if (looking-at &bubble-regexp)
		(pop-bubble)
	    )
	    (& (eolp) (> (current-column) 9))
	)
	(begin-new-scene)
	(progn
	    (speaker-name-mode)
	    (beginning-of-line)
	    (if (looking-at "^[ \t]*$")
		(delete-white-space)
		(progn
		    (end-of-line)
		    (newline)
		    (newline)
		)
	    )
	    (slide-to-column left-margin)
	    (save-excursion
		(insert-bubble "speaker name")
	    )
	)
    )
))

(defun (begin-speech
    (if (save-excursion
	    (goto-current-indent)
	    (if (looking-at &bubble-regexp)
		(pop-bubble)
	    )
	    (& (eolp) (> (current-column) 17))
	)
	(begin-new-scene)
	(progn
	    (newline)
	    (save-excursion
		(previous-line)
		(mark-line)
		(delete-white-space)
		(slide-to-column left-margin)
		(case-region-upper)
	    )
	    (speech-mode)
	    (slide-to-column left-margin)
	    (save-excursion
		(insert-bubble "speech")
	    )
	)
    )
))

; screenplay-tab is bound to tab in screenplay-mode.  It inserts whitespace
; to get to the next tabstop, and switches to the proper major mode for the
; indentation of the line.
; 
(defun (screenplay-tab	$last-context
    (if (= "scene-description-mode"
	    (setq $last-context (screenplay-context-sensor))
	)
	(tab)	; skip to speech-mode so the next tab will be speaker-name
    )
    (tab)
    (switch-context)
))

; #speech-begin-fill-hook is invoked by #fill-for-context (ESC-j) just
; before filling the current paragraph (i.e., speech).  Dot initially lies
; at the beginning of the speaker title that precedes the current speech, so
; here we move it to the beginning of the speech.
; 
(defun (#speech-begin-fill-hook
    (next-line)
    (goto-current-indent)
    (delete-white-space)
    (slide-to-column left-margin)
))

(defun (#speaker-name-begin-fill-hook
    (beginning-of-line)
    (delete-white-space)
    (set-mark)
    (slide-to-column left-margin)
    (end-of-line)
    (forward-character)
    (narrow-region)
    left-margin
))

(defun (edit-screenplay-abbrevs
    (edit-abbrev-list "screenplay")
))

(defun (list-scenes
    (#insert-or-typeout (interactive) "scene titles"
	(#find-matching-lines "^[0-9]+" "scene titles" 0)
    )
))

(defun (renumber-scenes
    (message "renumber-scenes is not yet implemented")
))

;----------------------------------------------------------------------
; doing things to some or all scenes in the script
;----------------------------------------------------------------------

(autoload "#with-all-bodies" "info.ml")

; #with-all-scenes   <statements>
;
; Does something to each node defined in a dbbuild script.
; For each node in the dbbuild script in the current buffer,
; narrows the buffer to enclose only that node and progns its args.
; 
(defun (#with-all-scenes	
    (#with-all-bodies
	(progn-args 1)
    )
))   

; #with-selected-scenes	<selector-predicate> <statements>
;
; For each node that satisfies the selector predicate,
; executes its second-through-last argument with the virtual buffer bounds
; narrowed to the node body.
; 
;   (#with-selected-scenes (! (error-occurred (search-forward "zolt")))
;	(end-of-file)
;	(insert-string "This scene has zolt in it.\n")
;   )
;   
(defun (#with-selected-scenes
    (#with-all-scenes
	(if (arg 1)
	    (progn-args 2)
	)
    )
))

; list-sorted-scenes lists the scenes sorted according to day/night.
; (Actually, this uses everything after the '-' as the sort key.)
; 
(defun (list-sorted-scenes
    (message "list-sorted-scenes is not yet implemented.")
))

; list-speakers generates a list of speakers and which scenes they are in.
; 
(defun (list-speakers
    (temp-use-buffer "*speaker-list*"
	(erase-buffer)
    )
    (#with-all-scenes	$scene
	(set-mark)
	(forward-word)
	(setq $scene (region-to-string))
	(while (! (eobp))
	    (if (> (current-indent) 17)
		(save-excursion	    $speaker
		    (goto-current-indent)
		    (set-mark)
		    (end-of-line)
		    (setq $speaker (region-to-string))
		    (temp-use-buffer "*speaker-list*"
			(end-of-file)
			(insert-string $speaker	"\t" $scene "\n")
		    )
		)
	    )
	    (check-for-abort (concat "Listing speakers in scene " $scene))
	    (next-line)
	)
    )
    (#insert-or-typeout (interactive) "*speaker-list*"
	(fix-speaker-list)
    )
))
(defun (fix-speaker-list    $scene
    (for-each-line-in-buffer
	(end-of-line)
	(set-mark)
	(backward-word)
	(setq $scene (region-to-string))
	(delete-white-space)
	(forward-character)
	(previous-line)
	(insert-string $scene)
	(tab)
    )
))
