; xonxoff.ml	set things up for terminal using xonxoff flow control
;
;		Copyright (c) 1988 UniPress Software, Inc.
;
;SYNOPSIS
;   Binds functions that had been bound to ^S and ^Q to
;   alternative keys
;
;KEYBINDINGS
;
;VARIABLES
;   xon/xoff-flow-control
;
;DESCRIPTION
; 
;   If your terminal is using XON/XOFF flow control, you should make sure
;   that the variable xon/xoff-flow-control is set nonzero.  You can do
;   this explicitly by giving the -x flag (i.e., by invoking Emacs by
;   'emacs -x'.  xon/xoff-flow-control may also be automatically turned on
;   by the internal driver for your terminal or by the terminal-specific
;   MLisp file for your terminal.  See the documentation for the variable
;   xon/xoff-flow-control.
; 
;   You should load this file, xonxoff.ml, after you have done any custom
;   bindings in your .emacs_pro.
; 
;   If you don't like the alternative key sequences given here,
;   (odds are you won't) by all means change them.  This file is
;   provided as more of a template for you to roll your own than
;   as a supported package.
;
;SEE ALSO
;   backdel.ml
;
;BUGS
;   This scheme is messy, because it has built-in
;   assumptions about which keys you are using as prefix keys.
;   Also no one can agree on what to use for alternative key
;   sequences.
;
;LATER
;   This would be done much better by a key-mapping table.
;
;HISTORY
;  {1}	21-Jun-85  Mike Gallaher (mg) at Unipress
;	Created.
;----------------------------------------------------------------------
(if xon/xoff-flow-control
    (progn    
	(bind-to-key (global-binding-of-key "\^S")	    "\es")
	(bind-to-key (global-binding-of-key "\^Q")	    "\eq")
	(bind-to-key (global-binding-of-key "\^X\^S")	    "\^Xs")
	(remove-binding "\^S")
	(remove-binding "\^Q")
    )
)

