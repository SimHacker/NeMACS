; 
; Functions for fixing up the info database generator shell script
; This is purely a hack, don't take it too seriously.
; 
(setq-default infosh-buf "info.sh")
(save-excursion (temp-use-buffer infosh-buf) (setq case-fold-search 0))
(defun (find-node
	(temp-use-buffer infosh-buf)
	(beginning-of-file)
	(visit-node (arg 1 "Node: "))
	(novalue)
       ))

(defun (visit-node	node
	(temp-use-buffer infosh-buf)
	(setq node (arg 1 "Node: "))
	(if (error-occurred (re-search-forward
		 (concat "dbadd[^\\\"]*\\\"" node "\\\"")))
	    (error-message "No such node " node))
	(novalue)
       ))

(defun (get-next-node	node
	(save-excursion 
	    (temp-use-buffer "nodes")
	    (beginning-of-line)
	    (set-mark)
	    (end-of-line)
	    (setq node (region-to-string))
	    (next-line)
	)
	node
	))
(defun (visit-dup-nodes	   name
	(switch-to-buffer infosh-buf)
	(delete-other-windows)
	(setq name (get-next-node))
	(find-node name)
	(split-current-window)
	(find-node (get-next-node))
	(line-to-top-of-window)
	(previous-window)
	(line-to-top-of-window)
	(novalue)
       ))

(defun (visit-next-node	   name
	(switch-to-buffer "info.sh")
	(delete-other-windows)
	(setq name (get-next-node))
	(find-node name)
	(line-to-top-of-window)
	(novalue)
       ))

(defun (beginning-of-node
	(re-search-reverse "^Node:\\|^File:")
       ))
(defun (end-of-node
	(re-search-forward "^Node:\\|^File:")
       ))

(defun (find-bad-info
	(re-search-forward ": [^\\\t,\\\n]*\\([ \\\t,\\\n]*\\)\\w*[:\\\n]")
	(region-around-match 1)
	(exchange-dot-and-mark)
	(if (! (looking-at "[\\\t,\\\n]"))
	    (error-message "Here's a bad one!"))
       ))

(defun (scan-bad-info
	(while (! (error-occurred (find-bad-info))))
       ))
