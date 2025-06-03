/* vmin.c	test USG tty driver VMIN/VTIME feature
 *
 * This program is provided as an aid in determining which settings of VMIN
 * and VTIME are correct when porting Emacs to a new System V Unix system.
 */
#include <stdio.h>
#include <termio.h>

main ()
{
    char c;
    int cc;
    struct termio t, old;
    (void) ioctl (0, TCGETA, &old);
    t = old;
    t.c_lflag &= ~ICANON;
    t.c_cc[VMIN] = 1;		/* try changing these two lines */
    t.c_cc[VTIME] = 10;		/* try changing these two lines */
    (void) ioctl (0, TCSETAW, &t);
    for (;;) {
	cc = read (0, &c, 1);
	(void) printf (" cc = %d    c = %02x\n", cc, c);
	Fflush (stdout);
	if (c == 3)
	    break;
    }
    (void) ioctl (0, TCSETAW, &old);
    return (0);
}
