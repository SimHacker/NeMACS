# Makefile	main Emacs makefile
#
#	    Copyright(c) 1985,1986	Unipress Software, Inc.
#
# The first part of this file defines things that you may want to change
# for your system.  The second part contains dependencies that you can
# invoke to build and install the various pieces of Emacs.  The third
# part has dependencies you normally don't need to invoke yourself.
#
# BUGS
#	Users on 4.1bsd have reported that the multi-line shell commands
#	in some of the dependencies (e.g., destdirs) will only work if
#	the semicolon on the first line (the "for" command) is removed.
#	Under 4.2bsd it works as distributed (with the ';').
#	
#	Under Unisoft V7 (at least), you may get "make: too may left
#	parts.  Stop."  If so, remove the dependencies you don't use.
#
# BEWARE
#   the action parts of rules MUST begin with a TAB, not spaces.
#   Otherwise the action will be taken to be null.
#   Under Unisoft SYS_V, backslash at end of line apparently also eats
#   leading whitespace off the next line, so "foo\<newline>    bar" will
#   be read as "foobar".

#### +++ CONFIG +++
## Emacs installation and configuration parameters.  Things you are most
## likely to want to change are first.

# ROOTDIR   common prefix of BINDIR and EBINDIR
# BINDIR    directory where temacs and helper binaries will be installed
# EBINDIR   directory where emacs-specific helper binaries will be installed
#	    BINDIR and EBINDIR must NOT have trailing '/', or mkdir
#	    will fail.  This makefile attempts to create them if necessary,
#	    but may not if the directories above them do not already exist.
# MANDIR    directory where man pages are to be installed
# EMACSNAME name given to Emacs image when it is installed in BINDIR
#======================================================================

ROOTDIR		= /usr/local
#BINDIR		= $(ROOTDIR)/bin
#LIBDIR		= $(ROOTDIR)/lib

BINDIR		= /usr/local/bin
LIBDIR		= /usr/local/lib
EBINDIR		= $(LIBDIR)/emacs
MANDIR		= /usr/man/u_man/man1
#MANDIR		= /usr/man/u_man/man1
EMACSNAME	= emacs

# EXPENDABLE 	names files that are to be removed by make clean whereever
# 		they occur.
#
# DISTDIRS	names directories that are cleaned by make cleanall.
# SRCSUBDIRS	names subdirectories of src that are cleaned by make
# 		cleansubdirs.
# MACDIRS	names subdirectories of maclib that will be installed under
# 		EBINDIR
# PSDIRS	names subdirectories of ps that will be installed under
# 		EBINDIR
#		
LEXPENDABLE = *.[oa] [pt]emacs dmacs lint.log
EXPENDABLE  = *.mo core* a.out *.CKP *~ *.BAK .emacs_[0-9]* OUT LINT \
		l.out* .nfs*
DISTDIRS    = ../databases ../maclib ../ps ../doc ../man
SRCSUBDIRS  = D.term D.helpers $(MACHSPECDIR) $(SYSSPECDIR) D.eipc
MACDIRS	    = . D.emulate D.public D.term D.uns D.prs D.ada D.cmacs D.viplus
PSDIRS	    = . D.uns D.demo

#======================================================================
# DBS	    list of databases to be built (see ../databases/Makefile)
# HELPERS   list of general helpers (see D.helpers/Makefile)
# EHELPERS  list of emacs-specific helpers (")
#
# Comment out MACDIRTREE for flat maclib directory, i.e. all .ml files
# in one directory.  Leave it uncommented to install the files in
# hierarchical directories.  If you use the hierarchy, be sure to set up
# EPATH to include all the directories in the hierarchy (ugh).
#
DBS		= info quickinfo troff termcap printcap postscript
HELPERS		= dbadd dbbuild dbcreate dbprint dblist \
		  eipccat eattach compress docscript
EHELPERS	= collectmail mergemail emacsedit emacsw nonstd \
		  indent loadst uml
SHELL		= /bin/sh
SYSTEM		= unix
#MACDIRTREE	= /$$$$j

#   BINMOVE	command used to move binaries to BINDIR and EBINDIR
#   LIBMOVE	command used to move libraries, unless overridden by following
#   MACMOVE	command used to move maclib files to EBINDIR/maclib
#   PSMOVE	command used to move ps files to EBINDIR/ps
#   DATMOVE	command used to move database files to EBINDIR/databases
#   MANMOVE	command used to move man pages to MANDIR
#   DOCMOVE	command used to move files to EBINDIR/doc
#   POSTTEMACS	command run just after temacs is built; used only on HP9000
#		or DV-1
# 'ln' is preferred for moving files because it saves disk space, but it
#  doesn't work across file systems.  'cp' wastes disk space but always works.
#======================================================================

#BINMOVE = install -c -m 444
BINMOVE	= cp
LIBMOVE = cp
MACMOVE	= $(LIBMOVE)
PSMOVE	= $(MACMOVE)
DATMOVE	= $(LIBMOVE)
MANMOVE	= $(LIBMOVE)
DOCMOVE	= $(LIBMOVE)


# POSTTEMACS gives the command to apply to temacs after it is compiled
#
#POSTHP9K5	= chatr +n temacs	# HP9000
#POSTNTDV1	= stksize temacs 10	# Northern Telecom DV1
#POSTTEMACS = $(POSTHP9K5)$(POSTNTDV1)

first:	temacs	    # this will be done if you invoke make with no args

# If you don't want man pages installed, comment the line setting INSTALLMAN.
# If you don't want machine-specific support files installed, comment the
# line that sets INSTALLMACH.
#
#INSTALLMAN  = installman
#INSTALLMACH = installmach
INSTALLPS   = installps
install:  installem installml $(INSTALLPS) installhl installdb installdoc \
	  $(INSTALLMACH) $(INSTALLMAN)

### Machine and system dependent parameters

# System specific subdirectory, where the system-specific library lives
# You needn't change this, as it is automatically set from SYSTEM.
#
SYSSPECDIR	= D.$(SYSTEM)

