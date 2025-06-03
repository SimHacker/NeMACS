; forth.ml	major mode for editing forth code
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
; This package defines the major mode forth-mode, suitable for editing
; forth programs, along with a facility for running interactive "forth
; listener" windows (this requires that you already have a forth interpreter
; running on your system).  You can invoke forth-mode yourself to set up the
; current buffer for editing forth code, or you can arrange that this be
; done automatically for all files that end with ".f" by adding the
; following to your .emacs_pro:
;   (autoload "forth-mode"  "forth.ml")
;   (auto-major-mode "*.f" "forth-mode")
; 
; NOTE: This package is still quite young...
; 
;FUNCTIONS
;
; forth-mode	    sets up the current buffer for editing forth programs.
; 		    Interactive forth listener windows are automatically placed
; 		    in forth-mode.  forth-mode sets up the syntax table so that
; 		    the Emacs word operations will work on forth words.  It
; 		    uses the abbrev table "forth" as the local abbrev table, so
; 		    you can define abbreviations for arbitrarily long words or
; 		    forth constructs by define-local-abbrev or
; 		    abbrev-word-in-buffer.  It also sets up the description
; 		    search-list "forth", making descriptions of forth words
; 		    available via ^X-^D (see below).  If you have defined a
; 		    function #forth-mode-init-hook, it will be executed after
; 		    the default settings have been made in the buffer, so that
; 		    any settings you make in the hook will override them.
; 
; forth	    	    starts an interactive "forth listener" window, which
; 		    behaves like an interactive forth session running on a
; 		    terminal -- it accepts forth commands that you type into
; 		    its buffer and inserts the resulting output into that
; 		    buffer.  The buffer is automatically placed in forth-mode,
; 		    so that ^X-^D shows descriptions of forth words, and Emacs
; 		    word operations work on forth words, etc.   If you have
; 		    defined a function called #forth-process-hook, it will be
; 		    executed when the process starts but before it has read any
; 		    input or generated any output.
;
;----------------------------------------------------------------------
; The following functions are of interest if you want to make minor personal
; customizations to the way forth-mode behaves and don't mind writing simple
; MLisp code. 
; 
; #forth-mode-load-hook	is a hook that you can define (e.g., in .emacs_pro).
; 			If you do, it will be executed as the last step when
; 			this library (forth.ml) is loaded -- it is executed
; 			exactly once per session, always before forth-mode has
; 			been executed.  Since this hook is executed after
; 			everything else has been done, any settings that you
; 			make in this hook will override the default settings.
; 			It is *not* called every time forth-mode is invoked --
; 			for a hook that is called then, see
; 			#forth-mode-init-hook.
; 
; #forth-mode-init-hook	is a hook that you can define (e.g., in .emacs_pro).
;			If you do, it will be executed as the last step when
; 			forth-mode is invoked -- it is executed once in every
; 			buffer that when that buffer is placed in forth-mode.
; 			For a hook that is called exactly once per session, see
; 			#forth-mode-load-hook.
; 
; #forth-process-hook	is a hook that you can define (e.g., in .emacs_pro).
;			If you do, it will be executed as the last step when
; 			the Emacs function "forth" is invoked to start a forth
; 			listener window -- it is executed once when the process
; 			starts up.  Any settings done by this hook override the
; 			defaults.  In particular, this is the correct place to
; 			put your favorite forth-listener-specific keybindings.
; 
;----------------------------------------------------------------------
; The following functions are of interest if you have a lot of descriptions of
; forth words that you would like to make available via ^X-^D in forth-mode.
;
; make-glossary-db  converts a Forth glossary file into a shell script that
; 		    builds an Emacs database.  make-glossary-db creates a full
; 		    database, in the directory db, for all words after dot.  To
; 		    use it, read the glossary into some buffer, go to its
; 		    beginning, and invoke make-glossary-db.  Respond to the
; 		    prompt with the name of the database you want to create,
; 		    e.g., kernel, window, extension, etc.  Find something else
; 		    to do for a while.  The shell script will be left in the
; 		    buffer "db", which you should write out to a file
; 		    somewhere.
; 
; 		    NOTE:  this function is probably not generally useful,
; 		    because it relies on the format of the glossary files
; 		    distributed with a particular implementation of Forth.  It
; 		    is provided mainly as an example of how to roll your own
; 		    function to convert word descriptions en masse into an
; 		    Emacs description database.  In particular, this function
; 		    now assumes that the description begins in column 1 and
; 		    extends to the next line that has non-space in column 1,
; 		    and that the key (i.e., the word) is the first word on the
; 		    first line.
;
; While in forth-mode, the following keybindings may be of interest:
; 
;   ^X-^D	show description of the word surrounding dot.  If given a
;		prefix argument, recursively edit the description of that
;		word. forth-mode uses the description-search-list "forth",
;		which initially includes some databases (provided in the
;		Emacs distribution in databases/forth) which contain
;		descriptions of many common forth words.  You can add your
;		own descriptions to the databases via ^U-^X-^D.  See
;		desword.ml and the Reference Manual entry "databases" for
;		more information on manipulating Emacs databases.
; 
; 		If you have lots of descriptions that you would like to make
; 		available via ^X-^D, it's easier to place them all in their own
; 		database and add that database to the search list.  To generate
; 		the database, you can embed the descriptions in a
; 		database-generating shell script, in the same format as those
; 		produced by the Emacs utility dblist -p (see the man page
; 		dblist(1) supplied with the Emacs distribution).  You can
; 		generate a database shell script from a glossary file via
; 		make-glossary-db, defined here.  Then execute that shell script
; 		with the Emacs utility dbbuild(1) to produce the .dir, .dat,
; 		and .pag files that comprise the database.  Once you have
; 		created the database, you must add it to the search list
; 		"forth" to make the descriptions available from inside
; 		forth-mode.  As a convenience, forth-mode automatically places
; 		the database "~/forth" (i.e., the database named "forth" in
; 		your home directory) at the head of the description
; 		search-list, so that you need only create that database before
; 		invoking forth-mode.  If you want to keep the database
; 		somewhere else, you have to add it to the search list yourself.
; 		For example, suppose you create the database called "kernel" in
; 		the directory /usr/local/lib/emacs/databases. You must execute
; 		the line
; 
;		(extend-database-search-list "forth"
;				"/usr/local/lib/emacs/databases/kernel")
; 
; 		to add the database to the forth search list.  A natural
; 		place for such lines is in your #forth-mode-load-hook.
; 		When you ask for a description of a forth word via ^X-^D,
; 		the first database in the search list that has an entry by
; 		that name wins.  To see the databases in the search list,
; 		in order, use list-databases.  To shuffle the databases
; 		around in the search list, use move-to-head-of-search-list.
;
; 
; FILES
;	databases/forth			    (in the emacs distribution)
;  or	/usr/local/lib/emacs/databases	    (after Emacs has been installed)
;	    These directories hold databases that contain descriptions of
; 	    common forth words, along with some that are specific to various
; 	    implementations of Forth and Forth packages.  This set of databases
; 	    will grow as we acquire more word descriptions.
; 
;SEE ALSO
;   desword.ml	    for more on how to use the description databases
; 
;LATER
;   Provide ways to mark interesting regions in forth code, such
;   as colon definitions, conditional clauses, common recognizable idioms, etc.
;   This could then be used to move over them, delete them, transpose, etc.
;----------------------------------------------------------------------

