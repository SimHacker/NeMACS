/* messages.h	    symbolic codes for messages
 *
 * This file needs config.h and defs.h to be included before it.
 *
 * NOTE: Err_see_errbuf must be first in this list for the benefit of
 * MLisp function renumber-error-defines, below.
 */
#define Err_see_errbuf		 -1
#define Err_nokeyboardmacro	  1
#define Err_arith1		  2
#define Err_arith2		  3
#define Err_cantwritefile	  4
#define Err_divbyzero		  5
#define Err_improperformat	  6
#define Err_modbyzero		  7
#define Err_noabrfile		  8
#define Err_noabrtable		  9
#define Err_noarg		 10
#define Err_nomarkersyet	 11
#define Err_notinteractive	 12
#define Err_notreguser		 13
#define Err_max			 14
#define Err_numargexpected	 15
#define Err_ubvar		 16
#define Err_gapoverrun		 17
#define Err_outofbufmem		 18
#define Err_uninitmarker	 19
#define Err_badsetmark		 20
#define Err_nomark		 21
#define Err_strcontoolong	 22
#define Err_newlineincon	 23
#define Err_cmpl1		 24
#define Err_cmpl2		 25
#define Err_cmpl3		 26
#define Err_nofile		 27
#define Err_nodatabase		 28
#define Err_nosearchlist	 29
#define Err_noentry		 30
#define Err_readonlydb		 31
#define Err_dbputfailed		 32
#define Err_argv		 33
#define Err_nostring		 34
#define Err_noerrors		 35
#define Err_nomoreerrors	 36
#define Err_badpattern		 37
#define Err_nofilewithbuf	 38
#define Err_nofn		 39
#define Err_fileio1		 40
#define Err_bufreadonly		 41
#define Err_newfile		 42
#define Err_readingfile		 43
#define Err_ioerr		 44
#define Err_pathofnotfound	 45
#define Err_kbd1		 46
#define Err_kbd2		 47
#define Err_kbd3		 48
#define Err_kbd4		 49
#define Err_kbd5		 50
#define Err_kbd6		 51
#define Err_noload		 52
#define Err_noexpansion		 53
#define Err_noenvvariable	 54
#define Err_alreadybound	 55
#define Err_procnotmacro	 56
#define Err_nonamedmacro	 57
#define Err_macros1		 58
#define Err_macros2		 59
#define Err_mchan1		 60
#define Err_forkfailed		 61
#define Err_mchan4		 62
#define Err_mchan5		 63
#define Err_noprocess		 64
#define Err_nocommand		 65
#define Err_mchan2		 66
#define Err_mchan3		 67
#define Err_outofmem		 68
#define Err_nullregion		 69
#define Err_mchan6		 70
#define Err_nullstring		 71
#define Err_mchan7		 72
#define Err_notaprocess		 73
#define Err_mchan8		 74
#define Err_mchan9		 75
#define Err_eof			 76
#define Err_notanumber		 77
#define Err_ambiguous		 78
#define Err_nonsense		 79
#define Err_stringexpected	 80
#define Err_aborted		 81
#define Err_minibuf1		 82
#define Err_bizaretype		 83
#define Err_mlisp1		 84
#define Err_noaccess		 85
#define Err_mlisp2		 86
#define Err_string		 87
#define Err_mlisp3		 88
#define Err_novariables		 89
#define Err_mlisp4		 90
#define Err_interactiveonly	 91
#define Err_dir1		 92
#define Err_notakeymap		 93
#define Err_longprocname	 94
#define Err_stackoverflow	 95
#define Err_options1		 96
#define Err_noautoload		 97
#define Err_undefproc		 98
#define Err_notfound		 99
#define Err_nomatch		100
#define Err_nullsrchstr		101
#define Err_noreplaces		102
#define Err_outofbounds		103
#define Err_longstring		104
#define Err_badsrchstr		105
#define Err_badbraces		106
#define Err_internal1		107
#define Err_bufferbounds	108
#define Err_nobuffer		109
#define Err_simplecoms1		110
#define Err_noprocbound		111
#define Err_syn1		112
#define Err_synerr		113
#define Err_nomatchparen	114
#define Err_parenmismatch	115
#define Err_nullcomment		116
#define Err_syn2		117
#define Err_syn3		118
#define Err_syn4		119
#define Err_notvalidsyn		120
#define Err_nomoreundo		121
#define Err_undo1		122
#define Err_undo2		123
#define Err_undo3		124
#define Err_DotNotInBuffer	125
#define Err_window1		126
#define Err_winman1		127
#define Err_winman2		128
#define Err_winman3		129
#define Err_chndir		130
#define Err_slavepty		131
#define Err_sharesock		132
#define Err_needproc		133
#define Err_badbufalloc		134
#define Err_invalbuf		135
#define Err_bufnminuse		136
#define Err_savestr		137
#define Err_rnminibuf		138
#define Err_nofn2		139
#define Err_nullkeymapname	140
#define Err_notyetdef		141
#define Err_ubvardef		142
#define Err_getarg1		143
#define Err_mlisponly		144
#define Err_syserr		145
#define Err_badfontfile		146
#define Err_badkeymapnm		147
#define Err_cantdeldefmap	148
#define Err_dellastmacro	149
#define Err_aprpsnomatch	150