## Compiler and linker options.
#
# Below are the macros you must set to the proper flags for your
# system, followed by their settings for various systems.
#
# LDFLAGS	gives the flags used to link Emacs (the "final" cc command)
# CFLAGSOPT	gives the flag that turns on optimization.
#		Comment out to disable optimization on all modules.
# CFLAGSPURE	gives flag that makes initialized data read-only and shared.
# CFLAGSALL	is used for all modules
# MCFLAGSINC	gives flags to search machine-specific directories for include
#		files.  Used only when compiling C module, not for linking.
#----------------------------------------------------------------------
# 4.1bsd, 4.2bsd compiler and linker flags.  These defaults apply to the
# rest of the systems listed except as noted.
#		LDFLAGS	   = -n
#		CFLAGSOPT  = 
#		CFLAGSPURE = -R
#		CFLAGSALL  =
# 
# Pyramid, Bell V7, Apollo SR9, Pixel	(same as 4.2 except no -R cc flag)
#		CFLAGSPURE =
# 4.1bsd (except Pixel)			(same as 4.2 except no -n ld flag)
#		LDFLAGS	=
#----------------------------------------------------------------------
# System III, System V compiler and linker flags.  These defaults apply to
# all the rest of the systems listed except as noted.
#		LDFLAGS	    = -n
# CFLAGSOPT   = 
#		CFLAGSPURE  =
#		CFLAGSALL   =
#
# 3b2 		CFLAGSOPT =		# optimizer on 3b2 is defective
#		CFLAGSALL = -f		# enable floating point code
# HP9000/500	LDFLAGS	  = -s -W l,-M24576
# 		CFLAGSOPT = 
# HP9000/300	CFLAGSOPT =		# HPUX optimizer has bugs
# PCS/Cadmus	CFLAGSALL = -4		# 4-byte integers
#		LDFLAGS	  = -f		# software floating point	
# XenixIII/286	CFLAGSALL = -Mlt200	# large model, 200-byte data thresh.
#		LDFLAGS	  = -F 2000	# stack size (hex)
# XenixV/286	CFLAGSALL = -Meht100	# huge model, using proctl().
#		LDFLAGS	  = -F 3800	# stack size (hex) 
#					# (may have to decrease)
#======================================================================

LDFLAGS		= -n
CFLAGSOPT	= -O
#CFLAGSPURE	= -R
CFLAGSALL	= -Nn10000 -Nd10000

MCFLAGSINC	=

#======================================================================
# The following are built from the above "configurable" macros - you
# normally don't have to change them.
#
# CFLAGSMINUSO	is used for modules that break the optimizer (e.g.
#		search.c on V7).
# CFLAGSIMPURE	is used for modules that have initialized data that must be
#		writable (eg config.c).  Under 4.2, this can't have the -R
#		(shared, readonly initialized data) flag.
# CFLAGS	is used by all other modules
#
# CFLAGSINC	gives the directories to search for .h files (this isn't
#		really built from anything, but you don't have to change it.)
#
CFLAGSINC	= -I. -I$(SYSSPECDIR) $(MCFLAGSINC)
CFLAGSMINUSO	= $(CFLAGSALL) $(CFLAGSINC) $(CFLAGSPURE)
CFLAGSIMPURE	= $(CFLAGSALL) $(CFLAGSINC) $(CFLAGSOPT)
CFLAGS		= $(CFLAGSALL) $(CFLAGSINC) $(CFLAGSOPT) $(CFLAGSPURE)

# The following give the flags for building the helpers, system-specific
# library, and machine-specific library.  We assume that -I. is implied.
#
HCFLAGSINC	= -I.. -I../$(SYSSPECDIR) -I../$(MACHSPECDIR) -I../D.term \
		  $(MCFLAGSINC)
HCFLAGSPURE	= $(CFLAGSPURE)
HCFLAGSOPT	= $(CFLAGSOPT)
HCFLAGSALL	= $(CFLAGSALL)
HCFLAGS		= $(HCFLAGSALL) $(HCFLAGSINC) $(HCFLAGSOPT) $(CFLAGSPURE)
HLDFLAGS	= $(LDFLAGS)

# These set the flags used to compile certain objects that need
# special flags because they break optimizers on some systems.
# Don't worry about this unless the finished Emacs doesn't work.
#   V7		SRCHCFLAGS  change $(CFLAGS) to $(CFLAGSMINUSO)
SRCHCFLAGS	= $(CFLAGS)	# for search.c

# Machine specific library, if any.  If your machine has no machine-specific
# library, comment out all the MACHSPEC lines and the MACHSPECLIBA line,
# and uncomment the line that sets MACHSPECLIBAN to ThereIsNone.
# (a kludge to keep make from complaining  about a null left side if
# MACHSPECLIBA is null, sigh -- MACHSPECLIBAN is used as a left side later.)
# This library is intended to contain implementations of functions that are
# optimized for that particular machine, such as bcopy, strcmp, etc.
# Functions not found in the machine-specific library will be taken from the
# generic library (libpre.a), or failing that, from the system library.
#======================================================================

#MACHSPEC	= vax
#MACHSPEC	= sun
#MACHSPEC	= nbi
#MACHSPEC	= ip32
#MACHSPECDIR	= D.$(MACHSPEC)	    # comment if no system-spec directory
#MACHSPECLIBA	= lib$(MACHSPEC).a  # comment if no system-spec library
#MACHSPECLIBAN	= $(MACHSPECLIBA)   # comment if no system-spec library
MACHSPECLIBAN	= ThereIsNone	    # uncomment if no system-spec library

#======================================================================
# System-supplied libraries used by Emacs
#
# These libraries are divided into independent classes, as shown below,
# according to what they contain and in what configurations they are used.
# Each member of the class is specified as a separate macro, so each may be
# turned off independently of the others.  All the members of the class are
# collected into an aggregate, which is then used later in the Makefile.  An
# entire class may thus be omitted for certain configurations simply by
# commenting out the definition of the aggregate, without having to know which
# of the individual members were enabled.  The ability to include or omit
# individual members is important when configuring for the particular system,
# and the ability to disable classes is important when generating different
# configurations on the same machine.  For instance, a Sun-specific
# configuration script could select the SunView library just by uncommenting
# the WLIBSSUN line.  Later, a "smallifying" script can disable all window
# system drivers simply by commenting the WLIBS line, or enable them again by
# uncomment it, without having to know which particular drivers were enabled.
#
# MLIBS 	General machine and system-specific libraries that are used
# 		only on this machine.  These are typically C runtimes, math
# 		packages, etc., and are used in all configurations of Emacs on
# 		that machine.  That is, they are always used no matter what
# 		window system, terminal drivers, etc.  are otherwise included
# 		or omitted. More than one of these may apply on a given system,
#		but most systems use only one of them.
#
# WLIBS		Window system libraries.  These libraries are supposed to
# 		contain the functions used by the window-system drivers in
# 		D.term or D.<system>.  More than one such driver may be
# 		included at a time, so more than one of these may be enabled.
#
# TLIBS		Uncomment exactly one of the three.  Use (in order of
# 		preference) TLIBSCAP, TLIBSLIB, or TLIBSCURSES.  For SYS_Vr2
# 		and HP9000, use TLIBSCURSES.
#======================================================================

#MLIBSSGI	= -lsun -lbsd -lm -lmalloc -lc_s # Silicon Graphis IRIS
#MLIBSSTRIDE	= -lmalloc	    # Stride 400 series under UniStride 1.1
#MLIBSXNX86	= -lx		    # Xenix 286 (for rdchk, proctl, etc.)
#MLIBSHP9K5	= -lPW		    # HP9000/500
#MLIBSHP9K8	= -lPW		    # HP9000/800
#MLIBSHP9K3	= -lPW		    # HP9000/300
#MLIBSJOBS	= -ljobs	    # 4.1bsd only, for job control
#MLIBSC		= -lc		    # use only if undefined name complaints

