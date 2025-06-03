/* keyboard.h	    key -> procedure mapping table definitions
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * Files that must be included before this file:
 *      <stdio.h>
 *	"config.h"
 *	"defs.h"
 *
 * This file uses pointers to structures defined in:
 *	"buffer.h"	BUFFER
 *
 */

#ifndef KeyboardH
#define KeyboardH

/* If MALLOC_KBD_MACROS is TRUE, then the body of the default keyboard macro
 * (the one in which keystrokes are initially collected) will be allocated
 * using malloc.  If FALSE, then it will be stored as an array of chars.
 */
#define MALLOC_KBD_MACROS   TRUE

#define LASTKEYMEMLEN	    400		/* # chars remembered in CMDlastKeys */
#define PUSHEDCHARSTACKSIZE 200
#define MAXKBDMACLEN	    1000	/* max. length if keyboard macro. */

/***************************************************************************\
*									    *
* 			    Keyboard Device				    *
*									    *
\***************************************************************************/

#define CHARMAP	    TRUE    /* TRUE to allow translation of input characters */
#define CHARMAPSIZE 256


typedef struct KbdDevice {
    SysIntVar k_metaPrefixChar;	    /* Character code used to prefix meta-ized
				     * input characters.
				     */
#if KANJI
    boolean k_kanjiState;	    /* TRUE if we have read the first
				     * character in a two-character sequence,
				     * i.e., if the next character we read
				     * will not be the first in a sequence.
				     */
#endif
#if CHARMAP
    /* CharMap has 256 entries even when !EIGHT_BIT_CHARS.  CharMapSize must
     * be a power of two.
     */
    char    k_charMap[CHARMAPSIZE];
#endif

} KbdDevice;

#define CURKBD	    CMDkbdDevice.

#define KBDmetaPrefixChar		CURKBD k_metaPrefixChar
#define KBDkanjiState			CURKBD k_kanjiState
#define KBDcharMap			CURKBD k_charMap


/***************************************************************************\
*									    *
* 				Keymaps					    *
*									    *
\***************************************************************************/

#define IntKeyMapName	"BOGUS!"    
				/* the name given to intermediate keymaps that
				 * are created by binding something to a
				 * multi-character sequence
				 */


/* Keymaps are structured as trees: an entry in a keymap
 * can point to yet another keymap -- this is how prefix
 * keys are handled.  Looking up a key in a keymap is an
 * FSM-like traversal.  The global and  local  maps  are
 * traversed in parallel when reading keystrokes.
 */

struct keymap {
    char	     *name;		/* the name of this keymap */
    struct exob	     *k_hook;		/* executed when keymap matched */
    struct exob	     *k_binding[LAST_CHAR + 1];
};

#define KEYMAP struct keymap
#define NULLKEYMAP  ((struct keymap *) NULL)


/***************  the set of predefined ("wired") keymaps  ******************/

typedef struct WiredMaps {
    
    /**********************  Wired keymaps  ***************************/

    KEYMAP	    wm_globalMap;	/* default global key bindings */


    KEYMAP	    wm_metaMap;		/* META-prefixed default commands */
    KEYMAP	    wm_ctlxMap;		/* ^X-prefixed default commands */

    /* The following keymaps are specially for the Minibuffer.  One is for
     * accepting input when spaces are allowed.  For example, when getting the
     * name of a buffer to switch to.  The other is for when command
     * completion is in effect, then spaces are special because they cause
     * commands to be expanded.
     */
    KEYMAP	    wm_mbLocalMap;	/* minibuf keymap allowing spaces */
    KEYMAP	    wm_mbLocalNSMap;	/* minibuf keymap disallowing spaces */

    /* wm_queryReplaceMap is used by query-replace mode.  This map should have
     * only the special-purpose wired functions defined in searchcmd.c bound
     * into it.
     */
    KEYMAP	    wm_queryReplaceMap;

} WiredMaps;

extern WiredMaps    curWiredMaps;	/* the set of all predefined keymaps */

