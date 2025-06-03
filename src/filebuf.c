/* filebuf.c	simple portable buffered file I/O based on file.c
 *
 *	    Copyright 1987  Unipress Software Inc.
 *
 */

#include "config.h"
#include "defs.h"
#include "messages.h"
#include "portfile.h"
#include "emalloc.h"	/* for DoMalloc/DoFree in BufOpen */

#if !USE_STDIO_BUFFER

/* _BufFill is internally  used by the BufGetC macro.
 *
 * It reads a buffer full of characters from the file, and returns the first
 * character just read into the buffer, or EOF if there are no more characters
 * left in the file.  If an error occurs, returns EOF.
 */
visible int
_BufFill (fp)
register BufferedFile *fp;
{
    fp->bufcount = file_read (fp->fd, fp->buffer, (bufpos) sizeof (fp->buffer));

    if (fp->bufcount < 0) {
	/* "couldn't read" error */
	return (EOF);
    }
    if (fp->bufcount == 0)
	return (EOF);

    fp->bufcount--;
    fp->bufptr = fp->buffer;
    return (*fp->bufptr++ & 0xff);
}

/* On MACH_TITAN BufGetC is a function in filebuf.c to work around a
 * compiler bug.  On other machines, it is a macro in portfile.h.
 */
#if MACH_TITAN
hidden
BufGetC(fp)
BufferedFile *fp;
{
        if ((fp)->bufcount > 0) {
                (fp)->bufcount--;
                return *(fp)->bufptr++;
        } else
                return _BufFill (fp);
}
#endif  MACH_TITAN

/* BufFlush writes the characters that have accumulated in the file's output
 * buffer (via BufPutC, BufWrite, etc.)  out to the file.  If writing to the
 * file incurs an error, returns FAIL, otherwise returns SUCCEED.
 */
BufFlush (fp)
BufferedFile *fp;
{
    if (fp->bufcount > 0) {
	if (file_write (fp->fd, fp->buffer, (bufpos) fp->bufcount) < 0) {
	    /* "couldn't write" error */
	    return (FAIL);
	}
    }
    fp->bufcount = 0;
    fp->bufptr = fp->buffer;
    return (SUCCEED);
}



/* BufOpen opens the file whose name is given, for reading if mode is "r" or
 * writing if mode is "w".  If the file was opened successfully, returns a
 * pointer to a struct BufFile that may be given to BufRead, BufWrite,
 * BufClose, etc.  If the file cannot be opened, returns NULL.  In that case,
 * file_error may be called to signal the error via the Emacs error mechanism.
 */
visible BufferedFile *
BufOpen (name, mode)
char *name;	    /* name of file to open */
char *mode;	    /* "r" or "w" */
{
    register struct BufFile *fp;
    int fd;

    if (name == NULL)
	return (NULL); /* This saves time and core dumps */

    if (*mode == 'r') {
	fd = file_open (name, O_RDONLY);
    } else {
	fileperms perm;

	setperm (perm, PublicPerms);
	fd = file_create (name, &perm);
    }
    if (fd < 0)
	return (NULL);	/* "couldn't open" error */

    /* NOTE:  this will leave the fd open if malloc fails!!
     */
    DoMalloc (fp, (struct BufFile *), sizeof (struct BufFile),
		return (NULL), "BufOpen:BufFile");
    fp->fd = fd;
    Strncpy (fp->filename, name, sizeof (fp->filename)-1);
    fp->bufcount = 0;
    fp->bufptr = fp->buffer;
    return (fp);
}

/* BufClose closes the file previously opened by BufOpen.
 */
BufClose (fp)
BufferedFile *fp;
{
    BufFlush (fp);
    file_close (fp->fd);
    DoFree (fp, "BufClose");
}

visible int
BufRead (buf, itemsize, count, fp)
char *buf;
int itemsize;
bufpos count;
BufferedFile *fp;
{
    register int c;

    count *= itemsize;
    while (count--) {
	c = BufGetC (fp);
	if (c == EOF)
	    break;
	*buf++ = c;
    }
}

visible int
BufWrite (buf, itemsize, count, fp)
char *buf;
int itemsize;
bufpos count;
BufferedFile *fp;
{
    count *= itemsize;
    while (count--) {
	BufPutC (*buf++, fp);	/* good thing BufPutC evals arg only once... */
    }
}


/* BufGetS reads characters from the stream, which must be open for input, and
 * stores them in the string s.  It reads up to count-1 characters, or until a
 * newline is read, whichever comes first.  A terminating null character is
 * appended to s.  If the newline was read, it is stored in s just before the
 * terminating null.  s is assumed to point to the beginning of an array.
 *
 * If successful, BufGetS returns s.  If EOF is the first character read, then
 * no characters are stored in s, not even the terminating null, and a null
 * pointer is returned.  If an input error occurs, then a null pointer is
 * returned and the string (array) s may be unaltered, partially altered, or
 * may contain invalid data.
 */
visible char *
BufGetS (s, count, fp)
register char *s;
register BufferedFile *fp;
{
    register int c;
    char *s0 = s;

    while (--count) {		/* not count--; we want count-1 iterations */
	c = BufGetC (fp);
	if (c == EOF)
	    break;
	*s++ = c;
	if (c == '\n' || c == '\r')
	    break;
    }
    if (s == s0)
	return (NULL);
    *s = '\0';
    return (s);
}

/* BufPutS writes the null-terminated string s to the stream, which must be
 * open for output.  It does not write the terminating null, nor does it append
 * a newline character after writing out the characters in the string, as does
 * puts.
 */
visible int
BufPutS (s, fp)
register char *s;
register BufferedFile *fp;
{
    while (*s)
	BufPutC (*s++, fp);
}

#else
int filebuf_dummy;	/* to keep symbol table from being empty */
#endif	    /* !USE_STDIO_BUFFER */