MLIBS		= $(MLIBSSGI) $(MLIBSSTRIDE) $(MLIBSHP9K3) $(MLIBSHP9K5) \
		  $(MLIBHP9K8) $(MLIBSXNX86) $(MLIBSC) $(MLIBSJOBS)

#--------------     libraries used by window systems      --------------------

#WLIBSSUN	= -lsuntool -lsunwindow -lpixrect   # SunView/SunWindows
#WLIBSPS		= /usr/NeWS/lib/libcps.a	    # NeWS C->PS lib support
#WLIBSX10	= -lXMenu -lX			    # X10
WLIBSX11	= -lXt -lX11		    	    # X11
#WLIBSSGI	= -lgl_s # Silicon Graphics IRIS
#WLIBSIP32	= -ltools			    # InterPro Environ V
#WLIBSNBI	= -lvt				    # NBI window system

WLIBS		= $(WLIBSSUN) $(WLIBSX10) $(WLIBSX11) $(WLIBSSGI) $(WLIBSIP32)\
		  $(WLIBSNBI) $(WLIBSPS)

#--------------     libraries used by terminal drivers    -------------------

#TLIBSCAP	= -ltermcap
#TLIBSLIB	= -ltermlib
TLIBSCURSES	= -lcurses

TLIBS		= $(TLIBSCAP) $(TLIBSLIB) $(TLIBSCURSES)

# If you have ranlib, uncomment the RANLIB macro.
# (uncomment for BSD 4.1/4.2, some Unisofts, Apollo SR9, and Xenix 286,
# comment for USG System III/V, Pixel).  Comment this line on HP9000;
# though ranlib exists there, it is unnecessary.
#
#RANLIB		= ranlib $@

#************************************************************************
# This marks the end of the part you should normally want to change.	*
# Following are the lists of modules that are placed in libraries.	*
#************************************************************************

# Generic modules.  These modules contain portable generic versions of
# functions that are not available in all system libraries (e.g. sindex and
# bcopy) for machines that do not have them in a machine-specific library.
#
#   SINDEXO	the sindex function.  Needed on all systems.
#   SRINDEXO	the srindex function.  Needed on all systems.
#   SIMILO	the simil function.  Needed on all systems.
#   BCOPYO	used on non-4.2bsd systems, or systems that do not have
#		bcopy in their machine specific library.  Comment this
#		under Unisoft, as bcopy is a macro in config.h that calls
# 		the Unisoft library function memcpy(3) (which is equivalent
# 		except that the source and destination arguments are
# 		transposed between the two.
#   PUTENVO	implements the putenv function for modifying the Emacs
#		session's environment variables.  System V already has this
#		in its system library.
#   OSPEEDO	defines ospeed in case system-supplied termcap, termlib, or
#		curses does not define it for us.  (ospeed is used by Trm.c
#		and TrmTERM.c, the termcap terminal driver.)
#   NDBMO	a set of very fast database primitives.  This is the lowest
#		level of the Emacs database facility, and must be used on all
#		systems.
#
#   FILEBUFO	a simple file i/o buffering mechanism to be used in place of
#		stdio.  This does only what Emacs needs; in particular, it
# 		allows only one open file at a time.  See portfile.h.
#
#   MALLOCO	2malloc is a fast malloc package originally from CalTech,
# 		which has been cleaned up (hopefully improved) and ported to
#		many different machines.  This package will be used if
#		NEWMALLOC is set to TRUE in 2malloc.h. 	If you want to use
#		the one provided by your system library instead, set NEWMALLOC
#		FALSE in 2malloc.h.
#
#   DEBUGLOGO	If debugging is turned on in some module, this maintains the
#		log buffer or file.  See debuglog.h.
#   
SINDEXO		= sindex.o
SRINDEXO	= srindex.o
SIMILO		= simil.o
#BCOPYO		= bcopy.o
#PUTENVO		= putenv.o
OSPEEDO		= ospeed.o
NDBMO		= ndbm.o
FILEBUFO	= filebuf.o
MALLOCO	    	= 2malloc.o memcmd.o
#MALLOCO		= /usr/lib/debug/malloc.o memcmd.o
DEBUGLOGO	= debuglog.o

# --- CONFIG ---

#UNEXECOBJS = impure.o
impure.o:   impure.c


# optional modules that may be included in some configurations.  If defined
# here, they will be compiled and placed in the archive libopt.a.  They will
# be linked into the Emacs image only if actually used by the rest of the
# code.  You don't really have to do anything to these, but if you know you
# will not need some of them you can save some compilation time by commenting
# them out here.  
#
# MOUSEO	used if no ReadFromKeyboard is in machine-specific library
#		At present this is used in ALL systems, but it may not be
#		someday; hence its presence here.  Always leave it
#		uncommented for now.
# FONTO		pay no attention to the man behind the curtain (for now).
#
MOUSEO		= mouse.o
FONTO		= font.o
MORSEO		= morsecmd.o morse.o

OPTOBJ = $(FONTO) $(MOUSEO) $(MORSEO)

# Divide the generic modules defined above between the two libraries:
#   PRESYSOBJ	will be searched before the system libraries
#		Put in this list modules that are to replace system
#		library modules.		
#   POSTSYSOBJ	will be searched after the system libraries
#		Put in this list modules that are to be used if the
#		system library does not have its own version.
#		Obviously, these modules cannot use anything in the
#		system libraries that has not already been brought in
#		by modules already loaded.

PRESYSOBJ   =	$(MALLOCO) $(DEBUGLOGO) $(FILEBUFO)	# $(NDBMO)
POSTSYSOBJ  =	$(SINDEXO) $(SRINDEXO) $(SIMILO) \
		$(BCOPYO) $(OSPEEDO) $(PUTENVO)

## Libraries used to build Emacs.  Library sources reside in subdirectories
## under emacs/src, eg src/D.term.  Makefile in each such directory, when
## invoked with no arguments, builds the library and moves it (usually,
## using ln) into emacs/src.  The types of libraries used here are
##
##  machine specific library	source resides in D.lib<machine>
##				archive in emacs/src/lib<machine>.a
##				To build, 'cd D.lib<machine>; make'
##  generic Emacs libraries	libpre.a and libpost.a, source scattered
##				in src
##  terminal driver library	libtrm.a, source in D.term
##  OS-dependent libraries  	functions that are different from one
## 				system to another, including emulations of
## 				UNIX calls in non-UNIX versions.  
##  system runtime library	e.g., /lib/libc.a
##				searched implicitly by cc command
## 
TRMLIBA		= libtrm.a
PRESYSLIBA	= libpre.a
POSTSYSLIBA	= libpost.a
OPTLIBA		= libopt.a
EIPCLIBA	= libeipc.a
SYSLIBA		= libsys.a

