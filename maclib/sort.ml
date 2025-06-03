; sort.ml	sort records in a buffer
;
;		    Copyright (c) 1988 UniPress Software, Inc.
;		    
; THIS IS NOT YET FINISHED.
; 
; sort-buffer	sorts the current buffer according to the sort rule named by
;		buffer-sort-rules.  sort-buffer invokes the four sort-rules
;		functions for each of the records in the buffer after dot.
; 
; Each buffer has its own set of sorting rules.  Sorting rules are stored as
; mlisp in a buffer, which defines four functions:
; 
;   @sort-mark-key	    invoked with region narrowed to record, dot at
;			    start, leaves dot and mark around key to be used
;			    for sorting.
; 
;   @sort-preprocess-keys   called in the buffer that lists the keys
;			    about to be used for sorting
; 
;   @sort-compare	    return -1 if a < b, 0 if a = b, 1 if a > b
;			    (NYI)
; 
; Sort rules are identified by naming the buffer that defines them.
; The sort rules associated with a buffer are stored in that buffer's
; instance of the buffer-specific variable buffer-sort-rules.
; 
; The sort rules as defined above have the following disadvantages:
; 
; We assume that the records form a partition of the buffer, i.e.  that no
; part of the buffer does not belong to a message.  The end of one message is
; therefore beginning of the next.  The first record is assumed to start
; at dot.
;----------------------------------------------------------------------

(declare-buffer-specific
    @sort-mark-key
    @sort-preprocess-keys
)

; At the moment, the sort rules are still hardwired.  The functions here
; will sort the messages in a Unix mail file according to date (extracted
; from the initial "From " line.

(setq-default @sort-mark-key	    "mark-message-date")
(setq-default @sort-preprocess-keys "numerify-dates-in-buffer")


;----------------------------------------------------------------------
; Stuff for sorting Unix mail files
;----------------------------------------------------------------------

; mark-message-date is invoked with region narrowed to the message, dot at
; start.  Leaves dot and mark around the date, which is the key to be used for
; sorting.  This is installed as the @sort-mark-key action.
; 
; Date format:	Mon Feb 10 17:42:04 1986
; 
(defun (mark-message-date
    (re-search-forward "[ \t][^ \t]*[ \t]\\(.*\\)")
    (region-around-match 1)
    (exchange-dot-and-mark)
    (forward-word)	    ; skip the day of the week
))

; numerify-dates-in-buffer turns the dates in standard unix date format in the
; current buffer into numbers that may be compared and sorted numerically.
; 
; This is installed as the @sort-preprocess-keys action, invoked at start of
; key-list buffer.
; 
(defun (numerify-dates-in-buffer
    (error-occurred (re-replace-string "Jan\\w*" "01"))
    (error-occurred (re-replace-string "Feb\\w*" "02"))
    (error-occurred (re-replace-string "Mar\\w*" "03"))
    (error-occurred (re-replace-string "Apr\\w*" "04"))
    (error-occurred (re-replace-string "May\\w*" "05"))
    (error-occurred (re-replace-string "Jun\\w*" "06"))
    (error-occurred (re-replace-string "Jul\\w*" "07"))
    (error-occurred (re-replace-string "Aug\\w*" "08"))
    (error-occurred (re-replace-string "Sep\\w*" "09"))
    (error-occurred (re-replace-string "Oct\\w*" "10"))
    (error-occurred (re-replace-string "Nov\\w*" "11"))
    (error-occurred (re-replace-string "Dec\\w*" "12"))
    (error-occurred (re-replace-string "\\(.*\\)19\\([0-9][0-9]\\)\\(.*\\)"
			"\\2\\1\\3"))
))

;----------------------------------------------------------------------
; Sorting functions
;----------------------------------------------------------------------

(defun (sort-buffer	$stop	$sort-buffer
    (setq $sort-buffer (current-buffer-name))
    (mark-whole-buffer)
    (copy-region-to-killbuffer)
    (temp-use-buffer "*sort-keys*" (erase-buffer))
    (message-for 0 "Sorting...")
    (#with-all-entries		$bucket-buf $sort-key
	(if (error-occurred
		(funcall @sort-mark-key))
	    (progn (message "Manually set region around key")
		    (recursive-edit)
		    (setq $stop recursive-edit-aborted)
	    )
	)
	(setq $sort-key (region-to-string))
	(setq $bucket-buf (#sort-grab-entry))
	(temp-use-buffer "*sort-keys*"
	    (end-of-file)
	    (insert-string $sort-key " " $bucket-buf "\n")
	)
    )
    (temp-use-buffer "*sort-keys*"
	(mark-whole-buffer)
	(funcall @sort-preprocess-keys)
	(filter-region "sort -n")
    )
    (erase-buffer)
    (temp-use-buffer "*sort-keys*"  $bucket
	(for-each-line-in-buffer
	    (progn
		(end-of-line)
		(push-mark)
		(re-search-reverse " ") (forward-character)
		(setq $bucket (region-to-string))
		(pop-mark)
		(temp-use-buffer $sort-buffer
		    (end-of-file)
		    (yank-buffer $bucket)
		)
	    )
	)
    )
    (#sort-cleanup)
    (message "Done!")
    (novalue)
))

; delete all the sort bucket buffers.
;
(defun (#sort-cleanup-buffer (delete-buffer (_apropos-match))))
(defun (#sort-cleanup
    (set-buffer-apropos-hook "#sort-cleanup-buffer"
	(save-window-excursion (buffer-apropos "*sort-bucket-"))
    )
))

; #sort-grab-entry copies current buffer contents to a scratch buffer and
; returns its name
; 
(defun (#sort-grab-entry	$sge-buf
    (setq $sge-buf (#scratch-buffer-name "sort-bucket"))
    (mark-whole-buffer)
    (copy-region-to-buffer $sge-buf)
    $sge-buf
))

;----------------------------------------------------------------------
; Unused stuff
;----------------------------------------------------------------------

; #extract-in-index-order <key list>
; 
; extract each record into the current buffer in order of the index
; (key list) in the given buffer.
;
(defun (#extract-in-index-order $sort-buffer
    (setq $sort-buffer (current-buffer-name))
    (temp-use-buffer (arg 1)  $bucket
	(for-each-line-in-buffer
	    (progn
		(end-of-line)
		(push-mark)
		(re-search-reverse " ") (forward-character)
		(setq $bucket (region-to-string))
		(pop-mark)
		(temp-use-buffer $sort-buffer
		    (end-of-file)
		    (yank-buffer $bucket)
		)
	    )
	)
    )
))

