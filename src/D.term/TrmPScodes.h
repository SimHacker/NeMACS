/* TrmPScodes.h		PS interface engine event encoding
 *
 *		    Copyright (c) 1987	UniPress Software, Inc.
 * 
 * This file defines how the interface engine encodes user input events in the
 * engine-to-client stream.
 */

#define MAXPSFRAMES	256

#define RSRVD   0
#define ERROR   1
#define NUSED   2
#define ASCII   3	    /* ascii key value */
#define BUCKY   4	    /* key modifier bits */
#define BUTDN   5	    /* mouse button down */
#define BUTUP   6	    /* mouse button up */
#define MDRAG   7	    /* mouse draggage */
#define NODSP	8	    /* nonmotion events pending; stalls update */
#define ENDSP	9	    /* no nonmotion events pending anymore */
#define FRAME	10	    /* frame focus change */
#define FMZAP	11	    /* frame zapped by user, needs to be taken down */
#define FMOPN	12	    /* frame opened (de-iconified) by user */
#define FMCLS	13	    /* frame closed (iconified) by user */
#define FMENT	14	    /* mouse moved into frame client canvas */
#define FMEXT	15	    /* mouse moved out of frame client canvas */
#define FMRSZ	16	    /* frame was changed (not necessarily client) */
#define FMMOV	17	    /* frame moved */
#define FCRSZ	18	    /* frame client resized  */
#define FCPNT	19	    /* frame client damaged, needs repainting */
#define FMMAP	20	    /* frame mapped */
#define FMUNM	21	    /* frame unmapped */
#define FCDAM	22	    /* frame region client damaged, needs repainting */

#define FONTINDEX   30
#define FONTNAME    31
#define FONTSIZE    32
#define FONTWIDTHS  33
#define FRAMELABEL  34
#define ICONLABEL   35
#define ICONIMAGE   36
#define ICONMOVED   37
#define COLORSCHEME 38


#define PC_META     1
#define PC_SHIFT    2
#define PC_CTRL     4

#ifdef __PSCTAB__

#ifndef lint
char *engineNames[] = {
    "RSRVD",	"ERROR",    "NUSED",	"ASCII",    "BUCKY",
    "BUTDN",	"BUTUP",    "MDRAG",	"NODSP",    "ENDSP",
    "FRAME",    "FMZAP",    "FMOPN",    "FMCLS",    "FMENT",
    "FMEXT",    "FMRSZ",    "FMMOV",	"FCRSZ",    "FCPNT",
    "FMMAP",    "FMUNM",    "FCDAM",
    "FONTINDEX", "FONTNAME", "FONTSIZE", "FONTWIDTHS", 
    "FRAMELABEL", "ICONLABEL", "ICONIMAGE", "ICONMOVED",
    "COLORSCHEME",
};
#endif /* lint */


/* If there is a "command" event pending, the display update in the
 * update-read-dispatch loop will be stalled until the event has been
 * serviced.  Events that affect the appearance of the screen should have TRUE
 * here.
 */
char engineIsCommands[] = {
    FALSE,	/* RSRVD */
    FALSE,	/* ERROR */
    FALSE,	/* NUSED */
    TRUE,	/* ASCII */
    TRUE,	/* BUCKY */	    /* was FALSE */
    TRUE,	/* BUTDN */
    FALSE,	/* BUTUP */
    FALSE,	/* MDRAG */
    TRUE,	/* NODSP */
    FALSE,	/* ENDSP */
    FALSE,	/* FRAME */	    /* was TRUE 27-May */
    FALSE,	/* FMZAP */
    FALSE,	/* FMOPN */
    FALSE,	/* FMCLS */
    FALSE,	/* FMENT */	    /* was TRUE 11-Jul-89 */
    FALSE,	/* FMEXT */	    /* was TRUE 11-Jul-89 */
    FALSE,	/* FMRSZ */	    /* was TRUE 11-Jul-89 */
    TRUE,	/* FMMOV */	    /* was FALSE */
    TRUE,	/* FCRSZ */
    TRUE,	/* FCPNT */
    TRUE,	/* FMMAP */
    FALSE,	/* FMUNM */
    FALSE,	/* FCDAM */	    /* was TRUE 11-Jul-89 */
    FALSE,	/* FONTINDEX */
    FALSE,	/* FONTNAME */
    FALSE,	/* FONTSIZE */
    FALSE,	/* FONTWIDTHS */
    FALSE,	/* FRAMELABEL */
    FALSE,	/* ICONLABEL */
    FALSE,	/* ICONIMAGE */
    FALSE,	/* ICONMOVED */	    /* was TRUE */
    FALSE,	/* COLORSCHEME */
};