# List of libraries that will be searched to build Emacs.
# NOTE: The order in which these appear is usually important!
#
# NONSYSLIBS	libraries provided as part of Emacs
# SYSLIBS	libraries provided by the system.  -ljobs should be part of
#		this (when used; 4.1bsd only) but must be the very last one
# PRESYSLIBS	searched before system libraries
# POSTSYSLIBS	searched after system libraries
#
PRESYSLIBS	= $(SYSLIBA) $(TRMLIBA) $(MACHSPECLIBA) $(OPTLIBA) \
		  $(PRESYSLIBA) $(EIPCLIBA)
SYSLIBS		= $(WLIBS) $(TLIBS) $(MLIBS)

POSTSYSLIBS	= $(POSTSYSLIBA)
NONSYSLIBS	= $(PRESYSLIBS) $(POSTSYSLIBS)

LIBS		= $(PRESYSLIBS) $(SYSLIBS) $(POSTSYSLIBS)

#
#************************************************************************
# Following are dependencies you can invoke to build and install Emacs. *
#************************************************************************


MLOBJ=	mlargs.o mlarith.o mlcompile.o mldebug.o mlfuncs.o \
	mlgen.o mlprims.o mlvars.o mlexec.o

OBJ=	DspTextFrame.o DspVScreen.o DspTrm.o DspFrame.o \
	Chan.o ChanCmd.o \
	abbrev.o apropos.o automode.o bindings.o bufcmd.o buffer.o \
	casefiddle.o columns.o common.o compat.o dbcmd.o \
	editcmd.o emacs.o errlog.o event.o \
	exobexec.o exobname.o filecmds.o filecomp.o fileio.o hook.o \
	Kbd.o keyboard.o keyecho.o keymem.o KeyName.o kbdmac.o keybind.o \
	keymap.o marker.o \
	minibuf.o modeline.o pfxarg.o search.o \
	searchcmd.o syntax.o typein.o undo.o waitcmd.o window.o wincmd.o \
	winsave.o winspecial.o winview.o wordlist.o \
	$(MLOBJ) $(NDBMO)

#IF NOT_XNX286
C_SRC = 2malloc.c abbrev.c automode.c bindings.c exobexec.c buffer.c \
	bufcmd.c casefiddle.c columns.c common.c compat.c config.c \
	dbcmd.c DspVScreen.c DspTrm.c DspFrame.c DspTextFrame.c \
	emacs.c errlog.c \
	event.c Kbd.c filecmds.c filecomp.c fileio.c font.c hook.c kbdmac.c \
	keybind.c keyboard.c KeyName.c keyecho.c keymap.c keymem.c exobname.c \
	marker.c messages.c apropos.c minibuf.c mlargs.c mlarith.c \
	mlcompile.c mldebug.c mlexec.c mlfuncs.c mlgen.c mlprims.c mlvars.c \
	modeline.c mouse.c ndbm.c Chan.c ChanCmd.c search.c searchcmd.c \
	editcmd.c simil.c sindex.c srindex.c syntax.c typein.c undo.c \
	version.c ospeed.c memcmd.c pfxarg.c waitcmd.c \
	window.c wincmd.c winview.c winsave.c wordlist.c

#	cmdline.c bcopy.c putenv.c vmalloc.c

# UNXC_SRC and TRMC_SRC are necessary for the lint dependency, below.
#
UNXC_SRC =  D.unix/file.c D.unix/filename.c D.unix/getwd.c D.unix/sigbsd.c \
	    D.unix/pipechan.c D.unix/mpxchan.c D.unix/ptychan.c \
	    D.unix/SysProc.c \
	    D.unix/sigchild.c D.unix/signal.c D.unix/sleep.c \
	    D.unix/syncproc.c D.unix/system.c D.unix/ttylock.c \
	    D.unix/SysTty.c D.unix/filebig.c D.unix/SysKbd.c \
	    D.unix/selectbsd.c D.eipc/eipc.c \
	    D.eipc/bsdEmacs.c D.eipc/bsdTcpAddr.c D.eipc/bsdTcpListen.c

TRMC_SRC =  D.term/Trm.c D.term/TrmPS.c \
	    D.term/TrmTERM.c D.term/TrmSun.c D.term/cm.c D.term/TrmX11.c

#ENDIF

EMACSOBJS	= $(OBJ)
#EMACSOBJS	= libemacs.a

#
# the "standard" full Emacs
#
FINALCC	    = $(CC)
LOOSEOBJS   = version.o messages.o main.o config.o

temacs: $(LOOSEOBJS)  $(NONSYSLIBS) $(UNEXECOBJS) $(EMACSOBJS)
	rm -f temacs
	$(FINALCC) $(LDFLAGS) $(CFLAGSALL) -o $@ \
	    $(LOOSEOBJS) $(EMACSOBJS) $(UNEXECOBJS) $(LIBS)
	$(POSTTEMACS)
	@echo "Done"

libemacs.a:	$(OBJ)
	ar clq $@ $(OBJ)
	$(RANLIB)

#IF NOT_XNX286
#
# Installation and cleanup
#
# installem	install the emacs binaries.
# installhl	install the emacs helper binaries.  Must be done before
#		the databases or installdb dependency.
# installml	install the mlisp libraries
# installdb	install the database files
# installman	install the man pages for Emacs and its utilities
# installdoc	install documentation files of interest to maintainers
# installmach	install machine-specific support files (fonts, etc.)
# install	does all the above installations in the correct order
# unupdate	remove update timestamps so all files will be installed
#		Do unupdate before install if you want to install all
#		the files instead of only those that changed.
# compile	compiles emacs and helper binaries but leaves them in
#		the distribution directories
# temacs	compiles the emacs binary
# helpers	compiles the emacs helper binaries
# databases	creates the database files.  installhl must be done before
#		this dependency.
# clean		removes all object and binary files from the src directory
# cleansubdirs	removes all object and binary files from the subdirectories
# cleandist	removes all object and binary files from the distribution
#		directories other than src
# cleanall	removes all object and binary files from all the distribution
#		directories, leaving them as they were before
#


# SUBMACS 	are the macro definitions that are to be passed to subdirs
# HELPERMACS 	are the macros passed to the helpers Makefile
# DATMACS	are the macro definitions passed to the databases Makefile
#
# SUBLIBMOVE	command used to move libraries from subdirs to src.
#		You shouldn't change this.
#
SUBLIBMOVE	= rm -f ../$@ ; ln $@ ../$@

SUBMACS = "SYSLIBA=$(SYSLIBA)" "TRMLIBA=$(TRMLIBA)" "MLIBS=$(MLIBS)" \
	  "MACHSPECLIBA=$(MACHSPECLIBA)" "EIPCLIBA=$(EIPCLIBA)" \
	  "RANLIB=$(RANLIB)" "SUBLIBMOVE=$(SUBLIBMOVE)" \
	  "LDFLAGS=$(HLDFLAGS)" "CFLAGS=$(HCFLAGS)" \
	  "CFLAGSALL=$(HCFLAGSALL)" "CFLAGSOPT=$(HCFLAGSOPT)" \
	  "CFLAGSPURE=$(HCFLAGSPURE)" "CFLAGSINC=$(HCFLAGSINC)"

