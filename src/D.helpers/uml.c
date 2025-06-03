/* D.helpers/uml.c	uncompile compiled ".mo" files.
 *
 * usage: uml filename
 *
 * uml regenerates the MLisp source file from an MLisp object file previously
 * compiled by emacs.  If this seems of little use to you, you then have not
 * made the silly mistake of "rm *.ml" instead of "rm *.mo".
 *
 * SYNOPSIS:
 * 
 * uml will reproduce the MLisp file exactly, except for tabbing and comments
 * (they are not compiled in).  The decompiled MLisp is not very pretty; it
 * has carriage-returns after every identifier (variable, name, call,
 * reference) so as to make it more readable.  (The other alternative is to
 * have no cr-lf's.)
 *
 * IMPLEMENTATION:
 * 
 * Uml just seeks forward, snatching up I_STATEMENTS, then backs up and reads
 * a HERESTR or REMOTESTR depending on what is specified in the I_STATEMENT.
 * On a REMOTESTR, it backs up again to get the symbol.  Uml then emits the
 * symbol according to its mode.  Literals are within quotes, function calls
 * are in ()'s and references are put out literally.
 * 
 * #if !MEMORY
 * 
 * Since uml does everything by seeking around in the file, it uses
 * finite memory - the core size. This will be helpfull for large mo
 * files on small machines, though it is not fastest (nor will it
 * take pipes), it is still pretty fast.
 *
 * #endif
 * 
 * #if MEMORY
 * 
 * Since uml does everything in memory -- you might get a memory allocation
 * failure and termination due to this (see above).  This is a faster version,
 * and works with pipes (unlike not MEMORY) since everything is read in and
 * only memory references need to be done.  I have yet to find it considerably
 * faster than the not MEMORY version, but at least this will work for pipes
 * and will serve as an uncompiling engine for emacs ....
 *
 * #endif
 *
 * I thought the MEMORY version might be a little faster -- but I was a bit
 * off.  It was considerably faster.  See below the log from the system I
 * devleped it on.  An Intergraph InterPro32C (SysV.3, Clipper Chip).  6 Meg
 * of memory.  Running the program from the same disk it was outputting to.
 * No optimization during compile.
 *
 * --------------------------------------------------------------------------
 * barfy /usr2/tpb/src/uml>cp /usr/local/lib/emacs/maclib/Globalpro.mo ./
 *
 * barfy /usr2/tpb/src/uml>time DISK-uml Globalpro.mo > DDDD
 *
 * real    0m2.95s
 * user    0m0.35s
 * sys     0m2.36s
 * barfy /usr2/tpb/src/uml>time MEMORY-uml Globalpro.mo > MMMM
 *
 * real    0m0.66s
 * user    0m0.26s
 * sys     0m0.11s
 * barfy /usr2/tpb/src/uml>
 * --------------------------------------------------------------------------
 *
 * It looks as though the system time was cut down dramatically by the
 * (considerably) fewer system calls. And the user time was cut down
 * by doing pointer arithmatic instead of (what??). Anyway, the overall
 * time elapsed is considerably less.
 *
 * HISTORY:
 *
 * {2}  1-Apr-88 Tp Brisco (brisco) at Unipress
 * 
 * Added #if MEMORY to run completely in memory or disk only.  You
 * should now define MEMORY if you want to run in-memory, or not to work on
 * the disk file directly.  Output is *identical*.
 * 
 * {1} 28-Mar-88 Tp Brisco (brisco) at Unipress
 *	Created.
 * 
 *
 */

#include <sys/types.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include "config.h"
#include "defs.h"
#include "mlcompile.h"

/* +++ CONFIG +++ */

#define MEMORY	    FALSE	/* TRUE to work on in-core copy of the
				 * compiled object code, FALSE to work on the
				 * disk file directly.  The in-core method is
				 * *much* faster.
				 */

/* --- CONFIG --- */

#define OpOf(is) (is).op

char *OpCodeName[] = {
    "NoOpCode",
    "op_string",
    "op_word",
    "op_number",
    "op_call",
    "op_debugtrace",
    "op_libinfo"
};

#if MEMORY
/* Allocate pointer for working. I treat these as
 * linear accessable memory. I.e. we just move
 * forwards or backwards on them.
 */
char * Memory;
char * LocalMemory;
#endif

