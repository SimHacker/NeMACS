; Gnu.ml    Start an attempt at a GnuEmacs mode for UniPress Emacs.
;
; This file can be loaded in the user's .profile if they wish
; to use this mode. The variable "&GnuMacroDirectory" only needs
; to be set for load time stuff, it is not used other than that.
; 

;
; This should be the directory where the Gnu Emacs files are going
; to be kept - don't forget to include the trailing "/" on the directory
; name.
(setq-default &GnuMacroDirectory "/usr/local/lib/emacs/maclib/D.emulate/")

; Don't change the order of these.
; Functions.ml declares (rather trivial) new functions.
; Names.ml binds gnu-style names to the equivalent UniPress names.
; Bindings.ml just sets up the keymaps for Gnu
(load (concat &GnuMacroDirectory "Functions.ml"))
(load (concat &GnuMacroDirectory "Names.ml"))
(load (concat &GnuMacroDirectory "Bindings.ml"))
(novalue)