BINMACS	    = "LIBDIR=$(LIBDIR)" "BINDIR=$(BINDIR)" "EBINDIR=$(EBINDIR)" \
		"BINMOVE=$(BINMOVE)" "LIBMOVE=$(LIBMOVE)"

HELPERMACS  = $(SUBMACS) $(BINMACS)  "ADDONS=$(ADDONS)" \
		"HELPERS=$(HELPERS)" "EHELPERS=$(EHELPERS)"

DATMACS	    = $(BINMACS) "ADDONS=$(ADDONS)" \
		"DATMOVE=$(DATMOVE)" "DBS=$(DBS)"

compile:  temacs helpers

# installalias	    installs an alias for the emacs binary.
# Emacs typically does different thing depending on the name used to invoke
# it.  This is used for addon products.  This assumes that Emacs has already
# been installed.
#
ALIAS	= cmacs
installalias:
	@-if [ ! -f $(BINDIR)/emacs ]					    ;\
	    then echo "Doing 'make installem'"				    ;\
		make $(MFLAGS) $(BINMACS) installem			    ;\
	fi
	@-if [ -f $(BINDIR)/emacs ]					    ;\
	    then echo "Installing alias $(ALIAS) for $(EMACSNAME)"	    ;\
		 (cd $(BINDIR); rm -f $(ALIAS); ln $(EMACSNAME) $(ALIAS))   ;\
	else echo "Couldn't install $(EMACSNAME) to be aliased"		    ;\
	fi

installem:  temacs bindir
	(cd $(BINDIR) && rm -f $(EMACSNAME))
	$(BINMOVE) temacs $(BINDIR)/$(EMACSNAME)

installhl:  bindir ebindir
	cd D.helpers; make $(MFLAGS) install $(HELPERMACS)

installml:  ebindir
	@-if [ -d ../maclib ]					    ;\
	    then cd ../maclib					    ;\
	    make $(MFLAGS) install $(BINMACS) "MACDIRS=$(MACDIRS)"  \
			'MACDIRTREE=$(MACDIRTREE)' "MACMOVE=$(MACMOVE)" ;\
	 else true; fi
installps:  ebindir
	@-if [ -d ../ps ]					    ;\
	    then cd ../ps					    ;\
	    make $(MFLAGS) install $(BINMACS) "PSDIRS=$(PSDIRS)"  \
			'MACDIRTREE=$(MACDIRTREE)' "PSMOVE=$(PSMOVE)" ;\
	 else true; fi
installdb:  ebindir
	@-if [ -d ../databases ]				    ;\
	    then cd ../databases				    ;\
	    make $(MFLAGS) install $(DATMACS)			    ;\
	 else true; fi
installman: mandir
	@-if [ -d ../man -a -d $(MANDIR) ]			    ;\
	    then cd ../man					    ;\
	    make $(MFLAGS) install "MANDIR=$(MANDIR)" "MANMOVE=$(MANMOVE)" ;\
	 else true; fi
installdoc:
	@-if [ -d ../doc ]					    ;\
	    then cd ../doc					    ;\
	    make $(MFLAGS) install "EBINDIR=$(EBINDIR)" "DOCMOVE=$(DOCMOVE)" ;\
	 else true; fi

installmach:
	@-if [ x$(MACHSPECDIR) != x ]; \
	    then if [ -d $(MACHSPECDIR) ] ; \
		    then cd $(MACHSPECDIR); make install; \
		    else true; fi; \
	    else true; fi


# remove update timestamps so all files will be installed
unupdate:
	cd D.helpers; make unupdate
	@-if [ -d ../maclib ] ; then cd ../maclib; make unupdate; else true; fi
	@-if [ -d ../ps ] ; then cd ../ps; make unupdate; else true; fi
	@-if [ -d ../man ] ; then cd ../man; make unupdate; else true; fi
	@-if [ -d ../doc ] ; then cd ../doc; make unupdate; else true; fi

# Note that the following assumes that the installed directory hierarchy
# looks like rootdir/libdir/ebindir and rootdir/bindir.  The man directory
# can be anywhere, so we don't assume that it is in this tree.
#
rootdir:
	@-if [ ! -d $(ROOTDIR) ] ;\
	    then echo "Creating  $(ROOTDIR)"; mkdir $(ROOTDIR) ; else true; fi
libdir: rootdir
	@-if [ ! -d $(LIBDIR) ] ;\
	    then echo "Creating  $(LIBDIR)"; mkdir $(LIBDIR) ; else true; fi
ebindir: libdir
	@-if [ ! -d $(EBINDIR) ] ;\
	    then echo "Creating  $(EBINDIR)"; mkdir $(EBINDIR) ; else true; fi
bindir: rootdir
	@-if [ ! -d $(BINDIR) ] ;\
	    then echo "Creating  $(BINDIR)"; mkdir $(BINDIR) ; else true; fi
mandir:
	@-if [ ! -d $(MANDIR) ] ;\
	    then echo "Creating $(MANDIR)"; mkdir $(MANDIR) ; else true; fi

helpers:
	cd D.helpers; make $(MFLAGS) $(HELPERMACS)
#
# installhl must be done before the databases dependency
#
databases:
	cd ../databases; make $(MFLAGS) $(DATMACS)
cleanmain:
	rm -f $(EXPENDABLE) $(LEXPENDABLE)
cleansubdirs:
	@for i in $(SRCSUBDIRS) ; do \
	    (cd $$i; make $(MFLAGS) "EXPENDABLE=$(EXPENDABLE)" cleanall) \
	    ; done
cleandist:
	@for i in $(DISTDIRS) ; do \
	    if [ -d $$i ] ;\
	    	then (cd $$i; \
			make $(MFLAGS) "EXPENDABLE=$(EXPENDABLE)" cleanall);\
	    fi ;\
	 done

cleanall:  cleanmain cleansubdirs cleandist
clean:	cleanmain cleansubdirs

#
# special dependencies
#
LINTFLAGS	= -b $(CFLAGSINC) -ID.term
LINTFILES	= $(C_SRC) $(TRMC_SRC) $(UNXC_SRC)
LINT		= lint
LINT1		= /usr/lib/lint1
LINTELIB 	= llib-lemacs
LINTX11LIB	= -lX11 -lXaw -lXmu -lXt #-loldX
LINTELIBBIN 	= $(LINTELIB).ln $(LINTX11LIB)

# Use the first definition of LINTLIBGEN for 4.2, second for System V
LINTLIBGEN	= $(LINT) -Cemacs $(LINTELIB)
#LINTLIBGEN	= $(LINT) -o emacs $(LINTELIB)
#LINTLIBGEN	= cc -E -C -Dlint $(LINTELIB)|\
#			$(LINT1) -vx -H/tmp/lint$$$$ >$(LINTELIBBIN)