#define CURMAPS	    curWiredMaps.

#define MAPglobal		CURMAPS	wm_globalMap
#define	MAPmeta			CURMAPS	wm_metaMap
#define MAPctlx			CURMAPS	wm_ctlxMap
#define MAPmbLocal		CURMAPS	wm_mbLocalMap
#define MAPmbLocalNS		CURMAPS	wm_mbLocalNSMap
#define MAPqueryReplace		CURMAPS	wm_queryReplaceMap

/* IsWiredMap returns TRUE if the given keymap is one of the wired keymaps
 */
#define IsWiredMap(k) \
	   (k == &MAPglobal	|| k == &MAPmeta		|| \
	    k == &MAPctlx	|| k == &MAPqueryReplace	|| \
	    k == &MAPmbLocal	|| k == &MAPmbLocalNS)


/***************************************************************************\
*									    *
* 				 Key memory				    *
*									    *
\***************************************************************************/


typedef struct KeyMem {

    /**************** for remembering keyboard macros ********************/

    int		    km_remembering;	/* true iff we're in "remember" mode */

#if MALLOC_KBD_MACROS
    char	   *km_memBuf;
#else
    char	    km_memBuf[MAXKBDMACLEN]; /* contents of keyboard macro */
#endif

    int		    km_memUsed;		/* the length of the keyboard macro +
					 * 1.  This is the index into KeyMem
					 * of the spot to be occupied by the
					 * character typed.  If zero then no
					 * keyboard macro is defined.
					 */
    int		    km_memNext;		/* The next position in KeyMem for
					 * remembering keystrokes
					 */

    /******************  for replaying keyboard macro  ******************/

    boolean	    km_executing;	/* true if executing the current
					 * unnamed keyboard macro
					 */
    char	   *km_memPtr;		/* pointer into the
					 * currently-being-expanded macro body
					 *
					 */
    int		    km_memLen;		/* holds the number of chars remaining
					 * in the currently executing keyboard
					 * macro
					 */

    /*******************  pushed-back char stack  ************************/

    char	   *km_pushedBack;	/* A stack of pushed-back characters.
					 * The top will be returned by GetChar
					 * the next time that GetChar is
					 * called
					 */
    char	    km_pushedCharStack[PUSHEDCHARSTACKSIZE];
    char	   *km_pushedBackStackBottom;	/* initially set to
						 * pushedCharStack,
						 * save-input-redirection sets
						 * this to prevent GetChar
						 * from returning pushed chars
						 */

    /***************  for remembering last n keystrokes ******************/

#if MALLOC_KBD_MACROS
    char	   *km_lastKeys;	/* Keystrokes are remembered in
					 * lastKeys.  Useful for debugging,
					 * and maybe for a "do-it-again"
					 * facility.
					 */
    char	   *km_lastKeysBuf;	/* Used as temporary by WLastKeys.
					 * This could be eliminated by making
					 * WLastKeys a bit smarter...
					 */
#else
    char	    km_lastKeys[LASTKEYMEMLEN];
    char	    km_lastKeysBuf[LASTKEYMEMLEN+1];
#endif

    int		    km_lastKeysNext;	/* index into lastKeys where the next
					 * character should go
					 */
    int		    km_lastCmdBoundary;	/* index into lastKeys of the first
					 * character of the last command
					 * sequence
					 */
} KeyMem;

#define CURKM	CURCD cd_keyMem.

#define KMremembering		CURKM	km_remembering
#define KMmemBuf		CURKM	km_memBuf
#define	KMmemUsed		CURKM	km_memUsed
#define KMmemNext		CURKM	km_memNext
#define KMexecuting		CURKM	km_executing
#define KMmemPtr		CURKM	km_memPtr
#define	KMmemLen		CURKM	km_memLen
#define KMpushedBack		CURKM	km_pushedBack
#define	KMpushedCharStack	CURKM	km_pushedCharStack
#define KMpushedBackStackBottom	CURKM	km_pushedBackStackBottom

