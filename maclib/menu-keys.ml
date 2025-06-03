
; 
; This file was generated on Thu Sep  7 03:39:48 1989 by the menu compiler.
; Any changes you make will be lost when the menu compiler
; is next used to compile a menu tree.
; 

  (#define-menu-keys
  )




  (autoload "keystroke-history" "help.ml")
  (autoload "#help-n-command" "help.ml")
  (define-key "#menu-301"	"\e[m301\n"	"menu|emacs-help:Key"
      "describe-key")
  (define-key "#menu-302"	"\e[m302\n"	"menu|emacs-help:History"
      "list-keystroke-history")
  (define-key "#menu-303"	"\e[m303\n"	"menu|emacs-help:Function"
      "describe-function")
  (define-key "#menu-304"	"\e[m304\n"	"menu|emacs-help:Variable"
      "describe-variable")
  (define-key "#menu-305"	"\e[m305\n"	"menu|emacs-help:Info"
      "info")
  (define-key "#menu-306"	"\e[m306\n"	"menu|emacs-help:Tutorial"
      "tutorial")
  (define-key "#menu-307"	"\e[m307\n"	"menu|emacs-help:News"
      "#help-n-command")
  (define-key "#menu-308"	"\e[m308\n"	"menu|emacs-help:Apropos"
      "apropos")
  (define-key "#menu-309"	"\e[m309\n"	"menu|emacs-help:Where Is"
      "where-is-bound")




  (#define-menu-keys
    (define-key "#menu-311"	"\e[m311\n"	"menu|emacs-help-current:Recursive Edit"
        "describe-recursive-edit")
    (define-key "#menu-312"	"\e[m312\n"	"menu|emacs-help-current:Bindings"
        "list-key-bindings")
    (define-key "#menu-313"	"\e[m313\n"	"menu|emacs-help-current:Major Mode"
        "describe-major-mode")
    (define-key "#menu-314"	"\e[m314\n"	"menu|emacs-help-current:Buffer"
        "describe-current-buffer")
  )




  (#define-menu-keys
    (define-key "#menu-316"	"\e[m316\n"	"menu|emacs-window:Save Layout"
        "save-window-layout-key")
    (define-key "#menu-317"	"\e[m317\n"	"menu|emacs-window:Toggle Modeline"
        "toggle-mode-line")
    (define-key "#menu-318"	"\e[m318\n"	"menu|emacs-window:Zoom"
        "zoom-current-window")
    (define-key "#menu-319"	"\e[m319\n"	"menu|emacs-window:Split"
        "split-window-nicely")
    (define-key "#menu-320"	"\e[m320\n"	"menu|emacs-window:Transpose"
        "transpose-windows")
    (define-key "#menu-321"	"\e[m321\n"	"menu|emacs-window:Restore Layout"
        "restore-window-layout-key")
    (define-key "#menu-322"	"\e[m322\n"	"menu|emacs-window:Delete"
        "delete-window-nicely")
    (define-key "#menu-323"	"\e[m323\n"	"menu|emacs-window:Freeze"
        "freeze-window")
    (define-key "#menu-324"	"\e[m324\n"	"menu|emacs-window:Guard"
        "guard-window")
    (define-key "#menu-325"	"\e[m325\n"	"menu|emacs-window:Delete Others"
        "delete-other-windows")
  )




  (#define-menu-keys
    (define-key "#menu-328"	"\e[m328\n"	"menu|emacs-buffer:Describe"
        "describe-current-buffer")
    (define-key "#menu-329"	"\e[m329\n"	"menu|emacs-buffer:Switch"
        "switch-to-buffer-menu")
    (define-key "#menu-330"	"\e[m330\n"	"menu|emacs-buffer:Rename"
        "rename-current-buffer")
    (define-key "#menu-331"	"\e[m331\n"	"menu|emacs-buffer:List"
        "edit-buffer-list")
    (define-key "#menu-332"	"\e[m332\n"	"menu|emacs-buffer:Delete"
        "confirm-delete-buffer")
    (define-key "#menu-333"	"\e[m333\n"	"menu|emacs-buffer:View All"
        "windows-on-all-buffers")
    (define-key "#menu-334"	"\e[m334\n"	"menu|emacs-buffer:Print"
        "print-current-buffer")
  )




  (#define-menu-keys
    (define-key "#menu-336"	"\e[m336\n"	"menu|emacs-major-mode:C"
        "c-mode")
    (define-key "#menu-337"	"\e[m337\n"	"menu|emacs-major-mode:MLisp"
        "elec-mlisp-mode")
    (define-key "#menu-338"	"\e[m338\n"	"menu|emacs-major-mode:Troff"
        "troff-mode")
    (define-key "#menu-339"	"\e[m339\n"	"menu|emacs-major-mode:Forth"
        "forth-mode")
    (define-key "#menu-340"	"\e[m340\n"	"menu|emacs-major-mode:PostScript"
        "postscript-mode")
    (define-key "#menu-341"	"\e[m341\n"	"menu|emacs-major-mode:Ada"
        "adamacs-mode")
    (define-key "#menu-342"	"\e[m342\n"	"menu|emacs-major-mode:Text"
        "text-mode")
    (define-key "#menu-343"	"\e[m343\n"	"menu|emacs-major-mode:Lisp"
        "lisp-mode")
  )




  (#define-menu-keys
    (define-key "#menu-345"	"\e[m345\n"	"menu|emacs-file:Find"
        "find-file")
    (define-key "#menu-346"	"\e[m346\n"	"menu|emacs-file:Describe"
        "describe-current-file")
    (define-key "#menu-347"	"\e[m347\n"	"menu|emacs-file:Insert"
        "insert-file")
    (define-key "#menu-348"	"\e[m348\n"	"menu|emacs-file:Rename"
        "rename-current-file")
    (define-key "#menu-349"	"\e[m349\n"	"menu|emacs-file:Save"
        "delete-current-file")
    (define-key "#menu-350"	"\e[m350\n"	"menu|emacs-file:Delete"
        "write-current-file")
    (define-key "#menu-351"	"\e[m351\n"	"menu|emacs-file:Revert"
        "revert-file")
    (define-key "#menu-352"	"\e[m352\n"	"menu|emacs-file:Print"
        "print-current-buffer")
  )




  (#define-menu-keys
  )






  (#define-menu-keys
    (define-key "#menu-358"	"\e[m358\n"	"menu|emacs-command:Refresh"
        "redraw-display")
  )


  (#define-menu-keys
    (define-key "#menu-110"	"\e[m110\n"	"menu:emacs-move:Up"
      "previous-line")
    (define-key "#menu-111"	"\e[m111\n"	"menu:emacs-move:Previous"
      "previous-page")
    (define-key "#menu-112"	"\e[m112\n"	"menu:emacs-move:Right"
      "forward-character")
    (define-key "#menu-113"	"\e[m113\n"	"menu:emacs-move:Next"
      "next-page")
    (define-key "#menu-114"	"\e[m114\n"	"menu:emacs-move:Down"
      "next-line")
    (define-key "#menu-115"	"\e[m115\n"	"menu:emacs-move:End"
      "end-of-file")
    (define-key "#menu-116"	"\e[m116\n"	"menu:emacs-move:Left"
      "backward-character")
    (define-key "#menu-117"	"\e[m117\n"	"menu:emacs-move:Beginning"
      "beginning-of-file")
  )

  (#define-menu-keys
    (define-key "#menu-367"	"\e[m367\n"	"menu|emacs-exit:Not really!"
        "nothing")
    (define-key "#menu-368"	"\e[m368\n"	"menu|emacs-exit:I'm sure!"
        "exit-emacs")
  )




  (#define-menu-keys
    (define-key "#menu-374"	"\e[m374\n"	"menu|emacs-edit:Yank"
        "yank-from-killbuffer")
    (define-key "#menu-375"	"\e[m375\n"	"menu|emacs-edit:Stuff"
        "stuff-primary-selection")
    (define-key "#menu-376"	"\e[m376\n"	"menu|emacs-edit:Kill"
        "delete-to-killbuffer")
    (define-key "#menu-377"	"\e[m377\n"	"menu|emacs-edit:Copy"
        "copy-region-to-killbuffer")
  )




  (#define-menu-keys
    (define-key "#menu-379"	"\e[m379\n"	"menu|emacs-macro:Name & Bind"
        "name-keyboard-macro")
    (define-key "#menu-380"	"\e[m380\n"	"menu|emacs-macro:Playback"
        "execute-keyboard-macro")
    (define-key "#menu-381"	"\e[m381\n"	"menu|emacs-macro:Stop"
        "stop-remembering")
    (define-key "#menu-382"	"\e[m382\n"	"menu|emacs-macro:Start"
        "start-remembering")
    (define-key "#menu-383"	"\e[m383\n"	"menu|emacs-macro:Edit"
        "edit-keyboard-macro")
  )




  (#define-menu-keys
    (define-key "#menu-385"	"\e[m385\n"	"menu|emacs-system:Shell"
        "shell")
    (define-key "#menu-386"	"\e[m386\n"	"menu|emacs-system:PS Shell"
        "psh")
    (define-key "#menu-387"	"\e[m387\n"	"menu|emacs-system:Info"
        "info")
  )




  (#define-menu-keys
    (define-key "#menu-389"	"\e[m389\n"	"menu|emacs-option:Any"
        "edit-options")
    (define-key "#menu-390"	"\e[m390\n"	"menu|emacs-option:Help Options"
        "edit-help-options")
    (define-key "#menu-391"	"\e[m391\n"	"menu|emacs-option:Mouse"
        "edit-mouse-options")
    (define-key "#menu-392"	"\e[m392\n"	"menu|emacs-option:Minor Mode"
        "edit-minor-modes")
    (define-key "#menu-393"	"\e[m393\n"	"menu|emacs-option:Preferences"
        "edit-session-options")
    (define-key "#menu-394"	"\e[m394\n"	"menu|emacs-option:Environment"
        "edit-environment-variable")
    (define-key "#menu-395"	"\e[m395\n"	"menu|emacs-option:Ruler"
        "edit-ruler")
    (define-key "#menu-396"	"\e[m396\n"	"menu|emacs-option:Description"
        "edit-word-description")
  )