char engineCodes [256] = {
/* (00 : 7f)
 * ASCII - reg'lar good old ascii chars
 */
    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,
    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,

    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,
    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,

    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,
    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,

    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,
    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,

    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,
    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,

    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,
    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,

    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,
    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,

    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,
    ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII, ASCII,
    
/* (80 : 9f)
 * BUCKY (80 : 9f)  - low five bits are bucky bits
 *      this code is a prefix to ASCII or MOUSE codes.
 */
    BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, 
    BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, 

    BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, 
    BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, BUCKY, 

/* (a0 : af)
 * BUTUP (a0 : a7)  - button up events
 * BUTDN (a8 : af)  - button down events
 *      These will encode up to 8 buttons (which is 7 buttons too many).
 *	Lower three bits gives button index.
 */
    BUTUP, BUTUP, BUTUP, BUTUP, BUTUP, BUTUP, BUTUP, BUTUP, 
    BUTDN, BUTDN, BUTDN, BUTDN, BUTDN, BUTDN, BUTDN, BUTDN, 

/* (b0 : bf)
 * MDRAG (b0)	    - mouse draggage
 * FMZAP (b1)	    - frame zapped by user, needs to be taken down
 * FMOPN (b2)	    - frame opened (de-iconified) by user
 * FMCLS (b3)	    - frame closed (iconified) by user
 * FMENT (b4)	    - mouse moved into frame client canvas
 * FMEXT (b5)	    - mouse moved out of frame client canvas
 * FMRSZ (b6)	    - frame resized (not necessarily client)
 * FMMOV (b7)	    - frame moved
 * FCRSZ (b8)	    - frame client resized
 * FCPNT (b9)	    - frame client damaged, needs repainting
 * FMMAP (ba)	    - frame became mapped (visible)
 * FMUNM (bb)	    - frame became unmapped (invisible)
 * ICONMOVED (bc)   - icon moved
 * COLORSCHEME (bd) - color scheme specifier
 * ENDSP (be)	    - end of NonMotion events (for now)
 * NODSP (bf)	    - NonMotion events PeNDing
 */
    MDRAG, FMZAP, FMOPN, FMCLS, FMENT, FMEXT, FMRSZ, FMMOV,
    FCRSZ, FCPNT, FMMAP, FMUNM, ICONMOVED, COLORSCHEME, ENDSP, NODSP,

/* (c0 : cf)
 * FRAME (c0 : cf)  - frame code
 * Used to be that the lower 4 bits are id of frame that now has input focus.
 * Now the frame ID is just sent as the next byte.
 */
    FRAME, NUSED, NUSED, NUSED, NUSED, NUSED, NUSED, NUSED, 
    NUSED, NUSED, NUSED, NUSED, NUSED, NUSED, NUSED, NUSED, 

/* (d0 : df)	Attribute change codes from display to client
 *	Some of these are followed by attribute values
 *	  - single byte (char)
 *	  - counted string (length byte, n chars)
 * 
 *  FONTINDEX	(d0)	- index of current font
 *  FONTNAME	(d1)	- name of font, string
 *  FONTSIZE	(d2)	- size of font, string
 *  FONTWIDTHS	(d3)	- width vector, 255 characters
 *  FRAMELABEL	(d4)	- frame label, string
 *  ICONLABEL	(d5)	- icon label, string
 *  ICONIMAGE	(d6)	- icon image name, string
 *  FCDAM       (d7)    - frame client region damaged, needs repainting
 *  NUSED (d8 : df)	- unused
 */
    FONTINDEX,	FONTNAME,	FONTSIZE,	FONTWIDTHS,
    FRAMELABEL, ICONLABEL,	ICONIMAGE,	FCDAM,
    NUSED,	NUSED,		NUSED,		NUSED,
    NUSED,	NUSED,		NUSED,		NUSED,

/* (e0 : ff)
 * control codes from client to display (?)
 * ERROR - we should never receive these guys.
 */
    ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, 
    ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, 

    ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, 
    ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, ERROR, 
};