#define KMlastKeys		CURKM	km_lastKeys
#define KMlastKeysBuf		CURKM	km_lastKeysBuf
#define	KMlastKeysNext		CURKM	km_lastKeysNext
#define KMlastCommandBoundary	CURKM	km_lastCmdBoundary


/* ReplayingKbdMacro is TRUE if a keyboard macro is being replayed.  This
 * generally means that the next character read will come from a macro body
 * rather than being the next one typed by the user.
 *
 * PushBackIsPending is TRUE if characters are available in the push-back
 * stack, having been put there by the input encoding mechanism, by
 * push-back-character, etc.
 * 
 * SaveInputSource saves away the current source of input, whether it is a
 * keyboard macro or the keyboard itself.  This must be matched by a
 * RestoreInputSource.
 *
 * SetInputSource arranges that the next characters read as keyboard input
 * come from the given string rather than from the real keyboard or the
 * keyboard macro.  This should be used only within a bracketing pair of
 * SaveInputSource and RestoreInputSource.  If given a null string
 * (SetInputSource (NULL, 0)), input will come from the keyboard.
 *
 * RestoreInputSource restores the source of input characters to what it was
 * when the last SaveInputSource was done.
 *
 * PushInputSource temporarily suspends the current command input stream and
 * arranges that command input will instead come from the given source.  This
 * can be thought of as pushing a stream onto the command stream stack.
 *
 * PopInputSource stops reading commands from the stream last installed by
 * PushInputSource and resumes reading them from the stream suspended by the
 * most recent PushInputSource.  This can be thought of as popping a stream
 * from the command stream stack.
 */
#define	    ReplayingKbdMacro()	    (KMmemPtr != NULLCHARP)

#define	    PushBackIsPending()	    (KMpushedBack > KMpushedBackStackBottom \
					|| KMpushedBack > KMpushedCharStack)


#define	    SaveInputSource()	    {	char *LmemPtr = KMmemPtr; \
					int LmemLen = KMmemLen

#define	    SetInputSource(s,l)		KMmemPtr = (s); KMmemLen = (l)

#define	    RestoreInputSource()	KMmemLen = LmemLen; \
					KMmemPtr = LmemPtr; }

#define	    PushInputSource(s,l)    SaveInputSource(); SetInputSource(s,l)

#define	    PopInputSource()	    RestoreInputSource()

/* RememberCommandBoundary is called by the keyboard command reader
 * (ProcessKeys) just before it reads the first keystroke of a command.  This
 * marks the current position in the keystroke memory so that the next
 * keystroke placed in the memory (by Remember) will be considered to be the
 * first one in a command sequence.
 */
#define RememberCommandBoundary() if (NLINT) { \
    register KeyMem *km = &curCmdDispatcher->cd_keyMem; \
 \
    if (km->km_remembering) \
	km->km_memUsed = km->km_memNext; \
    km->km_lastCmdBoundary = km->km_lastKeysNext; \
}


/***************************************************************************\
*									    *
* 			     Prefix Argument state			    *
*									    *
\***************************************************************************/

/* ARGSTATES enumerates the possible states that the prefix-argument scanning
 * could be in
 */
#define ARGSTATES	int
#define NoArg		1
#define HaveArg		2
#define PreparedArg	3


typedef struct PfxArgState {

    bufpos          pf_prefixArg;	/* Prefix argument to this command
					 */
    ARGSTATES	    pf_argState;	/* state of prefix arg scanning */

} PfxArgState;

#define CURPFA	CURCD cd_pfxArgState.

#define	PrefixArg		CURPFA	pf_prefixArg
#define ArgState		CURPFA	pf_argState


