#include "SigName.h"	/* Define signal mnemonics */

/* Sheesh. Sometimes this is, sometimes it ain't */
#ifndef TRUE
#define FALSE 0
#define TRUE !0
#endif

/***********************************************************************\
*				CONFIG Here!                            *
*                                                                       *
*     Here is where you should change things (if at all).               *
* Don't change other parts unless you really know what                  *
* you're up to!                                                         *
\***********************************************************************/
	/* Where for this dude to listen */
#define EMACSPORT  2048
	/* Whether to try and handle table overflows */
#define OVERFLOWPROTECT TRUE
	/* Where to dump debugging info */
#define INFOFILE "/tmp/EmacsInfo"
	/* MAXimum DETached SESsions on this machine */
#define MAXDETSES 20
	/* Whether to fork off automatically */
#define FORK TRUE
/***********************************************************************\
*				CONFIG End!                             *
\***********************************************************************/


/* For error logging: */
#define ADVISORY   2
#define FATALERROR 1
#define ERROR	   0
void	logerr ();
/* Debugging Levels   */
#define DBG0	   0  /* Always print */
#define DBG1	   1
#define DBG2	   2
#define DBG3	   3
#define DBG4	   4
#define DBG5	   5

/* Here's where to add new commands if you are interested */
/* Make an entry in the bottom of the main loop also.     */
/* Commands available:                                    */
#define LOOKUP 1
#define REMOVE 2
#define INSERT 3
#define QUITXX 4
#define DUMPXX 5
#define ZEROXX 6
#define ACKXXX 7

/* Don't screw around here. Important types */
typedef int  U_COMD[1];
typedef char U_NAME[10];
typedef int  U_HOST[20];
typedef char U_TTYN[10];
typedef int  U_EIPD[1];

/*
 * What a table entry looks like:
 * The server will search down through here looking
 * for matches to identify an emacs session.
 *
 * If you change this structure, make sure to change
 * the "tabentsize" structure accordingly (and in the
 * same order).   Also -- make sure to change the
 * routine GetEnt - which should check for matches
 * according to the offset of the type, always
 * returning a match "ok" on a null field.
 */
typedef struct tabent {
    U_COMD u_comd;	/* command for this data    */
    U_COMD u_data;	/* add'tl data for comnd    */
    U_NAME u_name;	/* Uname		    */
    U_HOST u_host;	/* network form of host#    */
    U_TTYN u_ttyn;	/* last ttyXXXX		    */
    U_EIPD u_eipd;	/* emacs pid #		    */
} TABENT;
