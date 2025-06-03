; diff.ml	process diff listings
; 
; This library is UNSUPPORTED - it is not guaranteed to work.
; 
;		Copyright (c) 1989 UniPress Software, Inc.
;
(defun (cmp file
    (setq file (current-file-name))
    (if (| (nargs) prefix-argument-provided (= (length file) 0))
	(progn
	    (setq file (arg 1 ": cmp against file: "))
	    (if (= (length file) 0) (setq file (current-file-name)))))
    (cmpdiff "cmp" file)
))


(defun (diff file
    (setq file (current-file-name))
    (if (| (nargs) prefix-argument-provided (= (length file) 0))
	(progn
	    (setq file (arg 1 ": diff against file: "))
	    (if (= (length file) 0) (setq file (current-file-name)))))
    (cmpdiff "diff" file)
))

(defun (cmpdiff type tmpfile curbuf curfil
    (setq type (arg 1))
    (setq tmpfile (concat "/tmp/diff-" (users-login-name)))
    (setq curbuf (current-buffer-name))
    (setq curfil (arg 2))
    (if (= (length curfil) 0)
	(error-message curbuf " has no associated filename")
	(! (file-exists curfil))
	(error-message curfil " does not exist -- aborted")
	(file-exists tmpfile)
	(error-message tmpfile " exists -- aborted"))
    (temp-use-buffer "Diff file")
    (erase-buffer)
    (setq needs-checkpointing 0)
    (yank-buffer curbuf)
    (write-named-file tmpfile)
    (delete-buffer "Diff file")
    (temp-use-buffer "Diff Log")
    (erase-buffer)
    (start-process (concat type " " curfil " " tmpfile) "Diff Log")
    (set-process-sentinel "Diff Log" "&diff-sentinel")
    (message type " running.")
))

(defun (&diff-sentinel curbuf result tmpfile
    (if (= (process-status "Diff Log") -1)
	(progn
	    (setq tmpfile (concat "/tmp/diff-" (users-login-name)))
	    (unlink-file tmpfile)
	    (setq curbuf (current-buffer-name))
	    (save-excursion
		(temp-use-buffer "Diff Log")
		(setq result (buffer-size)))
	    (if (= result 0)
		(progn
		    (delete-buffer "Diff Log")
		    (message "Buffer and file are identical.")
		    (sit-for 5))
		(progn
		    (pop-to-buffer "Diff Log")
		    (setq buffer-is-modified 0)
		    (pop-to-buffer curbuf)))))
))