main (argc, argv)
int     argc;
char    *argv[];
{
    int             fd;
    MLObjHeader     MLO;
    struct stat     statb;
    char *          filename;
#if MEMORY
    /* Only need this to check that we read in all of the
     * file.
     */
    int		    ret;
#endif

    if (argc < 2) {
        printf("Usage: %s <filename>\n", argv[0]);
        exit(0);
    }

    filename = argv[1];

    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        perror(filename);
        exit(1);
    }

    stat(filename, &statb);

#if MEMORY
    /* Allocate memory chunk to handle it*/
    Memory = (char *)malloc(statb.st_size);
    /* LocalMemory is the working variable.
     * Memory will only be used for comparisons.
     * Advance LocalMemory past the EmacsMagic
     */
    LocalMemory = Memory + sizeof(MLObjHeader);
#endif

    /* Handle it -- either read it all into memory, or just check
     * the EmacsMagic.
     */
#if MEMORY
    if ( (ret = read(fd, Memory, statb.st_size)) < (statb.st_size)){
	fprintf(stderr,"Invalid read: Cannot read entire file? (%d)\n", ret);
#endif

#if !MEMORY
    if ( read (fd, &MLO, sizeof(MLObjHeader)) < sizeof(MLObjHeader)){
#endif
	perror("read Memory");
	exit(1);
    }

    /* Fail and exit if this does not have
     * the magic header bytes.
     */
#if MEMORY
    if ( (*((MLObjHeader *)Memory)) != EmacsMagic ) {
#endif
#if !MEMORY
    if ( MLO != EmacsMagic ) {
#endif
	fprintf(stderr,"%s: Not EmacsMagic!\n",filename);
	/* exit(1); */
    }


    /* fd value is unused in MEMORY */
    ParseRest (fd, statb.st_size);

    printf("\n"); /* this is usually necessary */
    close(fd);
}

/*
 * Set up macros to deal with things approriately for
 * MEMORY or not MEMORY (DISK)
 */
#if MEMORY
#define fdtell(f) \
	    ((int)((char *)(f) - (char *)(Memory)))
#define lseek(m, dir, rel) \
	    ((rel == 1)?(m += (int)(dir)):(m = Memory + (dir)))
#define read(m, L, s) if (1) {\
	    Bcopy ((m), (L), (s));m += (s); } else

/* Next statement has a bug. the "m+=s" does *not* get executed */
#if 0
#define CheckReadFail(m, L, s) \
  (((char *)bcopy((char *)(m),(char *)(L),(int)(s)) != (char *)(L))&&(m+=(s)))
#else
#define CheckReadFail(m, L, s) \
	    Bcopy ((m),(L),(s))
#endif

#endif

#if !MEMORY
/* A side effect of lseek is that it returns the current place */
#define fdtell(f) lseek(f, 0L, 1)
#define CheckReadFail(m, L, s) (read(m, L, s) != s)
#endif

/*
 * printLpf -- given a LINKPREFIX, and a place in the file, generate
 * the string refered to by the LINKPREFIX in ``fancy form'' -- i.e.
 * with \n for carriage-return \t for tab etc etc.
 */
char *
printLpf (Lpf, fd)
LINKPREFIX Lpf;
int * fd;
#if MEMORY
/* if running MEMORY, ignore fd and use
 * macros by LocalMemory
 */
#define fd LocalMemory
#endif
{
    char buf[128];
    static char obuf[256];
    int  i, j=0;

    if (Lpf.len > 0) {
        read (fd, buf, Lpf.len);
        buf[Lpf.len] = '\0';
        for (i=0;i<Lpf.len;i++) {
            switch (buf[i]) {
                case '\t':
                    obuf[j++] = '\\';
                    obuf[j++] = 't';
                    break;
                case '\n':
                    obuf[j++] = '\\';
                    obuf[j++] = 'n';
                    break;
                default:
                    if ( buf[i] < ' ' ) {
                        obuf[j++] = '\\';
                        obuf[j++] = '^';
                        obuf[j++] = buf[i] | 0100;
                    } else if ( buf[i] == '\\' && (i == Lpf.len-1)) {
                        obuf[j++] = '\\';
                        obuf[j++] = '\\';
		    } else {
                        obuf[j++] = buf[i];
		    }
		    break;
            }
        }
    }
    obuf[j] = '\0';
    return obuf;
}
#if MEMORY
/* Don't trash next uses of fd */
#undef fd
#endif

