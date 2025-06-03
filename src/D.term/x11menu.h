#include <X11/copyright.h>

/*
 * Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts.
 *
 *                         All Rights Reserved
 *
 * Permission to use, copy, modify, and distribute this software and its
 * documentation for any purpose and without fee is hereby granted,
 * provided that the above copyright notice appear in all copies and that
 * both that copyright notice and this permission notice appear in
 * supporting documentation, and that the name of Digital Equipment
 * Corporation not be used in advertising or publicity pertaining to
 * distribution of the software without specific, written prior permission.
 *
 *
 * DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
 * ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
 * DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
 * ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
 * WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
 * ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
 * SOFTWARE.
 */

#if 0
#include <errno.h>
#include <stdio.h>
#include <X11/Xos.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#endif

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#define FAILURE -1

typedef struct _menuinfo {
  Display *dpy;			/* X display */
  Window window;		/* X window to put menu on */
  char *name;			/* Name of menu */
  char **item_list;		/* List of menu selections */
  int item_count;		/* Number of selections */
  GC gc, gc_inv;		/* X graphics contexts (normal & inverted) */
  int width, height;		/* Width & height of entire menu */
  int item_w, item_h;		/* Width & height of each selection */
  int hpad, vpad;		/* Horiz & vertical text spacing */
  int ascent;			/* Font ascent for characters */
  int borderwidth;		/* Borderwidth for lines */
  Pixmap image;			/* Menu image */
  Pixmap save;			/* Backing store for menu bits */
} MenuInfo;