#define Err_pslinedisc		151
#define Err_nopause		152
/*
 * New error codes introduced by maryland process code.
 */
#define Err_cantconnsub		153
#define Err_cantfindproc	154
#define Err_cantgetpty		155
#define Err_procexited		156
#define Err_illchanidx		157
#define Err_noprocout		158
#define Err_noeot		159
/*
 * New error messages for search.
 */
#define Err_badmetabrax		160
#define Err_maxmetas		161
#define Err_sclasstoobig	162

#define Err_nosynonym		163

#define Err_cmpnarray		164
#define Err_notarrayval		165
#define Err_arraysize		166
#define Err_arrayindex		167
#define Err_notvar		168

/* END OF ERROR MESSAGES - this message needs to be here! */

/*
 * This is a list of all quit messages used by Unipress Emacs.
 */

extern char    *Quit_badswitch;
extern char    *Quit_curdirfail;
extern char    *Quit_emacs;
extern char    *Quit_abnormaltermination;
extern char    *Quit_dumbterminal;
extern char    *Quit_noterminal;
extern char    *Quit_notermdriver;

/*
 * This is a list of all messages used by Unipress Emacs.
 */
extern char    *Msg_emptyfile;
extern char    *Msg_filedeleted;
extern char    *Msg_longmlret;
extern char    *Msg_mlret;
extern char    *Msg_wrotefile;
extern char    *Msg_remembering;
extern char    *Msg_kybdmacrodefed;
extern char    *Msg_linenumber;
extern char    *Msg_query;
extern char    *Msg_querytoresume;
extern char    *Msg_queryresumeing;
extern char    *Msg_queryoptions;
extern char    *Msg_numreplaces;

#if    SYS_4_1
extern char    *Msg_unblocking;

#endif /* SYS_4_1 */

extern char    *Msg_procstart;
extern char    *Msg_proccont;
extern char    *Msg_procend;
extern char    *Msg_shellstart;
extern char    *Msg_markset;
extern char    *Msg_print;
extern char    *Msg_notbound;
extern char    *Msg_isbound;
extern char    *Msg_commandreturn;
extern char    *Msg_number;
extern char    *Msg_quotedstring;
extern char    *Msg_marker;
extern char    *Msg_void;
extern char    *Msg_bizarreresult;
extern char    *Msg_modexistprompt;
extern char    *Msg_killprocprompt;


extern char    *Err[];		/* the global Error string array */

