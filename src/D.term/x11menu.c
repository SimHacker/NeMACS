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

/* problem: click too fast and won't get the buttonrelease event! */

#include "menu.h"

InitMenu(dpy, window, name, fontname, hpad, vpad, fore, back, borderwidth,
	 item_list, menu)
Display *dpy;
Window window;
char *name, *fontname;
int hpad, vpad;
unsigned long fore, back;
int borderwidth;
char **item_list;
MenuInfo *menu;
{
  int len, each;
  XFontStruct *fs;
  XWindowAttributes wa;
  XGCValues gcv;

  menu->dpy = dpy;
  menu->window = window;
  menu->name = name;
  menu->item_list = item_list;
  menu->borderwidth = borderwidth;
  menu->hpad = hpad;
  menu->vpad = vpad;

  gcv.foreground = fore;
  gcv.background = back;
  gcv.line_width = borderwidth;
  fs = XLoadQueryFont(dpy, fontname);
  gcv.font = fs->fid;
  menu->gc = XCreateGC(dpy, window,
		       GCForeground | GCBackground | GCLineWidth | GCFont,
		       &gcv);
  gcv.foreground = back;
  gcv.background = fore;
  menu->gc_inv = XCreateGC(dpy, window,
			   GCForeground | GCBackground | GCLineWidth | GCFont,
			   &gcv);

  menu->ascent = fs->max_bounds.ascent;
  menu->item_h = fs->max_bounds.ascent+fs->max_bounds.descent;
  menu->item_w = XTextWidth(fs, name, strlen(name));
;
  for (menu->item_count=0; menu->item_list[menu->item_count];
       menu->item_count++) {
    len = XTextWidth(fs, menu->item_list[menu->item_count],
		     strlen(menu->item_list[menu->item_count]));
    if (len > menu->item_w)
      menu->item_w = len;
  }
  menu->item_h += vpad*2;
  menu->item_w += hpad*2+1;	/* Why add 1? */

  menu->width = menu->item_w+2*borderwidth;
  menu->height = (menu->item_count+1)*(menu->item_h+borderwidth)+2*borderwidth;

  XGetWindowAttributes(dpy, window, &wa);
  menu->image = XCreatePixmap(dpy, window, menu->width, menu->height,
			      wa.depth);
  menu->save = XCreatePixmap(dpy, window, menu->width, menu->height, wa.depth);

  XFillRectangle(dpy, menu->image, menu->gc_inv, 0, 0,
		 menu->item_w+borderwidth, menu->height);
  XDrawString(dpy, menu->image, menu->gc, hpad+borderwidth,
	      vpad+borderwidth+menu->ascent, name, strlen(name));
  XDrawRectangle(dpy, menu->image, menu->gc, 0, 0, menu->item_w+borderwidth,
		 menu->item_h+borderwidth);
  for (each=0; each<menu->item_count; each++) {
    XDrawString(dpy, menu->image, menu->gc, hpad+borderwidth,
		menu->item_h+2*borderwidth+each*(menu->item_h+borderwidth)+
		  vpad+borderwidth+menu->ascent,
		menu->item_list[each], strlen(menu->item_list[each]));
    XDrawRectangle(dpy, menu->image, menu->gc, 0,
		   menu->item_h+2*borderwidth+each*(menu->item_h+borderwidth),
		   menu->item_w+borderwidth, menu->item_h+borderwidth);
  }
}

FinishMenu(menu)
MenuInfo *menu;
{
  XFreePixmap(menu->dpy, menu->image);
  XFreePixmap(menu->dpy, menu->save);
  XFreeGC(menu->dpy, menu->gc);
}

#define invert(num) \
  XFillRectangle(menu->dpy, menu->window, menu->gc, x0+menu->borderwidth, \
		 y0+menu->item_h+3*menu->borderwidth+ \
		   (num)*(menu->item_h+menu->borderwidth), \
		 menu->item_w, menu->item_h); \
  XDrawString(menu->dpy, menu->window, menu->gc_inv, \
	      x0+menu->hpad+menu->borderwidth, \
	      y0+menu->item_h+2*menu->borderwidth+ \
	      (num)*(menu->item_h+menu->borderwidth)+ \
	      menu->vpad+menu->borderwidth+menu->ascent, \
	      menu->item_list[(num)], strlen(menu->item_list[(num)]));

