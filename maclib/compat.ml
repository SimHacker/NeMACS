; compat.ml	allows V2.20 to run MLisp written for previous versions
;
;	    Copyright (c) 1989	UniPress Software, Inc.
;
; NOTE:  While loading this file will enable MLisp code from previous versions
; of Emacs to run under Emacs V2.20, it is far better to use the
; replace-obsolete-names function to modify the old MLisp code because the
; synonyms are redundant and will cause confusion.
; 
; This file will be loaded automatically by Globalpro.ml if you answer "yes"
; to the question "Install Emacs backward-compatibility option?"  asked by
; the installation procedure.
; 
; This file allows MLisp code from previous versions of Emacs, primarily a
; user's .emacs_pro file, to be run under Emacs V2.20.  There are two methods
; for doing this.  The first method, which is the preferred method, modifies
; the user's MLisp library by replacing the obsolete names with the new
; preferred names.  The second method does not require the library to be
; modified, but it defines many extra names that can be confusing to new
; users.
; 
; To modify old MLisp code so it will run under V2.20, load the file into an
; Emacs buffer (e.g., by visit-file) and invoke replace-obsolete-names.
; replace-obsolete-names replaces occurences of obsolete function and variable
; names in the current buffer with the preferred names.
; This is the preferred method.  Type
;
;	ESC-x replace-obsolete-names RETURN
; 
; and then save the file (^X-^S).
; 
; To run old MLisp code without modifying it put the following line in your
; .emacs_pro:
;
;	(load "compat.ml")
; 
; Loading compat.ml defines synonyms so that functions and variables that now
; have different names will be accessible through their old name.  Beware that
; loading this file will define many names that are redundant and confusing;
; that's why they are obsolete.
; 
(synonym-function "auto-major-mode"		"auto-execute")
(synonym-function "execute-mlisp-string"	"execute-mlisp-line")
(synonym-function "mouse-to-frame-x-y"		"mouse-to-x-y")
(synonym-function "bit&="			"&=")
(synonym-function "bit|="			"|=")
(synonym-variable "checkpoint-permissions"	"umask-for-checkpoints")
(synonym-variable "displayed-tab-size"		"tab-size")
(synonym-variable "default-displayed-tab-size"	"default-tab-size")
(synonym-variable "map-meta-to-prefix"		"use-meta-bit")

(synonym-function "clock"			"time")
(synonym-function "compare-windows"		"srccom")
(synonym-function "delete-region-to-killbuffer"	"kill-region")
(synonym-function "delete-current-buffer"	"confirm-delete-buffer")
(synonym-function "delete-current-file"		"confirm-delete-file")
(synonym-function "delete-file"			"unlink-file")
(synonym-function "dot-to-center"		"dot-to-centre")
(synonym-function "edit-buffer-list"		"buffer-edit")
(synonym-function "elec-c-mode"			"electric-c-mode")
(synonym-function "elec-lisp-mode"		"electric-lisp-mode")
(synonym-function "elec-mlisp-mode"		"electric-mlisp-mode")
(synonym-function "exit-emacs"			"exit-edit")
(synonym-function "file-is-directory"		"is-directory")
(synonym-function "info"			"#info")
(synonym-function "list-keystroke-history"	"keystroke-history")
(synonym-function "make-buffer-unmodified"	"buffer-not-modified")
(synonym-function "slide-to-column"		"to-col")
(synonym-function "tag-files"			"make-tag-table")
(synonym-function "undo"			"new-undo")

(synonym-variable "compare-white-space"		"&srccom-white-space")
(synonym-variable "fixed-tab-width"		"elec-c-indent-width")
(synonym-variable "split-height-threshold"	"split-height-threshhold")
(synonym-variable "tabs-use-only-spaces"	"use-spaces-in-to-col")
(synonym-variable "transpose-direction"		"&Default-Transpose-Direction")
(synonym-variable "transpose-follow"		"&Default-Transpose-Follow")
(synonym-variable "transpose-drag-at-bol/eol"	"&Default-Transpose-Magic")
(synonym-function "&list-all-bindings"		"list-all-bindings")
(synonym-function "&list-local-bindings"	"list-local-bindings")
(synonym-function "list-key-bindings"		"describe-bindings")
(synonym-function "list-local-key-bindings"	"describe-local-bindings")
(synonym-function "edit-search-lists"		"edit-search-list")
(synonym-function "move-mode-line-up"		"move-modeline-up")
(synonym-function "@normal-mode-keymap"		"default-global-keymap")