/* SavePfxArg	    saves the prefix-argument-scanning state so that it may be
 *		    restored by RestorePfxArg.  This must be matched by a
 *		    RestorePfxArg.
 * RestorePfxArg    Restores the prefix-argument state to that saved by the
 *		    last SavePfxArg.
 * PushPfxArg	    Saves the current prefix-argument state and sets the state
 *		    to the given values.  The saved state may be restored by a
 *		    matching PopPfxArg.
 * PopPfxArg	    Restores the prefix-argument state to that saved by the
 *		    last PushPfxArg.
 *
 * The most commonly used settings of arg and state are:
 * 
 *	to give an explicit prefix arg: PushPfxArg (h, arg,	HaveArg);
 *	to give no prefix arg:		PushArgstate (h, 1,	NoArg);
 */
#define SavePfxArg()		{   bufpos	larg	= PrefixArg; \
				    ARGSTATES	lstate	= ArgState;

#define RestorePfxArg()		PrefixArg = larg; ArgState = lstate; }
#define SetPfxArg(arg,state)	PrefixArg = arg; ArgState = state;

#define PushPfxArg(arg,state)	SavePfxArg(); SetPfxArg(arg,state)
#define PopPfxArg()		RestorePfxArg()


/***************************************************************************\
*                                                                           *
* 			     Input context                                  *
*                                                                           *
\***************************************************************************/

/* An input context defines an environment in which user input events may be
 * processed.
 * 
 * SaveInputContext records the current input context in the given
 * InputContext structure so that it may be later restored by
 * RestoreInputContext.
 *
 * RestoreInputContext switches to the input context described by the given
 * InputContext structure.
 * 
 * InitInputContext breathes life into the given InputContext.  It is
 * intended to be called on an already-allocated InputContext.
 *
 * RetireInputContext de-allocates all the resources used by the given
 * InputContext, but does not de-allocate the InputContext itself.
 *
 * IsActiveContext returns nonzero if the given InputContext holds a valid
 * context.  Inactive contexts are ignored by RestoreInputContext.
 *
 * MakeInactiveContext makes the given InputContext become inactive, so it
 * will be ignored when it is given to RestoreInputContext.
 */


typedef struct InputContext {

    int		    ic_frame;		/* Frame in which the next command is
					 * to be read.
					 */
    int		    ic_window;		/* Window in which the next command is
					 * to be read.
					 */
    struct marker  *ic_dot;		/* Position in the window's buffer
					 * where dot should lie when the next
					 * command is read.
					 */
} InputContext;

#define IsActiveContext(icp)		((icp)->ic_frame >= 0)
#define MakeInactiveContext(icp)	((icp)->ic_frame = -1)


#define SaveInputContext(icp)	    if (NLINT) {\
	(icp)->ic_frame = curFrameIndex; \
	(icp)->ic_window = WinIndex (curWin); \
	SetMark ((icp)->ic_dot, bf_cur, dot); \
    } else

/* The first SetDot is to ensure that bf_cur is the buffer we want to wind
 * up in; SwitchWindow will fight to make sure we do.
 */
#define RestoreInputContext(icp)    if (IsActiveContext (icp)) {\
	SwitchFrame ((icp)->ic_frame); \
	SetDot (ToMark ((icp)->ic_dot)); \
	SwitchWindow ((icp)->ic_window); \
	SetDot (ToMark ((icp)->ic_dot)); \
    } else

#define InitInputContext(icp)	    if (NLINT) {\
	(icp)->ic_dot = NewMark (); \
	MakeInactiveContext (icp); \
    } else

#define RetireInputContext(icp)   if (NLINT) {\
	DestMark ((icp)->ic_dot); \
    } else


/***************************************************************************\
* 									    *
* 			 Command dispatcher state			    *
* 									    *
\***************************************************************************/

/* The following identify the states in which the command dispatcher may be.
 */
#define CmdDispatchState    int

#   define DS_Command	0
					/* The next character is part of a
					 * command sequence.  Its binding will
					 * be looked up in the keymaps and
					 * executed.
					 */
#   define DS_Literal	1		
					/* The next character typed will be
					 * inserted literally into the buffer.
					 */
#   define DS_GetKey	2
					/* The next character is part of a
					 * sequence being read by getkey.
					 */
#   define DS_GetChar	3
					/* The next character will be returned
					 * by get-tty-character.
					 */


