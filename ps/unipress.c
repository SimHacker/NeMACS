/* unipress.c	    unipress logo
 *
 * Compile this into execute this file to draw unipress logo in current canvas
 * NOTE: Args to C functions are given in reverse order to compensate for a
 * slight bug in c2ps.
 */

topofstack () { }
pushstring (s) char s; { return s; }
pushint (i) int i; { return i; }


int letterthick;
int separation;
int offset;

int xp1;
int yp2;

int xp11;
int xp9;
int xp10;
int xp3;

int yp4;
int yp5;
int yp6;
int yp8;
int yp13;
int yp14;
int yp3;


u ()
{
    moveto (150, 0);
    arc (0, 180, 35, 35, 35);
    lineto (150, 70);
}

n ()
{
    moveto (0, 0);
    arcn (0, 180, 35, 70, 35);
    lineto (0, 70);
}

i ()
{
    moveto (0, 0);
    lineto (115, 0);

    moveto (137, letterthick / 2);
    arc (360, 0, letterthick/ 6, 137, 0);
}

p ()
{
    moveto (0, 0);
    arcn (270, 180, 35, 110, 35);
    moveto (70, 15);
    closepath ();
}

r ()
{
    moveto (0, 0);
    arcn (90, 180, 35, 70, 35);
}


e ()
{
    int x, y;

    moveto (letterthick*3, letterthick*3);
    currentpoint ();
    y = topofstack ();
    x = topofstack ();
    arc (x, y, y - letterthick, 45, 342); /*  dup letterthick sub 45 342 arc*/
    arc (342, 45, y - letterthick, y, x);
}

s ()
{
    moveto (yp2, xp1);
    curveto (yp5, xp3, yp4, xp3, yp2, xp3);
    curveto (yp8, xp9, yp8, xp10, yp6, xp3);
    curveto (yp14, xp1, yp13, xp1, yp8, xp11);
    curveto (yp3, xp3, yp3, xp1, yp3, xp1);
}

/*********************  program  ******************************/

/* linelength linethick linesclip   -- draw line stencil with fat lines
 */

linesclip (linethick, linelength)
int linethick, linelength;
{
    int i;

    setlinewidth (linethick);
    moveto ( ((separation - linethick)/2)  + offset, -letterthick);
    i = 16;
    while (i-- > 0) {
	currentpoint ();
	    rlineto (0, linelength);
	moveto ();
	rmoveto (separation, 0);
    }
    strokepath ();
    clip ();
    newpath ();
}

/* ufrag (linewidth)   -- draw fragment of U
 */
ufrag (linewidth)
int linewidth;
{
    gsave ();
	linesclip (linewidth, 60);
	setlinewidth (letterthick);
	u ();
	stroke ();
    grestore ();
    translate (0, letterthick);
}

/* ---------------------------------------------------------------------- */

/* linewidth allunipress	-- draw all letters
 */
allunipress (linewidth)
int linewidth;
{
    gsave ();
    linesclip (linewidth, 720);

    setlinewidth (letterthick);

    u ();
    translate (- letterthick/2, 70 + (4*letterthick/3));
    n ();
    translate (0, 70 + (4 * letterthick/3));
    i ();
    translate (0, 4 * letterthick/3);
    p ();
    translate (0, 60 + (4 * letterthick/3));
    r ();
    translate (-10, letterthick);
    e ();
    translate (letterthick, 100 + 4*letterthick/3);
    s ();
    translate (0, 60 + 4*letterthick/3);
    s ();
    stroke ();
    grestore ();
}


unipress ()
{
    xp1 = 0;
    yp2 = 0;
    xp11 = 32;
    xp9 = 36;
    xp10 = 44;
    xp3 = 72;
    yp4 = 3;
    yp5 = 18;
    yp6 = 33;
    yp8 = 45;
    yp13 = 60;
    yp14 = 72;
    yp3 = 90;

    translate (30, 60);
    setlinequality (1);

    erasepage ();

    ufrag (2);
    ufrag (4);
    allunipress (8);
}


main ()
{
    letterthick = 23;
    separation	= 10;
    offset	= -9;

    unipress ();

    showpage ();
    
}
