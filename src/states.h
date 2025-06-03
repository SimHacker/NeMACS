/* states.h	global state definitions for mode-line state indicator
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 */

#define	EMACS_STATE		unsigned char

#define	STATE_NORMAL		' '	/* between commands */
#define	STATE_LOADING		'L'	/* loading or compiling */
#define	STATE_EXECUTE		'E'	/* command execution */
#define	STATE_CHECKPOINT	'C'	/* checkpointing a file */
#define STATE_MINIBUFINPUT	'I'	/* accepting minibuffer input */
#define	STATE_PROCESSWAIT	'P'	/* waiting for a sync. process */
#define STATE_READFILE		'R'	/* Reading a file into a buffer */
#define STATE_WRITEFILE		'W'	/* Writing a buffer into a file */
#define STATE_DEBUG             'D'	/* when debugging MLisp */
#define STATE_HELP              'H'	/* when using Emacs Help stuff */

extern EMACS_STATE GlobalState;

/* What we need is a way to make DoDsp redraw ONLY the modeline(s).
   Doing a DoDsp here does indeed update the modeline, but also forces a
   redisplay of the buffers. */
#if 0
#define STATE_AND_DISPLAY(n)    if (n != GlobalState)\
				    {/*TFSetCant1LineOpt (TRUE);*/\
				     TFSetRedoModes (TRUE);\
				     GlobalState = n; DoDsp(TRUE);} else
#else
#define STATE_AND_DISPLAY(n)	GlobalState = n
#endif
#define STATE(n)                GlobalState = n