lint :	$(LINTELIBBIN)
	$(LINT) $(LINTFLAGS) $(LINTFILES) $(LINTELIBBIN) | tee lint.log

$(LINTELIBBIN) : $(LINTELIB)
	$(LINTLIBGEN)

lintx:
	lint -b -I. -ID.unix -ID.term D.term/TrmX11.c \
	-lX11 -lXaw -lXmu -lXt \
	 | grep -v 'pointer alignment' \
	 | tee lint.log

print:
	@print Makefile *.[hcs] D.term/Makefile D.term/*.c
#ENDIF

#
#************************************************************************
# The following dependencies you will normally not invoke yourself.	*
#************************************************************************

# Library archive files

# For the libraries built in subdirectories, pass the subdirectory CFLAGS
# components (HCFLAGSALL, HCFLAGSOPT, HCFLAGSPURE, and HCFLAGSINC) down
# so that the subdirectory's Makefile can get at them as CFLAGSALL, CFLAGSOPT,
# CFLAGSPURE, and CFLAGSINC.  CFLAGSINC gives the proper -I directives so .h
# files can be found in the main directory (src) and the system-specific
# and machine-specific directories.  
#
# 

$(SYSLIBA): always
	cd $(SYSSPECDIR); 	make $(MFLAGS) $(SUBMACS)
$(MACHSPECLIBAN): always	    # so MACHSPECLIBA can be null
	cd $(MACHSPECDIR); 	make $(MFLAGS) $(SUBMACS)
$(TRMLIBA): always
	cd D.term; 		make $(MFLAGS) $(SUBMACS)
$(EIPCLIBA): always
	cd D.eipc; 		make $(MFLAGS) $(SUBMACS)

$(PRESYSLIBA): $(PRESYSOBJ)
	ar r $@ $(PRESYSOBJ)
	$(RANLIB)
$(POSTSYSLIBA): $(POSTSYSOBJ)
	ar r $@ $(POSTSYSOBJ)
	$(RANLIB)
$(OPTLIBA): $(OPTOBJ)
	ar r $@ $(OPTOBJ)
	$(RANLIB)

### object modules




# Include file groups.  These are .h files that are often included as groups.
#
SYSFILEH	= portfile.h
SYSSIGH		= sigport.h
SYSDIRH		= $(SYSSPECDIR)/SysDir.h
SYSTYPESH	= $(SYSSPECDIR)/SysTypes.h
SYSERRORH	= $(SYSSPECDIR)/SysError.h
SYSKBDH		= $(SYSSPECDIR)/SysKbd.h
SYSTTYH		= $(SYSSPECDIR)/SysTty.h

CONFIG          = config.h defs.h messages.h
MLISPH		= mlargs.h mlvars.h
EXOBH		= exob.h exobexec.h $(MLISPH)

EVENTH		= event.h $(SYSSPECDIR)/SysEvent.h
CHANH		= Chan.h ChanDefs.h $(EXOBH) $(EVENTH)

TRMH		= Trm.h DspVScreen.h DspTextFrame.h keyboard.h \
		  $(SYSTTYH) $(SYSTYPESH) $(CHANH)

KEYBOARDH	= keyboard.h
KEYMAPH		= keyboard.h

BUFFERH		= buffer.h $(SYSTYPESH) $(SYSFILEH)
WINDOWH		= window.h $(BUFFERH)

VSCREENH	= $(TRMH)
FONTH		= $(TRMH)
FRAMEH		= DspTextFrame.h DspVScreen.h window.h buffer.h

#KANJIH		= kanji.h

## Generic modules.  Used if no corresponding modules in machine-specific
## or system libraries.
##
2malloc.o:	2malloc.c $(CONFIG) 2malloc.h
	$(CC) -c $(CFLAGSIMPURE) 2malloc.c
memcmd.o:	memcmd.c $(CONFIG) 2malloc.h $(BUFFERH) $(EXOBH)
bcopy.o:	bcopy.c
putenv.o:	putenv.c config.h stringdefs.h
sindex.o:	sindex.c config.h defs.h
	$(CC) $(CFLAGS) -c sindex.c
srindex.o:	srindex.c config.h defs.h
	$(CC) $(CFLAGS) -c srindex.c
simil.o:	simil.c
ospeed.o:	ospeed.c
debuglog.o:	debuglog.c $(CONFIG) $(BUFFERH)

ndbm.o:		ndbm.c	$(CONFIG) emalloc.h $(SYSFILEH) ndbm.h



# Main emacs sources
#

font.o:		font.c $(CONFIG) emalloc.h stringdefs.h \
		$(EXOBH) $(TRMH) $(FONTH)
mouse.o:	mouse.c $(CONFIG) mouse.h $(EXOBH) $(BUFFERH) \
		$(FRAMEH) $(WINDOWH) $(EVENTH) $(TRMH)

morse.o:	morse.c $(CONFIG) $(TRMH)
morsecmd.o:	$(CONFIG) $(EXOBH)

bindings.o:	bindings.c $(CONFIG) $(EXOBH) $(KEYMAPH) meta.h
config.o:	config.c $(CONFIG) $(CHANH)
	$(CC) -c $(CFLAGSIMPURE) config.c
# note config.o cannot have its data placed in a read-only segment,
# because its variables can be set at runtime.  In particular, you
# can't use 4.2's -R (make initialized data shared and readonly).

# The kernel modules are divided into the following groups:
#
#   Low-level terminal I/O and low-level display modules
#   High-level terminal I/O and window manager modules
#   Low-level file I/O
#   High-level process control
#   Extension language modules
#   System-independent modules
    
## Low-level terminal I/O and low-level display modules
#
DspVScreen.o:	DspVScreen.c $(CONFIG) emalloc.h \
		$(BUFFERH) $(EXOBH) $(SYSKBDH) \
		mouse.h states.h $(TRMH) $(VSCREENH)
DspTrm.o:	DspTrm.c $(CONFIG) $(EXOBH) emalloc.h \
		$(KEYBOARDH) $(CHANH) $(TRMH)
DspFrame.o:	DspFrame.c $(CONFIG) $(EXOBH) emalloc.h $(BUFFERH) \
		$(KEYBOARDH) $(CHANH) $(TRMH) $(FRAMEH)
DspTextFrame.o:	DspTextFrame.c $(CONFIG) emalloc.h \
		$(EXOBH) $(BUFFERH) mouse.h $(WINDOWH) \
		$(TRMH) $(FRAMEH) $(VSCREENH) $(FONTH)
modeline.o:	$(CONFIG) $(BUFFERH) $(KEYBOARDH) $(WINDOWH) \
		$(EXOBH) states.h $(SYSTTYH)
columns.o:	columns.c $(CONFIG) $(BUFFERH) $(EXOBH) $(FONTH) $(FRAMEH)

keyboard.o:	keyboard.c $(CONFIG) emalloc.h $(BUFFERH) $(EXOBH) \
		mlgen.h mldebug.h \
		$(KEYMAPH) $(EVENTH) $(FRAMEH) $(WINDOWH) states.h

keymem.o:	keymem.c $(CONFIG) emalloc.h $(BUFFERH) $(EXOBH) \
		$(KEYBOARDH) $(FRAMEH) $(WINDOWH) $(EVENTH)

event.o:	event.c	    $(CONFIG) $(EVENTH) $(CHANH) $(EXOBH) \
		$(SYSERRORH) $(SYSSIGH) $(SYSTYPESH) \
		$(KEYBOARDH) $(TRMH)

Kbd.o:		Kbd.c	    $(CONFIG) $(EVENTH) $(CHANH) $(EXOBH) \
		$(SYSERRORH) $(SYSSIGH) $(SYSTYPESH) $(TRMH)

keyecho.o:	keyecho.c $(CONFIG) $(EXOBH) buffer.h mlgen.h $(KEYBOARDH)

waitcmd.o:	waitcmd.c $(CONFIG) $(EXOBH) \
		$(FONTH) $(TRMH) $(FRAMEH) $(EVENTH)

## High-level terminal I/O and window manager modules
#
minibuf.o:	minibuf.c $(CONFIG) $(KEYMAPH) meta.h \
		$(BUFFERH) \
		mldebug.h mlgen.h $(EXOBH) \
		$(WINDOWH) $(FRAMEH) states.h 
typein.o:	typein.c $(CONFIG) $(BUFFERH) \
		meta.h $(KEYMAPH) \
		mlgen.h mldebug.h $(EXOBH) \
		states.h $(WINDOWH)

wordlist.o:	wordlist.c $(CONFIG) $(BUFFERH) \
		meta.h $(KEYMAPH) \
		mlgen.h $(EXOBH) \
		states.h $(WINDOWH) $(FRAMEH)

wincmd.o:	wincmd.c $(CONFIG) $(BUFFERH) $(EXOBH) $(KEYBOARDH) \
		$(WINDOWH) $(FRAMEH)
winsave.o:	winsave.c $(CONFIG) $(BUFFERH) $(EXOBH) \
		$(WINDOWH) $(FRAMEH)
winspecial.o:	winspecial.c $(CONFIG) $(BUFFERH) $(EXOBH) \
		$(WINDOWH) $(FRAMEH)
winview.o:	winview.c $(CONFIG) $(BUFFERH) $(EXOBH) $(KEYBOARDH) \
		$(WINDOWH) $(FRAMEH)
window.o:	window.c $(CONFIG) $(BUFFERH) $(EXOBH) \
		$(WINDOWH) $(FRAMEH) emalloc.h $(KEYBOARDH)

## High-level (user-accessible) file I/O
#
filecmds.o:	filecmds.c $(CONFIG) $(SYSDIRH) $(SYSFILEH) $(EXOBH) \
		$(KEYBOARDH) $(BUFFERH) $(FRAMEH) \
		states.h undo.h

## Low-level file I/O and filename manipulation
#
filebuf.o:	filebuf.c   $(CONFIG) $(SYSFILEH)
filecomp.o:	filecomp.c $(CONFIG) $(SYSDIRH) $(SYSFILEH)
fileio.o:	fileio.c $(CONFIG) $(SYSTYPESH) $(SYSDIRH) $(SYSFILEH) \
		$(EXOBH) mlgen.h $(BUFFERH) \
		$(FRAMEH) undo.h emalloc.h

## High-level process control
# low-level process control is in system-dependent library (e.g. D.unix)
#
Chan.o:		Chan.c $(CONFIG) $(EVENTH) $(TRMH) $(CHANH) \
		$(SYSSIGH) emalloc.h  emacsdump.h \
		$(BUFFERH) $(EXOBH) $(KEYBOARDH) mlgen.h $(WINDOWH)

ChanCmd.o:	ChanCmd.c $(CONFIG) $(CHANH) \
		$(SYSSIGH) emalloc.h emacsdump.h \
		$(BUFFERH) $(EXOBH) $(KEYBOARDH) mlgen.h $(WINDOWH)

## Extension language modules
#
mlargs.o:	mlargs.c $(CONFIG) $(EXOBH) exobname.h mlcompile.h \
		$(BUFFERH) $(KEYBOARDH)
mlarith.o:	mlarith.c $(CONFIG) emalloc.h $(BUFFERH) $(EXOBH)
mlcompile.o:	mlcompile.c $(CONFIG) emalloc.h $(SYSFILEH) \
		meta.h $(FRAMEH) $(BUFFERH) states.h \
		mlcompile.h $(EXOBH)
mldebug.o:	mldebug.c $(CONFIG) $(EXOBH) $(BUFFERH) $(WINDOWH)
mlexec.o:	mlexec.c $(CONFIG) emalloc.h $(BUFFERH) \
		$(EXOBH) exobname.h mlcompile.h mldebug.h
mlfuncs.o:	mlfuncs.c $(CONFIG) emalloc.h $(BUFFERH) \
		$(EXOBH) mlcompile.h
mlgen.o:	mlgen.c $(CONFIG) $(BUFFERH) $(KEYBOARDH) $(EXOBH)
mlprims.o:	mlprims.c $(CONFIG) emalloc.h $(BUFFERH) \
		$(EXOBH) mlcompile.h mldebug.h mlgen.h \
		$(WINDOWH) search.h
mlvars.o:	mlvars.c $(CONFIG) $(BUFFERH) $(FRAMEH) \
		$(EXOBH) emalloc.h

## Miscellaneous system-independent modules
#
messages.o:	messages.c $(CONFIG)
version.o:	version.c $(CONFIG)

abbrev.o:	abbrev.c $(CONFIG)  emalloc.h $(EXOBH) $(KEYBOARDH) \
		$(BUFFERH) abbrev.h syntax.h $(SYSFILEH)
automode.o:	automode.c $(CONFIG) emalloc.h $(BUFFERH) \
		$(EXOBH) mlgen.h $(KEYBOARDH)
exobexec.o:	exobexec.c $(CONFIG) $(KEYBOARDH) $(KEYMAPH) \
		$(BUFFERH) $(EXOBH) mldebug.h mlgen.h $(FRAMEH)
bufcmd.o:	bufcmd.c $(CONFIG) $(BUFFERH) $(KEYBOARDH) $(WINDOWH) $(EXOBH)
buffer.o:	buffer.c $(CONFIG) emalloc.h $(EXOBH) \
		$(BUFFERH) $(FRAMEH) $(WINDOWH) \
		abbrev.h syntax.h undo.h mlgen.h
casefiddle.o:	casefiddle.c $(CONFIG) $(BUFFERH) $(EXOBH) $(KEYBOARDH) \
		$(FRAMEH) syntax.h
common.o:	common.c $(CONFIG) emalloc.h
compat.o:	compat.c $(CONFIG) $(SYSFILEH) $(EXOBH) \
		$(BUFFERH) $(KEYBOARDH) search.h $(FRAMEH)
dbcmd.o:	dbcmd.c $(CONFIG) emalloc.h $(BUFFERH) $(EXOBH) \
		ndbm.h undo.h $(FRAMEH) 
emacs.o:	emacs.c $(CONFIG) $(SYSFILEH) $(KANJIH) \
		$(CHANH) $(BUFFERH) $(EXOBH) \
		$(TRMH) $(FRAMEH) $(KEYBOARDH) \
		states.h emacsdump.h
main.o:		main.c $(CONFIG) 2malloc.h mlgen.h $(KANJIH)
errlog.o:	errlog.c $(CONFIG) emalloc.h $(BUFFERH) $(EXOBH) \
		search.h $(FRAMEH)
hook.o:		hook.c $(CONFIG) $(BUFFERH) $(EXOBH) $(KEYBOARDH) mlgen.h
kbdmac.o:	kbdmac.c $(CONFIG) emalloc.h $(BUFFERH) $(EXOBH) $(FRAMEH)
keybind.o:	keybind.c $(CONFIG) $(BUFFERH) $(EXOBH) $(KEYMAPH)
keymap.o:	keymap.c $(CONFIG) emalloc.h $(BUFFERH) \
		$(EXOBH) exobname.h $(KEYMAPH) $(FRAMEH)
exobname.o:	exobname.c $(CONFIG) emalloc.h $(BUFFERH) \
		$(EXOBH) exobname.h meta.h $(KEYMAPH)
marker.o:	marker.c $(CONFIG) emalloc.h $(BUFFERH)
apropos.o:	apropos.c $(CONFIG) stringdefs.h $(BUFFERH) \
		$(EXOBH) exobname.h $(KEYBOARDH) $(KEYMAPH) $(FRAMEH)
KeyName.o:	KeyName.c $(CONFIG) emalloc.h $(BUFFERH) \
		$(EXOBH) meta.h abbrev.h $(FONTH) $(FRAMEH)
pfxarg.o:	pfxarg.c $(CONFIG) $(BUFFERH) $(FRAMEH) \
		$(EXOBH) $(KEYBOARDH) 
editcmd.o:	editcmd.c $(CONFIG) $(BUFFERH) $(EXOBH) \
		$(FONTH) $(KEYBOARDH) syntax.h undo.h
syntax.o:	syntax.c $(CONFIG) emalloc.h $(BUFFERH) $(EXOBH) \
		$(KEYMAPH) syntax.h search.h $(FRAMEH)
undo.o:		undo.c $(CONFIG) $(BUFFERH) $(EXOBH) $(KEYBOARDH) \
		$(FRAMEH) undo.h

searchcmd.o:	searchcmd.c $(CONFIG) emalloc.h $(BUFFERH) $(EXOBH) \
		syntax.h search.h $(FRAMEH)
search.o:	search.c     $(CONFIG) $(BUFFERH) $(EXOBH) \
		$(KEYBOARDH) syntax.h search.h $(SYSTTYH) $(FRAMEH)
	$(CC) -c $(SRCHCFLAGS) search.c


# the following is used to force execution of actions even if the targets
# are "up to date"
always:

#IF NOT_XNX286

# depend creates a list of Makefile dependencies based on the .h files
# included by the .c sources.
#
AWK = /bin/awk
depend:
	-grep '^#include' *.c | grep -v '<' | \
	      sed 's/:[^"]*"\([^"]*\)".*/: \1/' | \
	      sed 's/\.[cs]:/.o:/' | sed 's,^../[a-z]*/,,' | \
	${AWK} ' { if ($$1 != prev) { print rec; rec = $$0; prev = $$1; } \
		else { if (length(rec $$2) > 78) { print rec; rec = $$0; } \
		       else rec = rec " " $$2 } } \
	      END { print rec } ' > makedep
