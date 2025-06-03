/* messages.c	message strings
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *
 * HISTORY
 * {1}	30-Apr-85  David Medinets (dm) at unipress
 * 	I changed all the %.NNs to  %s.   It turned  out that restricting
 * 	the strings that way was not a good idea.
 * 
 */

#include "config.h"
#include "defs.h"

char Err_buf[540];		/* a global buffer for error messages */
char Msg_buf[540];		/* a global buffer for other messages */

/*
 * This is a list of all error messages used by Unipress Emacs.
 */
char *Err[] = {
  "", 
  "No Keyboard macro has been defined.",              /* Err_nokeyboardmacro*/
  "The first argument must be a variable name",       /* Err_arith1 */  
  "Illegal operand to comparison operator",           /* Err_arith2 */
  "Can't write the file %s",                          /* Err_cantwritefile */
  "Division by Zero",                                 /* Err_divbyzero */
  "Improperly formatted abbrev file.",                /* Err_improperformat */
  "Mod by Zero",                                      /* Err_modbyzero */
  "Can't find abbrev file",                           /* Err_noabrfile */
  "No abbrev table associated with this buffer.",     /* Err_noabrtable */
  "Missing Argument %d.",                             /* Err_noarg */
  "Sorry, can't handle markers yet.",                 /* Err_nomarkersyet */
  "This command cannot be used interactively.",       /* Err_notinteractive */
  "\"%s\" isn't a registered user.",                  /* Err_notreguser */
  "There are too many %s.",                           /* Err_max */
  "Wrong argument type: was supposed to be numeric.", /* Err_numargexpected */
  "unbound variable \"%s\"",                          /* Err_ubvar */
  "InsCStr gap overrun!",                             /* Err_gapoverrun */
  "Out of memory! Lost buffer %s",                    /* Err_outofbufmem */ 
  "Uninitialized marker!",                            /* Err_uninitmarker */
  "Bogus Setmark to %ld",                             /* Err_badsetmark */ 
  "Mark not set.",                                    /* Err_nomark */
  "String constant too long, line %d.",               /* Err_strcontoolong */
  "Newline in string constant, line %d",              /* Err_newlineincon */
  "open parens must be followed by function names, line %d.",
                                                      /* Err_cmpl1 */
  "close paren expected, line %d.",                   /* Err_cmpl2 */
  "Excess close parens, line %d",                     /* Err_cmpl3 */
  "Can't find the file %s",                           /* Err_nofile */
  "Can't find the database \"%s\"",                   /* Err_nodatabase */
  "No such database search list was defined",         /* Err_nosearchlist */
  "Entry not found",                                  /* Err_noentry */
  "%s is a read-only database.",                      /* Err_readonlydb */ 
  "Database put failed - probably a fatal key collision",
                                                      /* Err_dbputfailed */
  "%sargv can't return the %d'th argument; there are %d", /* Err_argv */
  "Can't find the string \"%s\"",                     /* Err_nostring */
  "No Errors!",                                       /* Err_noerrors */
  "No more Errors!",                                  /* Err_nomoreerrors */
  "Bad pattern '%s' should be either '*X' or 'X*'",   /* Err_badpattern */
  "No filename asssociated with buffer.",             /* Err_nofilewithbuf */
  "Filenames with zero length are no good.",          /* Err_nofn */
  "File %s is more recent than its buffer.",          /* Err_fileio1 */
  "Buffer %s is read-only; you can not change it",    /* Err_bufreadonly */
  "New file: %s",                                     /* Err_newfile */
  "Error reading file: %s",                           /* Err_readingfile */
  "IO error writing %s",                              /* Err_ioerr */
  ": path of %s not found",                           /* Err_pathofnotfound */
  "Keyboard macro too long, closing it.",             /* Err_kbd1 */
  "Already remembering keystrokes!",		      /* Err_kbd2 */
  "You can't call the keyboard macro while defining it.", /* Err_kbd3 */
  "You can't call a keyboard macro within itself.",   /* Err_kbd4 */
  "A keyboard macro has not been defined yet.",       /* Err_kbd5 */
  "Push-back stack overflow.", 			      /* Err_kbd6 */
  "Can't load the file: %s",    		      /* Err_noload */
  "Can't expand filename: %s",   		      /* Err_noexpansion */
  "There is no environment variable \"%s\"",          /* Err_noenvvariable */
  "\"%s\" is already bound to a wired procedure!",    /* Err_alreadybound */
  "\"%s\" is a procedure, not a macro!", 	      /* Err_procnotmacro */
  "This buffer doesn't contain a named macro.",       /* Err_nonamedmacro */
  "Definition bogosity, defining \"%s\"", 	      /* Err_macros1 */
  "Not allowed to define a macro while remembering.", /* Err_macros2 */
  "Can't open pty - perhaps all used, or none exist", /* Err_mchan1 */
  "Fork failed", 				      /* Err_forkfailed */
  "Process output with no destination", 	      /* Err_mchan4 */
  "Can't flush an active process", 		      /* Err_mchan5 */
  "Process does not exist", 			      /* Err_noprocess */
  "No command given", 				      /* Err_nocommand */
  "Unable to reply to process IOCTL",                 /* Err_mchan2 */
  "On-output procedure asked for input: you lose!",   /* Err_mchan3 */
  "Out of memory", 				      /* Err_outofmem */
  "Region is null.", 				      /* Err_nullregion */
  "Overwriting data on blocked channel", 	      /* Err_mchan6 */
  "Null string.", 				      /* Err_nullstring */
  "process-output can only be called from filter.",   /* Err_mchan7 */
  "Not a process.", 				      /* Err_notaprocess */
  "On-output procedure asked for input: you lose.",   /* Err_mchan8 */
  "Error writing to process.", 			      /* Err_mchan9 */
  "EOF on input.", 				      /* Err_eof */
  "\"%.40s\" doesn't make sense as a number.", 	      /* Err_notanumber */
  "\"%.40s\" is ambiguous.", 			      /* Err_ambiguous */
  "\"%.40s\" doesn't make any sense", 		      /* Err_nonsense */
  "String expected.", 				      /* Err_stringexpected */
  "Aborted.", 					      /* Err_aborted */
  "Key sequence too long.", 			      /* Err_minibuf1 */
  "Variable \"%s\" has a bizarre type!", 	      /* Err_bizaretype */
  "There is no single-step handler",                  /* Err_mlisp1 */
  "%s: protection violation",                         /* Err_noaccess */
  "All arguments should be variable names.", 	      /* Err_mlisp2 */
  "%.80s", 					      /* Err_string */
  "Error resolving buffer-specific variable (internal error)",
                                                      /* Err_mlisp3 */
  "There have been no variables defined.", 	      /* Err_novariables */
  "%s is not bound to a value.", 		      /* Err_mlisp4 */
  "This function is interactive only.",               /* Err_interactiveonly*/
  "Can't change to dir %.70s.",                       /* Err_dir1 */
  "%.40s is not a keymap.", 			       /* Err_notakeymap */
  "The procedure's name is too long.", 		       /* Err_longprocname */
  "MLisp execution stack limit exceeded", 	       /* Err_stackoverflow */
  "%.50s was invoked before it was defined", 	       /* Err_options1 */
  "%.50s was supposed to be defined by autoloading %s.",  /* Err_noautoload */
  "You are trying to use an undefined procedure.",     /* Err_undefproc */
  "Can't find \"%s\".",				       /* Err_notfound */
  "Can't find match for \"%s\".",		       /* Err_nomatch */
  "Null search string", 			       /* Err_nullsrchstr */
  "No replacements done.", 			       /* Err_noreplaces */
  "Argument out of bounds", 			       /* Err_outofbounds */
  "A string was too long", 			       /* Err_longstring */
  "Badly formed search string", 		       /* Err_badsrchstr */
  "Bad braces", 				       /* Err_badbraces */
  "Badly compiled pattern (Emacs internal error!)",    /* Err_internal1 */
  "You are at the %s of the buffer.",                  /* Err_bufferbounds */
  "non-existent buffer: %.40s",			       /* Err_nobuffer */
  "Inserting a buffer into itself!",                   /* Err_simplecoms1 */
  "can't find the procedure boundary.",		       /* Err_noprocbound */
  "You are using the Global Syntax Table; use your own.", /* Err_syn1 */
  "Bogus modify-syntax-table directive.   [TP{}Cc]",   /* Err_synerr */
  "No matching %s parenthesis.",                       /* Err_nomatchparen */
  "Parenthesis mismatch.", 			       /* Err_parenmismatch */
  "The %s comment is null.",     		       /* Err_nullcomment */
  "There is no such syntax table.", 		       /* Err_syn2 */
  "Only the global-syntax-table is left and you can't delete that.", 
                                                        /* Err_syn3 */
  "You can not delete the global-syntax-table; that is the default.", 
                                                        /* Err_syn4 */
  "That was not a valid syntax table.",                 /* Err_notvalidsyn */
  "Cannot undo more: changes have been made since the last undo",
						       /* Err_nomoreundo */
  "Sorry, I can't undo that.  What's done is done.",   /* Err_undo1 */
  "Found Un-undoable in undo [bug in Emacs]", 	       /* Err_undo2 */
  "Something rotten in undo = %d", 		       /* Err_undo3 */
  "X,Y position does not lie in a buffer",	       /* Err_DotNotInBuffer */
  "You can't have windows smaller than one line high.",   /* Err_window1 */
  "Can't change window size.",				/* Err_winman1 */
  "Emacs bug -- window size change.",			/* Err_winman2 */
  "There is no other window.",				/* Err_winman3 */
  "",							/* Err_chndir */
  "",							/* Err_slavepty */
  "",							/* Err_sharesock */
  "Need a process name.",				/* Err_needproc */
  "",							/* Err_badbufalloc */
  "Invalid null buffer name",				/* Err_invalbuf */
  "Target buffer name \"%s\" already in use",		/* Err_bufnminuse */
  "",							/* Err_savestr */
  "Can't rename Minibuf",				/* Err_rnminibuf */
  "",						        /* Err_nofn2 */
  "There is a null for the name of the local keymap.", /* Err_nullkeymapname*/
  "%s has not yet been defined.",			/* Err_notyetdef */
  "",						        /* Err_ubvardef */
  "",							/* Err_getarg1 */
  "",							/* Err_mlisponly */
  "%s: %s",                                             /* Err_syserr */
  "Couldn't open that font file.",		        /* Err_badfontfile */
  "That was not a valid keymap name.",                  /* Err_badkeymapnm */
  "You can't delete one of the default keymaps.",       /* Err_cantdeldefmap*/
  "You are trying to delete the last macro.",           /* Err_dellastmacro */
  "Apropos: There was no match for that pattern.",      /* Err_aprpsnomatch */

  "pause-emacs needs new BSD tty line discipline (stty new)",
							/* Err_pslinedisc */
  "pause-emacs doesn't work in this version of Unix.",  /* Err_nopause */

/*
 * New messages introduced by Maryland subprocess code.
 */
"Can't connect subchannel: %s",			    /* Err_cantconnsub */
"Can't find process",				    /* Err_cantfindproc */
"Can't get a pty",				    /* Err_cantgetpty */
"Exited",					    /* Err_procexited */
"Illegal channel index",			    /* Err_illchanidx */
"Null output",					    /* Err_noprocout */
"Unable to determine EOT",			    /* Err_noeot */
/* messages from esr's search code */
"Unbalanced meta-brackets.",			    /* Err_badmetabrax */
"Too many metabrackets.",			    /* Err_maxmetas */
"Character class too big.",			    /* Err_sclasstoobig */
"can't declare synonym - \"%s\" is already bound",  /* Err_nosynonym */

"Cannot compare an array with a non-array.",	    /* Err_cmpnarray */
"Variable not an array.",			    /* Err_notarrayval */
"Arrays must have sizes >= 0.",			    /* Err_arraysize */
"Array index must be in range 1..size-of-array.",   /* Err_arrayindex */
"Argument must be a variable name",		    /* Err_notvar */  

""
};

