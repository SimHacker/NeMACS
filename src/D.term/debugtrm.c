/* debugtrm.c	report on status of terminal drivers
 *
 *		Copyright(c) 1984,1985	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 *
 * This module is used only when debugging terminal drivers.  It is enabled by
 * setting DEBUGTRM to TRUE in Trm.h.
 */

#include <stdio.h>
#include "config.h"
#include "defs.h"
#include "Trm.h"
#include "event.h"	    /* for TTinStream etc. */

/* DumpColdTrmReport is invoked just after the driver's TrmXxx setup function
 * has been called, to report on the things that function sets up.  This is
 * one of the very first things that Emacs does during initialization.
 *
 * DumpWarmTrmReport is invoked just after the drivers t_init function has
 * been called, to report on the things that it sets up.  This is done just
 * before the first screen update, at startup and upon resuming after a pause.
 *
 */

DumpColdTrmReport ()
{
Fprintf (stderr, "----------\n\
Using driver %s for terminal type ($TERM) %s\n\
TTYdeviceName = %s\n\
\n\
TTinWindowManager = %d\n\
TTdspIsBitmap = %d\n\
TTYinStream = %d\n\
TTinStream = %d\n\
TTkbdIsTty = %d\n\
TTsupfile = %s\n\
\n\
TTneedspaces = %d\n\
TTHasMeta = %d\n\
TTpadc = %d\n\
\n\
enter_ca_mode = %s\n\
exit_ca_mode = %s\n\
cursor_normal = %s\n\
cursor_visible = %s\n\
auto_right_margin = %d\n\
InverseVideo = %d\n\
",
    TTdriverName,
    TTtermTypeName,

    TTYdeviceName,
    TTinWindowMgr,
    TTdspIsBitmap,
    TTYinStream,
    TTinStream,
    TTkbdIsTty,
    TTsupfile,

    TTneedspaces,
    TTHasMeta,
    TTpadc,

    exit_ca_mode,
    enter_ca_mode,
    cursor_normal,
    cursor_visible,
    auto_right_margin,
    TTinverseVideo
);
    Fflush (stderr);
}


DumpWarmTrmReport ()
{
Fprintf (stderr, "----------\n\
Screen %d columns, %d rows\n\
Hardware tabs = %d\n\
Xon/Xoff flow control = %d\n\
TTYbaudRate = %d\n\
\n\
TTILnpf = %f\n\
TTILnov = %d\n\
TTILpf = %f\n\
TTILov = %d\n\
TTDLnpf = %f\n\
TTDLnov = %d\n\
TTDLpf = %f\n\
TTDLov = %d\n\
\n\
TTICmf = %f\n\
TTICov = %d\n\
TTDCmf = %f\n\
TTDCov = %d\n\
\n",
    TTLines,
    TTColumns,
    TTYusesTabs,
    TTYxonFlow,
    TTYbaudRate,

    TTILnpf,
    TTILnov,
    TTILpf,
    TTILov,
    TTDLnpf,
    TTDLnov,
    TTDLpf,
    TTDLov,
    TTICmf,
    TTICov,
    TTDCmf,
    TTDCov

);
    Fflush (stderr);
}
