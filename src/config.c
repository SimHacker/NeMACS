/* config.c	load time configuration parameters
 *
 *		Copyright(c) 1984	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 */

#include "config.h"
#include "defs.h"
#include "ChanDefs.h"	/* ASYNCPROCESSES */

/* +++ CONFIG +++ */

#if SYS_UNIX
char           *Dfl_EPATH	= "/usr/local/lib/emacs/maclib";
char	       *Dfl_DbDir	= "/usr/local/lib/emacs/databases/";
char	       *Dfl_HlprDir	= "/usr/local/lib/emacs/";

char           *GlobalProfile	= "/usr/local/lib/emacs/maclib/Globalpro.ml";
char	       *UserProfile	= "~/.emacs_pro";

char           *DflBkpTemplate	= "%f.BAK";
char           *DflCkpTemplate	= "%f.CKP";
#endif

char           *Dfl_Modeline =
"%\S%[Buffer: %b%* %M %t %L (%m%<d,Def%>%<n,Narrow%>%<o,OverWrite%>%<r,ReadOnly%>) %f %p%] ";

SysIntVar       UseAsyncProcesses   = ASYNCPROCESSES;

/* --- CONFIG --- */

/* These define the system type.  You don't have to change these, since they
 * get these definitions from config.h.  These are DefIntVar'ed in system.c to
 * make them accessible to MLisp.
 */
SysIntVar       Sys42bsd    = SYS_4_2;
SysIntVar       Sys41bsd    = SYS_4_1;
SysIntVar       Sysv7	    = SYS_V7;
SysIntVar       SysIII	    = SYS_III;
SysIntVar       SysV	    = SYS_V;
SysIntVar       SysVMS	    = SYS_VMS;
SysIntVar       SysUnisoft  = SYS_UNISOFT;
SysIntVar	SysMac	    = SYS_MAC;

/****************  Terminal configuration section  *********************/

/* This is where the terminal drivers to be included in the emacs image are
 * selected.
 */ 
#define SMALLTERM TRUE	    /* TRUE to include only vt100 and termcap */



#define TrmGENERIC	TrmTERM
			    /* handles TERMCAP (4.2) and TERMINFO (SysV) */



extern TrmSun();		/* Sun full-screen and SunWindows driver */
extern TrmFSSun();		/* Sun full-screen-only driver */
extern TrmIRIS();		/* Silicon Graphics Iris workstation */
extern TrmMacintosh();		/* Apple Macintosh */
extern TrmX10();		/* X10 window driver */
extern TrmX11();		/* X11 window driver */
extern TrmPS();			/* PostScript window driver */

extern TrmGENERIC();		/* generic termcap/terminfo driver */

extern TrmVT100();		/* DEC vt100 */
extern TrmHP();			/* generic HP terminal driver */
extern TrmH19();		/* Heath/Zenith H19  */
extern TrmAmb();		/* Ann Arbor Ambassador */
extern TrmAmiga();		/* Amiga running rehmi's termulator */
extern TrmBG();			/* BBN Bitgraph */
extern TrmC100();		/* Concept 100 */
extern TrmCLNZ();		/* Concept LNZ */
extern TrmI400();		/* Infoton 400 */
extern TrmMiniB();		/* MiniBee */
extern TrmTEK4025();		/* Tektronix 4025 */
extern TrmGT40();		/* DEC GT40 */
extern TrmGigi();		/* DEC Gigi (vk100) */

extern TrmFr200();		/* Liberty Freedom 200 */
extern TrmHP2392A();		/* Hewlett-Packard 2392a */
extern TrmAAX364();		/* Ann Arbor Ambassador, Guru */
extern TrmAdm3a();		/* Lear-Siegler ADM3A */
extern TrmCIT500();		/* C. Itoh CIT500 */

/*************************************************************************/

visible struct termtype termtable[] = {

/*  +++ TERMLIST +++  */

	/* window-system terminal drivers that require a special library */
	/* ORDER IS IMPORTANT HERE! */
/*	{ "",		    TrmPS,	"TrmPS"		},	/* */
	{ "",		    TrmX11,	"TrmX11"	},	/* */
/*	{ "",		    TrmX10,	"TrmX10"	},	/* */
/*	{ "sun",	    TrmSun,	"TrmSun"	},	/* */
#if MACH_SGI
/*	{ "iris-ansi-net",  TrmGENERIC,	"TrmGENERIC"	},	/* */
/*	{ "rwsiris",	    TrmGENERIC,	"TrmGENERIC"	},	/* */
/*	{ "iris-ansi",	    TrmIRIS,	"TrmIRIS"	},	/* */
/*	{ "wsiris",	    TrmIRIS,	"TrmIRIS"	},	/* */
#endif
#if SYS_MAC
/*	{ "",		    TrmMacintosh, "TrmMacintosh"},	/* */
#endif

	/* character terminal drivers that require no special library */
	{ "hp",		    TrmHP,	"TrmHP"		},	/* */
	{ "9837",	    TrmHP,	"TrmHP"		},	/* */
	{ "26",		    TrmHP,	"TrmHP"		},	/* */
/*	{ "vt1",	    TrmVT100,	"TrmVT100"	},	/* */
#if !SMALLTERM
/*	{ "sun",	    TrmFSSun,	"TrmFSSun"	},	/* */
/*	{ "hp2392a",	    TrmHP2392A,	"TrmHP2392A"	},	/* */
/*	{ "h19",	    TrmH19,	"TrmH19"	},	/* */
/*	{ "z19",	    TrmH19,	"TrmH19"	},	/* */
/*	{ "aaa",	    TrmAAX364,	"TrmAAX364"	},	/* */
/*	{ "aaa",	    TrmAmb,	"TrmAmb"	},	/* */
/*	{ "amiga",	    TrmAmiga,	"TrmAmiga"	},	/* */
/*	{ "bg",		    TrmBG,	"TrmBG"		},	/* */
/*	{ "c100",	    TrmC100,	"TrmC100"	},	/* */
/*	{ "c100-lnz",	    TrmCLNZ,	"TrmCLNZ"	},	/* */
/*	{ "i400",	    TrmI400,	"TrmI400"	},	/* */
/*	{ "minib",	    TrmMiniB,	"TrmMiniB"	},	/* */
/*	{ "tek",	    TrmTEK4025,	"TrmTEK4025"	},	/* */
/*	{ "f200",	    TrmFr200,	"TrmFr200"	},	/* */
/*	{ "fr200",	    TrmFr200,	"TrmFr200"	},	/* */
/*	{ "gt40",	    TrmGT40,	"TrmGT40"	},	/* */
/*	{ "gigi",	    TrmGigi,	"TrmGigi"	},	/* */
/*	{ "cit500",	    TrmCIT500,	"TrmCIT500"	},	/* */
/*	{ "adm3a",	    TrmAdm3a,	"TrmAdm3a"	},	/* */
#endif
	{ "",		    TrmGENERIC, "TrmGENERIC"	},	/* */
/*  --- TERMLIST ---  */
	{ NULLCHARP, NULLFUNC }
};