# RCS files
.SUFFIXES:  .c,v    # maybe this needs to be first?
.c,v.o:
	co -q $*.c
	$(CC) $(CFLAGS) -c $*.c
	rm -f $*.c
.c,v.a:
	co -q $*.c
	$(CC) $(CFLAGS) -c $*.c
	ar rv $@ $*.o
	rm -f $*.c $*.o
.c,v:
	co -q $*.c
	$(CC) $(CFLAGS) $(LDFLAGS) $*.c -o $@
	rm -f $*.c
#ENDIF

#------------------------------------------------------------------------
# Compress all necessary files.
#------------------------------------------------------------------------

SOURCEFILES= $(C_SRC)

compressfiles: compressdir
	-@for file in $(SOURCEFILES) ; \
	do \
	    if [ -f $$file ] ; then \
		if [ -f $$file.Z ] ; then \
		    Znewer=`find $$file.Z -newer $$file -print` ; \
		    if [ -l "$$Znewer"x -ne 1 ] ; then \
			echo "$$file.Z newer than $$file -- no action" ;\
		    else \
			echo "compressing $$file over older $$file.Z" ;\
			PATH="$(BINDIR):$(EBINDIR)" compress -f $$file ;\
		    fi \
		else \
		    echo "compressing $$file" ; \
		    PATH="$(BINDIR):$(EBINDIR)" compress -f $$file ; \
		fi \
	    else \
		echo "no $$file" ; \
	    fi \
	done