/*
 * This is a list of all quit messages used by Unipress Emacs.
 */

char *Quit_badswitch = "Unknown switch: %s\n";

char *Quit_curdirfail = "\
I am unable to determine your current working directory.\n\
Something is seriously wrong, so I'm giving up.\n";

char *Quit_emacs = "";

char *Quit_abnormaltermination = "\
Emacs has been terminated by a %s signal.  All of the files\n\
that you were editing and have changed have been checkpointed.\n";

char *Quit_dumbterminal = "\
The terminal type \"%.20s\" could not be used on the display\n\
\"%.20s\" with the driver \"%.50s\",\n\
because %s.\n\
It is likely that the environment variable TERM is not set to the type\n\
of terminal you actually have, or that its termcap entry is incorrect.\n\
If you are trying to set the environment variable TERMCAP to the name of\n\
a new termcap file, make sure its name begins with / (i.e., it's absolute).\n\
A terminal needs clear-screen and direct-cursor addressing capability.\n";

char *Quit_noterminal = "\
I can't find terminal type \"%.20s\" in %.30s.\n\
See the man pages for termcap(5) or terminfo in the Unix\n\
documentation for more info on terminal types.  Be sure that the\n\
environment variable TERM is set to the type of your terminal.\n";

char *Quit_notermdriver = "\
This Emacs does not have a terminal driver suitable for this type\n\
of terminal (%.20s).\n";


