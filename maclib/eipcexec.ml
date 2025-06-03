; eipcexec.ml	    MLisp execution eipc service handler
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
(defun (#eipc-service-execute	$cmd $res
    (#eipc-with-buffered-input
	(if (!= "quit" (setq $cmd (#eipc-get-line)))
	    (if (error-occurred (setq $res (execute-mlisp-string $cmd)))
		(string-to-process (sending-process)
		    (concat (last-error-message) "\n")
		)
		; guard against null string
		(error-occurred
		    (string-to-process (sending-process) (concat $res "\n"))
		)
	    )
	    (#eipc-terminate-service)
	)
    )
))
