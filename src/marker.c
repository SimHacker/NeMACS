/* marker.c	marker  manipulation primitives
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * NOTE: ToMark is in the file buffer.c
 */

#include "config.h"
#include "defs.h"
#include "messages.h"

#include "emalloc.h"

#include "buffer.h"



/* NewMark creates a new marker */
visible struct marker *
NewMark ()
{
    register struct marker *m;

    DoMalloc (m, (struct marker *), sizeof (struct marker),
	      return (0), "NewMark");
    m->m_buf = NULL;
    m->m_pos = 0;
    m->m_modified = FALSE;
    m->m_next = NULL;
    m->m_prev = NULL;
    m->m_pop = NULL;
    m->m_stime = 0;
    return (m);
}

/* DestMark destroys a marker */
visible
DestMark (m)
register struct marker *m;
{
    if (m) {
	DelinkMark (m);
	DoFree ((char *) m, "DestMark");
    }
}


/* LinkMark links a given marker into a buffer's marker list. */
visible
LinkMark (m, b)
register struct marker *m;
register struct buffer *b;
{
    m->m_buf = b;
    m->m_modified = FALSE;
    m->m_prev = NULL;
    m->m_next = b->b_markset;
    /* if the buffer already had a marker then set its previous pointer to
       this new marker. */
    if (m->m_next)
	m->m_next->m_prev = m;

    b->b_markset = m;		/* Reroot the list. */
}

/* DelinkMark removes a marker from a list of markers
    {2} made public to work with LinkMark for the mark-stack commands */
visible
DelinkMark (m)
register struct marker *m;
{
    if (m == NULL || m->m_buf == NULL)
	return;
    if (m->m_prev)
	m->m_prev->m_next = m->m_next;
    else
	m->m_buf->b_markset = m->m_next;
    if (m->m_next)
	m->m_next->m_prev = m->m_prev;
}



/* SetMark sets a marker m in buffer b at position p
   {2} part of this split out to form LinkMark */
visible
SetMark (m, b, p)
register struct marker *m;	/* the marker to link in */
register struct buffer *b;	/* the buffer to link it to */
bufpos          p;		/* the position of the marker */
{
    if (m == NULL) {
	error (Err_uninitmarker);
	return;
    }
    DelinkMark (m);
    if (p < 1) {
	error2 (Err_badsetmark, (long) p);
	p = 1;
    }
    LinkMark (m, b);
    m->m_pos = p;
    m->m_stime++;
#if 0
    /* I claim this is not necessary because LinkMark always sets
       b->markset to m.  Thus the test will always succeed, and the
       assignment is degenerate. -mg */
    if (b->b_markset)
	m->m_pop = b->b_markset->m_pop; /* {2} point to old mark pop field */
#endif
    if (b == bf_cur) {
	if (p > s1_cache + 1)    /* compensate for gap position */
	    m->m_pos += gap_cache;
    } else if (p > b->b_size1 + 1)
	m->m_pos += b->b_gap;
}



#if	FULL_EMACS
/* CopyMark copies the value of the source marker to the destination,
 * handling all the nasty linking and delinking
 *
 * Returns:	pointer to the destination marker
 */
visible struct marker *
CopyMark (dst, src)
register struct marker *dst, *src;
{
    SetMark (dst, src->m_buf, (bufpos) 1);
    dst->m_pos = src->m_pos;
    return (dst);
}

#endif	/* FULL_EMACS */