(error-occurred (extend-database-search-list "forth" "~/forth"))
(error-occurred (extend-database-search-list "forth"
					(concat database-directory "forth")))
(error-occurred (extend-database-search-list "forth"
					(concat database-directory "kernel")))

; define forth-specific word-to-description-key mapping
; First, see if the database has a description for the word exactly as it
; appears in the buffer.  If that fails, convert the name to upper case and
; look for that key.  If that also fails, give up.
;
(defun (#forth-fetch-entry
    (&	(error-occurred (fetch-database-entry %desword-sl %desword-key))
	(error-occurred (fetch-database-entry %desword-sl
		    (setq %desword-key (upper-case-string %desword-word))))
    )
))

;----------------------------------------------------------------------
; functions that may be of use in other packages
;----------------------------------------------------------------------
; upper-case-string returns the given string with all lower-case letters
; replaced by their corresponding upper-case letter.
;
(defun (upper-case-string   $ucs-src
    (setq $ucs-src (arg 1))
    (temp-use-buffer "*scratch*"
	(erase-buffer)
	(set-mark)
	(insert-string $ucs-src)
	(case-region-upper)
	(region-to-string)
    )
))

;----------------------------------------------------------------------
; major mode forth-mode
;----------------------------------------------------------------------

(defun (forth-mode
    (setq description-search-list "forth")
    (setq mode-string "forth")
    (use-syntax-table "forth")
    (modify-syntax-entry "w    -+,.;:<>/?\\|\"`~[]{}!@#$%^&*()_'")
    (error-occurred (#forth-mode-init-hook))
    (novalue)
))

(setq-default &forth-prompt-re "^ok ")
(defun (forth (start-interactive-program "forth" "forth")))


;======================================================================
; This section implements ways to extract word descriptions from a glossary
; file into Emacs description database, so that they may be displayed via
; ^X-^D.

(declare-buffer-specific @glossary-database-name)
(setq-default @glossary-database-name "kernel")
(defun (make-glossary-db    @glossary-database-name
	(setq @glossary-database-name (arg 1 ":_database name "))
	(while (! (error-occurred (glossary-db-entry $db))))
))

(defun (glossary-db-entry   $key
    (prefix-argument-loop
	(re-search-forward "^[^ \t\n]")
	(backward-character)
	(push-mark)
	(re-search-forward "[ \t]")
	(backward-character)
	(setq $key (region-to-string))
	(end-of-line)
	(re-search-forward "^[^ \t\n]")
	(backward-character)
	(temp-use-buffer "db"
	    (end-of-file)
	    (insert-string "dbadd " @glossary-database-name " \"" $key "\" <<\"--OOO--\"\n")
	)
	(append-region-to-buffer "db")
	(temp-use-buffer "db"
	    (end-of-file)
	    (insert-string "--OOO--\n")
	)
    )
))

(error-occurred (#forth-mode-load-hook))
(novalue)
