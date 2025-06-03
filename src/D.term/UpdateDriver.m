; UpdateDriver.ml	updates old terminal drivers for Emacs X2.20
; 

(defun (doit
    (save-excursion
    (beginning-of-file)
    (if (! (error-occurred (search-forward "^#include[ \t]*\"cm\.h\"")))
	(progn
	(error-occurred (re-replace-string "Up\\([^d]\\)"    "cursor_up\\1"))
	(error-occurred (replace-string "Down"		"cursor_down"))
	(error-occurred (replace-string "Left"		"cursor_left"))
	(error-occurred (replace-string "Right"		"cursor_right"))
	(error-occurred (replace-string "Home"		"cursor_home"))
	(error-occurred (replace-string "CR"		"carriage_return"))
	(error-occurred (replace-string "UseTabs"	"TTuseTabs"))
	(error-occurred (replace-string "TabWidth"	"init_tabs"))
	(error-occurred (replace-string "Tab"		"tab"))
	(error-occurred (replace-string "usetabs"	"useTabs"))
	(error-occurred (replace-string "AbsPosition"   "cursor_address"))
	(error-occurred (replace-string "ColPosition"   "column_address"))
	(error-occurred (replace-string "RowPosition"   "row_address"))
	(error-occurred (replace-string "AutoWrap"	"auto_right_margin"))
	(error-occurred (replace-string "MagicWrap"	"eat_newline_glitch"))
	(error-occurred (replace-string "ScreenRows"    "TTLines"))
	(error-occurred (replace-string "ScreenCols"    "TTColumns"))
	(error-occurred (replace-string "cmgoto"	"TTcmgoto"))
	(error-occurred (replace-string "cmcostinit"    "TTcmcostinit"))
	))
    (error-occurred (replace-string "HLflags"	    "TThlByRow"))
    (error-occurred (replace-string "CurInsMode"    "TTcurInsMode"))
    (error-occurred (replace-string "DesInsMode"    "TTdesInsMode"))
    (error-occurred (replace-string "WindowSize"    "TTcurScrRegSize"))
    (error-occurred (replace-string "DesWindowSize" "TTdesScrRegSize"))
    (error-occurred (replace-string "InverseVideo"  "TTinverseVideo"))
    (error-occurred (replace-string "KbdIsTty"	    "TTkbdIsTty"))
    (error-occurred (replace-string "KbdInFd"	    "TTkbdInFd"))
    (error-occurred (replace-string "putstring"	    "TTputstring"))
    (error-occurred (replace-string "CurHL"	    "TTcurHL"))
    (error-occurred (replace-string "DesHL"	    "TTdesHL"))
    (error-occurred (replace-string "HLflags"	    "TThlByRow"))
    (error-occurred (replace-string "curY"	    "TTcurY"))
    (error-occurred (replace-string "curX"	    "TTcurX"))

    (error-occurred (replace-string "tt.t_length"	"TTLines"))
    (error-occurred (replace-string "tt.t_width"	"TTColumns"))
    (error-occurred (replace-string "tt.t_HasMeta"	"TTHasMeta"))
    (error-occurred (replace-string "tt.t_supfile"	"TTsupfile"))
    (error-occurred (replace-string "tt.t_driverName"	"TTdriverName"))
    (error-occurred (replace-string "tt.t_needspaces"	"TTneedspaces"))
    (error-occurred (replace-string "tt.t_padc"		"TTpadc"))

    (error-occurred (re-replace-string "tt.t_\\([ID][LC]\\)" "TT\\1"))

    (error-occurred (replace-string "t_init"	    "t_Resume"))
    (error-occurred (replace-string "t_cleanup"	    "t_SuspendTrm"))
    (error-occurred (replace-string "t_window"	    "t_SetScrollRegion"))

    (error-occurred (re-replace-string 
			"tt.t_\\([^ \t]*\\)[ \t]*=[ \t]*\\(.*\\);"
			"SetTT (t_\\1,	\\2);"))

    (error-occurred (replace-string "TTTT"	    "TT"))

    (error-occurred
	(re-search-forward "^Trm[^(]*(")
	(search-forward "{")
	(set-mark)
	(backward-character)
	(forward-paren)
	(align-SetTTs-in-region)
	(align-assignments-in-region)
    )
    )
))

; align-assignments-in-region aligns the equals sign in all assignments that
; lie between dot and mark so that it lies in column 33.  This is handy for
; formatting the driver setup function.
; 
(defun (align-assignments-in-region
    (save-excursion
	(narrow-bounds-region
	    (beginning-of-file)
	    (while (! (error-occurred (search-forward "=")))
		(backward-character)
		(delete-white-space)
		(slide-to-column 33)
		(end-of-line)
	    )
	)
    )
))

; align-SetTTs-in-region aligns the equals sign in all assignments that
; lie between dot and mark so that it lies in column 33.  This is handy for
; formatting the driver setup function.
; 
(defun (align-SetTTs-in-region
    (save-excursion
	(narrow-bounds-region
	    (beginning-of-file)
	    (while (! (error-occurred (search-forward "SetTT")))
		(search-forward ",")
		(delete-white-space)
		(slide-to-column 33)
		(end-of-line)
	    )
	)
    )
))
