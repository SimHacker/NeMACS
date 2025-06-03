; pwd.ml    functions for getting and setting Emacs's current directory
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; SYNOPSIS
;
; General directory functions
;
;   cd		set the current working directory
;   pwd		return Emacs's current working directory
;
; Functions emulating C shell built-ins.
;
;   pushd	go to a directory, pushing the old one onto the directory
;		stack
;   popd	go to the last stacked directory, pop it off the stack
;   dirs	displays the directory stack
;   swapd	swap two directories on the stack
;
; DESCRIPTION
;
; These functions work like their shell counterparts.  They display and modify
; Emacs's base for relative pathname searches.  The global variable cdpath is
; available to control the directories searched before the current working
; directory.
;
; N.B.:	The cdpath variable is handled as in the System V, release 2
; 	version of the Bourne shell.  That is, it is applied to all
; 	relative path names without exception, not just after a search in
; 	the current directory fails.  Thus, to get the equivalent of the C
; 	shell's behavior, one must make sure that .  (or a null path name)
; 	appears as the first component of cdpath.
;
; Auxiliary functions
;
; The package maintains the list of directories that constitutes the current
; dorectory stack in the buffer "Directory list".  The two functions described
; below manipulate this list and are available for other packages (notably
; dir.ml, which makes local bindings in the "Directory list" buffer) to use.
;
; #dirs-get-directory	Convert the current line in the "Directory list"
;			buffer into a string (naming one of the directories in
;			the directory stack).  Returns an error if the current
;			buffer isn't the "Directory list" buffer.
; #dirs-update-list	Remove all the entries in the blank-separated list
;			given as argument from the directory stack contained
;			in the "Directory list" buffer and make sure that the
;			first entry names the current working directory.

(defun (pwd
    $cwd

    (setq $cwd (working-directory))
    ; Check for redundant trailing "/" and strip it off.
    (message ": pwd => "
	(if (& (!= (length $cwd 1) 1) (= (substr $cwd -1 1) "/"))
	    (substr $cwd 1 -1)
	    $cwd
	)
    )
    (novalue)
))

(defun (cd
    $dir $still-looking

    (setq $dir
	(if (interactive)
	    (get-tty-file ": cd ")
	    (arg 1)
	)
    )
    ; If the user typed return or null then default to the home dir.
    (if (= $dir "") (setq $dir "~"))

    ; Dereference environment variables.
    (if (= (substr $dir 1 1) "$")
 	(error-occurred (setq $dir (getenv (substr $dir 2 -1))))
    )

    ; Determine whether the pathname is not relative.  In this case,
    ; it is pointless to fool around with cdpath.
    (if (|  (= (substr $dir 1 1) "/")
	    (= (substr $dir 1 1) "~")
	    ; The next clause is for naming directories;
	    ; comment it out if you do not have them.
	    ; (= (substr $dir 1 1) "@")
	)
	(setq $still-looking (error-occurred (change-directory $dir)))
	; Relative pathname -- try it with respect
	; to each directory of cdpath.
	(progn
	    $pathlist $path $ind

	    (setq $still-looking 1)
	    ; Simplify the boundary case of the loop below.
	    (setq $pathlist (concat cdpath ":"))
	    (while (& $still-looking (!= $pathlist ""))
		(setq $ind (index $pathlist ":"))
		; Get next path to try, treating the null path
		; as a synonym for '.'.
		(setq $path (substr $pathlist 1 (- $ind 1)))
		(if (= $path "") (setq $path "."))
		(setq $still-looking
		    (error-occurred
			(change-directory (concat $path "/" $dir))
		    )
		)
		; Strip off the directory we just tried.
		(setq $pathlist
		    (substr $pathlist (+ $ind 1) (length $pathlist))
		)
	    )
	)
    )
    (if $still-looking
	(error-message "There is no such directory")
	(progn
	    (quietly-read-abbrev-file ".abbrevs")
	    (message (concat ": cd " (working-directory)))
	)
    )
    (novalue)
))