#define EngineEvent	unsigned char

/* These should really use psio_getc, and fillbuffer should use
 * psio_availinputbytes.
 */
#define GetEngineEvent(eevp)	read (TTinStream, (char *) (eevp), 1)

#define GetEngineByte(bytep)	 if (NLINT) { \
	    if (read (TTinStream, (char *) bytep, 1) != 1) \
		PSdetachHappened = TRUE; \
	} else

/* GetEngineCString reads a counted string (length byte followed by that many
 * characters) from the engine.  If given a non-NULL int pointer, sets that
 * int to the length of the string read.  If given a NULL int pointer,
 * zero-terminates the string.
 */
#define GetEngineString(s)	 if (NLINT) { \
	    unsigned char count; \
	    if (read (TTinStream, (char *) &count, 1) != 1) \
		PSdetachHappened = TRUE; \
	    if (read (TTinStream, (char *) (s), count) != count) \
		PSdetachHappened = TRUE; \
	} else
#define GetEngineZString(s)	 if (NLINT) { \
	    unsigned char count; \
	    if (read (TTinStream, (char *) &count, 1) != 1) \
		PSdetachHappened = TRUE; \
	    if (read (TTinStream, (char *) (s), count) != count) \
		PSdetachHappened = TRUE; \
	    else (s)[count] = '\0'; \
	} else

#define EngToEmacsXYLoc(eevp, evp)	if (NLINT) { \
	    unsigned char uc[16]; \
	    if (read (TTinStream, (char *) uc, 4) != 4) \
		PSdetachHappened = TRUE; \
            SetEventXLoc (evp, (uc[1] << 8 | uc[0])); \
            SetEventYLoc (evp, (uc[3] << 8 | uc[2])); } else

#define EngToEmacsWH(eevp, evp)	if (NLINT) { \
	    unsigned char uc[16]; \
	    if (read (TTinStream, (char *) uc, 4) != 4) \
		PSdetachHappened = TRUE; \
            SetEventWidth (evp, (uc[1] << 8 | uc[0])); \
            SetEventHeight (evp, (uc[3] << 8 | uc[2])); } else

#endif

#define EngEvtAsciiBits(c)	 ((c) & 0x7f)
#define EngEvtBuckyBits(c)	(((c) & 0x1f) << 7)
#define EngEvtButton(c)		 ((c) & 0x07)
/* #define EngEvtFrame(c)		 ((c) & 0x0f) /* Not used any more */
#define EngEvtType(c)		engineCodes[(c) & 0xff]
#define EngEvtName(c)		engineNames[EngEvtType(c)]

/* IsEngEvtCommandType returns TRUE for all events that may affect the
 * appearance of the display.  When such events are seen to be pending, the
 * display update in the update-read-dispatch is stalled until the event has
 * been serviced.
 */
#define IsEngEvtCommandType(c)	(engineIsCommands[(c)])
#define IsEngPendCtl(c)		((c) == NODSP || (c) == ENDSP)