/* Macros for formatting error messages.  Unfortunately, the preprocessor
 * doesn't cope well with variable numbers of arguments, so we have to
 * resort to this ugliness.
 *
 * The macro errorstr accepts a string argument, which it will print as an
 * error message.
 *
 * If we have a _doprnt routine available to us, we can use a
 * bounds-checking version of sprintf (and avoid length limitations
 * on string formats elsewhere).
 */
#if HAS_DOPRNT
extern char    *sprintfl ();
#define Sprintfl (void) sprintfl

#define errorstr(n)		if(NLINT){ \
	Sprintfl (Err_buf, MAXDSPLINELEN, n);\
	error (Err_see_errbuf); } else
#define errorstr2(fmt, a)	if(NLINT){ \
	Sprintfl (Err_buf, MAXDSPLINELEN, fmt, a);\
	error (Err_see_errbuf); } else
#define errorstr3(fmt, a,b)	if(NLINT){ \
	Sprintfl (Err_buf, MAXDSPLINELEN, fmt, a, b);\
	error (Err_see_errbuf); } else
#define error2(n, arg)		if(NLINT){ \
	Sprintfl (Err_buf, MAXDSPLINELEN, Err[(n)], arg); \
	error (Err_see_errbuf); } else
#define error3(n, arg1, arg2)	if(NLINT){ \
	Sprintfl (Err_buf, MAXDSPLINELEN, Err[(n)], arg1, arg2); \
	error (Err_see_errbuf); } else
#define error4(n, arg1, arg2, arg3) if(NLINT){ \
	Sprintfl (Err_buf, MAXDSPLINELEN, Err[(n)], arg1, arg2, arg3); \
	error (Err_see_errbuf); } else

#else /* HAS_DOPRNT */

#define errorstr(n)		if(NLINT){ \
	Sprintf (Err_buf, n); error(Err_see_errbuf); } else
#define errorstr2(fmt,a)	if(NLINT){ \
	Sprintf (Err_buf, fmt, a); error(Err_see_errbuf); } else
#define errorstr3(fmt,a,b)	if(NLINT){ \
	Sprintf (Err_buf, fmt, a,b); error(Err_see_errbuf); } else

#define error2(n, arg) if(NLINT){ \
	Sprintf(Err_buf, Err[(n)], arg); \
	error(Err_see_errbuf); } else
#define error3(n, arg1, arg2) if(NLINT){ \
	Sprintf(Err_buf, Err[(n)], arg1, arg2); \
	error(Err_see_errbuf); } else
#define error4(n, arg1, arg2, arg3) if(NLINT){ \
	Sprintf(Err_buf, Err[(n)], arg1, arg2, arg3); \
	error(Err_see_errbuf); } else

#endif /* HAS_DOPRNT */


#if    0
; +++ MLISP +++

; This function can be executed to renumber the defines for the Err_XXX
; messages, which is much easier than doing it by hand.
; 
; 
(defun (renumber-error-defines i
    (beginning-of-file)
    (search-forward "#define Err_see_errbuf")
    (next-line)
    (beginning-of-line)
    (set-mark)
    (search-forward "END OF ERROR")
    (previous-line)
    (beginning-of-line)
    (narrow-region)
    (beginning-of-file)
    (while (!(eobp))
	(beginning-of-line)
	(if (looking-at "#define")
	    (progn
		(end-of-line)
		(delete-previous-word)
		(delete-white-space)
	    )
	)
	(next-line)
    )
    (beginning-of-file)
    (setq i 1)
    (while (!(eobp))
	(beginning-of-line)
	(if (looking-at "#define")
	    (progn
		(end-of-line)
		(to-col 33)
		(if (< i 10) (insert-string " "))
		(if (< i 100) (insert-string " "))
		(insert-string i)
		(++ i)
	    )
	)
	(next-line)
    )
    (widen-region)
))
; --- MLISP ---
#endif /* MLISP */