/*
 * This is a list of all messages used by Unipress Emacs.
 */
char *Msg_emptyfile      = "That was an empty file.";
char *Msg_filedeleted    = "%s successfully deleted.";
char *Msg_longmlret      = "%.35s ... => ";
char *Msg_mlret          = "%s => ";
char *Msg_wrotefile      = "Wrote the file %s";
char *Msg_remembering    = "Remembering your keystrokes...";
char *Msg_kybdmacrodefed = "The keyboard macro has been defined.";
char *Msg_query          = "Query-Replace Mode";
char *Msg_querytoresume  = "Type ^C to resume query-replace";
char *Msg_queryresumeing = "Continuing with query-replace ...";
char *Msg_queryoptions   =
"You are in query-replace mode.  Type one of the following:\n\
    <space>	replace this occurrence\n\
    n or DEL    don't replace this, but go on to next\n\
    q or ^G	exit query-replace, return to starting position\n\
    =		exit query-replace, leave dot here\n\
    , (comma)	replace this and stay here (type space to get to next)\n\
    !		replace this and all following without asking\n\
    .		replace this one and exit query-replace\n\
    ^R or r	enter recursive edit\n";
/*"Options: ' ' ','=>change; 'n'=>don't; '.'=>change, quit; '^G'=>quit"; */
char *Msg_numreplaces     = "Replaced %d occurrences";