(defun (pushd
    $argd

    (setq $argd
	  (if (| (interactive) (> (nargs) 0)) (arg 1 ": pushd ") "")
    )
    (if (= $argd "")
	(swapd)
	(progn
	      (cd $argd)
	      (#dirs-update-list "")
	)
    )
    (if (| (interactive) (>= (nargs) 2)) (dirs))
))

(defun (popd
    (temp-use-buffer "Directory list"
	(beginning-of-file)
	(next-line)
	(cd (#dirs-get-directory))
	(beginning-of-file)
	(#dirs-update-list (#dirs-get-directory))
    )
    (if (interactive) (dirs) (novalue))
))

(defun (swapd
    (temp-use-buffer "Directory list"
	(beginning-of-file)
	(next-line)
	(cd (#dirs-get-directory))
	(#dirs-update-list "")
    )
    (if (interactive) (dirs) (novalue))
))

(defun (dirs
    $msg $i

    (setq $msg ": dirs =")
    (temp-use-buffer "Directory list"
	(beginning-of-file)
	(while (! (eobp))
	    (beginning-of-line)
	    (set-mark)
	    (end-of-line)
	    (setq $msg (concat $msg " " (&dirs (region-to-string))))
	    (next-line)
	)
    )
    (while (> (length $msg) 70)
	(setq $i 70)
	(while (& $i (!= ' ' (string-to-char (substr $msg $i 1))))
		  (setq $i (- $i 1)))
	(if (< $i 1) (setq $i 70))
	(message (substr $msg 1 $i) "--more--")
	(setq $msg (substr $msg $i 10000000))
	(get-tty-character)
    )
    (message $msg)
))

(defun (&dirs
    $argd $alen $home $hlen

    (setq $argd
	  (expand-file-name
	      (if (| (interactive) (>= (nargs) 1))
		  (arg 1 ": &dirs ") "~")))
    (setq $alen (length $argd))
    (setq $home (expand-file-name "~"))
    (setq $hlen (length $home))

    (if (& (<= $hlen $alen) (= $home (substr $argd 1 $hlen)))
	(concat "~" (substr $argd (+ $hlen 1) (- $alen $hlen)))
	$argd
    )
))

; Auxiliary functions.

; Assuming that the current buffer is the "Directory list" buffer,
; obtain a directory name by taking the current line's contents.
(defun (#dirs-get-directory
    $dname

    (if	(!= (current-buffer-name) "Directory list")
	(error-message "Can't get directory name.")
    )
    (save-excursion
	(beginning-of-line)
	(set-mark)
	(end-of-line)
	(setq $dname (region-to-string))
    )
    $dname
))

; Add the current working directory to the front of the "Directory list"
; buffer, deleting all other occurrences of it and of the directories
; named in the argument string.
(defun (#dirs-update-list
    $zapees

    ; Set $zapees to a blank-separated, blank-terminated
    ; list of directories to delete.
    (setq $zapees
	(concat
	    (working-directory)
	    " "
	    (arg 1 ": #dirs-update-list, deleting ")
	)
    )
    (if	(!= (substr $zapees -1 1) " ")
	(setq $zapees (concat $zapees " "))
    )

    (save-search (temp-use-buffer  "Directory list"
	$ind $zapexp

	; Loop through each directory, removing it from the list.
	(while (!= $zapees "")
	    (setq $ind (index $zapees " "))
	    (setq $zapexp
		(concat "^" (quote (substr $zapees 1 (- $ind 1))) "$")
	    )
	    (beginning-of-file)
	    (while
		(! (error-occurred (re-search-forward $zapexp)))
		(kill-current-line)
	    )

	    ; Trim off the directory we just deleted.
	    (setq $zapees (substr $zapees (+ $ind 1) (length $zapees)))
	)

	; Put the working directory back at the beginning.
	(beginning-of-file)
	(insert-string (working-directory) "\n")
	(beginning-of-file)
	(setq buffer-is-modified 0)
    ))
))

; Package initialization.

(if (! (is-bound cdpath))
    (if (| (error-occurred (setq cdpath (getenv "CDPATH")))
	   (= cdpath ""))
	(setq-default cdpath ".:~")
    )
)

(temp-use-buffer "Directory list"
    (setq needs-checkpointing 0)
    (#dirs-update-list "")
)

(novalue)