; #re <regexp> <replacement> is an auxiliary function used by
; replace-obsolete-names.  It replaces strings matching its first argument
; with the string given by its second argument.  It does not generate an error
; if the first string is not found.
; 
(defun (#re
    (error-occurred (re-replace-string (arg 1) (arg 2)))
))

; replace-obsolete-names replaces occurences of obsolete function and variable
; names with the preferred names.
; 
(defun (replace-obsolete-names
    (elec-mlisp-mode)
    (beginning-of-file)
    (#re "\\bauto-execute\\b"		"auto-major-mode")
    (#re "\\bexecute-mlisp-line\\b"	"execute-mlisp-string")
    (#re "\\bmouse-to-x-y\\b"		"mouse-to-frame-x-y")
    (#re "\\b&=\\b"			"bit&=")
    (#re "\\b|=\\b"			"bit|=")
    (#re "\\bumask-for-checkpoints\\b"	"checkpoint-permissions")
    (#re "\\btab-size\\b"		"displayed-tab-size")
    (#re "\\bdefault-tab-size\\b"	"default-displayed-tab-size")
    (#re "\\buse-meta-bit\\b"		"map-meta-to-prefix")
    (#re "\\btime\\b"			"clock")
    (#re "\\bsrccom\\b"			"compare-windows")
    (#re "\\bkill-region\\b"		"delete-region-to-killbuffer")
    (#re "\\bconfirm-delete-buffer\\b"	"delete-current-buffer")
    (#re "\\bconfirm-delete-file\\b"	"delete-current-file")
    (#re "\\bunlink-file\\b"		"delete-file")
    (#re "\\bdot-to-centre\\b"		"dot-to-center")
    (#re "\\bbuffer-edit\\b"		"edit-buffer-list")
    (#re "\\belectric-c-mode\\b"	"elec-c-mode")
    (#re "\\belectric-lisp-mode\\b"	"elec-lisp-mode")
    (#re "\\belectric-mlisp-mode\\b"	"elec-mlisp-mode")
    (#re "\\bexit-edit\\b"		"exit-emacs")
    (#re "\\bis-directory\\b"		"file-is-directory")
    (#re "\\b#info\\b"			"info")
    (#re "\\bkeystroke-history\\b"	"list-keystroke-history")
    (#re "\\bbuffer-not-modified\\b"	"make-buffer-unmodified")
    (#re "\\bto-col\\b"			"slide-to-column")
    (#re "\\bmake-tag-table\\b"		"tag-files")
    (#re "\\bnew-undo\\b"		"undo")
    (#re "\\b&srccom-white-space\\b"	"compare-white-space")
    (#re "\\belec-c-indent-width\\b"	"fixed-tab-width")
    (#re "\\bsplit-height-threshhold\\b" "split-height-threshold")
    (#re "\\buse-spaces-in-to-col\\b"	"tabs-use-only-spaces")
    (#re "\\b&Default-Transpose-Direction\\b" "transpose-direction")
    (#re "\\b&Default-Transpose-Follow\\b" "transpose-follow")
    (#re "\\b&Default-Transpose-Magic\\b" "transpose-drag-at-bol/eol")
    (#re "\\blist-all-bindings\\b"	"\&list-all-bindings")
    (#re "\\blist-local-bindings\\b"	"\&list-local-bindings")
    (#re "\\bdescribe-bindings\\b"	"list-key-bindings")
    (#re "\\bdescribe-local-bindings\\b" "list-local-key-bindings")
    (#re "\\bedit-search-list\\b"	"edit-search-lists")
    (#re "\\bmove-modeline-up\\b"	"move-mode-line-up")
    (#re "\\bdefault-global-keymap\\b"	"@normal-mode-keymap")
))