typedef struct CmdDispatcher {

    PfxArgState	    cd_pfxArgState;	/* state of prefix-argument scan */

    KeyMem	    cd_keyMem;		/* key memory for this dispatcher */

    /****************  Keymaps currently in use *********************/

    KEYMAP	   *cd_curGlobalMap;	/* The keymap presently installed as
					 * the global keymap
					 */

    KEYMAP	   *cd_nextGlobalMap;	/* The "global" keymap to be used for
					 * the next key lookup; NULL => use
					 * Globalmap
					 */
    KEYMAP	   *cd_nextLocalMap;	/* The "local" keymap to be used for
					 * the next key lookup; NULL => use
					 * the map associated with the current
					 * buffer.
					 */
    /*********************  keyboard command state  ********************/

    InputContext    cd_inputContext;	/* The input context in which the next
					 * command is to be read.
					 */
    CmdDispatchState cd_dispatchState;	/* CMDdispatchState identifies the
					 * current state of the command
					 * dispatcher (ProcessKeys).
					 */
#if KANJI
    boolean	    cd_kanjiState;	/* TRUE if the first byte of a
					 * two-byte character has been read,
					 * FALSE if the next character read
					 * will be the first in a Kanji
					 * sequence.
					 */
#endif

    int             cd_recurseDepth;	/* Depth of recursion in recursive
					 * edits
					 */

    int             cd_minibufDepth;   /* Depth of recursion in minibuf edits
				        */


    boolean	    cd_updateDisplay;	/* TRUE if the current frame needs to
					 * be updated before the next input
					 * event is read and dispatched.
					 */
    boolean	    cd_grabInputFocus;	/* TRUE if the most recently processed
					 * user-input event (command) wants to
					 * force the input focus to its own
					 * context (frame) just before the
					 * next command event is read and
					 * dispatched.
					 */
    int		    cd_result;		/* Result recorded by event dispatcher
					 */
#define ED_NOEVENT	0
#define ED_EXIT		1
#define ED_COMMAND	2
#define ED_RETRY	3

    /************************  key-reader state  *************************/

    int		    cd_keystrokes;	/* number of keystrokes since last
					 * checkpoint
					 */
    SysIntVar       cd_checkpointFrequency; /* number of keystrokes between
					     * checkpoints
					     */

    KbdDevice	    cd_kbdDevice;	/* the input character mapper */
    char            cd_lastKeyStruck;	/* The last key struck as a command
					 */

    /********************  for chaining commands  ************************/

    int             cd_prevCmd;		/* This is the value of
					 * last-key-struck for the previous
					 * command.  It can be set by
					 * assigning to the variable
					 * previous-command, but this change
					 * will not actually occur until the
					 * next command is executed.  Useful
					 * for kill commands that are supposed
					 * to chain together
					 */
    SysIntVar       cd_thisCmd;		/* The value returned for
					 * (previous-command) in this command,
					 * it is the value of the
					 * previous-command variable set by
					 * the previous command
					 *
					 * DeleteToKillbuffer	-17397
					 * KillToEndOfLine	-17398
					 * LineMove		-17399
					 */

    struct buffer *cd_prevBuffer;	/* The buffer that was current the
					 * last time a command was read.
					 */
} CmdDispatcher;

extern	CmdDispatcher *curCmdDispatcher;
extern	CmdDispatcher *NewCmdDispatcher ();


#define CURCD	curCmdDispatcher->

#define CMDcurGlobalMap		CURCD	cd_curGlobalMap
#define CMDnextGlobalMap	CURCD	cd_nextGlobalMap
#define CMDnextLocalMap		CURCD	cd_nextLocalMap

