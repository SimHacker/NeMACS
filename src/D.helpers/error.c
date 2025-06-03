/* D.helpers/error.c
 *
 * This file contains simple versions of the error function
 * for the helpers.  In particular, the db* helpers use ndbm.o
 * from the main Emacs directory,  which uses the error function.
 */
#include <stdio.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

char Err_buf[MAXDSPLINELEN + 1];
error(code)
{
    Fprintf(stderr, "%s\n", Err[code]);
}