#define uninvert(num) \
  XFillRectangle(menu->dpy, menu->window, menu->gc_inv, x0+menu->borderwidth, \
		 y0+menu->item_h+3*menu->borderwidth+ \
		   (num)*(menu->item_h+menu->borderwidth), \
		 menu->item_w, menu->item_h); \
  XDrawString(menu->dpy, menu->window, menu->gc, \
	      x0+menu->hpad+menu->borderwidth, \
	      y0+menu->item_h+2*menu->borderwidth+ \
	      (num)*(menu->item_h+menu->borderwidth)+ \
	      menu->vpad+menu->borderwidth+menu->ascent, \
	      menu->item_list[(num)], strlen(menu->item_list[(num)]));

int
DoMenu(menu, x, y)
MenuInfo *menu;
int x, y;
{
  XWindowAttributes wa;
  int x0, y0, item, newitem;
  XEvent ev;

  XGetWindowAttributes(menu->dpy, menu->window, &wa);
  if (wa.width < menu->width || wa.height < menu->height)
    return(FAILURE);

  x0 = x-menu->width/2;
  y0 = y-1.5*menu->item_h;
  if (wa.width < x0+menu->width)
    x0 -= x0+menu->width-wa.width;
  if (wa.height < y0+menu->height)
    y0 -= y0+menu->height-wa.height;
  if (x0 < 0)
    x0 = 0;
  if (y0 < 0)
    y0 = 0;

  if (XGrabPointer(menu->dpy, menu->window, TRUE,
		   ButtonReleaseMask | PointerMotionMask,
		   GrabModeAsync, GrabModeAsync, None, None, CurrentTime) !=
      GrabSuccess) {
    XCopyArea(menu->dpy, menu->save, menu->window, menu->gc,
	      0, 0, menu->width, menu->height, x0, y0);
    return(FAILURE);
  }

  XCopyArea(menu->dpy, menu->window, menu->save, menu->gc, x0, y0, menu->width,
	    menu->height, 0, 0);
  XCopyArea(menu->dpy, menu->image, menu->window, menu->gc, 0, 0, menu->width,
	    menu->height, x0, y0);

  item = 0;
  ev.type = MotionNotify;
  ev.xmotion.x = x;
  ev.xmotion.y = y;

  while (TRUE) {
    switch (ev.type) {

    case MotionNotify:
      x = ev.xmotion.x;
      y = ev.xmotion.y;
      if (x < x0 || x >= x0+menu->width || y < y0 || y >= y0+menu->height) {
	XUngrabPointer(menu->dpy, CurrentTime);
	XSetFunction(menu->dpy, menu->gc, GXcopy);
	XCopyArea(menu->dpy, menu->save, menu->window, menu->gc,
		  0, 0, menu->width, menu->height, x0, y0);
	return(0);
      }
      newitem = (y-y0-menu->item_h-3*menu->borderwidth);
      if (newitem > 0)
	newitem = newitem/(menu->item_h+menu->borderwidth) + 1;
      if (newitem < 1) {
	newitem = 0;
	if (item) {
	  uninvert(item-1);
	}
      } else {
	if (item != newitem && item) {
	  uninvert(item-1);
	}
	if (item != newitem && newitem) {
	  invert(newitem-1);
	}
      }
      item = newitem;
      break;
    
    case ButtonRelease:
      XUngrabPointer(menu->dpy, CurrentTime);
      XSetFunction(menu->dpy, menu->gc, GXcopy);
      XCopyArea(menu->dpy, menu->save, menu->window, menu->gc,
		0, 0, menu->width, menu->height, x0, y0);
      return(item);
    }

    XMaskEvent(menu->dpy, ButtonReleaseMask | PointerMotionMask, &ev);
  }
}