#define CMDinputContext		CURCD	cd_inputContext
#define CMDdispatchState	CURCD	cd_dispatchState
#define CMDkanjiState		CURCD	cd_kanjiState
#define CMDrecurseDepth		CURCD	cd_recurseDepth
#define CMDminibufDepth		CURCD	cd_minibufDepth
#define CMDupdateDisplay	CURCD	cd_updateDisplay
#define CMDgrabInputFocus	CURCD	cd_grabInputFocus
#define CMDresult		CURCD	cd_result
#define CMDlastKeyStruck	CURCD	cd_lastKeyStruck
#define CMDpreviousCommand	CURCD	cd_prevCmd
#define CMDthisCommand		CURCD	cd_thisCmd

#define CMDkeystrokes		CURCD	cd_keystrokes
#define CMDcheckpointFrequency	CURCD	cd_checkpointFrequency
#define CMDkbdDevice		CURCD	cd_kbdDevice
#define CMDprevBuffer		CURCD	cd_prevBuffer

#define SetNextKeymap(m)	CMDnextLocalMap = (m)

/* SuspendCheckpointing prevents a checkpoint from being signaled until the
 * matching ResumeCheckpointing.
 */
#define SuspendCheckpointing() { int saveCKPF = (int) CMDcheckpointFrequency;\
				    CMDcheckpointFrequency = 0

#define ResumeCheckpointing()	 CMDcheckpointFrequency = saveCKPF; }


extern char    *KeyToStr ();	/* Given a sequence of keystrokes, return it as
				 * something printable (eg.  as "ESC-F")
				 */

/***************************************************************************\
*									    *
*				Keystroke echo				    *
*									    *
\***************************************************************************/

extern char     KeyBuf[10];	/* Buffer for keys from GetChar */
extern int      NextK;		/* Next index into KeyBuf */
extern SysIntVar EchoKeys;	/* >= 0 iff we are to echo keystrokes */
extern SysIntVar EchoArg;	/* >= 0 iff we are to echo arg */

extern int      Echo1, Echo2;	/* Stuff for final echo.  Echo1 is set in
				 * EchoThem when a non-final echo occurs.  It
				 * is copied to Echo2 after a key is read, and
				 * then zeroed.  If Echo2 is < 0 (this is set
				 * by the EchoString routine), a final echo
				 * may be done on the way out of GetKey.
				 */

/* EchoInit is called just before reading the first key in a command key
 *   sequence.
 */
#define EchoInit() \
    if (!TTinputPending && (EchoKeys == 0 || EchoArg == 0)) \
	EchoThem (-1);	    /* don't update display */ \
    else

/* SetKeyEcho is called after reading any character in a command key sequence.
 * EchoRead will already have been called.
 */
#define SetKeyEcho(c)	if (NLINT) { \
	if (NextK >= sizeof KeyBuf) \
	    NextK = 0; \
	KeyBuf[NextK++] = (c); \
    } else

/* ResetKeyEcho is called after an unbound key sequence has been typed.
 */
#define ResetKeyEcho()	    NextK = 0 

/* EchoFinal is called when a key is determined to have been the last in a
 * sequence.  (EchoRead and SetKeyEcho will have already been called.)
 */
#define EchoFinal() if (NLINT) { \
	/* If we echoed immediate preceding key, echo this one */ \
	if (!TTinputPending && Echo2)  \
	    EchoThem (0); \
	NextK = 0; \
    } else

/* EchoTimeOut is called the first time a keyboard read times out; that is,
 * when the user hasn't typed anything for KeyTimeoutInterval deciseconds.
 */
#define EchoTimeOut()	    EchoThem (1)

/* EchoRead is called after reading *any* character from the keyboard, even
 * characters that are not part of command key sequences, such as those read
 * by get-tty-character and quote-character.
 */
#define EchoRead(c)	if (NLINT) { \
	/* Fake an echo for the next key read after EchoString was called. */ \
	if (Echo2 < 0) { \
	    if (!TTinputPending && Echo1) { \
		KeyBuf[NextK++] = c; \
		EchoThem (0); \
	    } \
	    Echo1 = 0; \
	    NextK = 0; \
	} \
	Echo2 = Echo1;		/* Save last echoed-flag */ \
	Echo1 = 0;		/* Clear echoed-flag */ \
    } else

#endif	/* KeyboardH */
