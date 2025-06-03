/* xmf.c	X9700 Multi-font postprocessor for ul output
 *
 */
#include <stdio.h>

#define NORMFONTCHAR	'1'
#define BOLDFONTCHAR	'2'

#define LINELEN	    300

char linebuf[2*LINELEN], formatbuf[LINELEN], outbuf[2*LINELEN];

main()
{
    while (readline() != EOF) {
	procformat();
	puts(outbuf);
    }
    return(0);
}  /* main */


/* readline
 *
 * Reads line from stdin into linebuf.  If the line has an overstruck
 * format line after it, reads that line into formatbuf.
 * If the first character of formatbuf is a null,  then there was no
 * overstruck format line.
 *
 * Returns:	EOF	if EOF encountered on input
 *		0	otherwise
 */
readline()
{
    char *p = linebuf;
    int c;
    static int eflag = 0;

    if (eflag)
	return(EOF);
    *formatbuf = *linebuf = 0;
    while (c = getchar()) {
	*p = 0;
	if (c == EOF) {
	    eflag = EOF;
	    break;
	}
	if (c == '\r') {
	    p = formatbuf;
	    continue;
	}
	if (c == '\n')
	    return(0);
	*p++ = c;
    }
}  /* readline */


/* procformat
 *
 * process the format line.  Replaces with spaces the characters in
 * linebuf whose corresponding position in formatbuf have '_'.
 * Constructs in linebuf the completed line, with the line text, the
 * font character, and the format line.
 */
procformat()
{
    char *po = outbuf;
    char *pl = linebuf;
    char *pf = formatbuf;
    int	 nsflag = 0;

    *po = NORMFONTCHAR;
    if (*formatbuf) {
	while (*pf) {
	    if (*pf == '_') {	/* if format char is _ */
		*pf = *pl;	/* replace it with real char */
		*pl = ' ';	/* replace real char with space */
	    }
	    pf++;
	    pl++;
	}
	for (pl = linebuf; *pl ; pl++)
	    if (*pl != ' ')
		nsflag = 1;
	if (nsflag) {
	    *pl++ = '\r';
	    *pl++ = BOLDFONTCHAR;
	}
	else {
	    pl = linebuf;
	    *po = BOLDFONTCHAR;
	}
	strcpy(pl, formatbuf);
    }
    strcpy(++po, linebuf);
}
