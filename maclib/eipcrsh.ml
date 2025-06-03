; eipcrsh.ml	    remote shell command eipc service handler
;
;		Copyright (c) 1988 UniPress Software, Inc.
; 
(defun (#eipc-service-rsh   $cmd
    (#eipc-with-buffered-input
	(setq $cmd (#eipc-get-line))
	(erase-buffer)
	(if (length $cmd)
	    (progn
		(set-mark)
		(filter-region $cmd)
		(error-occurred
		    (string-to-process (sending-process) (region-to-string)))
		(erase-buffer)
	    )
	    (#eipc-terminate-service (sending-process))
	)
    )
))

