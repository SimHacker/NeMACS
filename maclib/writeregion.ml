; writeregion.ml	copy or append region to file
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
; This package defines functions for writing text in the region to a file,
; either replacing its contents (copy-region-to-file) or adding the new text
; at the end.  The region is not changed or deleted.
;
;SYNOPSIS
;
;   copy-region-to-file	    replaces contents of file with region
;   append-region-to-file   appends region to end of given file
;
;HISTORY
;   5-Nov-85	Mike Gallaher (mg) at Unipress Software
;	Added append-region-to-file, fixed to use new temp-use-buffer
;	Renamed write-region-to-file to copy-region-to-file.
;----------------------------------------------------------------------------


(defun (copy-region-to-file $fname
    (setq $fname (file-name-arg 1 ": copy-region-to-file "))
    (copy-region-to-buffer "*write-temp*")
    (temp-use-buffer "*write-temp*"
	(write-named-file $fname)
    )
    (delete-buffer "*write-temp*")
    (novalue)
))
(defun (append-region-to-file $fname
    (setq $fname (file-name-arg 1 ": append-region-to-file "))
    (copy-region-to-buffer "*write-temp*")
    (temp-use-buffer "*write-temp*"
	(append-to-file $fname)
    )
    (delete-buffer "*write-temp*")
    (novalue)
))