/*
 * ParseRest -- the naughty bits of the whole thing. We run along
 * fd until "until" position is found.  If we find an op_call (procedure
 * call) we recurse down with the limitations that the op_call has
 * set on size. This lets us know how far forward the op_call goes
 * -- that is, how many parameters it has. This enables us to emit
 * the closing paren at the correct moment. Along the way, we emit
 * symbols for numeric literals and strings.
 */
ParseRest (fd, until)
int   fd;
int   until;
{
#if MEMORY
/* now trash fd if in MEMORY.
 * have to do it here so as not
 * to screw up the declaration
 */
#define fd LocalMemory
#endif

    long            OldPlace, ROldPlace;
    I_STATEMENT     Ist;
    I_HERESTR       Hst;
    I_REMOTESTR     Rst;
    I_NUMBER        Inb;
    LINKPREFIX      Lpf;
    char            obuf[256];

    while ( fdtell(fd) < until) {

        if ( CheckReadFail(fd, &Ist, sizeof(I_STATEMENT))) {
            fprintf(stderr,"Read failed\n");
            perror("read");
            return;
        }
#if MEMORY
	/* This only needs to be done because the pointer */
	/* Advance part of the CheckReadFail macro does   */
	/* not seem to be executed.                       */
	lseek(fd, sizeof(I_STATEMENT), 1);
#endif

        /* Seek backwards a record size*/
        lseek(fd,  (-1 * sizeof(I_STATEMENT)), 1);

        printf("\n");  /* pretty printing */

        switch ( OpOf(Ist)) {
            case op_call:
            case op_string:
            case op_word:
                if (Ist.ophere) {  /* A HereStr */

                    ROldPlace = fdtell(fd);

                    read (fd, &Hst, sizeof (I_HERESTR));
                    strcpy(obuf, printLpf (Hst.link, fd));

                    OldPlace = ALIGNMENT - (fdtell(fd) % ALIGNMENT);
                    if (lseek (fd, OldPlace, 1) < 0) {
                        perror("lseek ALIGN on I_HERESTR");
                        exit(1);
                    }

                    if (OpOf(Ist) == op_word) {
                        printf(" %s ", obuf);
                    }
                    if (OpOf(Ist) == op_string) {
                        printf(" \"%s\" ", obuf);
                    }
                    if (OpOf(Ist) == op_call) {
                        printf("(%s ", obuf);
                        ParseRest (fd, ROldPlace + Ist.next);
                        printf(")");
                    }
                } else {

                    ROldPlace = fdtell(fd);

                    /* Read the REMOTESTR */
                    read (fd, &Rst, sizeof (I_REMOTESTR));
                    /* Print out the I_STATEMENT */

                    /* Remember where we're currently at */
                    OldPlace = fdtell(fd);
                    /* Seek back to the LINKPREFIX earlier in the file */
                    lseek (fd, (-1 * sizeof(I_REMOTESTR)), 1);
                    lseek (fd, Rst.linkoffset, 1);
                    read(fd, &Lpf, sizeof(LINKPREFIX));
                    strcpy(obuf,printLpf (Lpf, fd));

                    /* Regain our old place */
                    lseek (fd, OldPlace, 0);
                    /* Align forward                                    */
                    /* For some god unknown reason, we don't need to    */
                    /* seek forward ALIGNMENT bytes for REMOTE_STR, or  */
                    /* for anything other than HERESTR's -- don't know  */
                    /* why, but nothing other than the above will suffer*/
                    /* to be aligned.                                   */
                    /* OldPlace = ALIGNMENT - (fdtell(fd) % ALIGNMENT); */
                    /* printf("Aligning forward %d bytes\n", OldPlace); */
                    /* lseek (fd, OldPlace, 1);                     *****/

                    if (OpOf(Ist) == op_word) {
                        printf(" %s ", obuf);
                    }
                    if (OpOf(Ist) == op_string) {
                        printf(" \"%s\" ", obuf);
                    }
                    if (OpOf(Ist) == op_call) {
                        printf("(%s ", obuf);
                        ParseRest (fd, ROldPlace + Ist.next);
                        printf(")");
                    }
                }
                break;
            case op_number:
                read (fd, &Inb, sizeof (I_NUMBER));
                printf   (" %d \n", Inb.val); /* print the value */
                break;
            /* I don't believe these will ever be found in a file */
            /* they are not compiled to the .mo files             */
            case op_debugtrace:
            case op_libinfo:
                printf("debugtrace/libinfo: ??\n");
                exit(1);
                break;
            default:
                printf("Default: (%d)\n",OpOf(Ist));
                exit(1);
                break;
        }
    }                           /* end while */

}