#if	MINIMACS
char *Msg_buffersize     = "This buffer size is %ld";
char *Msg_currentcol     = "The current column is %d";
char *Msg_version        = "This Emacs version is %d";
char *Msg_expandfile     = "The expanded file name is \"%s\"";
char *Msg_currenttime    = "the current time is \"%s\"";
#endif	/* MINIMACS */
#if    SYS_4_1
char *Msg_unblocking     = "Unblocking";
#endif /* SYS_4_1 */

char *Msg_procstart      = "Starting up ...";
char *Msg_proccont       = "Chugging along ...";
char *Msg_procend        = "Done!";
char *Msg_shellstart	 = 
		     "Entering subshell, exit this shell to return to Emacs.";
char *Msg_markset        = "Mark Set.";
char *Msg_print          = ": print %s => ";
char *Msg_notbound       = "%s is not bound to anything.";
char *Msg_isbound        = "%s is %s bound to the %s called \"%s\"";
char *Msg_linenumber     = ": current-line-number => %d";
char *Msg_commandreturn  = ": (%s)  => ";
char *Msg_number         = "%ld";
char *Msg_quotedstring   = "\"%.80s\"";
char *Msg_marker         = "Marker (\"%s\", %ld)";
char *Msg_void           = "Void";
char *Msg_bizarreresult  = "Bizarre result";
char *Msg_modexistprompt =
		"%d modified buffer%s exist%s, do you really want to exit? ";
char *Msg_killprocprompt =
		"You have processes still running, Do you want to kill them? ";