uncompressfiles: uncompressdir
	-@for file in $(SOURCEFILES) ; \
	do \
	    if [ -f $$file.Z ] ; then \
		if [ -f $$file ] ; then \
		    Znewer=`find $$file -newer $$file.Z -print` ; \
		    if [ -l "$$Znewer"x -ne 1 ] ; then \
			echo "$$file newer than $$file.Z -- no action" ;\
		    else \
			echo "uncompressing $$file.Z over older $$file" ;\
			PATH="$(BINDIR):$(EBINDIR)" uncompress -f $$file.Z ;\
		    fi \
		else \
		    echo "uncompressing $$file.Z" ; \
		    PATH="$(BINDIR):$(EBINDIR)" uncompress -f $$file.Z ; \
		fi \
	    else \
		echo "no $$file.Z" ; \
	    fi \
	done


compressdir:
	-@for i in * ;\
	do \
	if [ -d $$i ] ; then \
		echo "compressing $$i" ; \
		(cd $$i; \
		make compressfiles "BINDIR=$(BINDIR)" "EBINDIR=$(EBINDIR)") ; \
	fi ; \
	done

uncompressdir:
	-@for i in * ; \
	do \
	if [ -d $$i ] ; then \
		echo "un-compressing $$i" ; \
		(cd $$i; \
		make uncompressfiles "BINDIR=$(BINDIR)" "EBINDIR=$(EBINDIR)") ; \
	fi ; \
	done
